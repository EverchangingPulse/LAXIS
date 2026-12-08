#include "ide_host.hpp"
#include "native-pair-bindings.hpp"
#include "native-pair-trace.hpp"
#include "port-files.hpp"

#include <filesystem>
#include <fstream>
#include <iostream>
#include <sstream>
#include <stdexcept>

namespace {
namespace fs=std::filesystem;
constexpr std::size_t limit=1024*1024;

void require(bool condition,const char* message) {
    if (!condition) throw std::runtime_error(message);
}

std::string read(const fs::path& path,std::size_t bound=limit) {
    if (!fs::is_regular_file(path) || fs::file_size(path)>bound)
        throw std::runtime_error("Missing or oversized candidate input: "+path.string());
    std::ifstream input(path,std::ios::binary);
    if (!input) throw std::runtime_error("Cannot read candidate input: "+path.string());
    return {std::istreambuf_iterator<char>{input},{}};
}

std::string read_machine_image(const fs::path& path) {
    auto bytes=read(path,laxis::aot::saved_image_size_limit);
    require(bytes.starts_with("LAXAOT2\n") ||
            (bytes.starts_with("LAXAOT1\n") && bytes.size()<=limit),
            "Android image has the wrong format or legacy size");
    return bytes;
}

void check_startup(const fs::path& source_assets,const fs::path& bundle,const fs::path& scratch) {
    const auto source=read(source_assets/"studio.lxs");
    const auto startup=read_machine_image(bundle/"native-startup/studio.lxc");
    lisp::IdeHost::StartupCompanions companions;
    std::size_t remaining=limit;
    for (const auto& entry:fs::directory_iterator(bundle/"native-startup/src/lib")) {
        const auto location=entry.path();
        require(location.extension()==".lxs" && !entry.is_symlink(),"Invalid Studio startup companion");
        const auto name="src/lib/"+location.filename().generic_string();
        auto bytes=read(location,remaining);
        remaining-=bytes.size();
        companions.emplace(name,std::move(bytes));
    }
    require(!companions.empty() && companions.size()<=128,"Invalid Studio companion count");

    constexpr auto dimensions="(360 780 \"LAXIS native build check\")";
    const auto layout="ide/layout-active.lxd";
    // Each run is a full cold start. Release the reference runtime before
    // opening the candidate so the smoke test never holds two full IDEs.
    const auto expected=[&] {
        lisp::IdeHost original(scratch/"reference",source);
        auto model=lisp::IdeHost::json(original.dispatch("init",dimensions,""));
        return std::pair{std::move(model),read(scratch/"reference"/layout)};
    }();
    {
        lisp::IdeHost candidate(scratch/"candidate",source,{},{},{},std::string_view(startup),companions);
        const auto actual=lisp::IdeHost::json(candidate.dispatch("init",dimensions,""));
        require(actual==expected.first,"Candidate Studio startup model differs from the original");
        require(actual.find("IDE error during init")==std::string::npos,"Cold startup reported an IDE error");
        require(read(scratch/"candidate"/layout)==expected.second,"Candidate Studio wrote a different active layout");
        const auto wiki=lisp::IdeHost::json(candidate.dispatch("wiki-search","quick-start",""));
        require(wiki.find("a batch of jobs to finish")!=std::string::npos &&
                wiki.find("No Wiki entries found")==std::string::npos,
                "Packaged graphical Wiki has no Quick Start lesson");
        candidate.dispatch("wiki-close","","");
        const auto git=lisp::IdeHost::json(candidate.dispatch("show-git","",""));
        require(git.find("\"git-target\"")!=std::string::npos &&
                git.find("\"git-shell\"")!=std::string::npos,
                "Git window has no repository toolbar or native Git shell action");
    }
    const auto upgraded=scratch/"upgraded";
    fs::create_directories(upgraded/"ide");
    const auto previous=source+"\n(def old-release-declaration 1)\n";
    { std::ofstream out(upgraded/"ide/studio-active-v239.lxs"); out<<previous; }
    { std::ofstream out(upgraded/"ide/project-user-data.lxd"); out<<"(user-notes \"keep\")\n"; }
    lisp::IdeHost updated(upgraded,source,{},{},{},std::string_view(startup),companions);
    const auto model=lisp::IdeHost::json(updated.dispatch("init",dimensions,""));
    require(model.find("IDE error during init")==std::string::npos &&
            model.find("native reload cannot add or remove declarations")==std::string::npos,
            "Upgrade attempted to hot-load the previous Studio declaration set");
    require(read(upgraded/"ide/studio-active-before-native-upgrade-0.lxs")==previous,
            "Upgrade lost the saved previous IDE source");
    require(read(upgraded/"ide/studio-active-v239.lxs")==source &&
            read(upgraded/"ide/project-user-data.lxd")=="(user-notes \"keep\")\n",
            "Upgrade did not retain the packaged override and unrelated data");
    std::cout << "PASS: exact packaged Studio startup and cold active layout\n";
    std::cout << "PASS: upgraded workspace retains prior source and bundled Quick Start opens\n";
    std::cout << "PASS: packaged Git window exposes the repository toolbar and shell action\n";
}

void check_assistant(const fs::path& source_assets,const fs::path& bundle) {
    using namespace lisp;
    const auto source=read(source_assets/"docs/assistant.lxs");
    const auto image=read_machine_image(bundle/"compiled/assistant.lxc");
    std::istringstream input;
    std::ostringstream output;
    Runtime runtime(input,output);
    runtime.bind_host("platform-call",native_pair::CheckedHostPrimitive{"platform-call",
        [](Runtime&,Environment&,const List&) -> Value { throw Error("Unexpected Assistant gateway call"); }});
    const auto no_deps=[](const std::string&) -> HostLoadSource {
        throw Error("Unpackaged Assistant service dependency");
    };
    (void)laxis::aot::load_file(runtime,"<entry>",{source,"assistant.lxs"},no_deps,image);
    auto& root=NativePairTraceAccess::top_level(runtime);
    for (const auto* name:{"agent-goal-view","agent-memory-view","agent-conversations","assistant-develop-optimized"}) {
        const auto target=root.get(name);
        const auto* function=std::get_if<std::shared_ptr<Function>>(&target.data);
        require(function && *function && is_verified_pair_callable(**function,root),
                "A packaged Assistant entry is not authenticated native code");
    }
    const auto target=root.get("agent-goal-view");
    const auto function=std::get<std::shared_ptr<Function>>(target.data);
    const auto site=read_one("(agent-goal-view platform-call \"\")");
    const auto result=NativePairTraceAccess::invoke_native_multicall(runtime,root,{&site,1},
        *function,{root.get("platform-call"),Value(std::string{})});
    require(result==Value(List{Value(std::string("No saved goal for this conversation."))}),
            "Candidate Assistant returned the wrong empty-goal state");
    std::cout << "PASS: packaged Assistant native service bindings and empty-goal result\n";
}
}

int main(int argc,char** argv) try {
    require(argc==4,"pass the original Android asset directory, staged native assets and a new scratch path");
    const fs::path scratch=argv[3];
    require(fs::create_directory(scratch),"Native Android scratch already exists");
    check_startup(argv[1],argv[2],scratch);
    check_assistant(argv[1],argv[2]);
    return 0;
} catch (const std::exception& error) {
    std::cerr << error.what() << '\n';
    return 1;
}

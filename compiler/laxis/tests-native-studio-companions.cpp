#include "ide_host.hpp"
#include "port-files.hpp"

#include <filesystem>
#include <fstream>
#include <iostream>
#include <stdexcept>

namespace {
namespace fs=std::filesystem;
void require(bool ok,const char* message) {
    if (!ok) throw std::runtime_error(message);
}
std::string read(const fs::path& path) {
    std::ifstream input(path,std::ios::binary);
    require(bool(input),"cannot read test input");
    return {std::istreambuf_iterator<char>{input},{}};
}
void write(const fs::path& path,std::string_view bytes) {
    fs::create_directories(path.parent_path());
    std::ofstream output(path,std::ios::binary);
    require(bool(output.write(bytes.data(),bytes.size())),"cannot write test input");
}
template<class Action>
void rejects(Action action,std::string_view expected) {
    try { action(); }
    catch (const std::exception& e) {
        require(std::string_view(e.what()).find(expected)!=std::string_view::npos,e.what());
        return;
    }
    throw std::runtime_error("expected rejection");
}
}

int main(int argc,char** argv) try {
    using namespace lisp;
    require(argc==2,"pass a fresh scratch path");
    const auto root=fs::path(argv[1]);
    require(fs::create_directory(root),"scratch path already exists");
    constexpr auto name="src/lib/assistant.lxs";
    const std::string dependency="(host-write \"from-loaded.lxs\" \"; loaded\")\n";
    // A cold workspace first writes an observable marker, then the
    // dependency. Companions must not make host-files non-empty early.
    const std::string program=R"LAXIS(
        (defn member? (x xs) (if (null? xs) false (if (eq? x (car xs)) true (member? x (cdr xs)))))
        (if (null? (host-files)) (host-write "cold.lxs" "; cold") unit)
        (if (member? "src/lib/assistant.lxs" (host-files)) unit (host-write "src/lib/assistant.lxs" "(host-write \"from-loaded.lxs\" \"; loaded\")\n"))
    )LAXIS"+std::string(";")+std::string(66*1024,'x')+"\n(load \"src/lib/assistant.lxs\")\n";
    const auto packaged=[&](const std::string& requested) -> HostLoadSource {
        require(requested==name,"wrong companion requested");
        return {dependency,requested};
    };
    const auto image=laxis::aot::compile_file("<entry>",{program,"ide/studio.lxs"},packaged);
    const IdeHost::StartupCompanions companions{{name,dependency}};

    const auto cold=root/"cold";
    IdeHost cold_host(cold,program,{},{},{},image,companions);
    require(read(cold/"cold.lxs")=="; cold","packaged pre-auth populated the workspace before native replay");
    require(read(cold/name)==dependency,"checked seed did not write the authenticated dependency");
    require(read(cold/"from-loaded.lxs")=="; loaded","authenticated dependency did not execute");

    const auto defaults=root/"defaults";
    rejects([&] { IdeHost host(defaults,program,{},{},{},image); },"missing or oversized file");
    require(!fs::exists(defaults/"cold.lxs"),"missing pre-auth dependency ran startup code");
    write(defaults/name,dependency);
    IdeHost warm_host(defaults,program,{},{},{},image);
    require(!fs::exists(defaults/"cold.lxs"),"default resolver changed warm startup");

    const auto stale=root/"stale";
    write(stale/name,"; user edits\n(+ 9 9)\n");
    rejects([&] { IdeHost host(stale,program,{},{},{},image,companions); },
        "AOT dependency no longer matches its authenticated source");
    require(read(stale/name)=="; user edits\n(+ 9 9)\n" && !fs::exists(stale/"cold.lxs")
        && !fs::exists(stale/"from-loaded.lxs"),
        "stale dependency was copied over or changed by replay");

    const auto tampered=root/"tampered";
    rejects([&] { IdeHost host(tampered,program,{},{},{},image,{{name,"(+ 41 2)\n"}}); },
        "AOT artifact source differs");
    require(!fs::exists(tampered/"cold.lxs"),"bad companion ran startup code");

    std::cout << "PASS: packaged pre-auth is separate from live seeded loads and preserves stale user files\n";
} catch (const std::exception& e) {
    std::cerr << e.what() << '\n';
    return 1;
}

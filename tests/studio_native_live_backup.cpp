// Test the original backup and source repair on fixture files only.
#include "ide_host.hpp"
#include "port-files.hpp"
#include <filesystem>
#include <fstream>
#include <iostream>

int main(int argc,char** argv) try {
    using namespace lisp;
    using namespace std::string_literals;
    namespace fs=std::filesystem;
    if (argc!=3 && argc!=4) throw Error("pass original definitions, a new workspace, and optionally cold start");
    const auto read=[](const fs::path& path) {
        std::ifstream input(path);
        if (!input) throw Error("cannot read "+path.string());
        return std::string(std::istreambuf_iterator<char>{input},{});
    };
    auto source=R"LAXIS(
    ; (def ide-chat-controls-revision 3)
    ; (def ide-git-panel-revision 13)
    ; (def ide-recovery-revision 11)
    )LAXIS"s;
    for (const auto* name:{"member?","ide-live-chat-current?","ide-live-upgrade-backup",
                            "ide-live-preserve-chat-upgrade","ide-live-upgrade-chat-source"})
        source+=read(fs::path(argv[1])/(std::string(name)+".lxs"))+"\n";
    const bool cold=argc==4;
    if (cold) {
        source+=R"LAXIS(
        (def studio-entry "")
        (def ide-live-entry "ide/studio-live.lxs")
        (def ide-live-active "ide/studio-active-v239.lxs")
        (def ide-live-previous "ide/studio-previous-v239.lxs")
        (def ide-live-modules "ide/live-modules.lisp")
        (def fixture-staged false)
        (defn ide-live-activate (source persist)
            (set fixture-staged true)
            (list source persist))
        )LAXIS"s+read(fs::path(argv[1])/"ide-live-start.lxs")+"\n";
    }
    source+=R"LAXIS(
    (defn dispatch (event argument edited)
      (if (eq? event "fixture") unit unit)
    )LAXIS";
    if (cold) source+=R"LAXIS(
      (if (eq? event "init") (ide-live-start "fixture initialized") unit)
    )LAXIS";
    if (cold) source+=R"LAXIS(
      (if (eq? event "did-stage") fixture-staged
    )LAXIS";
    source+=R"LAXIS(
      (if (eq? event "next") (ide-live-upgrade-backup 0)
          (ide-live-upgrade-chat-source argument))
    )LAXIS";
    source+=cold ? "))\n" : ")\n";
    const auto no_deps=[](const std::string& path)->HostLoadSource {throw Error("unexpected dependency "+path);};
    const auto image=laxis::aot::compile_file("<entry>",{source,"ide/studio.lxs"},no_deps);
    const auto root=fs::path(argv[2]);
    if (fs::exists(root)) throw Error("workspace already exists");
    constexpr auto entry="ide/fixture.lxs";
    for (const auto* branch:{"stock","native"}) {
        const auto dir=root/branch;
        fs::create_directories(dir/"ide");
        std::ofstream(dir/"ide/studio-live-before-v239.lisp")<<"older backup zero";
        std::ofstream(dir/"ide/studio-live-before-v239-1.lisp")<<"older backup one";
        std::ofstream(dir/entry)<<"outdated fixture source";
        std::ofstream(dir/"ide/fixture.lxs.before-git-panel-0.lisp")<<"first backup";
    }
    IdeHost original(root/"stock",source,{}, {},{});
    IdeHost native(root/"native",source,{}, {},{},image);
    for (auto* engine:{&original,&native}) {
        if (engine->dispatch("next","","")!=Value("ide/studio-live-before-v239-2.lisp"s))
            throw Error("backup name did not bypass existing files");
        engine->dispatch("upgrade",entry,"");
        engine->dispatch("upgrade",entry,"");
    }
    for (const auto* branch:{"stock","native"}) {
        const auto dir=root/branch;
        if (read(dir/entry)!=source ||
            read(dir/"ide/fixture.lxs.before-git-panel-0.lisp")!="first backup" ||
            read(dir/"ide/fixture.lxs.before-git-panel-1.lisp")!="outdated fixture source" ||
            fs::exists(dir/"ide/fixture.lxs.before-git-panel-2.lisp"))
            throw Error("repair overwrote an older backup or was not idempotent");
    }
    if (cold) {
        for (auto* engine:{&original,&native}) engine->dispatch("init","","");
        for (const auto* branch:{"stock","native"}) {
            const auto dir=root/branch/"ide";
            if (read(dir/"studio-live.lxs")!=source || read(dir/"studio-active-v239.lxs")!=source ||
                read(dir/"live-modules.lisp")!="()\n")
                throw Error("fresh workspace did not seed the original source and manifest");
            fs::remove(dir/"studio-active-v239.lxs"); // disposable fixture only
            std::ofstream(dir/"studio-live.lxs")<<"outdated startup source";
        }
        for (auto* engine:{&original,&native}) {
            engine->dispatch("init","","");
            engine->dispatch("init","","");
            if (engine->dispatch("did-stage","","")!=Value(false))
                throw Error("cold fixture unexpectedly invoked live staging");
        }
        for (const auto* branch:{"stock","native"}) {
            const auto dir=root/branch/"ide";
            if (read(dir/"studio-live.lxs")!=source || read(dir/"studio-active-v239.lxs")!=source ||
                read(dir/"studio-live-before-v239-2.lisp")!="outdated startup source" ||
                fs::exists(dir/"studio-live-before-v239-3.lisp"))
                throw Error("startup backup or repeat-run behavior differed");
        }
        std::cout << "PASS: native original startup seeds fresh files and preserves an older source without staging\n";
    }
    std::cout << "PASS: native original Studio repair preserves backup collisions and is idempotent\n";
} catch (const std::exception& e) {
    std::cerr << e.what() << '\n';
    return 1;
}

// Test original reload-source assembly using only synthetic local files.
#include "ide_host.hpp"
#include "port-files.hpp"
#include <filesystem>
#include <fstream>
#include <iostream>

int main(int argc,char** argv) try {
    using namespace lisp;
    using namespace std::string_literals;
    namespace fs=std::filesystem;
    if (argc!=3) throw Error("pass original definitions and a new test workspace");
    const auto read=[](const fs::path& path) {
        std::ifstream input(path);
        if (!input) throw Error("cannot read "+path.string());
        return std::string(std::istreambuf_iterator<char>{input},{});
    };
    const auto inputs=fs::path(argv[1]);
    auto source=R"LAXIS(
    (load "src/lib/sequence.lxs")
    (def ide-live-modules "ide/live-modules.lisp")
    (def ide-live-entry "ide/studio-live.lxs")
    )LAXIS"s;
    for (const auto* name:{"member?","ide-live-module?","ide-live-candidate"})
        source+=read(inputs/(std::string(name)+".lxs"))+"\n";
    source+=R"LAXIS(
    (defn dispatch (event argument edited)
      (if (eq? event "fixture") unit unit)
      (ide-live-candidate))
    )LAXIS";
    const auto library=read(inputs/"sequence.lxs");
    const auto resolver=[&](const std::string& path)->HostLoadSource {
        if (path!="src/lib/sequence.lxs") throw Error("unexpected dependency "+path);
        return {library,path};
    };
    const auto image=laxis::aot::compile_file("<entry>",{source,"ide/studio.lxs"},resolver);
    const auto root=fs::path(argv[2]);
    if (fs::exists(root)) throw Error("workspace already exists");
    for (const auto* branch:{"stock","native"}) {
        const auto dir=root/branch;
        fs::create_directories(dir/"ide/modules");
        fs::create_directories(dir/"src/lib");
        std::ofstream(dir/"src/lib/sequence.lxs")<<library;
        std::ofstream(dir/"ide/studio-live.lxs")<<"base fixture";
        std::ofstream(dir/"ide/modules/first.lxs")<<"first fixture";
        std::ofstream(dir/"ide/modules/second.lxs")<<"second fixture";
    }
    IdeHost original(root/"stock",source,{}, {},{});
    IdeHost native(root/"native",source,{}, {},{},image);
    const auto manifests=[&](const std::string& data) {
        for (const auto* branch:{"stock","native"})
            std::ofstream(root/branch/"ide/live-modules.lisp")<<data;
    };
    const auto good=[&](const std::string& expected) {
        if (original.dispatch("fixture","","")!=Value(expected) || native.dispatch("fixture","","")!=Value(expected))
            throw Error("native candidate did not preserve source bytes or module order");
    };
    good("base fixture");
    manifests("(\"ide/modules/second.lxs\" \"ide/modules/first.lxs\")");
    good("base fixture\nsecond fixture\n\nfirst fixture\n");
    for (const auto* data:{"4","(\"ide/modules/missing.lxs\")","(\"ide/studio-live.lxs\")","(\"../outside.lxs\")"}) {
        manifests(data);
        for (auto* host:{&original,&native}) {
            bool rejected=false;
            try { host->dispatch("fixture","",""); }
            catch (const Error& e) { rejected=std::string(e.what()).find("Live module manifest must list existing")!=std::string::npos; }
            if (!rejected) throw Error(std::string("invalid module manifest was accepted: ")+data);
        }
    }
    std::cout << "PASS: native original live source assembly keeps module order and rejects invalid manifests\n";
} catch (const std::exception& e) {
    std::cerr << e.what() << '\n';
    return 1;
}

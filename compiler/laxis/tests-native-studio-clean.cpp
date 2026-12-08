#include "ide_host.hpp"
#include "port-files.hpp"
#include <filesystem>
#include <fstream>
#include <iostream>

int main(int argc,char** argv) try {
    using namespace lisp;
    using namespace std::string_literals;
    namespace fs=std::filesystem;
    if (argc!=4) throw Error("pass original studio.lxs, standalone project-system.lxs and disposable workspace");
    const auto exact=[](const fs::path& path) {
        std::ifstream input(path);
        if (!input) throw Error("cannot read "+path.string());
        for (std::string line;std::getline(input,line);)
            if (line.starts_with("(defn ps-cache-path ")) return line+"\n";
        throw Error("missing original ps-cache-path");
    };
    const auto source=exact(argv[1]);
    if (source!=exact(argv[2])) throw Error("bundled and standalone cache stamp formats differ");
    const auto program=source+R"LAXIS(
(defn dispatch (event argument edited) unit (ps-cache-path argument))
)LAXIS";
    const auto no_deps=[](const std::string&) -> HostLoadSource {throw Error("unexpected dependency");};
    const auto artifact=laxis::aot::compile_file("<entry>",{program,"ide/studio.lxs"},no_deps);
    const auto root=fs::path(argv[3]);
    if (!fs::create_directory(root)) throw Error("workspace already exists");
    IdeHost original(root/"stock",program), native(root/"native",program,{},{},{},artifact);
    for (const auto& source_path:{"src/main.lxs"s,"projects/valid/src/primitive.lxs"s}) {
        const auto dir="build-cache/"+source_path,old=dir+"/stamp.lisp", fresh=dir+"/stamp.lxd";
        for (const auto& [ide,branch]:{std::pair{&original,root/"stock"},std::pair{&native,root/"native"}}) {
            fs::create_directories(branch/dir);
            {std::ofstream marker(branch/old); marker<<"legacy marker stays unchanged";}
            if (ide->dispatch("cache-path",source_path,"")!=Value(fresh) || fs::exists(branch/fresh))
                throw Error("wrong data-only cache path or unexpected migration");
            std::ifstream marker(branch/old);
            const auto value=std::string(std::istreambuf_iterator<char>{marker},{});
            if (value!="legacy marker stays unchanged") throw Error("legacy marker was modified");
        }
    }
    std::cout << "PASS: exact native and stock cache paths agree, use .lxd and never migrate a legacy marker\n";
} catch (const std::exception& e) {
    std::cerr << e.what() << '\n';
    return 1;
}

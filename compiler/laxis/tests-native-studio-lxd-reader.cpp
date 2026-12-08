#include "ide_host.hpp"
#include "port-files.hpp"
#include <filesystem>
#include <fstream>
#include <iostream>

int main(int argc,char** argv) try {
    using namespace lisp;
    if (argc!=3) throw Error("pass original studio.lxs and a new scratch directory");
    const auto root=std::filesystem::path(argv[2]);
    if (!std::filesystem::create_directory(root)) throw Error("scratch directory already exists");
    std::ifstream input(argv[1],std::ios::binary);
    if (!input) throw Error("cannot open original studio.lxs");
    const std::string studio{std::istreambuf_iterator<char>{input},{}};
    const auto first=studio.find("(defn lxd-read (source)");
    const auto last=studio.find("\n(defn ps-field ",first);
    if (first==std::string::npos || last==std::string::npos) throw Error("missing original lxd-read");
    const auto program=studio.substr(first,last-first)+R"STUDIO(
(if (car (lxd-read "(lxd (kind assistant-access) (name \"assistant-access\") (payload (demo)))")) unit (error "valid .lxd was rejected"))
(if (eq? (at (lxd-read "(lxd (kind assistant-access) (name \"assistant-access\") (payload (demo)))") 1) 'assistant-access) unit (error "wrong .lxd kind"))
(if (eq? (at (lxd-read "(lxd (kind assistant-access) (name \"assistant-access\") (payload (demo)))") 2) "assistant-access") unit (error "wrong .lxd name"))
(if (eq? (car (at (lxd-read "(lxd (kind assistant-access) (name \"assistant-access\") (payload (demo)))") 3)) 'demo) unit (error "wrong .lxd payload"))
(if (car (lxd-read "(lxd (kind test) (name 4) (payload nil))")) (error "invalid .lxd name accepted") unit)
(if (car (lxd-read "(")) (error "bad .lxd syntax accepted") unit)
)STUDIO";
    const auto no_deps=[](const std::string&) -> HostLoadSource {throw Error("unexpected dependency");};
    const auto image=laxis::aot::compile_file("<entry>",{program,"ide/studio.lxs"},no_deps);
    IdeHost original(root/"legacy",program);
    IdeHost candidate(root/"native",program,{},{},{},image);
    std::cout << "PASS: original .lxd envelope checks through real native Studio host bindings\n";
} catch (const std::exception& e) {
    std::cerr << e.what() << '\n';
    return 1;
}

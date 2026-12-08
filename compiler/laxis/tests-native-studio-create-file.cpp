#include "ide_host.hpp"
#include "port-files.hpp"
#include <filesystem>
#include <fstream>
#include <iostream>

int main(int argc,char** argv) try {
    using namespace lisp;
    namespace fs=std::filesystem;
    if (argc!=3) throw Error("pass original studio.lxs and a new scratch path");
    const auto read=[](const fs::path& path) {
        std::ifstream input(path,std::ios::binary);
        if (!input) throw Error("cannot read "+path.string());
        return std::string{std::istreambuf_iterator<char>{input},{}};
    };
    const auto source=read(argv[1]);
    const auto root=fs::path(argv[2]);
    if (!fs::create_directory(root)) throw Error("scratch already exists");
    const auto form=[&](std::string_view begin) {
        const auto first=source.find(begin);
        const auto last=source.find("\n(def",first+1);
        if (first==std::string::npos || last==std::string::npos) throw Error("missing original Studio declaration");
        return source.substr(first,last-first)+"\n";
    };
    const auto program=form("(def active ")+form("(def tabs ")+form("(def buffer ")+form("(def status ")+
        form("(defn member? ")+form("(defn open-file ")+form("(defn create-file ")+
        "(defn dispatch (event argument edited) (create-file argument) (list status active buffer tabs))\n";
    const auto no_deps=[](const std::string&) -> HostLoadSource {throw Error("unexpected dependency");};
    const auto image=laxis::aot::compile_file("<entry>",{program,"ide/studio.lxs"},no_deps);
    for (const auto* branch:{"legacy","native"}) {
        fs::create_directories(root/branch/"src");
        std::ofstream(root/branch/"src/existing.lxs") << "(print 42)\n";
    }
    IdeHost original(root/"legacy",program);
    IdeHost candidate(root/"native",program,{},{},{},image);
    for (const auto* path:{"src/existing.lxs","src/new-file.lxs","src/new-file.lxs"}) {
        const auto previous=original.dispatch("new-file",path,"");
        if (candidate.dispatch("new-file",path,"")!=previous)
            throw Error("native create-file reply differs");
    }
    if (!read(root/"native/src/new-file.lxs").empty() ||
        read(root/"native/src/existing.lxs")!="(print 42)\n" ||
        read(root/"legacy/src/existing.lxs")!=read(root/"native/src/existing.lxs"))
        throw Error("native create-file did not preserve existing source");
    std::cout << "PASS: original native Studio create-file preserves existing files and selects new ones\n";
} catch (const std::exception& e) {
    std::cerr << e.what() << '\n';
    return 1;
}

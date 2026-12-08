#include "ide_host.hpp"
#include "port-files.hpp"
#include <filesystem>
#include <fstream>
#include <iostream>

namespace {
std::string read(const std::filesystem::path& path) {
    std::ifstream input(path,std::ios::binary);
    if (!input) throw lisp::Error("cannot read "+path.filename().string());
    return {std::istreambuf_iterator<char>{input},{}};
}
std::string slice(const std::string& source,std::string_view begin,std::string_view end) {
    const auto first=source.find(begin);
    const auto last=source.find(end,first);
    if (first==std::string::npos || last==std::string::npos) throw lisp::Error("original declaration is missing");
    return source.substr(first,last-first);
}
}

int main(int argc,char** argv) try {
    using namespace lisp;
    namespace fs=std::filesystem;
    if (argc!=3) throw Error("pass original studio.lxs and a new scratch directory");
    const auto root=fs::path(argv[2]);
    if (!fs::create_directory(root)) throw Error("scratch directory already exists");
    const auto studio=read(argv[1]);
    const auto member_start=studio.find("(defn member? (x xs)");
    const auto member_end=studio.find('\n',member_start);
    if (member_start==std::string::npos || member_end==std::string::npos) throw Error("missing original member?");
    auto program=studio.substr(member_start,member_end-member_start)+"\n";
    program+=slice(studio,"(defn ps-manifest (kind","\n(defn ps-module-relative-path")+"\n";
    program+=slice(studio,"(defn ps-project-doc (name)","\n(defn ps-module-doc")+"\n";
    program+=slice(studio,"(defn ps-legacy? (source)","\n(defn ps-migrate ()");
    constexpr auto project="projects/demo/demo.lxp";
    program+="\n(if true (ps-migrate-one \"projects/demo/demo.lxp\" \"demo\") unit)\n";
    const auto unavailable=[](const std::string&) -> HostLoadSource {throw Error("unexpected dependency");};
    const auto asset=laxis::aot::compile_file("<entry>",{program,"ide/studio.lxs"},unavailable);
    const auto check=[&](const std::string& name,std::optional<std::string_view> contents,bool migrate) {
        const auto candidate=root/name/"native";
        const auto reference=root/name/"reference";
        for (const auto& directory:{candidate,reference}) {
            fs::create_directories((directory/project).parent_path());
            if (contents) std::ofstream(directory/project)<<*contents;
        }
        IdeHost old(reference,program);
        IdeHost native(candidate,program,{},{},{},asset);
        const auto output=read(candidate/project);
        if (output!=read(reference/project)) throw Error("native project migration differs");
        if (migrate && !output.starts_with("(project (name \"demo\")"))
            throw Error("native update did not write the canonical project structure");
        if (!migrate && output!=*contents) throw Error("native migration changed a customized manifest");
    };
    check("legacy","(def project-name \"demo\")\n",true);
    check("missing",{},true);
    check("custom","(project (name \"demo\") (description \"Keep this\"))\n",false);
    std::cout << "PASS: original native Studio migration for legacy, missing and customized .lxp files\n";
} catch (const std::exception& e) {
    std::cerr << e.what() << '\n';
    return 1;
}

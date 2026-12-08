#include "ide_host.hpp"
#include "port-files.hpp"
#include <filesystem>
#include <fstream>
#include <iostream>
#include <map>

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
        form("(def project-prefix ")+form("(defn member? ")+form("(defn open-file ")+form("(defn create-file ")+
        form("(defn project-path ")+form("(defn project-create-file ")+R"STUDIO(
(defn dispatch (event argument edited)
  (set project-prefix "projects/demo/")
  (project-create-file argument)
  (list status active buffer tabs))
)STUDIO";
    const auto no_deps=[](const std::string&) -> HostLoadSource {throw Error("unexpected dependency");};
    const auto image=laxis::aot::compile_file("<entry>",{program,"ide/studio.lxs"},no_deps);
    constexpr auto existing="projects/demo/src/existing.lxs";
    constexpr auto created="projects/demo/src/new-file.lxs";
    constexpr std::string_view contents="; user data\n(print 42)\n";
    for (const auto* branch:{"legacy","native"}) {
        const auto dir=root/branch;
        fs::create_directories((dir/existing).parent_path());
        fs::create_directories(dir/"src");
        fs::create_directories(dir/"test-target");
        if (!(std::ofstream(dir/existing)<<contents)) throw Error("cannot create disposable fixture");
        fs::create_directory_symlink(dir/"test-target",dir/"src/link");
    }
    IdeHost original(root/"legacy",program);
    IdeHost candidate(root/"native",program,{},{},{},image);
    const auto invalid=[](IdeHost& host,const std::string& path) {
        try { (void)host.dispatch("new-file",path,""); }
        catch (const ConditionError& failure) {
            auto fields=list(failure.condition());
            List trace;
            // Do not compare the fixture-only dispatch bridge's tail-call label.
            for (const auto& frame:list(fields.back()))
                if (car(frame)!=Value(std::string("dispatch"))) trace.push_back(frame);
            fields.back()=trace;
            return fields;
        }
        throw Error("unsafe project file path was accepted");
    };
    const auto snapshot=[&](const fs::path& branch) {
        std::map<std::string,std::string> files;
        for (const auto& entry:fs::recursive_directory_iterator(branch))
            if (!entry.is_symlink() && entry.is_regular_file())
                files.emplace(entry.path().lexically_relative(branch).string(),read(entry.path()));
        return files;
    };
    const auto baseline=snapshot(root/"legacy");
    for (const auto& input:{"", "../escape.lxs", "src/../escape.lxs", "src/./escape.lxs",
                          "src/name with space.lxs", "src/unsupported.txt", "src/link/unsafe.lxs"}) {
        const auto old=invalid(original,input),now=invalid(candidate,input);
        if (old!=now || symbol(now.at(1))!=":error" ||
            now.at(2)!=Value(std::string("Invalid project file path")))
            throw Error("native invalid project path condition or source span differs");
    }
    const auto absolute=(root/"absolute.lxs").string();
    if (invalid(original,absolute)!=invalid(candidate,absolute) || fs::exists(absolute) ||
        snapshot(root/"native")!=baseline || snapshot(root/"legacy")!=baseline)
        throw Error("unsafe project file path changed files");
    const auto checked=[&](std::string name,std::string status) {
        const auto old=original.dispatch("new-file",name,""),now=candidate.dispatch("new-file",name,"");
        if (old!=now || car(now)!=Value(status)) throw Error("native project file creation differs");
        return list(now);
    };
    checked("src/existing.lxs","File already exists");
    const auto added=checked("src/new-file.lxs","Opened projects/demo/src/new-file.lxs");
    if (added.at(1)!=Value(std::string(created)) || added.at(2)!=Value(std::string{}))
        throw Error("new file was not selected with an empty buffer");
    checked("src/new-file.lxs","File already exists");
    if (snapshot(root/"native")!=snapshot(root/"legacy") || !read(root/"native"/created).empty() ||
        read(root/"native"/existing)!=contents || fs::exists(root/"native/src/new-file.lxs"))
        throw Error("native create-file rewrote existing content or escaped the selected project");
    std::cout << "PASS: native original project-create-file rejects unsafe paths, preserves files and selects the new file\n";
} catch (const std::exception& e) {
    std::cerr << e.what() << '\n';
    return 1;
}

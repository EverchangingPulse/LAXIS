#include "ide_host.hpp"
#include "port-files.hpp"
#include <filesystem>
#include <fstream>
#include <iostream>

int main(int argc,char** argv) try {
    using namespace lisp;
    namespace fs=std::filesystem;
    if (argc!=4) throw Error("pass original studio.lxs, sequence.lxs and a new scratch directory");
    const auto root=fs::path(argv[3]);
    if (!fs::create_directory(root)) throw Error("scratch directory already exists");
    const auto read=[](const fs::path& path) {
        std::ifstream input(path,std::ios::binary);
        if (!input) throw Error("cannot read "+path.string());
        return std::string{std::istreambuf_iterator<char>{input},{}};
    };
    const auto studio=read(argv[1]);
    const auto sequence=read(argv[2]);
    const auto exact=[](const std::string& text,std::string_view begin,std::string_view end) {
        const auto first=text.find(begin);
        const auto last=text.find(end,first);
        if (first==std::string::npos || last==std::string::npos) throw Error("missing original startup declaration");
        return text.substr(first,last-first);
    };
    const auto form=[&](std::string_view begin) {return exact(studio,begin,"\n(def")+"\n";};
    const auto program=
        exact(sequence,"(defn sequence-all? ","(defn enumerate-step ")+
        form("(defn member? ")+form("(defn lxd-read ")+form("(defn ps-field ")+
        form("(defn ps-manifest ")+form("(defn ps-manifest-text ")+form("(defn ps-module-doc ")+
        form("(defn ps-module-relative-path ")+form("(defn ps-project-paths-in ")+
        form("(defn ps-key ")+form("(def ps-keys ")+form("(defn ps-unique ")+form("(defn ps-valid-fields? ")+
        form("(defn ps-valid-dep? ")+form("(defn ps-valid-version? ")+form("(defn ps-source-name? ")+
        form("(defn ps-profile? ")+form("(defn ps-all? ")+form("(defn ps-module-name ")+form("(defn ps-valid-doc? ")+
        form("(defn ps-read-in ")+form("(defn ps-read ")+form("(def active ")+form("(def project ")+
        form("(def project-prefix ")+form("(def tabs ")+form("(def buffer ")+form("(def status ")+
        form("(def build-entry ")+form("(def debug-active ")+form("(def debug-paused ")+
        form("(defn project-path ")+form("(defn open-file ")+form("(defn activate-project ")+
        form("(defn switch-project ")+form("(defn ps-root ")+form("(defn ps-module-path ")+
        form("(defn ps-create-module ")+form("(defn new-module ")+R"STUDIO(
(defn dispatch (event argument edited)
  (if (eq? event "select") (switch-project argument) (new-module argument))
  (list status project active buffer))
)STUDIO";
    const auto no_deps=[](const std::string&) -> HostLoadSource {throw Error("unexpected dependency");};
    const auto image=laxis::aot::compile_file("<entry>",{program,"ide/studio.lxs"},no_deps);
    const auto write=[](const fs::path& path,std::string_view contents) {
        fs::create_directories(path.parent_path());
        if (!(std::ofstream(path)<<contents)) throw Error("cannot create startup fixture");
    };
    const auto legacy=root/"legacy",native=root/"native";
    constexpr auto project_manifest="projects/demo/demo.lxp";
    constexpr auto saved_source="projects/demo/src/lib/kept.lxs";
    constexpr auto saved_tests="projects/demo/modules/kept/tests/core.lxs";
    constexpr auto orphan_manifest="projects/demo/modules/orphan/orphan.lxd";
    constexpr std::string_view original_document=
        "(project (name \"demo\") (version \"1.0.0\") (entry \"src/project-entry.lxs\") "
        "(sources (\"src/project-entry.lxs\")) (dependencies ()) (modules ()) "
        "(exports (main)) (profiles ((Debug mixed) (Release interpreted))) (tests ()))";
    for (const auto& branch:{legacy,native}) {
        write(branch/project_manifest,original_document);
        write(branch/"projects/demo/src/project-entry.lxs","(print 42)\n");
        write(branch/saved_source,"; user's source\n");
        write(branch/saved_tests,"; user's tests\n");
        write(branch/orphan_manifest,"; unmatched existing manifest\n");
    }
    IdeHost baseline(legacy,program);
    IdeHost candidate(native,program,{},{},{},image);
    const auto compare=[&](const std::string& event,const std::string& name,const std::string& status) {
        const auto old=baseline.dispatch(event,name,""),now=candidate.dispatch(event,name,"");
        if (old!=now || car(now)!=Value(status))
            throw Error("module creation differs: "+repr(now)+" vs "+repr(old));
        return list(now);
    };
    compare("new-module","bad/name","Invalid module name");
    compare("select","demo","Opened project demo");
    compare("new-module","orphan","Module already exists");
    if (read(native/project_manifest)!=original_document ||
        read(native/orphan_manifest)!="; unmatched existing manifest\n")
        throw Error("collision changed the original files");
    const auto created=compare("new-module","fresh","Created module: projects/demo/modules/fresh/fresh.lxd");
    if (created[2]!=Value(std::string("projects/demo/src/lib/fresh.lxs")) ||
        created[3]!=Value(std::string{}) ||
        !read(native/"projects/demo/src/lib/fresh.lxs").empty())
        throw Error("the new module source was not opened empty");
    compare("new-module","kept","Created module: projects/demo/modules/kept/kept.lxd");
    compare("new-module","fresh","Module already declared");
    if (read(native/saved_source)!="; user's source\n" || read(native/saved_tests)!="; user's tests\n")
        throw Error("module creation overwrote a user's source or tests");
    for (const auto* path:{project_manifest,"projects/demo/src/lib/fresh.lxs",
                          "projects/demo/modules/fresh/fresh.lxd","projects/demo/modules/fresh/tests/core.lxs",
                          saved_source,saved_tests,"projects/demo/modules/kept/kept.lxd"})
        if (read(native/path)!=read(legacy/path))
            throw Error("native module file differs: "+std::string(path));
    const auto manifest=read(native/project_manifest);
    if (manifest.find("(modules (\"fresh\" \"kept\"))")==std::string::npos ||
        manifest.find("(exports (main))")==std::string::npos ||
        read(native/"projects/demo/modules/fresh/tests/core.lxs")!="(load \"src/lib/fresh.lxs\")")
        throw Error("module registration, original manifest fields, or seed test differs");
    std::cout << "PASS: native original Studio module creation, registration and file preservation match the interpreter\n";
} catch (const std::exception& e) {
    std::cerr << e.what() << '\n';
    return 1;
}

#include "ide_host.hpp"
#include "port-files.hpp"
#include <filesystem>
#include <fstream>
#include <iostream>

int main(int argc,char** argv) try {
    using namespace lisp;
    namespace fs=std::filesystem;
    if (argc!=5) throw Error("pass original studio.lxs, sequence.lxs, ui.lxs and a new scratch directory");
    const auto root=fs::path(argv[4]);
    if (!fs::create_directory(root)) throw Error("scratch directory already exists");
    const auto read=[](const fs::path& path) {
        std::ifstream input(path,std::ios::binary);
        if (!input) throw Error("cannot read "+path.string());
        return std::string{std::istreambuf_iterator<char>{input},{}};
    };
    const auto studio=read(argv[1]);
    const auto sequence=read(argv[2]);
    const auto ui=read(argv[3]);
    const auto exact=[](const std::string& text,std::string_view begin,std::string_view end) {
        const auto first=text.find(begin);
        const auto last=text.find(end,first);
        if (first==std::string::npos || last==std::string::npos) throw Error("missing original startup declaration");
        return text.substr(first,last-first);
    };
    const auto form=[&](std::string_view begin) {return exact(studio,begin,"\n(def")+"\n";};
    const auto program=
        exact(sequence,"(defn sequence-any? ","(defn enumerate-step ")+
        form("(defn member? ")+form("(defn lxd-read ")+form("(defn ps-field ")+
        form("(defn ps-manifest ")+form("(defn ps-manifest-text ")+form("(defn ps-project-doc ")+
        form("(defn ps-module-relative-path ")+form("(defn ps-owner-prefix ")+
        form("(defn ps-project-paths-in ")+form("(defn ps-project-paths ")+form("(defn ps-workspace-read ")+
        form("(def profile ")+form("(def ps-build-profile-path ")+form("(defn ps-load-profile ")+
        form("(defn ps-legacy? ")+form("(defn ps-migrate-one ")+form("(defn ps-flat-library? ")+
        form("(defn ps-key ")+form("(def ps-keys ")+form("(defn ps-unique ")+form("(defn ps-valid-fields? ")+
        form("(defn ps-valid-dep? ")+form("(defn ps-valid-version? ")+form("(defn ps-source-name? ")+
        form("(defn ps-profile? ")+form("(defn ps-all? ")+form("(defn ps-module-name ")+form("(defn ps-valid-doc? ")+
        form("(defn ps-read-in ")+form("(defn ps-read ")+
        exact(ui,"(defn node ","(defmacro define-container ")+exact(ui,"(defn button ","\n(defn")+
        form("(defn project-manifests ")+form("(defn project-name-from-manifest ")+form("(defn project-button ")+R"STUDIO(
(defn dispatch (event argument edited)
  unit
  (list (project-manifests) (project-name-from-manifest argument) (project-button argument)))
)STUDIO";
    const auto no_deps=[](const std::string&) -> HostLoadSource {throw Error("unexpected dependency");};
    const auto image=laxis::aot::compile_file("<entry>",{program,"ide/studio.lxs"},no_deps);
    const auto legacy=root/"legacy",native=root/"native";
    const auto write=[](const fs::path& path,std::string_view source) {
        fs::create_directories(path.parent_path());
        if (!(std::ofstream(path)<<source)) throw Error("cannot create startup fixture");
    };
    for (const auto& branch:{legacy,native}) {
        write(branch/"projects/example/example.lxp","(project (name \"example\") (version \"1.2.3\") (entry \"src/main.lxs\") (sources (\"src/main.lxs\")) (dependencies ()) (modules ()) (profiles ((Debug mixed) (Release interpreted))) (tests ()) (exports (main)))");
        write(branch/"projects/current/current.lxp","(project (name \"current\"))");
    }
    IdeHost baseline(legacy,program);
    IdeHost candidate(native,program,{},{},{},image);
    for (const auto* path:{"projects/example/example.lxp","projects/current/current.lxp","projects/nope/nope.lxp"}) {
        const auto old=baseline.dispatch("inspect",path,""), now=candidate.dispatch("inspect",path,"");
        if (old!=now || car(now)!=read_one("(\"projects/example/example.lxp\")"))
            throw Error("native project index disagrees for "+std::string(path)+": interpreter "+repr(old)+"; native "+repr(now));
    }
    std::cout << "PASS: exact native project manifest listing, name extraction and button rendering\n";
} catch (const std::exception& e) {
    std::cerr << e.what() << '\n';
    return 1;
}

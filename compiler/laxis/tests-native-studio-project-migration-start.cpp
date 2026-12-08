#include "ide_host.hpp"
#include "port-files.hpp"
#include <filesystem>
#include <fstream>
#include <iostream>

int main(int argc,char** argv) try {
    using namespace lisp;
    namespace fs=std::filesystem;
    if (argc<4 || argc>5) throw Error("pass studio.lxs, sequence.lxs, a new scratch directory, and optionally named");
    const std::string_view mode=argc==5 ? argv[4] : "absent";
    if (mode!="absent" && mode!="named") throw Error("choose absent or named workspace");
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
    const auto program=";"+std::string(70000,'x')+"\n"+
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
        form("(def project ")+form("(def project-prefix ")+form("(def active ")+form("(def buffer ")+
        form("(def status ")+form("(def debug-active ")+form("(def debug-paused ")+form("(def build-entry ")+
        "(def tabs nil)\n"+form("(defn project-path ")+form("(defn open-file ")+
        form("(defn activate-project ")+form("(defn switch-project ")+
        form("(defn ps-migrate-library ")+form("(defn ps-migrate ")+R"STUDIO(
(ps-migrate)
(defn dispatch (event argument edited)
  unit
  (list profile (ps-project-paths) (ps-workspace-read) project active buffer status))
)STUDIO";
    const auto no_deps=[](const std::string&) -> HostLoadSource {throw Error("unexpected dependency");};
    const auto image=laxis::aot::compile_file("<entry>",{program,"ide/studio.lxs"},no_deps);
    if (!image.starts_with("LAXAOT2\n")) throw Error("expected late compact Studio startup");
    const auto legacy=root/"legacy",native=root/"native";
    const auto write=[](const fs::path& path,std::string_view source) {
        fs::create_directories(path.parent_path());
        if (!(std::ofstream(path)<<source)) throw Error("cannot create startup fixture");
    };
    for (const auto& branch:{legacy,native}) {
        if (mode=="named") {
            write(branch/"Fixture.lxw",
                "(workspace (projects (\"projects/legacy/legacy.lxp\")) (startup-project \"legacy\"))");
            write(branch/"projects/legacy/src/project-entry.lxs","; Original project entry fixture");
        }
        write(branch/"projects/legacy/legacy.lxp","(def project-name \"legacy\")");
        write(branch/"projects/current/current.lxp","(project (name \"current\"))");
        write(branch/"projects/other/ignored.lxp","(def project-name \"not-the-owner\")");
        write(branch/"src/lib/bytecode.lxs","; original structure needs generated module");
        write(branch/"src/lib/kept.lxs","; existing module metadata must remain");
        write(branch/"modules/kept/kept.lxd","(lxd (kind module) (name \"kept\") (payload custom))");
        write(branch/"ide/build-profile.lxd","(lxd (kind build-profile) (name \"build-profile\") (payload Release))");
    }
    IdeHost baseline(legacy,program);
    IdeHost candidate(native,program,{},{},{},image);
    const auto old=baseline.dispatch("inspect","",""), now=candidate.dispatch("inspect","","");
    if (old!=now || car(now)!=Value(Symbol{"Release"}))
        throw Error("workspace migration result/profile differs");
    if (mode=="named") {
        const auto report=list(now);
        if (!std::get<bool>(car(report[2]).data) ||
            report[3]!=Value(std::string("legacy")) ||
            report[4]!=Value(std::string("projects/legacy/src/project-entry.lxs")) ||
            report[5]!=Value(std::string("; Original project entry fixture")) ||
            report[6]!=Value(std::string("Opened project legacy")))
            throw Error("valid workspace did not select and open its original project source");
    }
    const auto compare=[&](const char* path) {
        const auto expected=read(legacy/path), actual=read(native/path);
        if (actual!=expected) throw Error(std::string("native workspace differs for ")+path);
        return actual;
    };
    if (!compare("projects/legacy/legacy.lxp").starts_with("(project ") ||
        compare("projects/current/current.lxp")!="(project (name \"current\"))" ||
        compare("projects/other/ignored.lxp")!="(def project-name \"not-the-owner\")" ||
        compare("modules/kept/kept.lxd")!="(lxd (kind module) (name \"kept\") (payload custom))" ||
        compare("modules/bytecode/bytecode.lxd").find("modules/sequence/sequence.lxd")==std::string::npos)
        throw Error("unexpected workspace migration destination");
    std::cout << "PASS: exact native ps-migrate in "<<mode<<" workspace, including project, library, and profile branches\n";
} catch (const std::exception& e) {
    std::cerr << e.what() << '\n';
    return 1;
}

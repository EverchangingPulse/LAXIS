#include "ide_host.hpp"
#include "port-files.hpp"
#include <filesystem>
#include <fstream>
#include <iostream>

int main(int argc,char** argv) try {
    using namespace lisp;
    namespace fs=std::filesystem;
    if (argc!=4) throw Error("pass original studio.lxs, sequence.lxs, and a new scratch directory");
    const auto root=fs::path(argv[3]);
    if (!fs::create_directory(root)) throw Error("scratch directory already exists");
    const auto read=[](const fs::path& path) {
        std::ifstream input(path,std::ios::binary);
        if (!input) throw Error("cannot read "+path.string());
        return std::string{std::istreambuf_iterator<char>{input},{}};
    };
    const auto studio=read(argv[1]);
    const auto sequence=read(argv[2]);
    const auto exact=[](const std::string& input,std::string_view begin,std::string_view end) {
        const auto first=input.find(begin);
        const auto last=input.find(end,first);
        if (first==std::string::npos || last==std::string::npos)
            throw Error("missing original Studio declaration");
        return input.substr(first,last-first);
    };
    const auto form=[&](std::string_view begin) {return exact(studio,begin,"\n(def")+"\n";};
    const auto default_def=form("(def layout-default-source ");
    const auto default_source=std::get<Text>(list(read_one(default_def))[2].data).storage;
    const auto program=";"+std::string(70000,'x')+"\n"+
        exact(sequence,"(defn sequence-all? ","(defn enumerate-step ")+
        form("(defn member? ")+form("(defn lxd-read ")+default_def+
        form("(def layout-v12-source ")+form("(def layout-v13-source ")+
        form("(def layout-v15-source ")+form("(def layout-v21-source ")+
        exact(studio,"(def layout-path ","(def ide-release ")+
        exact(studio,"(def layout-style-limits ","(defn layout-style-value ")+
        exact(studio,"(defn layout-section? ","(defn layout-try ")+
        form("(defn layout-reset ")+form("(defn layout-backup-slot ")+form("(defn layout-switch-adaptive ")+
        form("(def active ")+form("(def buffer ")+form("(def sidebar ")+form("(def bottom-visible ")+
        form("(def adaptive-destination ")+form("(def layout-mode-override ")+
        form("(def layout-preferences-path ")+form("(def layout-accessory-enabled ")+
        form("(defn layout-save-preferences ")+form("(def layout-adaptive-migration-path ")+
        form("(defn layout-upgrade-adaptive ")+R"STUDIO(
(layout-start)
(defn dispatch (event argument edited)
  (if (eq? event "upgrade") (layout-upgrade-adaptive) unit)
  (list layout-source-origin layout-message layout-current))
)STUDIO";
    const auto no_deps=[](const std::string&) -> HostLoadSource {throw Error("unexpected dependency");};
    const auto image=laxis::aot::compile_file("<entry>",{program,"ide/studio.lxs"},no_deps);
    if (!image.starts_with("LAXAOT2\n")) throw Error("expected compact startup artifact");
    const auto exercise=[&](std::string_view name,std::optional<std::string> active,
                            std::string_view expected_origin,std::string_view expected_message) {
        const auto legacy=root/(std::string(name)+"-legacy"), native=root/(std::string(name)+"-native");
        for (const auto& variant:{legacy,native}) {
            fs::create_directories(variant/"ide");
            if (active) std::ofstream(variant/"ide/layout-active.lxd")<<*active;
        }
        IdeHost baseline(legacy,program);
        IdeHost candidate(native,program,{},{},{},image);
        const auto old=baseline.dispatch("inspect","",""), current=candidate.dispatch("inspect","","");
        const auto state=list(current);
        if (old!=current || state.size()!=3 || state[0]!=Value(std::string(expected_origin)) ||
            state[1]!=Value(std::string(expected_message)) || car(state[2])!=Value(Symbol{"layout"}))
            throw Error("unexpected original layout startup state for "+std::string(name));
        for (const auto& variant:{legacy,native}) {
            if (read(variant/"ide/layout.lxd")!=*default_source ||
                read(variant/"ide/layout-active.lxd")!=active.value_or(*default_source))
                throw Error("unexpected layout startup writes for "+std::string(name));
        }
    };
    exercise("cold",{},"ide/layout-active.lxd","Layout ready");
    exercise("valid","; A valid active layout is retained\n"+*default_source,
             "ide/layout-active.lxd","Layout ready");
    exercise("malformed",std::string("("),"running Lisp IDE source","Invalid saved layout; using default");
    const std::string custom="(lxd (kind layout) (name \"custom\") (payload "
        "(layout (root (part 1 editor)) (files (label 1 \"heading\" \"Files\"))"
        " (search (label 1 \"heading\" \"Search\")) (settings (label 1 \"heading\" \"Settings\"))"
        " (build (label 1 \"heading\" \"Build\")) (debug (label 1 \"heading\" \"Debug\"))"
        " (tests (label 1 \"heading\" \"Tests\")) (console (label 1 \"heading\" \"Console\"))"
        " (other (label 1 \"heading\" \"Other\")))))";
    const auto legacy=root/"upgrade-legacy", native=root/"upgrade-native";
    for (const auto& branch:{legacy,native}) {
        fs::create_directories(branch/"ide/layout-backups");
        std::ofstream(branch/"ide/layout.lxd")<<custom;
        std::ofstream(branch/"ide/layout-active.lxd")<<custom;
        std::ofstream(branch/"ide/layout-backups/1-draft.lxd")<<"previous backup";
    }
    IdeHost original(legacy,program);
    IdeHost candidate(native,program,{},{},{},image);
    const auto current=candidate.dispatch("upgrade","","");
    if (original.dispatch("upgrade","","")!=current ||
        list(current).at(1)!=Value(std::string("Adaptive default active; previous layouts backed up in ide/layout-backups/2")))
        throw Error("original adaptive upgrade did not migrate the custom layout");
    for (const auto& branch:{legacy,native}) {
        if (read(branch/"ide/layout.lxd")!=*default_source ||
            read(branch/"ide/layout-active.lxd")!=*default_source ||
            read(branch/"ide/layout-backups/1-draft.lxd")!="previous backup" ||
            read(branch/"ide/layout-backups/2-draft.lxd")!=custom ||
            read(branch/"ide/layout-backups/2-active.lxd")!=custom ||
            read(branch/"ide/layout-adaptive-v231.lisp")!="(adaptive-migration 1)\n")
            throw Error("adaptive migration changed the original backup or marker behavior");
    }
    if (candidate.dispatch("upgrade","","")!=current ||
        fs::exists(native/"ide/layout-backups/3-draft.lxd"))
        throw Error("completed adaptive migration did not remain idempotent");
    std::cout << "PASS: exact native layout-start and one-time adaptive migration with preserved backups\n";
} catch (const std::exception& e) {
    std::cerr << e.what() << '\n';
    return 1;
}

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
        form("(def active ")+form("(def project ")+form("(def project-prefix ")+form("(def tabs ")+
        form("(def buffer ")+form("(def status ")+form("(def build-entry ")+form("(def debug-active ")+
        form("(def debug-paused ")+form("(defn project-path ")+form("(defn open-file ")+
        form("(defn activate-project ")+form("(defn switch-project ")+form("(defn ps-sync-project-list ")+
        form("(defn new-project ")+R"STUDIO(
(defn dispatch (event argument edited)
  (if (eq? event "sync") (ps-sync-project-list argument) (new-project argument))
  (list status project active buffer))
)STUDIO";
    const auto no_deps=[](const std::string&) -> HostLoadSource {throw Error("unexpected dependency");};
    const auto image=laxis::aot::compile_file("<entry>",{program,"ide/studio.lxs"},no_deps);
    const auto write=[](const fs::path& path,std::string_view contents) {
        fs::create_directories(path.parent_path());
        if (!(std::ofstream(path)<<contents)) throw Error("cannot create startup fixture");
    };
    for (const auto* mode:{"absent","valid","malformed"}) {
        const auto legacy=root/mode/"legacy",native=root/mode/"native";
        for (const auto& branch:{legacy,native}) {
            write(branch/"src/main.lxs","(print 42)\n");
            if (std::string_view(mode)=="valid")
                write(branch/"demo.lxw",R"((workspace (projects nil) (description "user data")))");
            if (std::string_view(mode)=="malformed")
                write(branch/"demo.lxw","(other (projects nil))");
        }
        IdeHost baseline(legacy,program);
        IdeHost candidate(native,program,{},{},{},image);
        const auto create=[&](const std::string& name,const std::string& expected) {
            const auto prior=baseline.dispatch("new-project",name,"");
            const auto actual=candidate.dispatch("new-project",name,"");
            if (actual!=prior || car(actual)!=Value(expected))
                throw Error("native project creation differs: "+repr(actual)+" vs "+repr(prior));
            return actual;
        };
        create("bad/name","Invalid project name");
        if (std::string_view(mode)=="malformed") {
            create("sample","Expected workspace object");
            const auto failure=[](IdeHost& host) -> Value {
                try { (void)host.dispatch("sync","sample",""); }
                catch (const ConditionError& e) { return e.condition(); }
                throw Error("malformed workspace did not raise its original condition during sync");
            };
            const auto original_failure=list(failure(baseline)),native_failure=list(failure(candidate));
            const auto source_trace=[](const Value& trace) {
                List source_frames;
                for (const auto& frame:list(trace))
                    if (car(frame)!=Value(std::string("dispatch"))) source_frames.push_back(frame);
                return source_frames;
            };
            // The test-only dispatcher may use a different outer tail-call convention.
            // Every condition field and every frame belonging to the original source must match.
            if (List(original_failure.begin(),original_failure.end()-1)!=
                    List(native_failure.begin(),native_failure.end()-1) ||
                native_failure[2]!=Value(std::string("Expected workspace object")) ||
                source_trace(original_failure[5])!=source_trace(native_failure[5]) ||
                source_trace(native_failure[5]).size()!=3)
                throw Error("dynamic sync error condition or original source trace differs");
            if (fs::exists(legacy/"projects") || fs::exists(native/"projects"))
                throw Error("invalid descriptor did not prevent host writes");
            continue;
        }
        const auto created=create("sample","Opened project sample");
        const auto fields=list(created);
        if (fields[1]!=Value(std::string("sample")) ||
            fields[2]!=Value(std::string("projects/sample/src/project-entry.lxs")))
            throw Error("the new project was not selected");
        const auto compare=[&](const char* path) {
            if (read(legacy/path)!=read(native/path)) throw Error("native project file differs: "+std::string(path));
        };
        compare("projects/sample/sample.lxp");
        compare("projects/sample/src/project-entry.lxs");
        compare("projects/sample/tests/check-project.lxs");
        constexpr std::string_view custom="; user-customized entry\n";
        for (const auto& branch:{legacy,native}) write(branch/"projects/sample/src/project-entry.lxs",custom);
        create("sample","Project already exists");
        if (read(native/"projects/sample/src/project-entry.lxs")!=custom ||
            read(legacy/"projects/sample/src/project-entry.lxs")!=custom)
            throw Error("duplicate project changed its entry");
        if (std::string_view(mode)=="valid") {
            compare("demo.lxw");
            const auto descriptor=read(native/"demo.lxw");
            if (descriptor.find("projects/sample/sample.lxp")==std::string::npos ||
                descriptor.find("user data")==std::string::npos)
                throw Error("workspace membership or user fields were lost");
            if (baseline.dispatch("sync","sample","")!=candidate.dispatch("sync","sample","") ||
                read(native/"demo.lxw")!=descriptor)
                throw Error("syncing an already registered project changed the workspace");
        } else if (fs::exists(native/"demo.lxw")) throw Error("unexpected workspace descriptor");
    }
    std::cout << "PASS: native original project creation and descriptor synchronization match the interpreter\n";
} catch (const std::exception& e) {
    std::cerr << e.what() << '\n';
    return 1;
}

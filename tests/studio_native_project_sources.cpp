// ARM64 native Studio regression; link with the LAXIS port-enabled lisp_core.
// Usage: studio-native-project-sources STUDIO_SOURCE SEQUENCE_SOURCE EMPTY_WORKSPACE
#include "ide_host.hpp"
#include "port-files.hpp"
#include <filesystem>
#include <fstream>
#include <iostream>

int main(int argc,char** argv) try {
    using namespace lisp;
    using namespace std::string_literals;
    namespace fs=std::filesystem;
    if (argc!=4) throw Error("pass original studio.lxs, sequence.lxs and a new workspace");
    const auto read_file=[](const char* path) {
        std::ifstream input(path);
        if (!input) throw Error("cannot read "+std::string(path));
        return std::string(std::istreambuf_iterator<char>{input},{});
    };
    const auto studio=read_file(argv[1]);
    const auto sequence=read_file(argv[2]);
    std::string source;
    const auto append_definition=[&](const std::string& text,const char* name,const char* kind="defn") {
        const auto start=text.find("("+std::string(kind)+" "+name+" ");
        if (start==std::string::npos) throw Error("missing original definition "+std::string(name));
        const auto end=text.find("\n(def",start+1);
        source+=text.substr(start,end-start)+"\n";
    };
    append_definition(sequence,"sequence-all?");
    for (const auto* name:{"member?","lxd-read","ps-field","ps-module-relative-path",
            "ps-module-name","ps-manifest-text","ps-project-paths-in","ps-owner-prefix","ps-valid-version?",
            "ps-valid-dep?","ps-all?","ps-profile?","ps-key"})
        append_definition(studio,name);
    append_definition(studio,"ps-keys","def");
    for (const auto* name:{"ps-source-name?","ps-valid-fields?","ps-valid-doc?","ps-read-in","ps-read",
            "ps-listed-sources-in","ps-listed-sources","ps-entry-path","ps-source-paths-in",
            "ps-deps-in","ps-record-in","ps-order-deps-in","ps-visit-in","ps-plan","ps-import-plan","ps-source-paths",
            "ps-deps","ps-record","ps-order-deps","ps-visit","ps-add-dependency","ps-replace-field","ps-set-field","ps-profile-set","ps-update-pin","ps-unique"})
        append_definition(studio,name);
    source+=R"LAXIS(
    (def status "")
    (def active "")
    (def buffer "")
    (def property-owner "projects/demo/demo.lxp")
    (def property-key 'Release)
    (defn dispatch (event path edited)
      (let ((selected (if (eq? edited "auto") (quote (project (entry "src/main.lxs") (sources auto) (modules ("owned")))) (quote (project (sources ("src/b.lxs" "src/main.lxs")))))))
        (if (member? event '("edit" "version" "profile" "pin" "remove"))
          (do (set active path) (set buffer "") (set status "")
            (if (eq? event "edit") (ps-add-dependency path edited) unit)
            (if (eq? event "version") (ps-set-field path 'version edited) unit)
            (if (eq? event "profile") (ps-profile-set edited) unit)
            (if (eq? event "pin") (ps-update-pin edited false) unit)
            (if (eq? event "remove") (ps-update-pin edited true) unit)) unit)
        (if (member? event '("edit" "version" "profile" "pin" "remove")) (list status buffer)
          (if (eq? event "listed") (ps-listed-sources path selected)
          (if (eq? event "sources") (ps-source-paths path selected)
            (if (eq? event "deps") (ps-deps path selected)
              (if (eq? event "record") (ps-record path selected)
                (if (eq? event "ordered") (ps-order-deps (list (list path edited)) nil nil)
                  (if (eq? event "import") (ps-import-plan path) (ps-visit path edited nil nil))))))))))
    )LAXIS"s;
    const auto deps=[](const std::string& path)->HostLoadSource {throw Error("unexpected dependency "+path);};
    const auto artifact=laxis::aot::compile_file("<entry>",{source,"ide/studio.lxs"},deps);
    const auto root=fs::path(argv[3]);
    if (fs::exists(root)) throw Error("workspace already exists");
    constexpr auto project="projects/demo/demo.lxp";
    constexpr auto module="projects/demo/modules/owned/owned.lxd";
    for (const auto* variant:{"stock","native"}) {
        const auto workspace=root/variant;
        const auto write=[&](const char* path,const char* contents) {
            const auto file=workspace/path;
            fs::create_directories(file.parent_path());
            std::ofstream(file)<<contents;
        };
        write(project,R"((project (name "demo") (version "1.0.0") (entry "src/main.lxs") (sources auto) (dependencies ()) (modules ("owned")) (exports ()) (profiles ((Debug mixed) (Release mixed))) (tests ())))");
        write(module,R"((lxd (kind module) (name "owned") (payload (module (name "owned") (version "1.0.0") (entry "") (sources ("src/owned.lxs")) (dependencies ()) (exports ()) (profiles ((Debug mixed) (Release mixed))) (tests ())))))");
        for (const auto* path:{"projects/demo/src/main.lxs","projects/demo/src/b.lxs",
                              "projects/demo/src/owned.lxs","projects/demo/src/legacy.lisp",
                              "projects/demo/src/data.lxd","projects/other/src/outside.lxs"})
            write(path,"fixture");
    }
    IdeHost original(root/"stock",source,{}, {},{});
    IdeHost native(root/"native",source,{}, {},{},artifact);
    struct Case { const char *event,*path,*edited,*expected; };
    for (const auto& test:{
            Case{"listed",project,"explicit",R"(("projects/demo/src/b.lxs" "projects/demo/src/main.lxs"))"},
            Case{"listed",project,"auto",R"(("projects/demo/src/b.lxs" "projects/demo/src/main.lxs"))"},
            Case{"sources",project,"auto",R"(("projects/demo/src/b.lxs" "projects/demo/src/main.lxs"))"},
            Case{"deps",project,"auto",R"((("projects/demo/modules/owned/owned.lxd" "1.0.0")))"},
            Case{"record",project,"auto",nullptr},
            Case{"ordered",project,"1.0.0",nullptr},
            Case{"import",project,"",R"((true ("projects/demo/src/owned.lxs" "projects/demo/src/b.lxs" "projects/demo/src/main.lxs")))"},
            Case{"import","projects/missing/missing.lxp","",R"((false "Missing manifest: projects/missing/missing.lxp"))"},
            Case{"visit",project,"1.0.0",nullptr},
            Case{"visit",project,"2.0.0",R"((false "Version mismatch: projects/demo/demo.lxp requires 2.0.0 but found 1.0.0"))"},
            Case{"visit","projects/missing/missing.lxp","",R"((false "Missing manifest: projects/missing/missing.lxp"))"}}) {
        const auto old=original.dispatch(test.event,test.path,test.edited);
        const auto now=native.dispatch(test.event,test.path,test.edited);
        if (old!=now || (test.expected && now!=read_one(test.expected)))
            throw Error(std::string(test.event)+" differs: "+repr(old)+" vs "+repr(now)+
                        (test.expected?", expected "+std::string(test.expected):""));
        if ((std::string(test.event)=="ordered" ||
             (std::string(test.event)=="visit" && std::string(test.edited)=="1.0.0")) &&
            (list(now).at(0)!=Value(true) ||
             list(list(list(now).at(1)).at(0)).at(0)!=Value(std::string(module))))
            throw Error("owned module must precede project: "+repr(now));
    }
    const auto read_bytes=[](const fs::path& path) {
        std::ifstream in(path);
        if (!in) throw Error("cannot read "+path.string());
        return std::string(std::istreambuf_iterator<char>{in},{});
    };
    constexpr auto external="projects/external/external.lxp";
    constexpr auto cycle="projects/cycle/cycle.lxp";
    for (const auto* variant:{"stock","native"}) {
        const auto write=[&](const char* path,const char* contents) {
            const auto file=root/variant/path;
            fs::create_directories(file.parent_path());
            std::ofstream(file)<<contents;
        };
        write(external,R"((project (name "external") (version "2.0.0") (entry "") (sources ()) (dependencies ()) (modules ()) (exports ()) (profiles ((Debug mixed) (Release mixed))) (tests ())))");
        write(cycle,R"((project (name "cycle") (version "1.0.0") (entry "") (sources ()) (dependencies (("projects/demo/demo.lxp" "1.0.0"))) (modules ()) (exports ()) (profiles ((Debug mixed) (Release mixed))) (tests ())))");
    }
    const auto edit=[&](const char* target,std::string_view expected,bool changed) {
        const auto before=read_bytes(root/"native"/project);
        const auto old=original.dispatch("edit",project,target),now=native.dispatch("edit",project,target);
        const auto after=read_bytes(root/"native"/project);
        const auto records=list(now);
        const auto status=repr(records.at(0));
        const auto buffer=records.at(1);
        if (old!=now || status.find(expected)==std::string::npos ||
            after!=read_bytes(root/"stock"/project) || (before!=after)!=changed ||
            buffer!=Value(changed ? after : std::string{}))
            throw Error("dependency mutation/rollback differs: "+repr(old)+" vs "+repr(now));
    };
    edit(module,"Dependency already exists",false);
    edit(external,"Dependency added",true);
    if (read_bytes(root/"native"/project).find("projects/external/external.lxp") == std::string::npos)
        throw Error("accepted external dependency not persisted");
    edit(external,"Dependency already exists",false);
    edit(cycle,"Circular dependency",false);
    edit("projects/missing/missing.lxp","Invalid dependency manifest",false);
    const auto property=[&](const char* event,const char* value,const char* expected,bool changed) {
        const auto before=read_bytes(root/"native"/project);
        const auto old=original.dispatch(event,project,value),now=native.dispatch(event,project,value);
        const auto after=read_bytes(root/"native"/project);
        if (old!=now || after!=read_bytes(root/"stock"/project) || (after!=before)!=changed ||
            list(now).at(0)!=Value(std::string(expected)) ||
            list(now).at(1)!=Value(changed ? after : std::string{}))
            throw Error(std::string(event)+" property mutation differs: "+repr(old)+" vs "+repr(now));
    };
    property("version","invalid","Invalid property value",false);
    property("version","3.2.1","Updated version in projects/demo/demo.lxp",true);
    property("profile","invalid","",false);
    property("profile","interpreted","Updated profiles in projects/demo/demo.lxp",true);
    for (const auto* variant:{"stock","native"}) {
        const auto file=root/variant/external;
        auto bytes=read_bytes(file);
        bytes.replace(bytes.find("2.0.0"),5,"2.1.0");
        std::ofstream(file)<<bytes;
    }
    property("pin",external,"Updated dependencies in projects/demo/demo.lxp",true);
    if (read_bytes(root/"native"/project).find("2.1.0")==std::string::npos)
        throw Error("dependency pin was not refreshed from its manifest");
    property("remove",external,"Updated dependencies in projects/demo/demo.lxp",true);
    if (read_bytes(root/"native"/project).find(external)!=std::string::npos)
        throw Error("dependency pin was not removed");
    std::cout << "PASS: native manifest properties, guarded updates and exact persisted dependency pins\n";
} catch (const std::exception& e) {
    std::cerr << e.what() << '\n';
    return 1;
}

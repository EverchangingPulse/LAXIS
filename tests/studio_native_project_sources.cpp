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
            "ps-module-name","ps-project-paths-in","ps-owner-prefix","ps-valid-version?",
            "ps-valid-dep?","ps-all?","ps-profile?","ps-key"})
        append_definition(studio,name);
    append_definition(studio,"ps-keys","def");
    for (const auto* name:{"ps-source-name?","ps-valid-fields?","ps-valid-doc?","ps-read-in",
            "ps-listed-sources-in","ps-listed-sources","ps-entry-path","ps-source-paths-in",
            "ps-deps-in","ps-record-in","ps-order-deps-in","ps-visit-in","ps-plan","ps-import-plan","ps-source-paths",
            "ps-deps","ps-record","ps-order-deps","ps-visit","ps-unique"})
        append_definition(studio,name);
    source+=R"LAXIS(
    (defn dispatch (event path edited)
      (let ((selected (if (eq? edited "auto") (quote (project (entry "src/main.lxs") (sources auto) (modules ("owned")))) (quote (project (sources ("src/b.lxs" "src/main.lxs")))))))
        (if (eq? event "listed") unit unit)
        (if (eq? event "listed") (ps-listed-sources path selected)
          (if (eq? event "sources") (ps-source-paths path selected)
            (if (eq? event "deps") (ps-deps path selected)
              (if (eq? event "record") (ps-record path selected)
                (if (eq? event "ordered") (ps-order-deps (list (list path edited)) nil nil)
                  (if (eq? event "import") (ps-import-plan path) (ps-visit path edited nil nil)))))))))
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
    std::cout << "PASS: native original source discovery, owned-module ordering and missing/version mismatch results\n";
} catch (const std::exception& e) {
    std::cerr << e.what() << '\n';
    return 1;
}

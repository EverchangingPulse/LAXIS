// ARM64 native Studio regression; link with the LAXIS port-enabled lisp_core.
// Usage: studio-native-project-tree STUDIO_SOURCE UI_SOURCE SEQUENCE_SOURCE EMPTY_WORKSPACE
#include "ide_host.hpp"
#include "port-files.hpp"
#include <filesystem>
#include <fstream>
#include <iostream>

int main(int argc,char** argv) try {
    using namespace lisp;
    using namespace std::string_literals;
    namespace fs=std::filesystem;
    if (argc!=5) throw Error("pass original studio.lxs, ui.lxs, sequence.lxs and a new workspace");
    const auto read_file=[](const char* path) {
        std::ifstream input(path);
        if (!input) throw Error("cannot read "+std::string(path));
        return std::string(std::istreambuf_iterator<char>{input},{});
    };
    const auto studio=read_file(argv[1]), ui=read_file(argv[2]), sequence=read_file(argv[3]);
    auto source=R"LAXIS(
    (def active "projects/demo/src/main.lxs")
    (def project "demo")
    (def profile 'Debug)
    (def project-prefix "projects/demo/")
    (def expanded-folders '("src/" "src/nested/"))
    (defn git-explorer-indicator (path)
      (let ((selected (eq? path active)))
        (if selected unit unit)
        (if selected "[M] " "")))
    (defn git-editor-watch-label ()
      (let ((text "Git fixture")) (if (eq? text "") unit unit) (list "label" -24 "muted" text "" "" nil)))
    )LAXIS"s;
    const auto append_definition=[&](const std::string& text,const char* name) {
        const auto start=text.find("(defn "+std::string(name)+" ");
        const auto end=text.find("\n(def",start+1);
        if (start==std::string::npos || end==std::string::npos)
            throw Error("missing original definition "+std::string(name));
        source+=text.substr(start,end-start)+"\n";
    };
    const auto containers_end=ui.find("(defn label ");
    if (containers_end==std::string::npos) throw Error("missing original container macro group");
    source+=ui.substr(0,containers_end);
    append_definition(ui,"button");
    append_definition(sequence,"sequence-any?");
    for (const auto* name:{"member?","ps-unique","ps-indent","ps-children","ps-tree-entry","ps-tree","project-files","ps-visible-files","ps-explorer"})
        append_definition(studio,name);
    source+=R"LAXIS(
    (defn dispatch (event prefix edited)
      (let ((files '("projects/demo/src/main.lxs" "projects/demo/src/nested/helper.lxs"
                     "projects/demo/docs/note.lxd" "projects/other/src/outside.lxs")))
        (if (eq? event "collapsed") (set expanded-folders nil) unit)
        (if (eq? event "release") (set profile 'Release) unit)
        (if (eq? event "indent") (ps-indent 3)
          (if (eq? event "children") (ps-children prefix (reverse (cdr (cdr (reverse files)))))
            (if (if (eq? event "explorer") true (eq? event "release")) (ps-explorer -84)
              (ps-tree prefix files 0))))))
    )LAXIS";
    const auto deps=[](const std::string& path)->HostLoadSource {throw Error("unexpected dependency "+path);};
    const auto artifact=laxis::aot::compile_file("<entry>",{source,"ide/studio.lxs"},deps);
    const auto root=fs::path(argv[4]);
    if (fs::exists(root)) throw Error("workspace already exists");
    for (const auto* variant:{"stock","native"}) {
        for (const auto* path:{"projects/demo/src/main.lxs","projects/demo/src/nested/helper.lxs",
                              "projects/other/src/outside.lxs","build-cache/stale.lxd",
                              "build-asm/obsolete.lxc","ide/layout-active.lxd"}) {
            const auto file=root/variant/path;
            fs::create_directories(file.parent_path());
            std::ofstream(file)<<"fixture";
        }
    }
    IdeHost original(root/"stock",source,{}, {},{});
    IdeHost native(root/"native",source,{}, {},{},artifact);
    for (const auto* event:{"indent","children","expanded","explorer","release","collapsed"}) {
        const auto old=original.dispatch(event,"projects/demo/",""), now=native.dispatch(event,"projects/demo/","");
        if (old!=now) throw Error(std::string(event)+" differs: "+repr(old)+" vs "+repr(now));
        if (std::string(event)=="indent") {
            if (now!=Value("      "s)) throw Error("wrong native indentation: "+repr(now));
        } else if (std::string(event)=="children") {
            if (now!=read_one(R"(("src"))")) throw Error("wrong native child grouping: "+repr(now));
        } else if (std::string(event)=="explorer" || std::string(event)=="release") {
            const auto view=repr(now);
            const auto profile=std::string(event)=="release" ? "Profile: Release" : "Profile: Debug";
            if (!view.starts_with("(\"scroll\" -84") || view.find("Project: demo")==std::string::npos ||
                view.find(profile)==std::string::npos || view.find("Git fixture")==std::string::npos ||
                view.find("[M] main.lxs")==std::string::npos || view.find("helper.lxs")==std::string::npos ||
                view.find("outside.lxs")!=std::string::npos || view.find("stale.lxd")!=std::string::npos ||
                view.find("obsolete.lxc")!=std::string::npos || view.find("layout-active.lxd")!=std::string::npos)
                throw Error("wrong native Explorer content: "+view);
        } else {
            const auto view=repr(now);
            const bool expanded=std::string(event)=="expanded";
            if ((view.find("[M] main.lxs")!=std::string::npos)!=expanded ||
                (view.find("helper.lxs")!=std::string::npos)!=expanded ||
                view.find("note.lxd")!=std::string::npos ||
                view.find("outside.lxs")!=std::string::npos ||
                view.find("tree-toggle")==std::string::npos)
                throw Error("wrong expansion or project scoping: "+view);
        }
    }
    std::cout << "PASS: native original Explorer controls, real workspace filtering, profile and project tree\n";
} catch (const std::exception& e) {
    std::cerr << e.what() << '\n';
    return 1;
}

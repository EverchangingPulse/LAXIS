// ARM64 native Studio regression; link with the LAXIS port-enabled lisp_core.
// Usage: studio-native-project-tree STUDIO_SOURCE UI_SOURCE EMPTY_WORKSPACE
#include "ide_host.hpp"
#include "port-files.hpp"
#include <filesystem>
#include <fstream>
#include <iostream>

int main(int argc,char** argv) try {
    using namespace lisp;
    using namespace std::string_literals;
    namespace fs=std::filesystem;
    if (argc!=4) throw Error("pass original studio.lxs, ui.lxs and a new workspace");
    const auto read_file=[](const char* path) {
        std::ifstream input(path);
        if (!input) throw Error("cannot read "+std::string(path));
        return std::string(std::istreambuf_iterator<char>{input},{});
    };
    const auto studio=read_file(argv[1]), ui=read_file(argv[2]);
    auto source=R"LAXIS(
    (def active "projects/demo/src/main.lxs")
    (def project-prefix "projects/demo/")
    (def expanded-folders '("src/" "src/nested/"))
    (defn git-explorer-indicator (path)
      (let ((selected (eq? path active)))
        (if selected unit unit)
        (if selected "[M] " "")))
    )LAXIS"s;
    const auto append_definition=[&](const std::string& text,const char* name) {
        const auto start=text.find("(defn "+std::string(name)+" ");
        const auto end=text.find("\n(def",start+1);
        if (start==std::string::npos || end==std::string::npos)
            throw Error("missing original definition "+std::string(name));
        source+=text.substr(start,end-start)+"\n";
    };
    for (const auto* name:{"node","button"}) append_definition(ui,name);
    for (const auto* name:{"member?","ps-unique","ps-indent","ps-children","ps-tree-entry","ps-tree"})
        append_definition(studio,name);
    source+=R"LAXIS(
    (defn dispatch (event prefix edited)
      (let ((files '("projects/demo/src/main.lxs" "projects/demo/src/nested/helper.lxs"
                     "projects/demo/docs/note.lxd" "projects/other/src/outside.lxs")))
        (if (eq? event "collapsed") (set expanded-folders nil) unit)
        (if (eq? event "indent") (ps-indent 3)
          (if (eq? event "children") (ps-children prefix (reverse (cdr (cdr (reverse files)))))
            (ps-tree prefix files 0)))))
    )LAXIS";
    const auto deps=[](const std::string& path)->HostLoadSource {throw Error("unexpected dependency "+path);};
    const auto artifact=laxis::aot::compile_file("<entry>",{source,"ide/studio.lxs"},deps);
    const auto root=fs::path(argv[3]);
    if (fs::exists(root)) throw Error("workspace already exists");
    IdeHost original(root/"stock",source,{}, {},{});
    IdeHost native(root/"native",source,{}, {},{},artifact);
    for (const auto* event:{"indent","children","expanded","collapsed"}) {
        const auto old=original.dispatch(event,"projects/demo/",""), now=native.dispatch(event,"projects/demo/","");
        if (old!=now) throw Error(std::string(event)+" differs: "+repr(old)+" vs "+repr(now));
        if (std::string(event)=="indent") {
            if (now!=Value("      "s)) throw Error("wrong native indentation: "+repr(now));
        } else if (std::string(event)=="children") {
            if (now!=read_one(R"(("src"))")) throw Error("wrong native child grouping: "+repr(now));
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
    std::cout << "PASS: native original project tree indentation, grouping, expansion and project scoping\n";
} catch (const std::exception& e) {
    std::cerr << e.what() << '\n';
    return 1;
}

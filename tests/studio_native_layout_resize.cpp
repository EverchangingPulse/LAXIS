// ARM64 native Studio regression; link with the LAXIS port-enabled lisp_core.
// Usage: studio-native-layout-resize STUDIO_SOURCE LIB_DIR EMPTY_WORKSPACE
#include "ide_host.hpp"
#include "port-files.hpp"
#include <filesystem>
#include <fstream>
#include <iostream>

int main(int argc,char** argv) try {
    using namespace lisp;
    using namespace std::string_literals;
    namespace fs=std::filesystem;
    if (argc!=4) throw Error("pass studio.lxs, LIB_DIR and a new disposable workspace directory");
    const auto read_file=[](const fs::path& path) {
        std::ifstream input(path);
        if (!input) throw Error("cannot read "+path.string());
        return std::string(std::istreambuf_iterator<char>{input},{});
    };
    const auto studio=read_file(argv[1]);
    const auto lib=fs::path(argv[2]);
    // The test view exposes state only. The original resize and history
    // callbacks and real editor/sequence libraries are unchanged.
    auto source=R"LAXIS(
    (load "src/lib/editor.lxs")
    (load "src/lib/sequence.lxs")
    (def window-width 0)
    (def window-height 0)
    (def active "src/main.lxs")
    (def buffer "base")
    (def observer-dirty false)
    (def editor-undo-list nil)
    (def editor-redo-list nil)
    (def layout-panel-sizes nil)
    (def layout-panel-sizes-path "ide/panel-sizes.lxd")
    (defn view ()
      (let ((dirty observer-dirty))
        (if dirty unit unit)
        (list window-width window-height buffer dirty editor-undo-list layout-panel-sizes)))
    )LAXIS"s;
    for (const auto* name:{"member?","layout-size?","layout-panel-record?","layout-panel-record-match?",
                          "%adaptive-set-dimensions","editor-record","adaptive-window","layout-panel-resize"}) {
        const auto start=studio.find("(defn "+std::string(name)+" ");
        if (start==std::string::npos) throw Error("missing original Studio definition");
        const auto end=studio.find("\n(def",start+1);
        source+=studio.substr(start,end-start)+"\n";
    }
    source+=R"LAXIS(
    (defn dispatch (event argument edited)
      (let ((mode event))
        (if (eq? mode "window") unit unit)
        (if (eq? mode "window") (adaptive-window argument edited) (layout-panel-resize argument edited))))
    )LAXIS";
    const auto deps=[&](const std::string& path)->HostLoadSource {
        if (path!="src/lib/editor.lxs" && path!="src/lib/sequence.lxs")
            throw Error("unexpected dependency "+path);
        return {read_file(lib/fs::path(path).filename()),path};
    };
    const auto artifact=laxis::aot::compile_file("<entry>",{source,"ide/studio.lxs"},deps);
    const auto root=fs::path(argv[3]);
    if (fs::exists(root)) throw Error("workspace already exists");
    for (const auto* variant:{"stock","native"}) {
        const auto workspace=root/variant;
        fs::create_directories(workspace/"src/lib");
        fs::create_directories(workspace/"ide");
        std::ofstream(workspace/"src/main.lxs")<<"base";
        for (const auto* name:{"editor.lxs","sequence.lxs"})
            fs::copy_file(lib/name,workspace/"src/lib"/name);
    }
    IdeHost original(root/"stock",source,{}, {},{});
    IdeHost native(root/"native",source,{}, {},{},artifact);
    const auto compare=[&](const std::string& action,const std::string& arg,const std::string& edited,
                            const std::string& expected) {
        const auto old=original.dispatch(action,arg,edited);
        const auto now=native.dispatch(action,arg,edited);
        if (old!=now || now!=read_one(expected))
            throw Error("resize state differs: "+repr(old)+" vs "+repr(now)+", expected "+expected);
    };
    compare("window","(800 500)","base","(800 500 \"base\" false () ())");
    compare("window","(-2 9)","draft","(800 500 \"draft\" true ((\"src/main.lxs\" \"base\" \"draft\")) ())");
    compare("panel","(wide \"sidebar\" -180 250)","draft","(800 500 \"draft\" true ((\"src/main.lxs\" \"base\" \"draft\")) ((wide \"sidebar\" -180 250)))");
    compare("panel","(wide \"sidebar\" -180 300)","draft","(800 500 \"draft\" true ((\"src/main.lxs\" \"base\" \"draft\")) ((wide \"sidebar\" -180 300)))");
    compare("panel","(wide \"sidebar\" -180 50)","draft","(800 500 \"draft\" true ((\"src/main.lxs\" \"base\" \"draft\")) ((wide \"sidebar\" -180 300)))");
    const auto old=read_file(root/"stock/ide/panel-sizes.lxd");
    const auto now=read_file(root/"native/ide/panel-sizes.lxd");
    if (old!=now || read_one(now)!=read_one("(lxd (kind panel-sizes) (name \"panel-sizes\") (payload ((wide \"sidebar\" -180 300))))"))
        throw Error("resize preference bytes differ");
    std::cout << "PASS: native original resize handlers preserve dimensions, editor history and panel sizes\n";
} catch (const std::exception& e) {
    std::cerr << e.what() << '\n';
    return 1;
}

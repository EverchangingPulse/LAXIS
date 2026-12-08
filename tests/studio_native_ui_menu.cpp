// ARM64 native Studio regression; link with the LAXIS port-enabled lisp_core.
// Usage: studio-native-ui-menu STUDIO_SOURCE UI_LIBRARY EMPTY_WORKSPACE
#include "ide_host.hpp"
#include "port-files.hpp"
#include <filesystem>
#include <fstream>
#include <iostream>

int main(int argc,char** argv) try {
    using namespace lisp;
    using namespace std::string_literals;
    namespace fs=std::filesystem;
    if (argc!=4) throw Error("pass studio.lxs, ui.lxs and a new disposable workspace directory");
    const auto read_file=[](const fs::path& path) {
        std::ifstream input(path);
        if (!input) throw Error("cannot read "+path.string());
        return std::string(std::istreambuf_iterator<char>{input},{});
    };
    const auto studio=read_file(argv[1]);
    const auto library=read_file(argv[2]);
    auto source=R"LAXIS(
    (load "src/lib/ui.lxs")
    (def active "src/main.lxs")
    (def project "")
    (def project-prefix "")
    (def build-action nil)
    )LAXIS"s;
    for (const auto* name:{"project-files","project-path","file-button","command","prompt-action","choose-action",
                          "path-options","choose-file","choose-entry","choose-test","choose-library"}) {
        const auto start=studio.find("(defn "+std::string(name)+" ");
        if (start==std::string::npos) throw Error("missing original Studio definition");
        const auto end=studio.find("\n(def",start+1);
        source+=studio.substr(start,end-start)+"\n";
    }
    source+=R"LAXIS(
    (defn dispatch (event argument edited)
      (let ((kind event))
        (set build-action nil)
        (let ((node-result (if (eq? kind "file-button") (file-button argument)
                              (if (eq? kind "command") (command "Compile" "build-file" argument) nil))))
          (if (eq? kind "prompt") (prompt-action "New file" "Name" "create" "main")
            (if (eq? kind "files") (choose-file)
              (if (eq? kind "entry") (choose-entry)
                (if (eq? kind "test") (choose-test)
                  (if (eq? kind "library") (choose-library) unit)))))
          (list node-result build-action))))
    )LAXIS";
    const auto deps=[&](const std::string& path) -> HostLoadSource {
        if (path!="src/lib/ui.lxs") throw Error("unexpected dependency "+path);
        return {library,path};
    };
    const auto artifact=laxis::aot::compile_file("<entry>",{source,"ide/studio.lxs"},deps);
    const auto root=fs::path(argv[3]);
    if (fs::exists(root)) throw Error("workspace already exists");
    for (const auto* variant:{"stock","native"}) {
        const auto workspace=root/variant;
        fs::create_directories(workspace/"src/lib");
        fs::create_directories(workspace/"tests");
        std::ofstream(workspace/"src/lib/ui.lxs")<<library;
        std::ofstream(workspace/"src/main.lxs")<<"1";
        std::ofstream(workspace/"tests/example.lxs")<<"2";
    }
    IdeHost original(root/"stock",source,{}, {},{});
    IdeHost native(root/"native",source,{}, {},{},artifact);
    struct Case { const char *event,*arg,*present,*absent; };
    for (const auto& test:{
            Case{"file-button","src/main.lxs","selected","tests/example.lxs"},
            Case{"command","src/main.lxs","build-file","tests/example.lxs"},
            Case{"prompt","","create","src/main.lxs"},
            Case{"files","","src/main.lxs","does-not-exist"},
            Case{"entry","","select-entry","does-not-exist"},
            Case{"test","","tests/example.lxs","src/main.lxs"},
            Case{"library","","src/lib/ui.lxs","tests/example.lxs"}}) {
        const auto old=original.dispatch(test.event,test.arg,"");
        const auto now=native.dispatch(test.event,test.arg,"");
        const auto text=repr(now);
        if (old!=now || text.find(test.present)==std::string::npos || text.find(test.absent)!=std::string::npos)
            throw Error("menu result differs: "+repr(old)+" vs "+text);
    }
    std::cout << "PASS: original native Studio UI helpers preserve buttons, prompt and filtered chooser models\n";
} catch (const std::exception& e) {
    std::cerr << e.what() << '\n';
    return 1;
}

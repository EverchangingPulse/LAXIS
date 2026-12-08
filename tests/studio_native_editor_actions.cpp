// ARM64 native Studio regression; link with the LAXIS port-enabled lisp_core.
// Usage: studio-native-editor-actions STUDIO_SOURCE LIB_DIR EMPTY_WORKSPACE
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
    auto source=R"LAXIS(
    (def active "first.lxs")
    (def tabs '("first.lxs" "second.lxs"))
    (def project-prefix "")
    (def panel "Console")
    (def buffer "")
    (def output "")
    (def problems "")
    (def status "")
    (def execution-mode "")
    (defn open-file (name)
      (let ((target name)) (set active target) target))
    (defn open-requested-wiki ()
      (let ((ignored true)) (if ignored unit unit) unit))
    )LAXIS"s;
    for (const auto* name:{"member?","project-path","record-run","run-mixed","import-source","run-selected-mode","close-tab"}) {
        const auto start=studio.find("(defn "+std::string(name)+" ");
        if (start==std::string::npos) throw Error("missing original Studio definition");
        const auto end=studio.find("\n(def",start+1);
        source+=studio.substr(start,end-start)+"\n";
    }
    source+=R"LAXIS(
    (defn dispatch (event argument edited)
      (let ((text edited))
        (set buffer text)
        (set execution-mode argument)
        (if (eq? event "import") (import-source edited)
          (if (eq? event "close") (close-tab) (run-selected-mode)))
        (list active tabs panel status output)))
    )LAXIS";
    const auto deps=[](const std::string& path) -> HostLoadSource {throw Error("unexpected dependency "+path);};
    const auto artifact=laxis::aot::compile_file("<entry>",{source,"ide/studio.lxs"},deps);
    const auto root=fs::path(argv[3]);
    if (fs::exists(root)) throw Error("workspace already exists");
    for (const auto* variant:{"stock","native"}) {
        const auto workspace=root/variant;
        fs::create_directories(workspace/"src/lib");
        for (const auto* name:{"sequence.lxs","bytecode.lxs"})
            fs::copy_file(fs::path(argv[2])/name,workspace/"src/lib"/name);
    }
    IdeHost original(root/"stock",source,{}, {},{});
    IdeHost native(root/"native",source,{}, {},{},artifact);
    struct Case { const char *event,*arg,*edited,*present; };
    for (const auto& test:{
            Case{"close","","","second.lxs"},
            Case{"close","","","Keep at least one"},
            Case{"import","","without newline","Invalid import"},
            Case{"import","","../outside.lxs\n1","Invalid imported filename"},
            Case{"import","","inside.lxs\n(+ 1 2)","Imported src/inside.lxs"},
            Case{"import","","inside.lxs\n999","Import refused"},
            Case{"run","Interpreter","(+ 40 2)","42"},
            Case{"run","Mixed","(+ 40 3)","43"}}) {
        const auto old=original.dispatch(test.event,test.arg,test.edited);
        const auto now=native.dispatch(test.event,test.arg,test.edited);
        const auto normalize=[](const Value& value) {
            auto fields=list(value);
            auto text=*std::get<Text>(fields.at(3).data).storage;
            if (const auto p=text.find(" (");p!=std::string::npos && text.ends_with(" ms)"))
                fields[3]=text.substr(0,p);
            return Value(fields);
        };
        if (normalize(old)!=normalize(now) || repr(now).find(test.present)==std::string::npos)
            throw Error("editor action differs: "+repr(old)+" vs "+repr(now)+", expected "+test.present);
    }
    for (const auto* variant:{"stock","native"}) {
        const auto dir=root/variant;
        if (read_file(dir/"src/inside.lxs")!="(+ 1 2)" || fs::exists(dir/"outside.lxs"))
            throw Error("unsafe or changed import bytes");
    }
    std::cout << "PASS: native editor actions preserve tab safeguards, import bytes and console mode selection\n";
} catch (const std::exception& e) {
    std::cerr << e.what() << '\n';
    return 1;
}

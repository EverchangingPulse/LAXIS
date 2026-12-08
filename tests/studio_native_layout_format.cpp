// ARM64 native Studio regression; link with the LAXIS port-enabled lisp_core.
// Usage: studio-native-layout-format STUDIO_SOURCE EMPTY_WORKSPACE
#include "ide_host.hpp"
#include "port-files.hpp"
#include <filesystem>
#include <fstream>
#include <iostream>

int main(int argc,char** argv) try {
    using namespace lisp;
    using namespace std::string_literals;
    namespace fs=std::filesystem;
    if (argc!=3) throw Error("pass studio.lxs and a new disposable workspace directory");
    const auto read_file=[](const fs::path& path) {
        std::ifstream input(path);
        if (!input) throw Error("cannot read "+path.string());
        return std::string(std::istreambuf_iterator<char>{input},{});
    };
    const auto studio=read_file(argv[1]);
    // Use native validation and preview test doubles to isolate the original
    // formatter and draft transaction without depending on the full IDE.
    auto source=R"LAXIS(
    (def layout-path "ide/layout.lxd")
    (def active "ide/layout.lxd")
    (def buffer "")
    (def layout-message "")
    (def allow true)
    (defn layout-validate (source)
      (let ((ok allow)) (if ok unit unit)
        (if ok (list true source) (list false "test draft rejected"))))
    (defn layout-try (commit)
      (let ((saved commit)) (set layout-message (if saved "saved" "preview")) unit))
    )LAXIS"s;
    for (const auto* name:{"member?","ld-container?","ld-children","ld-indent","ld-format-node","ld-format","ld-store"}) {
        const auto start=studio.find("(defn "+std::string(name)+" ");
        if (start==std::string::npos) throw Error("missing original Studio definition");
        const auto end=studio.find("\n(def",start+1);
        source+=studio.substr(start,end-start)+"\n";
    }
    source+=R"LAXIS(
    (defn dispatch (event argument edited)
      (let ((doc (read argument)))
        (set allow (not (eq? edited "reject")))
        (if (eq? event "format") (ld-format doc)
            (let ((ok (ld-store doc))) (list ok layout-message buffer)))))
    )LAXIS";
    const auto deps=[](const std::string& path)->HostLoadSource {throw Error("unexpected dependency "+path);};
    const auto artifact=laxis::aot::compile_file("<entry>",{source,"ide/studio.lxs"},deps);
    const auto root=fs::path(argv[2]);
    if (fs::exists(root)) throw Error("workspace already exists");
    for (const auto* variant:{"stock","native"}) {
        const auto workspace=root/variant/"ide";
        fs::create_directories(workspace);
        std::ofstream(workspace/"layout.lxd")<<"old";
    }
    IdeHost original(root/"stock",source,{}, {},{});
    IdeHost native(root/"native",source,{}, {},{},artifact);
    const auto compare=[&](const std::string& event,const std::string& doc,const std::string& mode) {
        const auto old=original.dispatch(event,doc,mode);
        const auto now=native.dispatch(event,doc,mode);
        if (old!=now) throw Error("layout format/store differs: "+repr(old)+" vs "+repr(now));
        return now;
    };
    const auto first=R"LAXIS((layout (styles ((button-radius 7))) (root (col 1 (when shown (row 2 (label 3)))))))LAXIS"s;
    const auto second="(layout (root (label 8)))"s;
    const auto formatted=compare("format",first,"");
    const auto bytes=*std::get<Text>(formatted.data).storage;
    if (bytes.find("\n      (when shown\n        (row 2") == std::string::npos ||
        bytes.find("button-radius 7")==std::string::npos)
        throw Error("missing nested layout indentation or styles: "+bytes);
    const auto saved=compare("store",first,"");
    if (saved!=Value(List{true,"preview"s,formatted})) throw Error("missing preview state");
    const auto rejected=compare("store",second,"reject");
    if (rejected!=Value(List{false,"Move rejected: test draft rejected"s,formatted}))
        throw Error("invalid draft changed the preview state");
    for (const auto* variant:{"stock","native"})
        if (read_file(root/variant/"ide/layout.lxd")!=bytes)
            throw Error("unexpected or changed draft bytes");
    std::cout << "PASS: native original layout formatter and store preserve indentation, bytes and rejected drafts\n";
} catch (const std::exception& e) {
    std::cerr << e.what() << '\n';
    return 1;
}

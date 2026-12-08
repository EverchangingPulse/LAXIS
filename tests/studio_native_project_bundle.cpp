// ARM64 native Studio regression; link with the LAXIS port-enabled lisp_core.
#include "ide_host.hpp"
#include "port-files.hpp"
#include <filesystem>
#include <fstream>
#include <iostream>

int main(int argc,char** argv) try {
    using namespace lisp;
    using namespace std::string_literals;
    namespace fs=std::filesystem;
    if (argc!=3) throw Error("pass original studio.lxs and a new test workspace");
    std::ifstream input(argv[1]);
    if (!input) throw Error("cannot read original studio.lxs");
    const auto studio=std::string(std::istreambuf_iterator<char>{input},{});
    const auto begin=studio.find("(defn ps-source-bundle ");
    const auto end=studio.find("\n(def",begin+1);
    if (begin==std::string::npos || end==std::string::npos)
        throw Error("missing original Studio source bundle definition");
    auto source=studio.substr(begin,end-begin)+R"LAXIS(
    (defn dispatch (event path edited)
      (let ((paths (if (eq? event "empty") nil
                       (if (eq? event "ordered") (list path "second.lxs" path)
                           (list path "another-missing.lxs")))))
        (if (eq? event "case") unit unit)
        (ps-source-bundle paths)))
    )LAXIS";
    const auto deps=[](const std::string& path)->HostLoadSource {throw Error("unexpected dependency "+path);};
    const auto artifact=laxis::aot::compile_file("<entry>",{source,"ide/studio.lxs"},deps);
    const auto root=fs::path(argv[2]);
    if (fs::exists(root)) throw Error("workspace already exists");
    for (const auto* variant:{"stock","native"}) {
        const auto dir=root/variant;
        fs::create_directories(dir);
        std::ofstream(dir/"first.lxs",std::ios::binary)<<"α\r\n";
        std::ofstream(dir/"second.lxs",std::ios::binary)<<"second";
    }
    IdeHost original(root/"stock",source,{}, {},{});
    IdeHost native(root/"native",source,{}, {},{},artifact);
    for (const auto* event:{"empty","ordered"}) {
        const auto old=original.dispatch(event,"first.lxs","");
        const auto now=native.dispatch(event,"first.lxs","");
        const auto expected=Value(std::string(event)=="empty" ? ""s : "α\r\n\nsecond\nα\r\n\n"s);
        if (old!=now || now!=expected)
            throw Error("source bundle differs: "+repr(old)+" vs "+repr(now));
    }
    const auto rejection=[](IdeHost& ide) -> std::string {
        try { (void)ide.dispatch("missing","first-missing.lxs",""); }
        catch (const Error& e) { return e.what(); }
        throw Error("missing first source was accepted");
    };
    const auto old_error=rejection(original),new_error=rejection(native);
    if (old_error!=new_error || new_error.find("missing or oversized file: first-missing.lxs")==std::string::npos)
        throw Error("native read error/order differs: "+old_error+" vs "+new_error);
    std::cout << "PASS: native original source bundling preserves file bytes, order, repeated paths and first read failure\n";
} catch (const std::exception& e) {
    std::cerr << e.what() << '\n';
    return 1;
}

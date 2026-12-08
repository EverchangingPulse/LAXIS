// ARM64 native Studio regression; link with the LAXIS port-enabled lisp_core.
// Usage: studio-native-compile-buffer STUDIO_SOURCE EMPTY_WORKSPACE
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
    std::ifstream input(argv[1]);
    if (!input) throw Error("cannot read original Studio");
    const auto studio=std::string(std::istreambuf_iterator<char>{input},{});
    auto source=R"LAXIS(
    (def buffer "")
    (def panel "Console")
    (def status "")
    (def problems "")
    (def output "")
    )LAXIS"s;
    for (const auto* name:{"bootstrap-compile","bootstrap-compile-buffer"}) {
        const auto start=studio.find("(defn "+std::string(name)+" ");
        if (start==std::string::npos) throw Error("missing original Studio definition");
        const auto end=studio.find("\n(def",start+1);
        source+=studio.substr(start,end-start)+"\n";
    }
    source+=R"LAXIS(
    (defn dispatch (event argument edited)
      (let ((data edited))
        (set buffer data)
        (set panel "Console")
        (set status "")
        (set problems "")
        (set output "")
        (bootstrap-compile-buffer argument)
        (list panel status problems output)))
    )LAXIS";
    const auto no_deps=[](const std::string&) -> HostLoadSource {throw Error("unexpected dependency");};
    const auto artifact=laxis::aot::compile_file("<entry>",{source,"ide/studio.lxs"},no_deps);
    const auto root=fs::path(argv[2]);
    if (fs::exists(root)) throw Error("workspace already exists");
    IdeHost original(root/"stock",source,{}, {},{});
    IdeHost native(root/"native",source,{}, {},{},artifact);
    const auto compare=[&](const std::string& selection,const std::string& buffer,
                            const std::string& panel,const std::string& expected) {
        const auto old=original.dispatch("compile",selection,buffer);
        const auto now=native.dispatch("compile",selection,buffer);
        const auto fields=list(now);
        if (old!=now || fields.size()!=4 || fields[0]!=Value(panel) ||
            repr(now).find(expected)==std::string::npos)
            throw Error("editor compilation differs: "+repr(old)+" vs "+repr(now)+", expected "+expected);
    };
    compare("","(+ 6 7)","Output","lisp_entry");
    compare("(+ 9 20)","(this is not the selected form)","Output","ARM64 assembly generated");
    compare("","(+ 1 2) (+ 3 4)","Problems","exactly one expression");
    std::cout << "PASS: native compile preview preserves buffer/selection and multiple-form rejection\n";
} catch (const std::exception& e) {
    std::cerr << e.what() << '\n';
    return 1;
}

// ARM64 native Studio regression; link with the LAXIS port-enabled lisp_core.
// Usage: studio-native-console-host EMPTY_WORKSPACE LIB_DIR
#include "ide_host.hpp"
#include "port-files.hpp"
#include <array>
#include <filesystem>
#include <iostream>

int main(int argc,char** argv) try {
    using namespace lisp;
    using namespace std::string_literals;
    if (argc!=3) throw Error("pass a new disposable workspace directory and the LAXIS lib directory");
    const auto source=R"LAXIS(
    (defn dispatch (mode argument source)
      (let ((result (if (eq? mode "mixed")
                       (host-run-mixed source)
                       (host-run source (eq? mode "reset")))))
        (if (car result) true false)
        (list (car result) (at result 1))))
    )LAXIS"s;
    const auto no_deps=[](const std::string&) -> HostLoadSource {throw Error("unexpected dependency");};
    const auto artifact=laxis::aot::compile_file("<entry>",{source,"ide/studio.lxs"},no_deps);
    const auto root=std::filesystem::path(argv[1]);
    if (std::filesystem::exists(root)) throw Error("workspace already exists");
    for (const auto* variant:{"stock","native"}) {
        const auto lib=root/variant/"src/lib";
        std::filesystem::create_directories(lib);
        for (const auto* name:{"sequence.lxs","bytecode.lxs"})
            std::filesystem::copy_file(std::filesystem::path(argv[2])/name,lib/name);
    }
    IdeHost original(root/"stock",source,{}, {},{});
    IdeHost native(root/"native",source,{}, {},{},artifact);
    for (const auto& test:std::array<std::array<std::string,3>,4>{
            {{"reset","(def console-x 40) (+ console-x 2)","42"},
             {"eval","(+ console-x 3)","43"},
             {"mixed","(+ 40 4)","44"},
             {"eval","(error \"expected console failure\")","expected console failure"}}}) {
        const auto old=original.dispatch(test[0],"",test[1]);
        const auto now=native.dispatch(test[0],"",test[1]);
        const auto fields=list(now);
        const bool ok=test[0]!="eval" || test[2]=="43";
        if (now!=old || fields.size()!=2 || truth(fields[0])!=ok ||
            (ok ? fields[1]!=Value(test[2]) : repr(fields[1]).find(test[2])==std::string::npos))
            throw Error("native console result differs: "+repr(old)+" vs "+repr(now));
    }
    std::cout << "PASS: native Studio entry preserves console reset, persistent eval, mixed run and errors\n";
} catch (const std::exception& e) {
    std::cerr << e.what() << '\n';
    return 1;
}

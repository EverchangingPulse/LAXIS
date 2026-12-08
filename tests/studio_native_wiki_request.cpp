// ARM64 native Studio regression; link with the LAXIS port-enabled lisp_core.
// Usage: studio-native-wiki-request EMPTY_WORKSPACE
#include "ide_host.hpp"
#include "port-files.hpp"
#include <filesystem>
#include <iostream>
#include <string_view>

int main(int argc,char** argv) try {
    using namespace lisp;
    using namespace std::string_literals;
    if (argc!=2) throw Error("pass a new disposable workspace directory");
    const auto source=R"LAXIS(
    (defn dispatch (event argument source)
      (let ((answer (host-run source true)))
        (if (car answer) unit unit)
        (let ((first (host-take-wiki-request)) (second (host-take-wiki-request)))
          (list first second))))
    )LAXIS"s;
    const auto no_deps=[](const std::string&) -> HostLoadSource {throw Error("unexpected dependency");};
    const auto artifact=laxis::aot::compile_file("<entry>",{source,"ide/studio.lxs"},no_deps);
    const auto root=std::filesystem::path(argv[1]);
    if (std::filesystem::exists(root)) throw Error("workspace already exists");
    IdeHost original(root/"stock",source,{}, {},{});
    IdeHost native(root/"native",source,{}, {},{},artifact);
    for(const auto& [code,expected]:{
            std::pair{"(+ 1 2)","(() ())"},
            std::pair{"(g-wiki \"cons\")","((\"cons\" false) ())"},
            std::pair{"(g-wiki 'cons)","((cons true) ())"},
            std::pair{"(g-wiki 'cons) (error \"expected console failure\")","(() ())"}}) {
        const auto old=original.dispatch("run","",code);
        const auto now=native.dispatch("run","",code);
        if (now!=old || repr(now)!=expected)
            throw Error("wiki request result differs: "+repr(old)+" vs "+repr(now)+", expected "+expected);
    }
    std::cout << "PASS: native Wiki request preserves text, symbols, empty requests and one-shot consumption\n";
} catch (const std::exception& e) {
    std::cerr << e.what() << '\n';
    return 1;
}

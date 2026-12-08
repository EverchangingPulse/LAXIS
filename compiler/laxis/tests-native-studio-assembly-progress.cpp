#include "ide_host.hpp"
#include "port-files.hpp"
#include <filesystem>
#include <fstream>
#include <iostream>

int main(int argc,char** argv) try {
    using namespace lisp;
    namespace fs=std::filesystem;
    if (argc!=3) throw Error("pass original studio.lxs and disposable workspace path");
    std::ifstream input(argv[1],std::ios::binary);
    if (!input) throw Error("cannot read original Studio source");
    const std::string source(std::istreambuf_iterator<char>{input},{});
    const auto begin=source.find("(defn kit-line ");
    const auto end=source.find("\n(def",begin);
    if (begin==std::string::npos || end==std::string::npos)
        throw Error("missing the original progress line formatter");
    const auto program=source.substr(begin,end-begin)+R"LAXIS(
(defn dispatch (event argument edited)
    unit
    (if (eq? event "invalid") (host-progress 7)
        (host-progress (kit-line "LIVE PHASE" (text+ "ASSEMBLY " argument " form " 7)))))
)LAXIS";
    const auto no_deps=[](const std::string&) -> HostLoadSource {throw Error("unexpected dependency");};
    const auto artifact=laxis::aot::compile_file("<entry>",{program,"ide/studio.lxs"},no_deps);
    const auto root=fs::path(argv[2]);
    if (!fs::create_directory(root)) throw Error("workspace already exists");

    std::vector<std::string> interpreted_lines,native_lines;
    IdeHost original(root/"legacy",program,{},[&](const std::string& text){interpreted_lines.push_back(text);});
    IdeHost native(root/"native",program,{},[&](const std::string& text){native_lines.push_back(text);},{},artifact);
    for (const auto* path:{"src/main.lxs","projects/demo/src/example.lxs"})
        if (original.dispatch("progress",path,"")!=Value(true) ||
            native.dispatch("progress",path,"")!=Value(true))
            throw Error("unexpected progress acknowledgement");
    const std::vector<std::string> expected{
        "LIVE PHASE ASSEMBLY src/main.lxs form 7\n",
        "LIVE PHASE ASSEMBLY projects/demo/src/example.lxs form 7\n"};
    if (native_lines!=interpreted_lines || native_lines!=expected)
        throw Error("emission progress callback differs from the original");

    const auto failure=[](IdeHost& ide) {
        try { (void)ide.dispatch("invalid","",""); }
        catch (const ConditionError& exception) {
            const auto fields=list(exception.condition());
            return List{fields.at(1),fields.at(2),fields.at(3),fields.at(4)};
        }
        throw Error("non-text progress unexpectedly reached a callback");
    };
    if (failure(original)!=failure(native) || native_lines!=expected || interpreted_lines!=expected)
        throw Error("progress input error or callback precedence differs");

    // With no consumer the existing host API ignores the payload after checking arity.
    IdeHost no_consumer(root/"without-consumer",program,{},{},{},artifact);
    if (no_consumer.dispatch("invalid","","")!=Value(true))
        throw Error("missing progress consumer changed the original behavior");
    std::cout << "PASS: native original Studio assembly progress text, callback and error contract\n";
} catch (const std::exception& e) {
    std::cerr << e.what() << '\n';
    return 1;
}

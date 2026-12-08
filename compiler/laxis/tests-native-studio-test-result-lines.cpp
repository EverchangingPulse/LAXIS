#include "ide_host.hpp"
#include "port-files.hpp"
#include <filesystem>
#include <fstream>
#include <iostream>

int main(int argc,char** argv) try {
    using namespace lisp;
    using namespace std::string_literals;
    namespace fs=std::filesystem;
    if (argc!=4) throw Error("pass studio.lxs, standalone project-system.lxs and disposable workspace");
    const auto exact=[](const fs::path& path) {
        std::ifstream input(path);
        if (!input) throw Error("cannot read "+path.string());
        const auto src=std::string(std::istreambuf_iterator<char>{input},{});
        const auto start=src.find("(defn ps-test-result-lines "),end=src.find("\n(def",start);
        if (start==std::string::npos || end==std::string::npos) throw Error("missing original test result renderer");
        return src.substr(start,end-start)+"\n";
    };
    const auto source=exact(argv[1]);
    if (source!=exact(argv[2])) throw Error("bundled and standalone test result renderer differ");
    const auto program=source+R"LAXIS(
(defn dispatch (event argument edited) unit
    (ps-test-result-lines (read argument) (read edited)))
)LAXIS";
    const auto no_deps=[](const std::string&) -> HostLoadSource {throw Error("unexpected dependency");};
    const auto artifact=laxis::aot::compile_file("<entry>",{program,"ide/studio.lxs"},no_deps);
    const auto root=fs::path(argv[3]);
    if (!fs::create_directory(root)) throw Error("workspace already exists");
    IdeHost original(root/"stock",program), native(root/"native",program,{},{},{},artifact);
    const auto verify=[&](const std::string& paths,const std::string& outcomes,const std::string& expected) {
        const auto old=original.dispatch("render",paths,outcomes),now=native.dispatch("render",paths,outcomes);
        if (old!=now || now!=Value(expected))
            throw Error("test result differs: "+repr(old)+" vs "+repr(now)+" expected "+repr(Value(expected)));
    };
    verify(R"LAXIS(("a.lxs" "b.lxs"))LAXIS",R"LAXIS(((true "π: 42" 4) (false "Expected 5" 5)))LAXIS",
           "PASS a.lxs\nπ: 42\nFAIL b.lxs\nExpected 5\n");
    verify("()","()","");
    verify(R"LAXIS(("a.lxs" "ignored.lxs"))LAXIS",R"LAXIS(((false "oops" 9)))LAXIS","FAIL a.lxs\noops\n");
    const auto failure=[](IdeHost& ide) -> List {
        try {(void)ide.dispatch("render",R"LAXIS(("a.lxs"))LAXIS","((true))");}
        catch (const ConditionError& exception) {
            const auto fields=list(exception.condition());
            return {fields.at(1),fields.at(2),fields.at(3),fields.at(4)};
        }
        throw Error("short result was accepted");
    };
    const auto old=failure(original),now=failure(native);
    if (old!=now) throw Error("test report condition differs: "+repr(old)+" vs "+repr(now));
    std::cout << "PASS: exact Studio test result lines preserve ordered pairing, UTF-8, and diagnostics\n";
} catch (const std::exception& e) {
    std::cerr << e.what() << '\n';
    return 1;
}

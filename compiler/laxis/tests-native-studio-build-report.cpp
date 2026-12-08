#include "ide_host.hpp"
#include "port-files.hpp"
#include <filesystem>
#include <fstream>
#include <iostream>

int main(int argc,char** argv) try {
    using namespace lisp;
    using namespace std::string_literals;
    namespace fs=std::filesystem;
    if (argc!=4) throw Error("pass original sequence.lxs, studio.lxs and disposable workspace");
    const auto exact=[](const char* path,const std::string& name) {
        std::ifstream input(path,std::ios::binary);
        if (!input) throw Error("cannot read original source");
        const std::string source(std::istreambuf_iterator<char>{input},{});
        const auto begin=source.find("(defn "+name+" "),end=source.find("\n(def",begin);
        if (begin==std::string::npos || end==std::string::npos) throw Error("missing "+name);
        return source.substr(begin,end-begin)+"\n";
    };
    const auto program=exact(argv[1],"sequence-all?")+exact(argv[2],"build-report-file")+R"LAXIS(
(defn dispatch (event argument edited)
    unit
    (build-report-file (read edited)))
)LAXIS";
    const auto no_deps=[](const std::string&) -> HostLoadSource {throw Error("unexpected dependency");};
    const auto image=laxis::aot::compile_file("<entry>",{program,"ide/studio.lxs"},no_deps);
    const auto root=fs::path(argv[3]);
    if (!fs::create_directory(root)) throw Error("workspace already exists");
    IdeHost original(root/"legacy",program);
    IdeHost native(root/"native",program,{},{},{},image);
    const auto compare=[&](const std::string& source,const std::string& output) {
        const auto old=original.dispatch("report","",source),now=native.dispatch("report","",source);
        if (now!=old || now!=Value(output))
            throw Error("report differs: "+repr(old)+" vs "+repr(now)+" expected "+repr(Value(output)));
    };
    compare(R"(("src/main.lxs" false "missing paren"))",
            "  FAIL src/main.lxs — source processing: missing paren\n");
    compare(R"(("src/main.lxs" true ()))",
            "  FAIL src/main.lxs\n    No native output or compile-time declarations\n");
    compare(R"(("src/main.lxs" true () 2))",
            "  PASS src/main.lxs\n    Compile-time declarations processed: 2\n");
    compare(R"(("src/main.lxs" true ((true "build-asm/form-1.lxc") (true "build-asm/form-2.lxc")) 1))",
            "  PASS src/main.lxs\n    Compile-time declarations processed: 1\n"
            "    Native assembly: build-asm/form-1.lxc\n    Native assembly: build-asm/form-2.lxc\n");
    compare(R"(("src/main.lxs" true ((false "unsupported") (true "build-asm/form-2.lxc")) 0))",
            "  FAIL src/main.lxs\n    FAIL unsupported\n    Native assembly: build-asm/form-2.lxc\n");
    const auto failure=[](IdeHost& ide,const std::string& s) -> Value {
        try { (void)ide.dispatch("report","",s); }
        catch (const ConditionError& exception) {
            const auto fields=list(exception.condition());
            return List{fields.at(1),fields.at(2),fields.at(3),fields.at(4)};
        }
        throw Error("malformed report did not signal");
    };
    for (const auto& source:{R"(("src/main.lxs"))",R"(("src/main.lxs" true ((true))))",
                             R"(("src/main.lxs" true () "bad-count"))"}) {
        const auto old=failure(original,source),now=failure(native,source);
        if (old!=now) throw Error("malformed report condition differs: "+repr(old)+" vs "+repr(now));
    }
    if (!fs::is_empty(root/"legacy") || !fs::is_empty(root/"native"))
        throw Error("report unexpectedly wrote to the workspace");
    std::cout << "PASS: original build-report-file results, order and malformed data conditions\n";
} catch (const std::exception& error) {
    std::cerr << error.what() << '\n';
    return 1;
}

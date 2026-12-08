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
    const auto begin=source.find("(defn bootstrap-compile ");
    const auto end=source.find("\n(def",begin);
    if (begin==std::string::npos || end==std::string::npos)
        throw Error("missing the original native compiler frontend");
    const auto program=source.substr(begin,end-begin)+R"LAXIS(
(defn dispatch (event argument edited)
    unit
    (bootstrap-compile (read edited)))
)LAXIS";
    const auto no_deps=[](const std::string&) -> HostLoadSource {throw Error("unexpected dependency");};
    const auto artifact=laxis::aot::compile_file("<entry>",{program,"ide/studio.lxs"},no_deps);
    if (artifact.find("!laxis-prepared-ir!")!=std::string::npos)
        throw Error("dynamic compiler fixture unexpectedly has a prepared literal table");
    const auto root=fs::path(argv[2]);
    if (!fs::create_directory(root)) throw Error("workspace already exists");
    IdeHost original(root/"legacy",program);
    IdeHost native(root/"native",program,{},{},{},artifact);

    for (const auto* form:{"(+ 6 7)","(+ 9 20)","11","(defn increment ((x :i64)) :i64 (+ x 1))"}) {
        const auto old=original.dispatch("compile","",form),now=native.dispatch("compile","",form);
        const auto fields=list(now);
        if (old!=now || fields.size()!=3 || fields[0]!=Value(true) || symbol(fields[1])!=":i64" ||
            !std::holds_alternative<Text>(fields[2].data))
            throw Error("live native compiler result differs for "+std::string(form)+": "+repr(now)+" vs "+repr(old));
    }
    const auto bad="(+ true 7)";
    const auto old_error=original.dispatch("compile","",bad),new_error=native.dispatch("compile","",bad);
    if (old_error!=new_error || new_error!=read_one("(false \"native operand type mismatch\" \"\")"))
        throw Error("live native compiler type diagnostic differs: "+repr(new_error));

    // The independent candidate does not yet support subtraction. A successful
    // stock backend result is deliberately not available as a fallback.
    const auto unsupported="(- 9 2)";
    if (!truth(car(original.dispatch("compile","",unsupported))) ||
        native.dispatch("compile","",unsupported)!=
            read_one("(false \"Unsupported independent native IR source\" \"\")"))
        throw Error("unsupported candidate input was not rejected without a fallback");
    for (const auto& branch:{root/"legacy",root/"native"})
        if (!fs::is_empty(branch)) throw Error("an in-memory compiler call wrote to the workspace");
    std::cout << "PASS: original bootstrap-compile emits verified live native IR and assembly without file writes or fallback\n";
} catch (const std::exception& e) {
    std::cerr << e.what() << '\n';
    return 1;
}

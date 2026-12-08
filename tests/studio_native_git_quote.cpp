// Compare the original renderer's argument quoting as inert text only.
#include "ide_host.hpp"
#include "port-files.hpp"
#include <filesystem>
#include <fstream>
#include <iostream>

int main(int argc,char** argv) try {
    using namespace lisp;
    using namespace std::string_literals;
    namespace fs=std::filesystem;
    if (argc!=3) throw Error("pass original Git quoting definition and a new test workspace");
    std::ifstream input(argv[1]);
    if (!input) throw Error("cannot read original Git quoting definition");
    auto source=std::string(std::istreambuf_iterator<char>{input},{});
    source+="\n(def quote-fixture-value \"\")\n(defn dispatch (event argument edited) (set quote-fixture-value (git-shell-quote argument)) (list quote-fixture-value))\n";
    const auto deps=[](const std::string& path)->HostLoadSource {throw Error("unexpected dependency "+path);};
    const auto artifact=laxis::aot::compile_file("<entry>",{source,"ide/studio.lxs"},deps);
    const auto root=fs::path(argv[2]);
    if (fs::exists(root)) throw Error("workspace already exists");
    IdeHost original(root/"stock",source,{}, {},{});
    IdeHost native(root/"native",source,{}, {},{},artifact);
    for (const auto& [arg,expected]:{
        std::pair{""s,"''"s}, std::pair{"space here"s,"'space here'"s},
        std::pair{"O'Neil"s,"'O'\\''Neil'"s}, std::pair{"a''b"s,"'a'\\'''\\''b'"s},
        std::pair{"α😀\nβ"s,"'α😀\nβ'"s}, std::pair{R"(brackets $ {} ; & | \)"s,R"('brackets $ {} ; & | \')"s}}) {
        const auto old=original.dispatch("quote",arg,""), now=native.dispatch("quote",arg,"");
        if (old!=now || now!=Value(List{expected})) throw Error("Git argument text differs: "+repr(old)+" vs "+repr(now));
    }
    std::cout << "PASS: original Git quote native output preserves quotes, UTF-8 and inert metacharacters\n";
} catch (const std::exception& e) {
    std::cerr << e.what() << '\n';
    return 1;
}

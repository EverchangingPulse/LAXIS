// Matched Git output using local data, without executing any Git command.
#include "ide_host.hpp"
#include "port-files.hpp"
#include <filesystem>
#include <fstream>
#include <iostream>

int main(int argc,char** argv) try {
    using namespace lisp;
    using namespace std::string_literals;
    namespace fs=std::filesystem;
    if (argc!=6) throw Error("pass four original output definitions and a new test workspace");
    std::string source;
    for (int i=1;i<argc-1;++i) {
        std::ifstream input(argv[i]);
        if (!input) throw Error("cannot read original Git output definition");
        source.append(std::istreambuf_iterator<char>{input},{});
        source+='\n';
    }
    source+=R"LAXIS(
    (def parsed nil)
    (defn dispatch (event argument edited)
      (set parsed (git-result-lines argument))
      (list (git-lines argument) parsed (git-capped? argument) (git-shell-ok? argument)))
    )LAXIS";
    const auto deps=[](const std::string& path)->HostLoadSource {throw Error("unexpected dependency "+path);};
    const auto artifact=laxis::aot::compile_file("<entry>",{source,"ide/studio.lxs"},deps);
    const auto root=fs::path(argv[argc-1]);
    if (fs::exists(root)) throw Error("workspace already exists");
    IdeHost original(root/"stock",source,{}, {},{});
    IdeHost native(root/"native",source,{}, {},{},artifact);
    const auto run=[&](const std::string& data) {
        const auto old=original.dispatch("parse",data,""), now=native.dispatch("parse",data,"");
        if (old!=now) throw Error("native Git output differs: "+repr(old)+" vs "+repr(now));
        return list(now);
    };
    (void)run("");
    (void)run("header\r\nα😀\r\n\r\n[exit 0]\r\n");
    const auto success=run("header\nα😀\n\nnormal\n[exit 0]");
    if (success.at(1)!=Value(List{"α😀"s,"normal"s}) || success.at(2)!=Value(false) || success.at(3)!=Value(true))
        throw Error("valid Git output lost rows or success status");
    const auto capped=run("header\n[output capped]\n[exit 0]");
    if (capped.at(2)!=Value(true) || capped.at(3)!=Value(false))
        throw Error("truncated output was marked successful");
    if (run("header\n[exit 2]").at(3)!=Value(false) ||
        run("header\n[exit 0]\nnot the status").at(3)!=Value(false))
        throw Error("unsuccessful output was marked successful");
    std::cout << "PASS: original Git output parsing matches blank lines, Unicode, CRLF and incomplete status\n";
} catch (const std::exception& e) {
    std::cerr << e.what() << '\n';
    return 1;
}

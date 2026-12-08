// Compares UI state and inert action records. Does not launch a terminal.
#include "ide_host.hpp"
#include "port-files.hpp"
#include <filesystem>
#include <fstream>
#include <iostream>

int main(int argc,char** argv) try {
    using namespace lisp;
    using namespace std::string_literals;
    namespace fs=std::filesystem;
    if (argc!=3) throw Error("pass original terminal definition and a new test workspace");
    std::ifstream input(argv[1]);
    if (!input) throw Error("cannot read original terminal definition");
    const std::string definition(std::istreambuf_iterator<char>{input},{});
    const auto source=R"LAXIS(
    (def project "demo")
    (def panel "Console")
    (def bottom-visible false)
    (def build-action nil)
    (def terminal-output "")
    (defn member? (x xs) (if (null? xs) false (if (eq? x (car xs)) true (member? x (cdr xs)))))
    (defn choose-action (title event choices) (set build-action (list title event choices)))
    )LAXIS"s+definition+R"LAXIS(
    (defn dispatch (event argument edited)
      (set build-action nil)
      (terminal-command event argument)
      (list build-action panel bottom-visible terminal-output))
    )LAXIS";
    const auto deps=[](const std::string& path)->HostLoadSource {throw Error("unexpected dependency "+path);};
    const auto artifact=laxis::aot::compile_file("<entry>",{source,"ide/studio.lxs"},deps);
    const auto root=fs::path(argv[2]);
    if (fs::exists(root)) throw Error("workspace already exists");
    IdeHost original(root/"stock",source,{}, {},{});
    IdeHost native(root/"native",source,{}, {},{},artifact);
    const auto run=[&](const char* event,const char* arg="") {
        const auto old=original.dispatch(event,arg,""),now=native.dispatch(event,arg,"");
        if (old!=now) throw Error(std::string(event)+" native terminal UI differs: "+repr(old)+" vs "+repr(now));
        return list(now);
    };
    const auto show=run("show-terminal");
    if (show.at(0)!=read_one(R"(("terminal-manage" "demo" "display"))") ||
        show.at(1)!=Value("Terminal"s) || show.at(2)!=Value(true))
        throw Error("show terminal did not expose the original display state");
    if (run("terminal-next").at(0)!=read_one(R"(("terminal-manage" "demo" "next"))") ||
        run("terminal-action","unsupported").at(0)!=Value(Nil{}) ||
        run("terminal-run").at(0)!=Value(Nil{}))
        throw Error("terminal command gating failed");
    if (run("terminal-menu").at(0)!=read_one(R"(("Terminal session" "terminal-action" (("Refresh" "display") ("Reset shell" "reset") ("Close session" "close") ("Clear output" "clear"))))"))
        throw Error("terminal menu action differs");
    if (run("terminal-replace","other\nwrong").at(3)!=Value(""s) ||
        run("terminal-replace","demo\nα").at(3)!=Value("α"s) ||
        run("terminal-result","β").at(3)!=Value("α\nβ"s))
        throw Error("terminal output replacement or project scope differs");
    std::cout << "PASS: original native terminal UI displays, gates invalid actions, and isolates project output\n";
} catch (const std::exception& e) {
    std::cerr << e.what() << '\n';
    return 1;
}

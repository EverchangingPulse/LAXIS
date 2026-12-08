// Verify top-level UI command routing with inert fixture endpoints.
#include "ide_host.hpp"
#include "port-files.hpp"
#include <filesystem>
#include <fstream>
#include <iostream>

int main(int argc,char** argv) try {
    using namespace lisp;
    using namespace std::string_literals;
    namespace fs=std::filesystem;
    if (argc!=3) throw Error("pass original definition directory and a new test workspace");
    auto source=R"LAXIS(
    (def fixture-count 0) (def build-action nil)
    (def project "example") (def studio-entry "ide/studio.lxs") (def profile "Debug")
    (def panel "") (def sidebar "Hidden") (def bottom-visible false)
    (def package-suffix "abcdef") (def active "src/core.lxs") (def buffer "hello")
    (def status "") (def build-entry "") (def layout-accessory-enabled false)
    (def adaptive-destination "Editor") (def adaptive-chat-pinned false)
    (def chat-opened false) (def chat-shell false) (def execution-mode "Mixed")
    (def compile-selection "")
    (defn editor-commands (event arg) (set fixture-count (+ fixture-count 1)) unit)
    (defn ide-memory-report () (set fixture-count (+ fixture-count 1)) "memory fixture")
    (defn file-menu () (set fixture-count (+ fixture-count 1)) (set build-action (list "file-menu")))
    (defn prompt-action (title hint event initial) (set fixture-count (+ fixture-count 1)) (set build-action (list "prompt-action" title hint event initial)))
    (defn choose-project () (set fixture-count (+ fixture-count 1)) (set build-action (list "choose-project")))
    (defn choose-file () (set fixture-count (+ fixture-count 1)) (set build-action (list "choose-file")))
    (defn choose-entry () (set fixture-count (+ fixture-count 1)) (set build-action (list "choose-entry")))
    (defn choose-library () (set fixture-count (+ fixture-count 1)) (set build-action (list "choose-library")))
    (defn choose-test () (set fixture-count (+ fixture-count 1)) (set build-action (list "choose-test")))
    (defn import-source (payload) (set fixture-count (+ fixture-count 1)) (set build-action (list "import-source" payload)))
    (defn project-files () (set fixture-count (+ fixture-count 1)) (list "src/core.lxs"))
    (defn run-one-test (path) (set fixture-count (+ fixture-count 1)) (set build-action (list "run-one-test" path)))
    (defn build-files (paths) (set fixture-count (+ fixture-count 1)) (set build-action (list "build-files" paths)))
    (defn layout-save-preferences () (set fixture-count (+ fixture-count 1)) unit)
    (defn adaptive-compact? () (set fixture-count (+ fixture-count 1)) false)
    (defn choose-action (title event choices) (set fixture-count (+ fixture-count 1)) (set build-action (list "choose-action" title event choices)))
    (defn run-selected-mode () (set fixture-count (+ fixture-count 1)) (set build-action (list "run-selected-mode")))
    (defn compile-menu () (set fixture-count (+ fixture-count 1)) (set build-action (list "compile-menu")))
    )LAXIS"s;
    for (const auto* name:{"member?","ui-command"}) {
        std::ifstream input(fs::path(argv[1])/(std::string(name)+".lxs"));
        if (!input) throw Error(std::string("cannot read original definition ")+name);
        source.append(std::istreambuf_iterator<char>{input},{});
        source+='\n';
    }
    source+=R"LAXIS(
    (defn dispatch (event argument edited)
      (set build-action nil)
      (ui-command event argument)
      (list build-action panel build-entry execution-mode))
    )LAXIS";
    const auto artifact=laxis::aot::compile_file("<entry>",{source,"ide/studio.lxs"},{});
    std::ifstream event_input(fs::path(argv[1])/"ui-command.lxs");
    std::string changed(std::istreambuf_iterator<char>{event_input},{});
    const auto close=changed.find("show-tests");
    if (close==std::string::npos) throw Error("missing original event definition");
    changed.replace(close,std::string("show-tests").size(),"show-tests-changed");
    bool refused=false;
    try { (void)laxis::aot::compile_file("<entry>",{changed,"ide/studio.lxs"},{}); }
    catch (const Error& e) { refused=std::string(e.what()).find("requires a named definition")!=std::string::npos; }
    if (!refused) throw Error("altered oversized event definition was not refused");

    const auto root=fs::path(argv[2]);
    if (fs::exists(root)) throw Error("workspace already exists");
    fs::create_directories(root/"stock");
    fs::create_directories(root/"native");
    IdeHost original(root/"stock",source,{}, {},{});
    IdeHost native(root/"native",source,{}, {},{},artifact);
    const auto run=[&](const std::string& event,const std::string& data="") {
        const auto old=original.dispatch(event,data,""), now=native.dispatch(event,data,"");
        if (old!=now) throw Error("native admin UI differs: "+repr(old)+" vs "+repr(now));
        return list(now);
    };
    const auto target=[&](const std::string& event,const std::string& argument,const std::string& expected) {
        const auto result=run(event,argument);
        if (list(result.at(0)).at(0)!=Value(expected)) throw Error("wrong route for "+event);
        return result;
    };
    const auto terminal=target("kit-terminal-check","","terminal-run");
    if (terminal.at(1)!=Value("Terminal"s) ||
        repr(terminal.at(0)).find("lbuild check-ide")==std::string::npos)
        throw Error("terminal request lost panel or command data");
    (void)target("file-menu","","file-menu");
    (void)target("memory-status","","memory-status");
    (void)target("new-project-dialog","","prompt-action");
    if (run("select-entry","missing.lxs").at(2)!=Value(""s))
        throw Error("unknown build entry was accepted");
    if (run("select-entry","src/core.lxs").at(2)!=Value("src/core.lxs"s))
        throw Error("valid build entry was not selected");
    if (run("set-mode","invalid").at(3)!=Value("Mixed"s) ||
        run("set-mode","Interpreted").at(3)!=Value("Interpreted"s))
        throw Error("execution mode validation differed");
    (void)target("test-selected","src/core.lxs","run-one-test");
    (void)target("build-selected","src/core.lxs","build-files");
    if (run("event-not-registered","").at(0)!=Value(Nil{}))
        throw Error("unregistered event produced an action");
    std::cout << "PASS: original Studio UI commands preserve request models and validation\n";
} catch (const std::exception& e) {
    std::cerr << e.what() << '\n';
    return 1;
}

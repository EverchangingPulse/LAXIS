// Verify central UI event routing with disposable files and inert endpoints.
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
    (load "src/lib/sequence.lxs")
    (def fixture-count 0) (def fixture-switches 0) (def fixture-event "") (def fixture-argument "") (def fixture-note "")
    (def build-action nil) (def chat-working false) (def compile-selection "src/fixture.lxs")
    (def ide-initialized false) (def layout-mode-override nil) (def sidebar "Hidden")
    (def bottom-visible false) (def runtime-identity "") (def adaptive-destination "Editor")
    (def active "src/fixture.lxs") (def buffer "initial") (def observer-dirty false)
    (def panel "") (def build-entry "") (def studio-entry "ide/studio.lxs") (def package-suffix "")
    (def build-report "") (def output "") (def status "") (def query "") (def dark false)
    (def problems "") (def test-output "") (def debug-active false) (def debug-forms nil)
    (def debug-index 0) (def debug-log "") (def debug-paused false)
    (defn %adaptive-set-dimensions (dimensions) (set fixture-count (+ fixture-count 1)) unit)
    (defn adaptive-enabled? () (set fixture-count (+ fixture-count 1)) false)
    (defn adaptive-track (event argument) (set fixture-count (+ fixture-count 1)) (set fixture-event event) (set fixture-argument argument))
    (defn ask-chatgpt () (set fixture-count (+ fixture-count 1)) unit)
    (defn bootstrap-compile-buffer (selection) (set fixture-count (+ fixture-count 1)) unit)
    (defn build-files (paths) (set fixture-count (+ fixture-count 1)) unit)
    (defn build-module (name) (set fixture-count (+ fixture-count 1)) unit)
    (defn build-project () (set fixture-count (+ fixture-count 1)) (set build-action "build-project"))
    (defn chat-command (event arg) (set fixture-count (+ fixture-count 1)) unit)
    (defn chat-load-access () (set fixture-count (+ fixture-count 1)) unit)
    (defn choose-action (title event choices) (set fixture-count (+ fixture-count 1)) unit)
    (defn close-tab () (set fixture-count (+ fixture-count 1)) unit)
    (defn debug-break (argument) (set fixture-count (+ fixture-count 1)) unit)
    (defn debug-continue (skip-current-break) (set fixture-count (+ fixture-count 1)) unit)
    (defn debug-start () (set fixture-count (+ fixture-count 1)) unit)
    (defn debug-step () (set fixture-count (+ fixture-count 1)) unit)
    (defn debug-watch (argument) (set fixture-count (+ fixture-count 1)) unit)
    (defn editor-record (path before after) (set fixture-count (+ fixture-count 1)) unit)
    (defn g-wiki (query) (set fixture-count (+ fixture-count 1)) unit)
    (defn git-command (event arg) (set fixture-count (+ fixture-count 1)) unit)
    (defn layout-command (event) (set fixture-count (+ fixture-count 1)) unit)
    (defn layout-load-preferences () (set fixture-count (+ fixture-count 1)) unit)
    (defn layout-mode-choice (argument) (set fixture-count (+ fixture-count 1)) unit)
    (defn layout-style-change (argument) (set fixture-count (+ fixture-count 1)) unit)
    (defn layout-style-choice (argument) (set fixture-count (+ fixture-count 1)) unit)
    (defn layout-upgrade-adaptive () (set fixture-count (+ fixture-count 1)) unit)
    (defn ld-designer () (set fixture-count (+ fixture-count 1)) unit)
    (defn ld-edit (event argument) (set fixture-count (+ fixture-count 1)) unit)
    (defn new-module (name) (set fixture-count (+ fixture-count 1)) unit)
    (defn new-project (name) (set fixture-count (+ fixture-count 1)) unit)
    (defn open-file (name) (set fixture-count (+ fixture-count 1)) unit)
    (defn project-create-file (name) (set fixture-count (+ fixture-count 1)) unit)
    (defn ps-command (event arg) (set fixture-count (+ fixture-count 1)) unit)
    (defn ps-properties-command (event arg) (set fixture-count (+ fixture-count 1)) unit)
    (defn record-run (source reset) (set fixture-count (+ fixture-count 1)) unit)
    (defn request-build () (set fixture-count (+ fixture-count 1)) unit)
    (defn run-mixed () (set fixture-count (+ fixture-count 1)) unit)
    (defn run-one-test (path) (set fixture-count (+ fixture-count 1)) unit)
    (defn run-tests () (set fixture-count (+ fixture-count 1)) unit)
    (defn run-tests-mode (mixed) (set fixture-count (+ fixture-count 1)) unit)
    (defn save-all () (set fixture-count (+ fixture-count 1)) unit)
    (defn save-buffer () (set fixture-count (+ fixture-count 1)) unit)
    (defn switch-project (name) (set fixture-count (+ fixture-count 1)) (set fixture-switches (+ fixture-switches 1)))
    (defn terminal-command (event arg) (set fixture-count (+ fixture-count 1)) unit)
    (defn ui-command (event argument) (set fixture-count (+ fixture-count 1)) (if (eq? event "ui-note") (set fixture-note argument) unit))
    (defn view () (set fixture-count (+ fixture-count 1)) (list fixture-event fixture-argument buffer fixture-note (list fixture-switches build-action ide-initialized) output))
    )LAXIS"s;
    const auto read=[](const fs::path& path) {
        std::ifstream input(path);
        if (!input) throw Error("cannot read original source "+path.string());
        return std::string(std::istreambuf_iterator<char>{input},{});
    };
    for (const auto* name:{"member?","dispatch-ui"}) {
        source+=read(fs::path(argv[1])/(std::string(name)+".lxs"));
        source+='\n';
    }
    source+=R"LAXIS(
    (defn dispatch (event argument edited)
      (set build-action nil)
      (if (eq? event "fixture-busy")
        (do (set chat-working true) (dispatch-ui "switch-project" argument edited))
        (dispatch-ui event argument edited)))
    )LAXIS";
    const auto lib=fs::path(argv[1])/"sequence.lxs";
    const auto alien=read(lib);
    const auto deps=[&](const std::string& path)->HostLoadSource {
        if (path!="src/lib/sequence.lxs") throw Error("unexpected dependency "+path);
        return {alien,path};
    };
    const auto artifact=laxis::aot::compile_file("<entry>",{source,"ide/studio.lxs"},deps);
    const auto root=fs::path(argv[2]);
    if (fs::exists(root)) throw Error("workspace already exists");
    for (const auto* side:{"stock","native"}) {
        const auto dest=root/side/"src/lib";
        fs::create_directories(dest);
        fs::copy_file(lib,dest/"sequence.lxs");
        std::ofstream(dest.parent_path()/"fixture.lxs") << "initial";
    }
    IdeHost original(root/"stock",source,{}, {},{});
    IdeHost native(root/"native",source,{}, {},{},artifact);
    const auto run=[&](const std::string& event,const std::string& data="",const std::string& edited="initial") {
        const auto old=original.dispatch(event,data,edited), now=native.dispatch(event,data,edited);
        if (old!=now) throw Error("native UI dispatch differs: "+repr(old)+" vs "+repr(now));
        return list(now);
    };
    const auto init=run("init","legacy","keep away");
    if (list(init.at(4)).at(2)!=Value(true) || init.at(2)!=Value("initial"s))
        throw Error("initialization did not preserve the editor buffer");
    const auto command=run("file-command","compile","changed text");
    if (command.at(0)!=Value("compile"s) || command.at(1)!=Value("src/fixture.lxs"s) ||
        command.at(2)!=Value("changed text"s))
        throw Error("event and argument normalization changed editor input");
    const auto build=run("build-project","","changed text");
    if (list(build.at(4)).at(1)!=Value("build-project"s))
        throw Error("Build Project event lost its route");
    const auto inspection=run("macro-inspect","", "(+ 1 2)");
    if (repr(inspection.at(5)).find("(+ 1 2)")==std::string::npos)
        throw Error("macro inspection did not use the dispatcher host bridge");
    const auto origins=run("macro-origin-inspect","","(+ 1 2)");
    if (repr(origins.at(5)).find("Inspection complete")==std::string::npos)
        throw Error("macro origin inspection did not complete");
    const auto busy=run("fixture-busy","other","changed text");
    if (busy.at(0)!=Value("ui-note"s) || list(busy.at(4)).at(0)!=Value(std::int64_t{0}) ||
        repr(busy.at(3)).find("Wait for the current assistant response")==std::string::npos)
        throw Error("busy assistant did not block project switching");
    std::cout << "PASS: original central UI dispatcher preserves initialization, event normalization, buffer and build routing\n";
} catch (const std::exception& e) {
    std::cerr << e.what() << '\n';
    return 1;
}

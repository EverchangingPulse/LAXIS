// ARM64 parity for the original final dispatcher with inert UI endpoints.
#include "ide_host.hpp"
#include "port-files.hpp"
#include <filesystem>
#include <fstream>
#include <iostream>

int main(int argc,char** argv) try {
    using namespace lisp;
    using namespace std::string_literals;
    namespace fs=std::filesystem;
    if (argc!=3) throw Error("pass original definitions and a new workspace");
    const auto read=[](const fs::path& path) {
        std::ifstream input(path);
        if (!input) throw Error("cannot read "+path.string());
        return std::string(std::istreambuf_iterator<char>{input},{});
    };
    auto source=R"LAXIS(
    (def active "ide/fixture.lxs") (def buffer "") (def observer-dirty false)
    (def build-action nil) (def fixture-route "") (def fixture-argument "")
    (def ide-live-entry "ide/live.lxs") (def ide-live-previous "ide/previous.lxs")
    (defn view ()
      (if (null? build-action) unit unit)
      (list fixture-route fixture-argument buffer))
    (defn %g-wiki-dispatch (event argument)
      (set fixture-route event) (set fixture-argument argument) unit)
    (defn editor-record (path before after)
      (set fixture-argument after) unit)
    (defn ide-live-failure (message)
      (set fixture-route "failure") (set fixture-argument message) (view))
    (defn ide-live-activate (source persist)
      (set fixture-route "staged") (set fixture-argument source) (view))
    (defn ide-live-start (model)
      (set fixture-route "initialized") (list fixture-route model))
    (defn ide-live-candidate ()
      (set fixture-route "candidate") "synthetic fixture")
    (defn agent-export-plan (a b c d)
      (set fixture-route "fixture-export") (list a b c d))
    (defn agent-task (a b c d)
      (set fixture-route "fixture-task") (list a b c d))
    (defn adaptive-window (argument edited)
      (set fixture-route "window") (list argument edited))
    (defn layout-panel-resize (argument edited)
      (set fixture-route "panel") (list argument edited))
    (defn dispatch-ui (event argument edited)
      (set fixture-route event) (list event argument edited))
    )LAXIS"s;
    for (const auto* name:{"member?","ide-live-sync-editor","ide-live-command","dispatch-base","dispatch-unsafe"})
        source+=read(fs::path(argv[1])/(std::string(name)+".lxs"))+"\n";
    source+=R"LAXIS(
    (defn dispatch (event argument edited)
      (if (eq? event "") unit unit)
      (dispatch-unsafe event argument edited))
    )LAXIS";
    const auto no_deps=[](const std::string& path)->HostLoadSource {throw Error("unexpected dependency "+path);};
    const auto image=laxis::aot::compile_file("<entry>",{source,"ide/studio.lxs"},no_deps);
    const auto root=fs::path(argv[2]);
    if (fs::exists(root)) throw Error("workspace already exists");
    IdeHost original(root/"stock",source,{}, {},{});
    IdeHost native(root/"native",source,{}, {},{},image);
    const auto run=[&](const std::string& event,const std::string& arg,const std::string& edited) {
        const auto old=original.dispatch(event,arg,edited), now=native.dispatch(event,arg,edited);
        if (old!=now) throw Error(event+" routed differently: "+repr(old)+" vs "+repr(now));
        return now;
    };
    if (run("init","","typed")!=Value(List{"initialized"s,List{"init"s,""s,"typed"s}}) ||
        run("wiki-search","cons","")!=Value(List{"wiki-search"s,"cons"s,""s}) ||
        run("window-layout","wide","draft")!=Value(List{"wide"s,"draft"s}) ||
        run("file-command","ide-live-open","dirty")!=Value(List{"open"s,"ide/live.lxs"s,"dirty"s}))
        throw Error("unexpected result for active UI routes");
    const auto rejected=run("chat-ide-agent-reload","rollback","edit");
    if (list(rejected).at(0)!=Value("failure"s) ||
        repr(rejected).find("FAIL No saved IDE source")==std::string::npos)
        throw Error("missing rollback source was not rejected");
    std::cout << "PASS: original final native routing matches init, Wiki, window, and inert reload routes\n";
} catch (const std::exception& e) {
    std::cerr << e.what() << '\n';
    return 1;
}

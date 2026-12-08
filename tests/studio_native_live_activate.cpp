// Verify the original reload call fails before legacy staging in native preview.
#include "ide_host.hpp"
#include "port-files.hpp"
#include <filesystem>
#include <fstream>
#include <iostream>

int main(int argc,char** argv) try {
    using namespace lisp;
    using namespace std::string_literals;
    namespace fs=std::filesystem;
    if (argc!=3) throw Error("pass original activation definitions and a new workspace");
    const auto read=[](const fs::path& path) {
        std::ifstream input(path);
        if (!input) throw Error("cannot read "+path.string());
        return std::string(std::istreambuf_iterator<char>{input},{});
    };
    auto source=R"LAXIS(
    (def status "")
    (def build-action nil)
    (def ide-live-active "ide/studio-active.lxs")
    (def ide-live-previous "ide/studio-previous.lxs")
    (defn view ()
      (if (null? build-action) unit unit)
      (list status build-action))
    (defn ide-live-snapshot () (if (null? build-action) unit unit) (list 1 nil nil))
    )LAXIS"s;
    for (const auto* name:{"ide-live-result","ide-live-failure","ide-live-chat-current?","ide-live-activate"})
        source+=read(fs::path(argv[1])/(std::string(name)+".lxs"))+"\n";
    source+=R"LAXIS(
    (defn dispatch (event argument edited)
      (if (eq? event "fixture") unit unit)
      (ide-live-activate argument true))
    )LAXIS";
    const auto no_deps=[](const std::string& path)->HostLoadSource {throw Error("unexpected dependency "+path);};
    const auto image=laxis::aot::compile_file("<entry>",{source,"ide/studio.lxs"},no_deps);
    const auto root=fs::path(argv[2]);
    if (fs::exists(root)) throw Error("workspace already exists");
    for (const auto* branch:{"stock","native"}) {
        const auto dir=root/branch/"ide";
        fs::create_directories(dir);
        std::ofstream(dir/"studio-active.lxs")<<"active fixture source";
        std::ofstream(dir/"studio-previous.lxs")<<"previous fixture source";
    }
    IdeHost original(root/"stock",source,{}, {},{});
    IdeHost native(root/"native",source,{}, {},{},image);
    const auto old=original.dispatch("fixture","outdated synthetic source","");
    if (native.dispatch("fixture","outdated synthetic source","")!=old ||
        repr(old).find("FAIL Source predates current chat controls")==std::string::npos)
        throw Error("original outdated-source guard did not match");
    const auto new_source="(def ide-chat-controls-revision 3)\n(def ide-git-panel-revision 13)\n(def ide-recovery-revision 11)\n"s;
    bool stopped=false;
    try {
        native.dispatch("fixture",new_source,"");
    } catch (const Error& e) {
        stopped=std::string(e.what()).find("Native Studio live staging is not enabled; current source retained")!=std::string::npos;
    }
    if (!stopped || read(root/"native/ide/studio-active.lxs")!="active fixture source" ||
        read(root/"native/ide/studio-previous.lxs")!="previous fixture source")
        throw Error("native staging did not stop safely or changed persisted source");
    if (native.dispatch("fixture","outdated synthetic source","")!=old)
        throw Error("native staging rejection changed the active runtime");
    std::cout << "PASS: native original activation preserves source and runtime and never enters legacy staging\n";
} catch (const std::exception& e) {
    std::cerr << e.what() << '\n';
    return 1;
}

// Verify the exact early project menu declaration without moving source actions.
#include "ide_host.hpp"
#include "port-files.hpp"
#include "native-pair-trace.hpp"
#include <filesystem>
#include <fstream>
#include <iostream>
#include <sstream>

int main(int argc,char** argv) try {
    using namespace lisp;
    using namespace std::string_literals;
    namespace fs=std::filesystem;
    if (argc!=3) throw Error("pass original definitions and a new test workspace");
    const auto read=[](const fs::path& path) {
        std::ifstream input(path);
        if (!input) throw Error("cannot read "+path.string());
        return std::string(std::istreambuf_iterator<char>{input},{});
    };
    const auto in=fs::path(argv[1]);
    const auto manifest=read(in/"project-manifests.lxs");
    const auto paths=read(in/"ps-project-paths.lxs"), project_read=read(in/"ps-read.lxs");
    const auto delayed=R"LAXIS(
    (def fixture-startup-marker "runs before the later declarations")
    (defn ps-project-paths-in (files)
      (if (null? files) unit unit) (list "fixture.lxp"))
    (defn ps-read-in (path files)
      (if (null? files) unit unit) (list true path))
    )LAXIS"s;
    const auto dispatch=R"LAXIS(
    (defn dispatch (event argument edited)
      (if (eq? event "") unit unit)
      (list fixture-startup-marker (project-manifests)))
    )LAXIS"s;
    const auto no_deps=[](const std::string& path)->HostLoadSource {throw Error("unexpected dependency "+path);};
    const auto root=fs::path(argv[2]);
    if (fs::exists(root)) throw Error("workspace already exists");
    const auto source=manifest+"\n"+delayed+"\n"+paths+"\n"+project_read+"\n"+dispatch;
    const auto image=laxis::aot::compile_file("<entry>",{source,"ide/studio.lxs"},no_deps);
    IdeHost original(root/"stock",source,{}, {},{});
    IdeHost native(root/"native",source,{}, {},{},image);
    const auto expected=Value(List{"runs before the later declarations"s,Value(List{"fixture.lxp"s})});
    if (original.dispatch("fixture","","")!=expected || native.dispatch("fixture","","")!=expected)
        throw Error("deferred project menu did not match original activation");
    const auto bad=manifest+"\n"+delayed+"\n"+project_read+"\n"+dispatch;
    const auto bad_image=laxis::aot::compile_file("<entry>",{bad,"ide/studio.lxs"},no_deps);
    bool rejected=false;
    try { IdeHost incomplete(root/"rejected",bad,{}, {},{},bad_image); }
    catch (const Error& e) {
        rejected=std::string(e.what()).find("AOT member was not installed from this prepared set: ps-project-paths")!=std::string::npos;
    }
    if (!rejected) throw Error("missing same-unit project peer was accepted");
    std::istringstream input;
    std::ostringstream output;
    Runtime stale(input,output);
    auto& stale_root=NativePairTraceAccess::top_level(stale);
    stale_root.define("ps-project-paths","unrelated older binding"s);
    bool stale_rejected=false;
    try { laxis::aot::load_file(stale,"<entry>",{source,"ide/studio.lxs"},no_deps,image); }
    catch (const Error& e) {
        stale_rejected=std::string(e.what()).find("stale binding for deferred AOT member: ps-project-paths")!=std::string::npos;
    }
    if (!stale_rejected || stale_root.get("ps-project-paths")!=Value("unrelated older binding"s) ||
        stale_root.bindings.contains("project-manifests"))
        throw Error("loader reused a stale target or installed the forward caller before rejecting");
    const auto build_source=R"LAXIS(
    (def project "fixture")
    (def profile 'Debug)
    (def output "")
    )LAXIS"s+read(in/"build-project.lxs")+R"LAXIS(
    (def fixture-build-marker "declaration order preserved")
    (defn agent-task (name action target selected-profile)
      (if (eq? name "fixture") unit unit)
      (if (eq? action "build") unit unit)
      (if (eq? target "") unit unit)
      (if (eq? selected-profile "Debug") (list true "native synthetic build") (list false "wrong profile")))
    (defn dispatch (event argument edited)
      (if (eq? event "") unit unit)
      (list (build-project) output fixture-build-marker))
    )LAXIS";
    const auto build_image=laxis::aot::compile_file("<entry>",{build_source,"ide/studio.lxs"},no_deps);
    IdeHost original_build(root/"stock-build",build_source,{}, {},{});
    IdeHost native_build(root/"native-build",build_source,{}, {},{},build_image);
    const auto build_expected=Value(List{true,"native synthetic build"s,"declaration order preserved"s});
    if (original_build.dispatch("fixture","","")!=build_expected ||
        native_build.dispatch("fixture","","")!=build_expected)
        throw Error("original Build Project did not link its later task across a top-level initializer");
    std::cout << "PASS: original project menu and Build Project link later declarations in order; missing or stale peers rejected\n";
} catch (const std::exception& e) {
    std::cerr << e.what() << '\n';
    return 1;
}

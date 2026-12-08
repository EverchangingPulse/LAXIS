// ARM64 parity for the original export-plan function. No packaging or network.
#include "ide_host.hpp"
#include "port-files.hpp"
#include <algorithm>
#include <filesystem>
#include <fstream>
#include <iostream>

int main(int argc,char** argv) try {
    using namespace lisp;
    using namespace std::string_literals;
    namespace fs=std::filesystem;
    if (argc!=4) throw Error("pass original member?, original agent-export-plan, and a new workspace");
    const auto read=[](const char* path) {
        std::ifstream input(path);
        if (!input) throw Error(std::string("cannot read original definition ")+path);
        return std::string(std::istreambuf_iterator<char>{input},{});
    };
    auto source=R"LAXIS(
    (def build-action nil) (def build-report "fixture-report") (def status "Ready")
    (def output "") (def project "") (def project-prefix "") (def profile 'Debug)
    (def package-suffix "") (def build-entry "")
    (defn request-build ()
      (set build-action (list "export-apk" package-suffix "(+ 1 2)" nil)))
    (defn ps-project-apk ()
      (set build-action (list "project-plan" project-prefix profile package-suffix)))
    (defn project-path (path)
      (text+ project-prefix path))
    )LAXIS"s+read(argv[1])+"\n"+read(argv[2])+R"LAXIS(
    (defn dispatch (event argument edited)
      (if (eq? event "") unit unit)
      (let ((project-name (if (eq? event "bad-project") "" (if (eq? event "ide") "" "demo")))
            (path (if (eq? event "ide") "ide/entry.lxs" ""))
            (selected (if (eq? event "bad-profile") "Other" "Debug"))
            (suffix (if (eq? event "bad-package") "bad" "fix123")))
        (agent-export-plan project-name path selected suffix)))
    )LAXIS";
    const auto no_deps=[](const std::string& path)->HostLoadSource {throw Error("unexpected dependency "+path);};
    const auto artifact=laxis::aot::compile_file("<entry>",{source,"ide/studio.lxs"},no_deps);
    const auto root=fs::path(argv[3]);
    if (fs::exists(root)) throw Error("workspace already exists");
    for (const auto* variant:{"stock","native"}) {
        const auto workspace=root/variant;
        for (const auto* folder:{"projects/demo","ide","src/lib","scratch"})
            fs::create_directories(workspace/folder);
        std::ofstream(workspace/"projects/demo/demo.lxp")<<"(project)";
        std::ofstream(workspace/"ide/entry.lxs")<<"fixture-entry";
        std::ofstream(workspace/"src/lib/a.lxs")<<"fixture-library";
        for (const auto* excluded:{"ide/assistant-access.lxd","ide/assistant-access.lisp","ide/studio.lxs","ide/studio.lisp","scratch/excluded.lxs"})
            std::ofstream(workspace/excluded)<<"fixture-excluded";
    }
    IdeHost original(root/"stock",source,{}, {},{});
    IdeHost native(root/"native",source,{}, {},{},artifact);
    const auto run=[&](const std::string& event) {
        const auto old=original.dispatch(event,"",""), now=native.dispatch(event,"","");
        if (old!=now) throw Error(event+" export plan differs: "+repr(old)+" vs "+repr(now));
        return list(now);
    };
    for (const auto& test:std::vector<std::pair<std::string,std::string>>{
             {"bad-project","FAIL Select a named project"},{"bad-package","FAIL Invalid package suffix"},{"bad-profile","FAIL Invalid profile"}}) {
        if (run(test.first)!=List{false,test.second,Nil{}})
            throw Error("invalid export request passed: "+test.first);
    }
    const auto project=run("project");
    if (project.at(0)!=Value(true) ||
        project.at(2)!=Value(List{"project-plan"s,"projects/demo/"s,Symbol{"Debug"},"fix123"s}))
        throw Error("named project route did not preserve the export plan");
    const auto ide=run("ide");
    const auto action=list(ide.at(2));
    const auto entries=list(action.at(3));
    if (ide.at(0)!=Value(true) || entries.size()!=3 ||
        entries.front()!=Value(List{"ide/studio.lxs"s,"(+ 1 2)"s}) ||
        std::find(entries.begin(),entries.end(),Value(List{"ide/entry.lxs"s,"fixture-entry"s}))==entries.end() ||
        std::find(entries.begin(),entries.end(),Value(List{"src/lib/a.lxs"s,"fixture-library"s}))==entries.end())
        throw Error("IDE export did not include exact allowed payload or exclude private fixture paths");
    std::cout << "PASS: original agent export plan preserves validation, named project routing and exact filtered IDE payload\n";
} catch (const std::exception& e) {
    std::cerr << e.what() << '\n';
    return 1;
}

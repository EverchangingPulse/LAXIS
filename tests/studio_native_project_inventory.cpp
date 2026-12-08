// ARM64 native Studio regression; link with the LAXIS port-enabled lisp_core.
// Usage: studio-native-project-inventory STUDIO_SOURCE EMPTY_WORKSPACE
#include "ide_host.hpp"
#include "port-files.hpp"
#include <filesystem>
#include <fstream>
#include <iostream>

int main(int argc,char** argv) try {
    using namespace lisp;
    using namespace std::string_literals;
    namespace fs=std::filesystem;
    if (argc!=3) throw Error("pass studio.lxs and a new disposable workspace directory");
    std::ifstream input(argv[1]);
    if (!input) throw Error("cannot read original Studio");
    const auto studio=std::string(std::istreambuf_iterator<char>{input},{});
    // A native workspace-response test double isolates the inventory reader;
    // module discovery uses the original scanner and real disposable files.
    auto source=R"LAXIS(
    (def workspace-ok false)
    (defn choose-action (title event choices)
      (let ((selected (list title event choices)))
        (if (null? choices) unit unit)
        selected))
    (defn ps-workspace-read ()
      (let ((ok workspace-ok))
        (if ok unit unit)
        (if ok (list true '(workspace (projects ("projects/demo/demo.lxp"))))
            (list false "invalid workspace"))))
    )LAXIS"s;
    for (const auto* name:{"ps-field","ps-module-name","ps-project-paths-in","ps-project-paths","ps-solution-projects","ps-modules-in","ps-modules","ps-all-manifests","ps-choose-dependency"}) {
        const auto start=studio.find("(defn "+std::string(name)+" ");
        if (start==std::string::npos) throw Error("missing original Studio definition");
        const auto end=studio.find("\n(def",start+1);
        source+=studio.substr(start,end-start)+"\n";
    }
    source+=R"LAXIS(
    (defn dispatch (event argument edited)
      (let ((prefix argument))
        (set workspace-ok (eq? edited "valid"))
        (if (eq? event "projects") (ps-solution-projects)
          (if (eq? event "manifests") (ps-all-manifests)
            (if (eq? event "dependencies") (ps-choose-dependency prefix edited)
              (ps-modules prefix))))))
    )LAXIS";
    const auto deps=[](const std::string& path)->HostLoadSource {throw Error("unexpected dependency "+path);};
    const auto artifact=laxis::aot::compile_file("<entry>",{source,"ide/studio.lxs"},deps);
    const auto root=fs::path(argv[2]);
    if (fs::exists(root)) throw Error("workspace already exists");
    for (const auto* variant:{"stock","native"}) {
        const auto workspace=root/variant;
        for (const auto* path:{"modules/alpha/alpha.lxd","modules/beta/not-beta.lxd",
                              "modules/legacy/legacy.lisp","projects/demo/modules/other/other.lxd",
                              "projects/second/modules/share/share.lxd","projects/demo/demo.lxp",
                              "projects/second/second.lxp","projects/third/not-third.lxp"}) {
            const auto file=workspace/path;
            fs::create_directories(file.parent_path());
            std::ofstream(file)<<"fixture";
        }
    }
    IdeHost original(root/"stock",source,{}, {},{});
    IdeHost native(root/"native",source,{}, {},{},artifact);
    struct Case { const char *event,*prefix,*edited,*expected; };
    for (const auto& test:{
            Case{"modules","","","(\"modules/alpha/alpha.lxd\")"},
            Case{"modules","projects/demo/","","(\"projects/demo/modules/other/other.lxd\")"},
            Case{"modules","projects/missing/","","()"},
            Case{"projects","","valid","(\"projects/demo/demo.lxp\")"},
            Case{"projects","","invalid","()"},
            Case{"manifests","","",R"(("projects/demo/demo.lxp" "projects/second/second.lxp" "modules/alpha/alpha.lxd" "projects/demo/modules/other/other.lxd" "projects/second/modules/share/share.lxd"))"},
            Case{"dependencies","projects/demo/demo.lxp","choose-dependency",
                  R"LAXIS(("Choose dependency (exact installed version)" "choose-dependency" (("projects/second/second.lxp" "projects/second/second.lxp") ("modules/alpha/alpha.lxd" "modules/alpha/alpha.lxd") ("projects/demo/modules/other/other.lxd" "projects/demo/modules/other/other.lxd") ("projects/second/modules/share/share.lxd" "projects/second/modules/share/share.lxd"))))LAXIS"}}) {
        const auto old=original.dispatch(test.event,test.prefix,test.edited);
        const auto now=native.dispatch(test.event,test.prefix,test.edited);
        if (old!=now || now!=read_one(test.expected))
            throw Error("inventory differs: "+repr(old)+" vs "+repr(now)+", expected "+test.expected);
    }
    std::cout << "PASS: native original inventory and dependency chooser exclude invalid paths and self-selection\n";
} catch (const std::exception& e) {
    std::cerr << e.what() << '\n';
    return 1;
}

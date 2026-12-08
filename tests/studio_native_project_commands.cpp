// ARM64 native Studio regression; checks original project dispatcher with
// real profile persistence and module scans, plus controlled downstream actions.
#include "ide_host.hpp"
#include "port-files.hpp"
#include <filesystem>
#include <fstream>
#include <iostream>

int main(int argc,char** argv) try {
    using namespace lisp;
    using namespace std::string_literals;
    namespace fs=std::filesystem;
    if (argc!=3) throw Error("pass original studio.lxs and a new test workspace");
    std::ifstream input(argv[1]);
    if (!input) throw Error("cannot read original Studio");
    const auto studio=std::string(std::istreambuf_iterator<char>{input},{});
    auto source=R"LAXIS(
    (def project "demo")
    (def project-prefix "projects/demo/")
    (def profile 'Debug)
    (def ps-build-profile-path "ide/build-profile.lxd")
    (def status "Ready")
    (def panel "Console")
    (def output "")
    (def build-action nil)
    (def expanded-folders '("src/"))
    (def selected-module "")
    (def property-owner "")
    (def property-key nil)
    (defn choose-action (title event choices)
      (let ((action (list title event choices)))
        (if (null? choices) unit unit)
        (set build-action action)))
    (defn ps-root () (let ((path "projects/demo/demo.lxp")) (if (eq? path "") unit unit) path))
    (defn ps-workspace-read () (let ((r (list true nil "demo.lxw"))) (if (car r) unit unit) r))
    (defn open-file (path) (set status (text+ "open:" path)))
    (defn ps-build-solution () (set status "workspace-build"))
    (defn agent-task (name mode argument profile) (let ((r (list true (text+ mode ":" name ":" profile)))) (if (car r) unit unit) r))
    (defn ps-build (path force) (set status (text+ "build:" path ":" (if force "force" "incremental"))))
    (defn ps-clean (path) (set status (text+ "clean:" path)))
    (defn ps-choose-dependency (path event) (set status (text+ "choose:" path ":" event)))
    (defn ps-add-dependency (path dependency) (set status (text+ "dependency:" path ":" dependency)))
    (defn ps-run-plan () (set status "run-plan"))
    (defn ps-test-plan (path) (set status (text+ "test:" path)))
    (defn ps-project-apk () (set status "prepare-apk"))
    (defn ps-read (path)
      (let ((r (list true '(project (name "demo") (version "1.2.3")
          (dependencies (("projects/other/other.lxp" "1.0.0")))))))
        (if (eq? path "") unit unit)
        r))
    (defn prompt-action (title hint event value)
      (set build-action (list title hint event value)))
    (defn ps-set-field (owner key value)
      (set status (text+ owner ":" key ":" value)))
    (defn ps-profile-set (mode)
      (set status (text+ "profile:" property-key ":" mode)))
    (defn ps-update-pin (path remove)
      (set status (text+ (if remove "remove:" "refresh:") path)))
    (defn ps-solution-projects ()
      (let ((paths (list "projects/demo/demo.lxp")))
        (if (null? paths) unit unit)
        paths))
    (defn ps-startup-set (name) (set status (text+ "startup:" name)))
    )LAXIS"s;
    for (const auto* name:{"member?","ps-module-name","ps-modules-in","ps-modules",
                           "ps-toggle-folder","ps-menu","ps-module-menu","ps-command","ps-field","ps-owner-prefix","project-files",
                           "ps-properties","ps-property-deps","ps-properties-command"}) {
        const auto begin=studio.find("(defn "+std::string(name)+" ");
        const auto end=studio.find("\n(def",begin+1);
        if (begin==std::string::npos || end==std::string::npos)
            throw Error("missing original definition "+std::string(name));
        source+=studio.substr(begin,end-begin)+"\n";
    }
    source+=R"LAXIS(
    (defn dispatch (event argument edited)
      (set status "Ready")
      (set build-action nil)
      (if (eq? edited "properties") (ps-properties-command event argument)
        (ps-command event argument))
      (list status panel output profile selected-module expanded-folders build-action))
    )LAXIS";
    const auto deps=[](const std::string& path)->HostLoadSource {throw Error("unexpected dependency "+path);};
    const auto artifact=laxis::aot::compile_file("<entry>",{source,"ide/studio.lxs"},deps);
    const auto root=fs::path(argv[2]);
    if (fs::exists(root)) throw Error("workspace already exists");
    constexpr auto module="projects/demo/modules/base/base.lxd";
    for (const auto* variant:{"stock","native"}) {
        for (const auto* path:{module,"projects/other/modules/out/out.lxd","projects/demo/modules/bad/wrong.lxd","projects/demo/src/main.lxs","projects/other/src/other.lxs"}) {
            const auto file=root/variant/path;
            fs::create_directories(file.parent_path());
            std::ofstream(file)<<"fixture";
        }
    }
    IdeHost original(root/"stock",source,{}, {},{});
    IdeHost native(root/"native",source,{}, {},{},artifact);
    const auto run=[&](const char* event,const char* argument="") {
        const auto old=original.dispatch(event,argument,""), now=native.dispatch(event,argument,"");
        if (old!=now) throw Error(std::string(event)+" native dispatch differs: "+repr(old)+" vs "+repr(now));
        return list(now);
    };
    if (run("tree-toggle","src/").at(5)!=Value(Nil{}) || run("tree-toggle","tests/").at(5)!=Value(List{"tests/"s}))
        throw Error("folder toggle was not preserved");
    if (run("set-profile","wrong").at(3)!=Value(Symbol{"Debug"}) ||
        fs::exists(root/"native/ide/build-profile.lxd"))
        throw Error("invalid profile changed persisted profile");
    if (run("set-profile","Release").at(0)!=Value("Profile: Release"s))
        throw Error("valid profile not selected");
    const auto native_file=root/"native/ide/build-profile.lxd", stock_file=root/"stock/ide/build-profile.lxd";
    const auto read=[](const fs::path& path) {
        std::ifstream input(path);
        if (!input) throw Error("missing persisted profile");
        return std::string(std::istreambuf_iterator<char>{input},{});
    };
    if (read(native_file)!=read(stock_file) || read_one(read(native_file))!=read_one("(lxd (kind build-profile) (name \"build-profile\") (payload Release))"))
        throw Error("persisted profile differs");
    const auto options=list(run("module-menu").at(6));
    if (options.at(1)!=Value("module-select"s) || options.at(2)!=read_one(R"((("projects/demo/modules/base/base.lxd" "projects/demo/modules/base/base.lxd")))"))
        throw Error("module options did not preserve project scope: "+repr(options));
    if (run("module-select","projects/other/modules/out/out.lxd").at(4)!=Value(""s) ||
        run("module-select",module).at(4)!=Value(std::string(module)))
        throw Error("invalid or valid module selection differs");
    if (run("module-rebuild").at(0)!=Value("build:"s+module+":force") ||
        run("module-tests").at(0)!=Value("test:"s+module) ||
        run("clean-project").at(2)!=Value("clean:demo:Release"s) ||
        run("project-setup").at(0)!=Value("open:projects/demo/demo.lxp"s) ||
        run("solution-setup").at(0)!=Value("open:demo.lxw"s) ||
        run("build-solution").at(0)!=Value("workspace-build"s))
        throw Error("downstream project command routing differs");
    const auto property=[&](const char* event,const char* argument="") {
        const auto old=original.dispatch(event,argument,"properties");
        const auto now=native.dispatch(event,argument,"properties");
        if (old!=now) throw Error(std::string(event)+" native properties differs: "+repr(old)+" vs "+repr(now));
        return list(now);
    };
    if (list(property("project-properties").at(6)).at(0)!=Value("Properties: demo"s) ||
        list(property("property-version-dialog").at(6)).at(3)!=Value("1.2.3"s) ||
        property("property-version","2.0.0").at(0)!=Value("projects/demo/demo.lxp:version:2.0.0"s) ||
        list(property("property-release").at(6)).at(1)!=Value("property-profile-mode"s) ||
        property("property-profile-mode","interpreted").at(0)!=Value("profile:Release:interpreted"s))
        throw Error("version or profile menu routing differs");
    const auto entry_options=repr(property("property-entry").at(6));
    if (entry_options.find("projects/demo/src/main.lxs")==std::string::npos ||
        entry_options.find("projects/other/src/other.lxs")!=std::string::npos ||
        property("property-entry-set","projects/other/src/other.lxs").at(0)!=Value("Ready"s) ||
        property("property-entry-set","projects/demo/src/main.lxs").at(0)!=Value("projects/demo/demo.lxp:entry:src/main.lxs"s))
        throw Error("project entry options or path gate differs");
    const auto dep_options=repr(property("property-refresh").at(6));
    if (dep_options.find("projects/other/other.lxp @ 1.0.0")==std::string::npos ||
        property("property-refresh-pin","projects/other/other.lxp").at(0)!=Value("refresh:projects/other/other.lxp"s) ||
        property("property-remove-pin","projects/other/other.lxp").at(0)!=Value("remove:projects/other/other.lxp"s) ||
        list(property("choose-startup").at(6)).at(1)!=Value("set-startup"s) ||
        property("set-startup","demo").at(0)!=Value("startup:demo"s))
        throw Error("dependency or startup routing differs");
    std::cout << "PASS: original native project and property menu dispatch, scoped choices and profile persistence\n";
} catch (const std::exception& e) {
    std::cerr << e.what() << '\n';
    return 1;
}

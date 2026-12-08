// ARM64 native Studio regression; link with the LAXIS port-enabled lisp_core.
// Usage: studio-native-layout-preview STUDIO_SOURCE EMPTY_WORKSPACE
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
    const auto read_file=[](const fs::path& path) {
        std::ifstream input(path);
        if (!input) throw Error("cannot read "+path.string());
        return std::string(std::istreambuf_iterator<char>{input},{});
    };
    const auto studio=read_file(argv[1]);
    // The validator is a deterministic native test double. This fixture
    // exercises the original preview/apply transaction and file I/O.
    auto source=R"LAXIS(
    (def layout-path "ide/layout.lxd")
    (def layout-active-path "ide/layout-active.lxd")
    (def layout-preferences-path "ide/layout-preferences.lxd")
    (def layout-mode-override 'wide)
    (def layout-accessory-enabled false)
    (def layout-current "old")
    (def layout-source-origin "")
    (def layout-preview false)
    (def layout-message "")
    (defn layout-validate (source)
      (let ((valid (eq? source "new"))) (if valid unit unit)
        (if valid (list true source) (list false "invalid draft"))))
    )LAXIS"s;
    for (const auto* name:{"layout-try","layout-save-preferences"}) {
        const auto start=studio.find("(defn "+std::string(name)+" ");
        if (start==std::string::npos) throw Error("missing original Studio definition");
        const auto end=studio.find("\n(def",start+1);
        source+=studio.substr(start,end-start)+"\n";
    }
    source+=R"LAXIS(
    (defn dispatch (event argument edited)
      (let ((commit (eq? event "apply")))
        (if (eq? event "preferences") (layout-save-preferences) (layout-try commit))
        (list layout-current layout-source-origin layout-preview layout-message)))
    )LAXIS";
    const auto deps=[](const std::string& path)->HostLoadSource {throw Error("unexpected dependency "+path);};
    const auto artifact=laxis::aot::compile_file("<entry>",{source,"ide/studio.lxs"},deps);
    const auto root=fs::path(argv[2]);
    if (fs::exists(root)) throw Error("workspace already exists");
    for (const auto* variant:{"stock","native"}) {
        const auto workspace=root/variant/"ide";
        fs::create_directories(workspace);
        std::ofstream(workspace/"layout.lxd")<<"new";
        std::ofstream(workspace/"layout-active.lxd")<<"old";
    }
    IdeHost original(root/"stock",source,{}, {},{});
    IdeHost native(root/"native",source,{}, {},{},artifact);
    const auto compare=[&](const std::string& action,const Value& expected,const std::string& bytes) {
        const auto old=original.dispatch(action,"","");
        const auto now=native.dispatch(action,"","");
        if (old!=now || now!=expected)
            throw Error("layout state differs: "+repr(old)+" vs "+repr(now)+", expected "+repr(expected));
        for (const auto* variant:{"stock","native"})
            if (read_file(root/variant/"ide/layout-active.lxd")!=bytes)
                throw Error("layout active bytes differ");
    };
    compare("preview",List{"new"s,"ide/layout.lxd"s,true,"Layout preview (not saved as active)"s},"old");
    compare("apply",List{"new"s,"ide/layout-active.lxd"s,false,"Layout applied"s},"new");
    for (const auto* variant:{"stock","native"})
        std::ofstream(root/variant/"ide/layout.lxd")<<"bad";
    const Value rejected=List{"new"s,"ide/layout-active.lxd"s,false,"Layout rejected: invalid draft"s};
    compare("apply",rejected,"new");
    compare("preferences",rejected,"new");
    const auto old=read_file(root/"stock/ide/layout-preferences.lxd");
    const auto now=read_file(root/"native/ide/layout-preferences.lxd");
    if (old!=now || read_one(now)!=read_one("(lxd (kind layout-preferences) (name \"layout-preferences\") (payload (wide false)))"))
        throw Error("layout preferences differ");
    std::cout << "PASS: native original layout preview, apply and preference writes preserve state and file bytes\n";
} catch (const std::exception& e) {
    std::cerr << e.what() << '\n';
    return 1;
}

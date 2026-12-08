// ARM64 native Studio regression; link with the LAXIS port-enabled lisp_core.
// Usage: studio-native-export STUDIO_SOURCE EMPTY_WORKSPACE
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
    auto source=R"LAXIS(
    (def project "")
    (def project-prefix "")
    (def build-entry "")
    (def package-suffix "")
    (def build-report "")
    (def build-action nil)
    )LAXIS"s;
    for (const auto* name:{"member?","project-files","project-path","export-files","request-build"}) {
        const auto start=studio.find("(defn "+std::string(name)+" ");
        if (start==std::string::npos) throw Error("missing original Studio definition");
        const auto end=studio.find("\n(def",start+1);
        source+=studio.substr(start,end-start)+"\n";
    }
    source+=R"LAXIS(
    (defn dispatch (event argument edited)
      (let ((entry argument))
        (set build-entry entry)
        (set package-suffix edited)
        (set build-action nil)
        (if (eq? event "files") (export-files)
          (do (request-build) (list build-report build-action)))))
    )LAXIS";
    const auto no_deps=[](const std::string&) -> HostLoadSource {throw Error("unexpected dependency");};
    const auto artifact=laxis::aot::compile_file("<entry>",{source,"ide/studio.lxs"},no_deps);
    const auto root=fs::path(argv[2]);
    if (fs::exists(root)) throw Error("workspace already exists");
    IdeHost original(root/"stock",source,{}, {},{});
    IdeHost native(root/"native",source,{}, {},{},artifact);
    for (const auto* variant:{"stock","native"}) {
        const auto folder=root/variant;
        for (const auto* dir:{"ide","src/lib","build-cache"}) fs::create_directories(folder/dir);
        std::ofstream(folder/"ide/studio.lxs")<<"(defn dispatch (event argument edited) unit)";
        std::ofstream(folder/"bad.lxs")<<"(+ 2 3)";
        std::ofstream(folder/"src/lib/util.lxs")<<"(def utility 9)";
        std::ofstream(folder/"ide/assistant-access.lxd")<<"fixture-secret";
        std::ofstream(folder/"ide/assistant-access.lisp")<<"fixture-secret";
        std::ofstream(folder/"build-cache/marker.lxd")<<"fixture-cache";
    }
    struct Case { const char *event,*entry,*suffix,*present,*absent; };
    for (const auto& test:{
            Case{"build","ide/studio.lxs","studio","Invalid package suffix","export-apk"},
            Case{"build","missing.lxs","demo12","Entry file not found","export-apk"},
            Case{"build","bad.lxs","demo12","Entry must define dispatch","export-apk"},
            Case{"build","ide/studio.lxs","demo12","export-apk","fixture-secret"},
            Case{"files","ide/studio.lxs","demo12","src/lib/util.lxs","fixture-cache"}}) {
        const auto old=original.dispatch(test.event,test.entry,test.suffix);
        const auto now=native.dispatch(test.event,test.entry,test.suffix);
        const auto text=repr(now);
        if (old!=now || text.find(test.present)==std::string::npos || text.find(test.absent)!=std::string::npos)
            throw Error("export result differs: "+repr(old)+" vs "+text);
    }
    std::cout << "PASS: exact native Studio export preparation preserves package checks, source validation and excluded files\n";
} catch (const std::exception& e) {
    std::cerr << e.what() << '\n';
    return 1;
}

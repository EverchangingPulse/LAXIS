#include "ide_host.hpp"
#include "port-files.hpp"
#include "native-lexical-control.hpp"
#include <algorithm>
#include <filesystem>
#include <fstream>
#include <iostream>

int main(int argc,char** argv) try {
    using namespace lisp;
    namespace fs=std::filesystem;
    if (argc!=4) throw Error("pass original studio.lxs, ui.lxs, and a new scratch directory");
    const auto root=fs::path(argv[3]);
    if (!fs::create_directory(root)) throw Error("scratch directory already exists");
    const auto read=[](const char* path) {
        std::ifstream input(path,std::ios::binary);
        if (!input) throw Error("cannot open original LAXIS source");
        return std::string{std::istreambuf_iterator<char>{input},{}};
    };
    const auto studio=read(argv[1]);
    const auto ui=read(argv[2]);
    const auto form=[&](std::string_view begin) {
        const auto first=studio.find(begin);
        const auto end=studio.find("\n(def",first);
        if (first==std::string::npos || end==std::string::npos) throw Error("missing original legacy renderer dependency");
        return studio.substr(first,end-first)+"\n";
    };
    std::string program=";"+std::string(70000,'x')+"\n(load \"src/lib/ui.lxs\")\n";
    for (const std::string_view name:{
            "(def dark ", "(def active ", "(def project ", "(def bottom-visible ",
            "(def execution-mode ", "(def query ", "(def status ", "(def package-suffix ",
            "(def build-entry ", "(defn layout-legacy-part "}) program+=form(name);
    program+=R"STUDIO(
(defn dispatch (event argument edited)
  (if (eq? edited "light") (set dark false) (set dark true))
  (cond ((eq? event "title") (layout-legacy-part -36 'title))
        ((eq? event "theme") (layout-legacy-part -36 'theme))
        ((eq? event "status") (layout-legacy-part -36 'status))
        ((eq? event "search-field") (layout-legacy-part -36 'search-field))
        ((eq? event "build-entry") (layout-legacy-part -36 'build-entry))
        ((eq? event "package") (layout-legacy-part -36 'package))
        (true (layout-legacy-part -36 'unknown))))
)STUDIO";
    const auto resolve=[&](const std::string& path) -> HostLoadSource {
        if (path!="src/lib/ui.lxs") throw Error("unexpected library");
        return {ui,path};
    };
    const auto definition=list(read_one(form("(defn layout-legacy-part ")));
    const auto plan=native_pair::ordinary_lexical_control_plan(
        definition.at(2),std::span(definition).subspan(3));
    if (!plan || plan->sites.size()<=256 ||
        std::none_of(plan->sites.begin()+256,plan->sites.end(),[](const auto& site) {
            return site.name=="text+" && site.slot>255 &&
                site.kind==native_pair::LexicalControlSite::Kind::ScopedBuiltinInvoke;
        }))
        throw Error("renderer fixture does not exercise wide indexed native calls");
    auto altered=form("(defn layout-legacy-part ");
    const auto package=altered.find("Package: ");
    if (package==std::string::npos) throw Error("missing original renderer package label");
    altered.replace(package,9,"Bundle: ");
    const auto alternate=list(read_one(altered));
    if (native_pair::ordinary_lexical_control_plan(alternate.at(2),std::span(alternate).subspan(3)))
        throw Error("altered renderer acquired the exact-source wide plan");
    const auto image=laxis::aot::compile_file("<entry>",{program,"ide/studio.lxs"},resolve);
    for (const auto* branch:{"legacy","native"}) {
        const auto directory=root/branch/"src/lib";
        fs::create_directories(directory);
        std::ofstream(directory/"ui.lxs")<<ui;
    }
    IdeHost original(root/"legacy",program);
    IdeHost candidate(root/"native",program,{},{},{},image);
    for (const auto* key:{"title","theme","status","search-field","build-entry","package","unknown"}) {
        for (const auto* theme:{"light","dark"}) {
            const auto actual=candidate.dispatch(key,"",theme);
            if (actual!=original.dispatch(key,"",theme))
                throw Error("exact native legacy renderer changed a selected view node");
        }
    }
    std::cout << "PASS: exact wide native Studio legacy view renderer (14 cases)\n";
} catch (const std::exception& e) {
    std::cerr << e.what() << '\n';
    return 1;
}

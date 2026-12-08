// ARM64 native Studio regression; link with the LAXIS port-enabled lisp_core.
// Usage: studio-native-adaptive-track STUDIO_SOURCE EMPTY_WORKSPACE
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
    auto source=R"LAXIS(
    (def adaptive-on true)
    (def adaptive-prefer "none")
    (def adaptive-destination "Editor")
    (def sidebar "Hidden")
    (def panel "Console")
    (def bottom-visible false)
    (defn adaptive-enabled? ()
      (let ((result adaptive-on)) (if result unit unit) result))
    )LAXIS"s;
    for (const auto* name:{"member?","adaptive-track"}) {
        const auto start=studio.find("(defn "+std::string(name)+" ");
        if (start==std::string::npos) throw Error("missing original Studio definition");
        const auto end=studio.find("\n(def",start+1);
        source+=studio.substr(start,end-start)+"\n";
    }
    source+=R"LAXIS(
    (defn dispatch (event argument edited)
      (let ((action event))
        (set adaptive-on (not (eq? edited "disabled")))
        (set sidebar (if (eq? argument "show-search") "Search" "Hidden"))
        (set bottom-visible (eq? argument "bottom"))
        (adaptive-track action argument)
        (list adaptive-prefer adaptive-destination)))
    )LAXIS";
    const auto deps=[](const std::string& path)->HostLoadSource {throw Error("unexpected dependency "+path);};
    const auto artifact=laxis::aot::compile_file("<entry>",{source,"ide/studio.lxs"},deps);
    const auto root=fs::path(argv[2]);
    if (fs::exists(root)) throw Error("workspace already exists");
    IdeHost original(root/"stock",source,{}, {},{});
    IdeHost native(root/"native",source,{}, {},{},artifact);
    struct Case { const char *event,*argument,*edited,*expected; };
    for (const auto& test:{
            Case{"adaptive-search","show-search","","(\"sidebar\" \"Search\")"},
            Case{"open","","","(\"sidebar\" \"Editor\")"},
            Case{"run","","","(\"tool\" \"Console\")"},
            Case{"toggle-bottom","","","(\"tool\" \"Editor\")"},
            Case{"toggle-bottom","bottom","","(\"tool\" \"Console\")"},
            Case{"adaptive-search","show-search","disabled","(\"tool\" \"Console\")"}}) {
        const auto old=original.dispatch(test.event,test.argument,test.edited);
        const auto now=native.dispatch(test.event,test.argument,test.edited);
        if (old!=now || now!=read_one(test.expected))
            throw Error("adaptive event state differs: "+repr(old)+" vs "+repr(now)+", expected "+test.expected);
    }
    std::cout << "PASS: native original adaptive tracking preserves nested effects, ordering and disabled behavior\n";
} catch (const std::exception& e) {
    std::cerr << e.what() << '\n';
    return 1;
}

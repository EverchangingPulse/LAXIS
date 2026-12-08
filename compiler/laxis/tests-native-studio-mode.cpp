#include "ide_host.hpp"
#include "port-files.hpp"
#include <filesystem>
#include <fstream>
#include <iostream>

int main(int argc,char** argv) try {
    using namespace lisp;
    namespace fs=std::filesystem;
    if (argc!=3) throw Error("pass original studio.lxs and disposable workspace");
    std::ifstream input(argv[1],std::ios::binary);
    if (!input) throw Error("cannot read original Studio source");
    const std::string source(std::istreambuf_iterator<char>{input},{});
    const auto exact=[&](const std::string& prefix) {
        const auto start=source.find(prefix),end=source.find("\n(def",start);
        if (start==std::string::npos || end==std::string::npos) throw Error("missing original "+prefix);
        return source.substr(start,end-start)+"\n";
    };
    const auto program=exact("(defn ps-field ")+exact("(def profile ")+exact("(defn ps-mode ")+R"LAXIS(
(defn dispatch (event argument edited)
    (if (eq? event "change") (set profile (read edited)) unit)
    (ps-mode (read argument)))
)LAXIS";
    const auto no_deps=[](const std::string&) -> HostLoadSource {throw Error("unexpected dependency");};
    const auto artifact=laxis::aot::compile_file("<entry>",{program,"ide/studio.lxs"},no_deps);
    const auto root=fs::path(argv[2]);
    if (!fs::create_directory(root)) throw Error("workspace already exists");
    const auto old_root=root/"stock",new_root=root/"native";
    IdeHost original(old_root,program),native(new_root,program,{},{},{},artifact);

    const auto run=[&](const std::string& event,const std::string& document,const std::string& profile,
                       const std::string& mode) {
        const auto old=original.dispatch(event,document,profile),now=native.dispatch(event,document,profile);
        if (old!=now || now!=Value(Symbol{mode}))
            throw Error("profile mode differs: "+repr(old)+" vs "+repr(now)+", expected "+mode);
    };
    const auto project=R"((project (profiles ((Debug mixed) (Release interpreted)))))";
    const auto module=R"((module (profiles ((Debug interpreted) (Release mixed)))))";
    run("mode",module,"","interpreted");         // Original global starts at Debug.
    run("change",project,"Release","interpreted");
    run("mode",module,"","mixed");               // Uses the live Release value, not initial capture.
    run("change",module,"Debug","interpreted");
    run("change",project,"Absent","mixed");
    run("mode","(project)","","mixed");
    run("change",R"((project (profiles ((Debug interpreted) (Debug mixed)))))","Debug","interpreted");
    run("mode",R"((project (profiles ((Debug interpreted))) (profiles ((Debug mixed)))))","","mixed");
    if (!fs::is_empty(old_root) || !fs::is_empty(new_root))
        throw Error("selecting a profile mode wrote to workspace");
    std::cout << "PASS: exact Studio mode uses live profile, first ordered match and original default\n";
} catch (const std::exception& e) {
    std::cerr << e.what() << '\n';
    return 1;
}

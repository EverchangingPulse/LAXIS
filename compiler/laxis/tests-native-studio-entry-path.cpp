#include "ide_host.hpp"
#include "port-files.hpp"
#include <filesystem>
#include <fstream>
#include <iostream>

int main(int argc,char** argv) try {
    using namespace lisp;
    using namespace std::string_literals;
    namespace fs=std::filesystem;
    if (argc!=3) throw Error("pass original studio.lxs and disposable workspace");
    std::ifstream in(argv[1],std::ios::binary);
    if (!in) throw Error("cannot read original Studio");
    const std::string source(std::istreambuf_iterator<char>{in},{});
    std::string program;
    for (const auto* name:{"ps-field","ps-owner-prefix","ps-entry-path","ps-source-name?"}) {
        const auto begin=source.find("(defn "+std::string(name)+" "),end=source.find("\n(def",begin);
        if (begin==std::string::npos || end==std::string::npos) throw Error("missing original provider");
        program+=source.substr(begin,end-begin)+"\n";
    }
    program+=R"LAXIS(
(defn dispatch (event argument edited)
    unit
    (if (eq? event "check") (ps-source-name? argument)
        (ps-entry-path argument (read edited))))
)LAXIS";
    const auto no_deps=[](const std::string&) -> HostLoadSource {throw Error("unexpected dependency");};
    const auto image=laxis::aot::compile_file("<entry>",{program,"ide/studio.lxs"},no_deps);
    const auto root=fs::path(argv[2]);
    if (!fs::create_directory(root)) throw Error("workspace already exists");
    IdeHost original(root/"legacy",program),native(root/"native",program,{},{},{},image);
    const auto compare=[&](const std::string& path,const std::string& document,const std::string& expected) {
        const auto stock=original.dispatch("entry",path,document),actual=native.dispatch("entry",path,document);
        if (actual!=stock || actual!=Value(expected))
            throw Error("entry path differs: "+repr(actual)+" vs "+repr(stock));
    };
    compare("projects/demo/demo.lxp",R"((project (entry "src/z.lxs")))", "projects/demo/src/z.lxs");
    compare("workspace.lxp",R"((project (entry "src/z.lxs")))", "src/z.lxs");
    compare("projects/demo/modules/z/z.lxd",R"((module (entry "src/z.lxs")))", "");
    compare("projects/demo/demo.lxp",R"((project (sources auto)))", "projects/demo/");
    for (const auto& [path,ok]:std::vector<std::pair<std::string,bool>>{
            {"src/z.lxs",true},{"src/z.lisp",false},{"../z.lxs",false},{"/z.lxs",false}}) {
        if (original.dispatch("check",path,"")!=Value(ok) || native.dispatch("check",path,"")!=Value(ok))
            throw Error("entry source validation differs for "+path);
    }
    if (!fs::is_empty(root/"legacy") || !fs::is_empty(root/"native"))
        throw Error("entry path resolution wrote to a workspace");
    std::cout << "PASS: original ps-entry-path and checked .lxs source names\n";
} catch (const std::exception& error) {
    std::cerr << error.what() << '\n';
    return 1;
}

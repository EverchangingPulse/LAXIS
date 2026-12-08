#include "ide_host.hpp"
#include "port-files.hpp"
#include <filesystem>
#include <fstream>
#include <iostream>

int main(int argc,char** argv) try {
    using namespace lisp;
    using namespace std::string_literals;
    namespace fs=std::filesystem;
    if (argc!=4) throw Error("pass studio.lxs, standalone project-system.lxs and disposable workspace");
    const auto read=[](const fs::path& path) {
        std::ifstream input(path);
        if (!input) throw Error("cannot read "+path.string());
        return std::string(std::istreambuf_iterator<char>{input},{});
    };
    const auto exact=[](const std::string& src,const std::string& name) {
        const auto start=src.find("(defn "+name+" "),end=src.find("\n(def",start);
        if (start==std::string::npos || end==std::string::npos) throw Error("missing original definition "+name);
        return src.substr(start,end-start)+"\n";
    };
    const auto studio=read(argv[1]), standalone=read(argv[2]);
    std::string program;
    for (const auto* name:{"member?","ps-field","ps-module-name","ps-owner-prefix","ps-test-path","ps-test-paths"}) {
        const auto original=exact(studio,name);
        if ((name=="ps-test-path"s || name=="ps-test-paths"s) && original!=exact(standalone,name))
            throw Error("bundled and standalone test path selection differs");
        program+=original;
    }
    program+=R"LAXIS(
(defn dispatch (event argument edited) unit
    (if (eq? event "path") (ps-test-path argument (read edited))
        (ps-test-paths argument (read edited))))
)LAXIS";
    const auto no_deps=[](const std::string&) -> HostLoadSource {throw Error("unexpected dependency");};
    const auto artifact=laxis::aot::compile_file("<entry>",{program,"ide/studio.lxs"},no_deps);
    const auto root=fs::path(argv[3]);
    if (!fs::create_directory(root)) throw Error("workspace already exists");
    IdeHost original(root/"stock",program), native(root/"native",program,{},{},{},artifact);
    const auto project="projects/demo/demo.lxp"s,module="projects/demo/modules/util/util.lxd"s;
    const auto local="projects/demo/modules/util/tests/local.lxs"s, project_test="projects/demo/tests/sibling.lxs"s;
    const auto explicit_module="modules/other/tests/explicit.lxs"s, elsewhere="projects/demo/"+explicit_module;
    for (const auto& branch:{root/"stock",root/"native"}) {
        for (const auto& path:{local,project_test,elsewhere}) {
            fs::create_directories((branch/path).parent_path());
            std::ofstream(branch/path)<<"(assert-equal 3 (+ 1 2))";
        }
    }
    const auto verify=[&](const std::string& event,const std::string& manifest,const Value& input,const Value& expected) {
        const auto old=original.dispatch(event,manifest,repr(input)),now=native.dispatch(event,manifest,repr(input));
        if (old!=now || now!=expected)
            throw Error("test path result differs: "+repr(old)+" vs "+repr(now)+" expected "+repr(expected));
    };
    verify("path",module,"tests/local.lxs"s,local);
    verify("path",module,"tests/sibling.lxs"s,project_test);
    verify("path",module,explicit_module,elsewhere);
    verify("path",project,"tests/sibling.lxs"s,project_test);
    const Value tests=List{Symbol{"module"},List{Symbol{"tests"},List{"tests/sibling.lxs"s,"tests/local.lxs"s,explicit_module}}};
    verify("paths",module,tests,List{project_test,local,elsewhere});
    verify("paths",project,List{Symbol{"project"}},Nil{});
    for (const auto& branch:{root/"stock",root/"native"}) {
        if (fs::exists(branch/"build-asm") || fs::exists(branch/"build-cache") ||
            read(branch/local)!="(assert-equal 3 (+ 1 2))")
            throw Error("test selection touched source or build output");
    }
    std::cout << "PASS: exact Studio test paths preserve module/project precedence, order, and read-only behavior\n";
} catch (const std::exception& e) {
    std::cerr << e.what() << '\n';
    return 1;
}

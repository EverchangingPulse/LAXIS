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
    const auto studio=read(argv[1]);
    const auto standalone=read(argv[2]);
    auto program=exact(studio,"ps-field")+exact(studio,"ps-owner-prefix")+exact(studio,"ps-entry-path")+exact(studio,"ps-unique");
    for (const auto* name:{"ps-runtime-sources","ps-all-sources","ps-named-sources","ps-test-prelude"}) {
        const auto source=exact(studio,name);
        if (source!=exact(standalone,name)) throw Error("bundled and standalone runtime source selection differs");
        program+=source;
    }
    program+=R"LAXIS(
(defn dispatch (event argument edited) unit
    (if (eq? event "all") (ps-all-sources (read argument) edited)
        (if (eq? event "prelude") (ps-test-prelude (read argument))
            (ps-runtime-sources (read argument)))))
)LAXIS";
    const auto no_deps=[](const std::string&) -> HostLoadSource {throw Error("unexpected dependency");};
    const auto artifact=laxis::aot::compile_file("<entry>",{program,"ide/studio.lxs"},no_deps);
    const auto root=fs::path(argv[3]);
    if (!fs::create_directory(root)) throw Error("workspace already exists");
    IdeHost original(root/"stock",program), native(root/"native",program,{},{},{},artifact);
    const auto verify=[&](const std::string& input,const Value& expected) {
        const auto old=original.dispatch("sources",input,""),now=native.dispatch("sources",input,"");
        if (old!=now || now!=expected)
            throw Error("runtime source result differs: "+repr(old)+" vs "+repr(now)+" expected "+repr(expected));
    };
    verify(R"LAXIS(("projects/demo/demo.lxp" (project (entry "src/main.lxs")) ("projects/demo/src/lib.lxs" "projects/demo/src/main.lxs" "projects/demo/src/lib.lxs")))LAXIS",
           List{"projects/demo/src/lib.lxs"s,"projects/demo/src/lib.lxs"s});
    verify(R"LAXIS(("modules/util/util.lxd" (module (entry "unused")) ("src/a.lxs" "src/b.lxs")))LAXIS",
           List{"src/a.lxs"s,"src/b.lxs"s});
    verify(R"LAXIS(("projects/demo/demo.lxp" (project (entry "src/main.lxs")) ("projects/demo/src/main.lxs")))LAXIS",Nil{});
    verify(R"LAXIS(("projects/demo/demo.lxp" (project (entry "src/main.lxs")) ()))LAXIS",Nil{});
    const auto failure=[](IdeHost& ide,const std::string& input) -> List {
        try {(void)ide.dispatch("sources",input,"");}
        catch (const ConditionError& exception) {
            const auto fields=list(exception.condition());
            return {fields.at(1),fields.at(2),fields.at(3),fields.at(4)};
        }
        throw Error("invalid runtime source record accepted");
    };
    for (const auto& input:{"()",R"LAXIS(("demo.lxp" (project) 7))LAXIS",
                            R"LAXIS((4 (project) ("a.lxs")))LAXIS"})
        if (failure(original,input)!=failure(native,input)) throw Error("runtime source diagnostic differs");
    const auto begin="projects/demo/src/start.lxs"s,provider="projects/demo/src/lib.lxs"s,shared="projects/demo/src/shared.lxs"s;
    const auto plan=R"LAXIS((("projects/demo/modules/base/base.lxd" (module (entry "unused")) ("projects/demo/src/lib.lxs" "projects/demo/src/shared.lxs"))
                              ("projects/demo/demo.lxp" (project (entry "src/start.lxs")) ("projects/demo/src/start.lxs" "projects/demo/src/shared.lxs"))))LAXIS";
    for (const auto& branch:{root/"stock",root/"native"}) {
        fs::create_directories((branch/provider).parent_path());
        std::ofstream(branch/provider)<<"(+ 3 4)";
        std::ofstream(branch/shared)<<"(+ 5 8)";
        std::ofstream(branch/begin)<<"(error \"entry must not be read\")";
    }
    const auto compare=[&](const std::string& event,const std::string& input,const std::string& excluded,const Value& expected) {
        const auto old=original.dispatch(event,input,excluded),now=native.dispatch(event,input,excluded);
        if (old!=now || now!=expected)
            throw Error("prelude selection differs: "+repr(old)+" vs "+repr(now)+" expected "+repr(expected));
    };
    compare("all",plan,"",List{provider,shared});
    compare("all",plan,provider,List{shared});
    compare("prelude",plan,"",List{List{provider,"(+ 3 4)"s},List{shared,"(+ 5 8)"s}});
    compare("prelude","()","",Nil{});
    std::cout << "PASS: exact runtime source filter preserves order and duplicates while excluding project entries, and prelude preserves dependency order and contents\n";
} catch (const std::exception& e) {
    std::cerr << e.what() << '\n';
    return 1;
}

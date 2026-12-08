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
    std::ifstream input(argv[1],std::ios::binary);
    if (!input) throw Error("cannot read original Studio source");
    const std::string source(std::istreambuf_iterator<char>{input},{});
    const auto exact=[&](const std::string& name) {
        const auto start=source.find("(defn "+name+" "),end=source.find("\n(def",start);
        if (start==std::string::npos || end==std::string::npos) throw Error("missing original "+name);
        return source.substr(start,end-start)+"\n";
    };
    const auto program=exact("ps-build-prelude")+exact("ps-unique")+R"LAXIS(
(defn dispatch (event argument edited)
    (if (eq? event "rebound") (set append (fn (left right) (error "fake append ran"))) unit)
    (ps-build-prelude (read argument) (read edited)))
)LAXIS";
    const auto no_deps=[](const std::string&) -> HostLoadSource {throw Error("unexpected dependency");};
    const auto artifact=laxis::aot::compile_file("<entry>",{program,"ide/studio.lxs"},no_deps);
    const auto root=fs::path(argv[2]);
    if (!fs::create_directory(root)) throw Error("workspace already exists");
    const auto old_root=root/"stock",new_root=root/"native";
    IdeHost original(old_root,program),native(new_root,program,{},{},{},artifact);

    const auto run=[&](const std::string& record,const std::string& stamps,const Value& expected) {
        const auto old=original.dispatch("prelude",record,stamps),now=native.dispatch("prelude",record,stamps);
        if (old!=now || now!=expected)
            throw Error("prelude is not the original ordered union: "+repr(old)+" vs "+repr(now)+", expected "+repr(expected));
    };
    const auto stamps=R"LAXIS((("mods/beta.lxd" "b" ("src/overlap.lxs" "src/b.lxs" "src/b.lxs"))
                               ("mods/alpha.lxd" "a" ("src/a.lxs" "src/overlap.lxs"))
                               ("mods/alpha.lxd" "duplicate" ("src/ignored.lxs"))
                               ("mods/empty.lxd" "empty" ())))LAXIS"s;
    run(R"(("root.lxp" nil nil (("mods/alpha.lxd" "1.0") ("mods/empty.lxd" "1.0") ("mods/beta.lxd" "2.0"))))",
        stamps,List{"src/a.lxs"s,"src/overlap.lxs"s,"src/b.lxs"s});
    run(R"(("root.lxp" nil nil (("mods/beta.lxd" "2.0") ("mods/alpha.lxd" "1.0") ("mods/beta.lxd" "2.0"))))",
        stamps,List{"src/overlap.lxs"s,"src/b.lxs"s,"src/a.lxs"s});
    run(R"(("root.lxp" nil nil ()))","71",Nil{});
    const auto failure=[](IdeHost& ide,const std::string& event,const std::string& record,const std::string& stamps) -> List {
        try { (void)ide.dispatch(event,record,stamps); }
        catch (const ConditionError& exception) {
            const auto fields=list(exception.condition());
            return {fields.at(1),fields.at(2),fields.at(3),fields.at(4)};
        }
        throw Error("invalid dependency stamp was accepted");
    };
    for (const auto& [record,inputs]:std::vector<std::pair<std::string,std::string>>{
            {R"(("root.lxp" nil nil (("mods/missing.lxd" "1.0"))))",stamps},
            {R"(("root.lxp" nil nil (("mods/alpha.lxd" "1.0"))))","71"},
            {R"(("root.lxp"))",stamps}}) {
        const auto old=failure(original,"prelude",record,inputs),now=failure(native,"prelude",record,inputs);
        if (old!=now) throw Error("prelude error differs: "+repr(old)+" vs "+repr(now));
    }
    const auto guard=repr(failure(native,"rebound",R"(("root.lxp"))","71"));
    if (guard.find("requires canonical append before reading dependency stamps")==std::string::npos ||
        guard.find("fake append ran")!=std::string::npos)
        throw Error("append authentication did not precede stamp traversal");
    if (!fs::is_empty(old_root) || !fs::is_empty(new_root))
        throw Error("prelude planning wrote to the workspace");
    std::cout << "PASS: exact Studio build prelude uses first matching stamps, stable deduplication and guarded errors\n";
} catch (const std::exception& e) {
    std::cerr << e.what() << '\n';
    return 1;
}

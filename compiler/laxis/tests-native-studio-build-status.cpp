#include "ide_host.hpp"
#include "port-files.hpp"
#include <filesystem>
#include <fstream>
#include <iostream>

int main(int argc,char** argv) try {
    using namespace lisp;
    using namespace std::string_literals;
    namespace fs=std::filesystem;
    if (argc!=4) throw Error("pass original studio.lxs, sequence.lxs and disposable workspace");
    const auto read=[](const fs::path& path) {
        std::ifstream input(path,std::ios::binary);
        if (!input) throw Error("cannot read "+path.string());
        return std::string(std::istreambuf_iterator<char>{input},{});
    };
    const auto source=read(argv[1]);
    const auto exact=[](const std::string& bytes,const std::string& name) {
        const auto start=bytes.find("(defn "+name+" "),end=bytes.find("\n(def",start);
        if (start==std::string::npos || end==std::string::npos) throw Error("missing original "+name);
        return bytes.substr(start,end-start)+"\n";
    };
    auto program=exact(read(argv[2]),"sequence-all?");
    for (const auto* name:{"kit-line","kit-progress","kit-total","kit-record-result"}) program+=exact(source,name);
    program+=R"LAXIS(
(defn dispatch (event argument edited)
    unit
    (if (eq? event "progress") (kit-progress (read argument) (read edited))
        (if (eq? event "total") (kit-total (read argument))
            (kit-record-result (read argument) (read edited)))))
)LAXIS";
    const auto no_deps=[](const std::string&) -> HostLoadSource {throw Error("unexpected dependency");};
    const auto artifact=laxis::aot::compile_file("<entry>",{program,"ide/studio.lxs"},no_deps);
    const auto root=fs::path(argv[3]);
    if (!fs::create_directory(root)) throw Error("workspace already exists");
    const auto stock_root=root/"stock",native_root=root/"native";
    IdeHost original(stock_root,program),native(native_root,program,{},{},{},artifact);

    const auto run=[&](const std::string& event,const std::string& input,const std::string& secondary,const Value& expected) {
        const auto old=original.dispatch(event,input,secondary),now=native.dispatch(event,input,secondary);
        if (old!=now || now!=expected)
            throw Error(event+" differed: "+repr(old)+" vs "+repr(now)+", expected "+repr(expected));
    };
    run("progress","0","0","PROGRESS 0/0\n"s);
    run("progress","17","25","PROGRESS 17/25\n"s);
    run("progress","-1","12","PROGRESS -1/12\n"s);
    run("total","nil","",std::int64_t{0});
    run("total","((a) (b c) (d))","",std::int64_t{3});
    const auto rec=R"(("projects/demo/demo.lxp" nil ("src/demo.lxs") nil))";
    run("report",rec,R"(((true "ok") (true "ok")))", "PASS MODULE projects/demo/demo.lxp\n"s);
    run("report",rec,R"(((true "ok") (false "problem") 71))","FAIL MODULE projects/demo/demo.lxp\n"s);
    run("report",rec,"nil","PASS MODULE projects/demo/demo.lxp\n"s);
    const auto failure=[](IdeHost& ide,const std::string& event,const std::string& input,const std::string& secondary) -> List {
        try { (void)ide.dispatch(event,input,secondary); }
        catch (const ConditionError& exception) {
            const auto fields=list(exception.condition());
            return {fields.at(1),fields.at(2),fields.at(3),fields.at(4)};
        }
        throw Error("invalid build status input did not signal");
    };
    if (failure(original,"total","71","")!=failure(native,"total","71","") ||
        failure(original,"report",rec,"(71)")!=failure(native,"report",rec,"(71)"))
        throw Error("build status conditions differ");
    if (!fs::is_empty(stock_root) || !fs::is_empty(native_root)) throw Error("build status wrote to a workspace");
    std::cout << "PASS: exact Studio kit-progress, kit-total and kit-record-result preserve reports and checked failures\n";
} catch (const std::exception& e) {
    std::cerr << e.what() << '\n';
    return 1;
}

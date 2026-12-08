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
    const auto exact=[](const fs::path& path) {
        std::ifstream input(path);
        if (!input) throw Error("cannot read "+path.string());
        const auto src=std::string(std::istreambuf_iterator<char>{input},{});
        const auto start=src.find("(defn ps-named-sources "),end=src.find("\n(def",start);
        if (start==std::string::npos || end==std::string::npos) throw Error("missing original ps-named-sources");
        return src.substr(start,end-start)+"\n";
    };
    const auto source=exact(argv[1]);
    if (source!=exact(argv[2])) throw Error("bundled and standalone named source loaders differ");
    const auto program=source+R"LAXIS(
(defn dispatch (event argument edited) unit (ps-named-sources (read argument)))
)LAXIS";
    const auto no_deps=[](const std::string&) -> HostLoadSource {throw Error("unexpected dependency");};
    const auto artifact=laxis::aot::compile_file("<entry>",{program,"ide/studio.lxs"},no_deps);
    const auto root=fs::path(argv[3]);
    if (!fs::create_directory(root)) throw Error("workspace already exists");
    IdeHost original(root/"stock",program), native(root/"native",program,{},{},{},artifact);
    const auto first="src/named-provider.lxs"s,second="src/named-client.lxs"s;
    const auto a="(defn answer () 42)\n"s,b="(answer)\n"s;
    const auto write=[](const fs::path& path,const std::string& data) {
        fs::create_directories(path.parent_path());
        std::ofstream out(path);
        if (!(out << data)) throw Error("cannot write fixture");
    };
    for (const auto& branch:{root/"stock",root/"native"}) {
        write(branch/first,a);
        write(branch/second,b);
    }
    const auto verify=[&](const List& paths,const Value& expected) {
        const auto input=repr(Value(paths));
        const auto old=original.dispatch("sources",input,""),now=native.dispatch("sources",input,"");
        if (old!=now || now!=expected) throw Error("named source result differs: " + repr(old) + " vs " + repr(now) + " expected " + repr(expected));
    };
    verify({second,first,second},List{List{second,b},List{first,a},List{second,b}});
    verify({},Nil{});
    for (const auto& branch:{root/"stock",root/"native"}) write(branch/first,"(defn answer () 43)\n");
    verify({first},List{Value(List{first,"(defn answer () 43)\n"s})});
    const auto failure=[](IdeHost& ide,const List& paths) -> List {
        try {(void)ide.dispatch("sources",repr(Value(paths)),"");}
        catch (const ConditionError& exception) {
            const auto fields=list(exception.condition());
            return {fields.at(1),fields.at(2),fields.at(3),fields.at(4)};
        }
        throw Error("invalid named source request accepted");
    };
    for (const auto& paths:{List{first,"src/absent.lxs"s},List{"../outside.lxs"s,first},List{first,std::int64_t{4}}})
        if (failure(original,paths)!=failure(native,paths)) throw Error("named source diagnostic differs");
    std::cout << "PASS: exact named source loader preserves order, duplicates, live contents and read errors\n";
} catch (const std::exception& e) {
    std::cerr << e.what() << '\n';
    return 1;
}

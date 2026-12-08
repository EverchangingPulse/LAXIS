// ARM64 parity for the original validator, including nested and malformed UI data.
#include "native-pair-trace.hpp"
#include "port-files.hpp"
#include <fstream>
#include <iostream>
#include <sstream>

int main(int argc,char** argv) try {
    using namespace lisp;
    using namespace std::string_literals;
    if (argc!=4) throw Error("pass original UI validator, sequence library, and member?");
    const auto read=[](const char* path) {
        std::ifstream input(path);
        if (!input) throw Error(std::string("cannot read original source ")+path);
        return std::string(std::istreambuf_iterator<char>{input},{});
    };
    const auto definition=read(argv[1]);
    const auto sequence=read(argv[2]);
    const auto member=read(argv[3]);
    std::istringstream input;
    std::ostringstream output;
    Runtime original(input,output), compiled(input,output);
    auto& native=NativePairTraceAccess::top_level(compiled);
    std::istringstream stock_library(sequence);
    Reader library_reader(stock_library,"src/lib/sequence.lxs");
    while (auto form=library_reader.next()) original.eval(*form);
    original.eval(read_one(member));
    original.eval(read_one(definition));
    const auto source="(load \"src/lib/sequence.lxs\")\n"s+member+"\n"+definition;
    const auto deps=[&](const std::string& path)->HostLoadSource {
        if (path!="src/lib/sequence.lxs") throw Error("unexpected dependency "+path);
        return {sequence,path};
    };
    compiled.bind_host("load",HostLoadEntry{[](Runtime&,Environment&,const List&)->Value {
        throw Error("native replay called the ordinary source loader");
    },deps});
    const auto image=laxis::aot::compile_file("<entry>",{source,"ide/studio.lxs"},deps);
    laxis::aot::load_file(compiled,"<entry>",{source,"ide/studio.lxs"},deps,image);
    const auto callable=std::get<std::shared_ptr<Function>>(native.get("ide-live-valid-node?").data);
    if (!callable || !callable->native) throw Error("validator did not load as a native function");
    const auto node=[](const std::string& kind,Value children) -> Value {
        return List{kind,std::int64_t{1},"id"s,"label"s,"action"s,"argument"s,std::move(children)};
    };
    const auto leaf=node("label",Nil{});
    const auto editor=node("editor",List{"one"s,"two"s});
    const auto nested=node("col",List{node("row",List{leaf}),editor});
    const auto check=[&](const char* label,const Value& value,std::int64_t depth,bool expected) {
        const auto stock=original.eval(List{Symbol{"ide-live-valid-node?"},List{Symbol{"quote"},value},depth});
        const auto now=callable->native(compiled,native,{value,depth});
        if (now!=stock || now!=Value(expected)) throw Error(std::string(label)+" differs: "+repr(stock)+" / "+repr(now));
    };
    check("leaf",leaf,0,true);
    check("recursive child and editor",nested,0,true);
    check("unknown kind",node("unknown",Nil{}),0,false);
    check("short node",List{"row"s,std::int64_t{1}},0,false);
    check("bad child",node("row",List{std::int64_t{1}}),0,false);
    check("bad editor text",node("editor",List{"text"s,std::int64_t{2}}),0,false);
    check("leaf at maximum depth",leaf,64,true);
    check("child beyond maximum depth",node("row",List{leaf}),64,false);
    std::cout << "PASS: native original Studio view validator matches nested/editor nodes, malformed fields, and depth boundaries\n";
} catch (const std::exception& e) {
    std::cerr << e.what() << '\n';
    return 1;
}

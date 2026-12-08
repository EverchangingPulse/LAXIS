// ARM64 comparison of the unchanged Studio snapshot, with synthetic state only.
#include "native-pair-trace.hpp"
#include "port-files.hpp"
#include <fstream>
#include <iostream>
#include <sstream>

int main(int argc,char** argv) try {
    using namespace lisp;
    using namespace std::string_literals;
    if (argc!=3) throw Error("pass original snapshot and original state keys");
    const auto read=[](const char* path) {
        std::ifstream input(path);
        if (!input) throw Error(std::string("cannot read original source ")+path);
        return std::string(std::istreambuf_iterator<char>{input},{});
    };
    const auto source=read(argv[1]);
    const auto declaration=list(read_one(read(argv[2])));
    const auto keys=list(list(declaration.at(2)).at(1));
    std::istringstream input;
    std::ostringstream output;
    Runtime original(input,output), compiled(input,output);
    auto& stock=NativePairTraceAccess::top_level(original);
    auto& native=NativePairTraceAccess::top_level(compiled);
    List expected;
    for (std::size_t n=0;n<keys.size();++n) {
        const auto key=symbol(keys[n]);
        Value value;
        switch (n%4) {
            case 0: value=std::int64_t(n); break;
            case 1: value="fixture-"+std::to_string(n); break;
            case 2: value=List{true,Nil{},Symbol{"fixture"}}; break;
            default: value=Nil{}; break;
        }
        if (key=="layout-preview") value=false;
        stock.define(key,value);
        native.define(key,value);
        expected.emplace_back(List{keys[n],value});
    }
    const auto layout=Value(List{"col"s,std::int64_t{3}});
    for (auto* env:{&stock,&native}) {
        env->define("ide-live-state-keys",keys);
        env->define("layout-current",layout);
    }
    const auto no_deps=[](const std::string& path)->HostLoadSource {throw Error("unexpected dependency "+path);};
    original.eval(read_one(source));
    const auto image=laxis::aot::compile_file("<entry>",{source,"ide/studio.lxs"},no_deps);
    laxis::aot::load_file(compiled,"<entry>",{source,"ide/studio.lxs"},no_deps,image);
    const auto callable=std::get<std::shared_ptr<Function>>(native.get("ide-live-snapshot").data);
    if (!callable || !callable->native) throw Error("snapshot did not load as a native function");
    const auto call=[&] { return callable->native(compiled,native,{}); };
    const auto stock_call=[&] {return original.eval(List{Symbol{"ide-live-snapshot"}});};
    const auto without_layout=Value(List{std::int64_t{1},expected,Nil{}});
    if (call()!=without_layout || stock_call()!=without_layout)
        throw Error("snapshot changed exact key order or values");
    for (auto* env:{&stock,&native}) env->assign("layout-preview",true);
    for (auto& row:expected) {
        auto parts=list(row);
        if (symbol(parts.at(0))=="layout-preview") row=List{parts.front(),true};
    }
    const auto with_layout=Value(List{std::int64_t{1},expected,layout});
    if (call()!=with_layout || stock_call()!=with_layout)
        throw Error("snapshot changed layout-preview behavior");
    native.assign("ide-live-state-keys",List{Symbol{"eval"}});
    try {
        call();
        throw Error("unexpected snapshot name was accepted");
    } catch (const Error& e) {
        if (std::string(e.what()).find("unsupported native Studio snapshot key")==std::string::npos) throw;
    }
    std::cout << "PASS: native original Studio snapshot preserves " << keys.size()
              << " ordered state values and layout, rejects unlisted names, never evaluates the key\n";
} catch (const std::exception& e) {
    std::cerr << e.what() << '\n';
    return 1;
}

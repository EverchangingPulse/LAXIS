// ARM64 comparison of the unchanged Studio snapshot, with synthetic state only.
#include "native-pair-trace.hpp"
#include "port-files.hpp"
#include <fstream>
#include <iostream>
#include <sstream>

int main(int argc,char** argv) try {
    using namespace lisp;
    using namespace std::string_literals;
    if (argc<3 || argc>5) throw Error("pass original snapshot and state keys, optionally original restore functions");
    const auto read=[](const char* path) {
        std::ifstream input(path);
        if (!input) throw Error(std::string("cannot read original source ")+path);
        return std::string(std::istreambuf_iterator<char>{input},{});
    };
    const auto snapshot=read(argv[1]);
    const auto restore=argc>=4 ? read(argv[3]) : std::string{};
    const auto restore_entry=argc==5 ? read(argv[4]) : std::string{};
    const auto local_fixture=restore_entry.empty() ? std::string{} : R"LAXIS(
        (def fixture-invalid-view false)
        (def build-action nil)
        (def studio-entry "")
        (def status "")
        (def ide-live-entry "ide/studio-live.lxs")
        (defn dispatch (event argument edited)
            (if (eq? event "chat-delta") (set chat-draft (text+ chat-draft argument)) unit)
            unit)
        (defn view ()
            (if fixture-invalid-view unit unit)
            (list false (list "label" 1 "" "" "" "" nil) nil status false))
        (defn ide-live-valid-node? (node depth)
            (if fixture-invalid-view unit unit)
            (if (list? node) (not fixture-invalid-view) false))
    )LAXIS"s;
    const auto source=snapshot+"\n"+restore+"\n"+local_fixture+"\n"+restore_entry;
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
    original.eval(read_one(snapshot));
    if (!restore.empty()) original.eval(read_one(restore));
    if (!restore_entry.empty()) {
        std::istringstream fixtures(local_fixture);
        Reader reader(fixtures);
        while (auto form=reader.next()) original.eval(*form);
        original.eval(read_one(restore_entry));
    }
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
    if (!restore.empty()) {
        const auto restore_fn=std::get<std::shared_ptr<Function>>(native.get("ide-live-restore-state").data);
        if (!restore_fn || !restore_fn->native) throw Error("restore did not load as a native function");
        for (auto* env:{&stock,&native}) {
            env->assign("layout-current",List{"other"s});
            env->assign("buffer","mutated fixture buffer"s);
        }
        const auto old=original.eval(List{Symbol{"ide-live-restore-state"},List{Symbol{"quote"},with_layout}});
        const auto now=restore_fn->native(compiled,native,{with_layout});
        if (now!=old || call()!=with_layout || stock_call()!=with_layout)
            throw Error("round-trip restoration changed fields or layout");
        const auto eval_binding=native.get("eval");
        const auto invalid=Value(List{std::int64_t{1},List{Value(List{Symbol{"eval"},Nil{}})},Nil{}});
        try {
            restore_fn->native(compiled,native,{invalid});
            throw Error("unexpected restore name was accepted");
        } catch (const Error& e) {
            if (std::string(e.what()).find("unsupported native Studio restoration key")==std::string::npos) throw;
        }
        if (native.get("eval")!=eval_binding || call()!=with_layout)
            throw Error("unlisted restore key changed a live binding");
        std::cout << "PASS: original native state restoration round-trips all keys and layout and blocks an unlisted write\n";
        if (!restore_entry.empty()) {
            const auto entry=std::get<std::shared_ptr<Function>>(native.get("ide-live-restore").data);
            if (!entry || !entry->native) throw Error("reload validation did not load as a native function");
            const auto state=repr(with_layout);
            const auto stock_entry=[&] {return original.eval(List{Symbol{"ide-live-restore"},state});};
            const auto native_entry=[&] {return entry->native(compiled,native,{state});};
            const auto restored=stock_entry();
            if (native_entry()!=restored ||
                list(restored).at(3)!=Value("Live IDE code activated"s) ||
                native.get("chat-draft")!=stock.get("chat-draft") ||
                native.get("studio-entry")!=Value("ide/studio-live.lxs"s))
                throw Error("reload restoration probe or returned view differs");
            const auto name="fixture-invalid-view";
            stock.assign(name,true);
            native.assign(name,true);
            const auto rejected=[](const auto& action) {
                try { action(); } catch (const Error& e) {
                    return std::string(e.what()).find("Candidate returned an invalid Android view tree")!=std::string::npos;
                }
                return false;
            };
            if (!rejected(stock_entry) || !rejected(native_entry))
                throw Error("invalid view was not rejected by reload validation");
            std::cout << "PASS: native original reload entry restores state, runs the probe, clears it, and rejects an invalid view\n";
        }
    }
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

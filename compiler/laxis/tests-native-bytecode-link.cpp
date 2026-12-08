#include "bytecode_vm.hpp"
#include "native-pair-trace.hpp"
#include "port-files.hpp"
#include <fstream>
#include <iostream>
#include <sstream>
#include <stdexcept>

namespace {
using namespace lisp;
std::string read(const char* path) {
    std::ifstream input(path,std::ios::binary);
    if (!input) throw Error("cannot read original bytecode source");
    return {std::istreambuf_iterator<char>{input},{}};
}
void require(bool ok,const char* message) {
    if (!ok) throw Error(message);
}
template<class Call> void rejects(Call call,std::string_view expected) {
    try { call(); }
    catch (const std::exception& failure) {
        if (std::string_view(failure.what()).find(expected)!=std::string_view::npos) return;
        throw;
    }
    throw Error("expected native console VM rejection");
}
}

int main(int argc,char** argv) try {
    using namespace lisp;
    if (argc!=2) throw Error("pass original lib/bytecode.lxs");
    const auto source=HostLoadSource{read(argv[1]),"bytecode.lxs"};
    const auto no_deps=[](const std::string&) -> HostLoadSource {
        throw Error("unexpected bytecode source dependency");
    };
    const auto compiled=laxis::aot::compile_file("<entry>",source,no_deps);

    std::istringstream input;
    std::ostringstream output;
    Runtime rt(input,output);
    auto& root=NativePairTraceAccess::top_level(rt);
    (void)laxis::aot::load_file(rt,"<entry>",source,no_deps,compiled);
    NativePairTraceAccess::LexicalScopes frames(rt);
    auto& console=frames.push(&root);
    install_bytecode_vm(rt,console,[&](const std::string& name,Function::Native native) {
        auto function=std::make_shared<Function>();
        function->native=std::move(native);
        function->debug_name=name;
        console.define(name,function);
        return function;
    });
    require(!root.bindings.contains("bytecode-vm-compile") && !root.bindings.contains("bytecode-vm-run"),
        "console VM service leaked to compiled root");
    const auto vm_add=read_one("(bytecode-vm-link '(true ((a :i64) (b :i64)) :i64 "
                                "((argument 0) (argument 1) (binary +))))");
    auto function=rt.eval(vm_add,console);
    const auto& fn=std::get<std::shared_ptr<Function>>(function.data);
    require(fn && fn->native && fn->result_type==":i64" && fn->params.size()==2,
        "VM linker did not return a typed native callable");
    console.define("test-vm-add",function);
    require(rt.eval(read_one("(test-vm-add 20 22)"),console)==Value(std::int64_t(42)),
        "compiled VM add returned the wrong value");
    rejects([&]{(void)rt.eval(read_one("(test-vm-add 20)"),console);},"incorrect argument count");
    rejects([&]{(void)rt.eval(read_one(R"LAXIS((test-vm-add 20 "22"))LAXIS"),console);},"expected integer");
    const auto vm_bool=rt.eval(read_one(
        "(bytecode-vm-link '(true ((flag :bool)) :bool ((argument 0))))"),console);
    console.define("test-vm-bool",vm_bool);
    require(rt.eval(read_one("(test-vm-bool true)"),console)==Value(true),
        "compiled VM Boolean identity returned the wrong value");
    rejects([&]{(void)rt.eval(read_one("(test-vm-bool 1)"),console);},"expected Boolean argument");
    console.define("test-vm-bad-result",rt.eval(read_one(
        "(bytecode-vm-link '(true () :bool ((push 7))))"),console));
    rejects([&]{(void)rt.eval(read_one("(test-vm-bad-result)"),console);},"expected Boolean return value");
    rejects([&]{(void)rt.eval(read_one("(bytecode-vm-link '(false \"original error\"))"),console);},
        "original error");
    rejects([&]{(void)rt.eval(vm_add,root);},"bytecode-vm-compile");

    rejects([&]{(void)rt.eval(read_one(
        "(let ((bytecode-vm-compile (fn (program) program))) "
        "(bytecode-vm-link '(true () :i64 ((push 42)))))"),console);},"original console-only service");
    (void)rt.eval(read_one("(def + (fn (a b) 99))"),console);
    rejects([&]{(void)rt.eval(read_one("(test-vm-add 20 22)"),console);},"original arithmetic binding");
    std::cout<<"PASS: full bytecode module, native typed VM link, console isolation and binding guards\n";
} catch (const std::exception& failure) {
    std::cerr<<failure.what()<<'\n';
    return 1;
}

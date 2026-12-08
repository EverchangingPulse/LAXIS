#include "native-pair-bindings.hpp"
#include "native-pair-trace.hpp"
#include "port-files.hpp"
#include <fstream>
#include <iostream>
#include <sstream>

int main(int argc,char** argv) try {
    using namespace lisp;
    using namespace std::string_literals;
    if(argc!=2) throw Error("pass the checked-in HTTP library source");
    std::ifstream source(argv[1]);
    if(!source) throw Error("missing HTTP library");
    const HostLoadSource unit{std::string(std::istreambuf_iterator<char>{source},{}),"http.lxs"};
    const auto no_deps=[](const std::string&) -> HostLoadSource {throw Error("unexpected library load");};
    const auto image=laxis::aot::compile_file("<entry>",unit,no_deps);
    std::istringstream input;
    std::ostringstream output;
    Runtime runtime(input,output);
    List calls;
    runtime.bind_host("net-request",native_pair::CheckedHostPrimitive{"net-request",
        [&](Runtime&,Environment&,const List& args)->Value {
            if(args.size()!=4) throw Error("incorrect HTTP host arity");
            calls.emplace_back(args);
            return List{int64_t{201},"fixture-body"s};
        }});
    (void)laxis::aot::load_file(runtime,"<entry>",unit,no_deps,image);
    auto& root=NativePairTraceAccess::top_level(runtime);
    for (const auto* name:{"http-request","http-get","http-post","http-status","http-ok?"}) {
        const auto fn=std::get<std::shared_ptr<Function>>(root.get(name).data);
        if (!fn || !is_verified_pair_callable(*fn,root)) throw Error("HTTP definition did not activate natively");
    }

    const auto get=runtime.eval(read_one(R"LAXIS((http-get "https://fixture.invalid/a"))LAXIS"));
    const auto post=runtime.eval(read_one(R"LAXIS((http-post "https://fixture.invalid/b" '(("Content-Type" "text/plain")) "payload"))LAXIS"));
    const auto expected=read_one(R"LAXIS((("GET" "https://fixture.invalid/a" nil "")
        ("POST" "https://fixture.invalid/b" (("Content-Type" "text/plain")) "payload")))LAXIS");
    const auto ok_min=runtime.eval(read_one(R"LAXIS((http-ok? '(200 "x")))LAXIS"));
    const auto ok_max=runtime.eval(read_one(R"LAXIS((http-ok? '(300 "x")))LAXIS"));
    if (get!=Value(List{int64_t{201},"fixture-body"s}) || post!=get || Value(calls)!=expected ||
        ok_min!=Value(true) || ok_max!=Value(false))
        throw Error("native HTTP differs: GET "+repr(get)+", POST "+repr(post)+
                    ", host calls "+repr(Value(calls))+" expected "+repr(expected)+", 200 "+repr(ok_min)+", 300 "+repr(ok_max));
    std::cout << "PASS: native HTTP requests forward exact four arguments to inert host and classify responses\n";
} catch(const std::exception& e){std::cerr<<e.what()<<'\n';return 1;}

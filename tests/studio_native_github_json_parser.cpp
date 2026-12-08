// Compare the original Studio JSON reader on local data; no requests or service calls.
#include "ide_host.hpp"
#include "port-files.hpp"
#include <filesystem>
#include <fstream>
#include <iostream>

int main(int argc,char** argv) try {
    using namespace lisp;
    using namespace std::string_literals;
    namespace fs=std::filesystem;
    if (argc!=3) throw Error("pass original definition directory and a new test workspace");
    auto source=R"LAXIS(
    (load "src/lib/sequence.lxs")
    (def fixture-checks 0)
    )LAXIS"s;
    for (const auto* name:{"github-json-char","github-json-space","github-json-string-read",
                          "github-json-number-read","github-json-literal","github-json-field-read",
                          "github-json-collection","github-json-value","github-json-parse"}) {
        std::ifstream input(fs::path(argv[1])/(std::string(name)+".lxs"));
        if (!input) throw Error(std::string("cannot read original definition ")+name);
        source.append(std::istreambuf_iterator<char>{input},{});
        source+='\n';
    }
    source+=R"LAXIS(
    (defn dispatch (event argument edited)
      (set fixture-checks (+ fixture-checks 1))
      (github-json-parse argument))
    )LAXIS";
    const auto lib=fs::path(argv[1])/"sequence.lxs";
    std::ifstream seq(lib);
    if (!seq) throw Error("cannot read original Sequence module");
    const std::string sequence(std::istreambuf_iterator<char>{seq},{});
    const auto deps=[&](const std::string& path)->HostLoadSource {
        if (path!="src/lib/sequence.lxs") throw Error("unexpected dependency "+path);
        return {sequence,path};
    };
    const auto artifact=laxis::aot::compile_file("<entry>",{source,"ide/studio.lxs"},deps);
    const auto root=fs::path(argv[2]);
    if (fs::exists(root)) throw Error("workspace already exists");
    for (const auto* side:{"stock","native"}) {
        const auto dest=root/side/"src/lib";
        fs::create_directories(dest);
        fs::copy_file(lib,dest/"sequence.lxs");
    }
    IdeHost original(root/"stock",source,{}, {},{});
    IdeHost native(root/"native",source,{}, {},{},artifact);
    const auto run=[&](const std::string& data) {
        const auto old=original.dispatch("parse",data,""), now=native.dispatch("parse",data,"");
        if (old!=now) throw Error("native JSON read differs: "+repr(old)+" vs "+repr(now));
        return now;
    };
    if (run("  true \t\n")!=Value(true) || run("false")!=Value(false) ||
        run("null")!=Value(Symbol{"json-null"}) || run("42")!=Value(std::int64_t{42}))
        throw Error("scalar JSON result differed");
    if (run(R"JSON("a\/b")JSON")!=Value("a/b"s) || run(R"JSON("α")JSON")!=Value("α"s))
        throw Error("escaped or UTF-8 string result differed");
    const auto nested=list(run(R"JSON({"one":[1,{"yes":true}],"two":null})JSON"));
    const auto empty=list(run("[]"));
    if (nested.size()!=2 || nested.at(0)!=Value(Symbol{"json-object"}) ||
        list(nested.at(1)).size()!=2 || empty.size()!=2 ||
        empty.at(0)!=Value(Symbol{"json-array"}) || !list(empty.at(1)).empty())
        throw Error("nested JSON result lost its shape");
    (void)run("-2.5e-2");
    const auto failure=[&](const std::string& input,const std::string& message) {
        for (auto* host:{&original,&native}) {
            bool refused=false;
            try { (void)host->dispatch("parse",input,""); }
            catch (const Error& e) { refused=std::string(e.what()).find(message)!=std::string::npos; }
            if (!refused) throw Error("expected JSON rejection: "+message);
        }
    };
    failure("[1,]","Trailing JSON comma");
    failure("{\"x\" 1}","Missing JSON colon");
    failure("true garbage","Unexpected JSON suffix");
    failure(R"JSON("\q")JSON","Invalid JSON escape");
    failure(std::string(25,'[')+"0"+std::string(25,']'),"JSON nesting exceeds limit");
    std::cout << "PASS: original Studio JSON parser preserves scalars, nesting, escapes and malformed-input rejection\n";
} catch (const std::exception& e) {
    std::cerr << e.what() << '\n';
    return 1;
}

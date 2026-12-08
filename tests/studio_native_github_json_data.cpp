// Compare the original Studio JSON field helpers and serializer on local data; no requests or service calls.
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
                          "github-json-collection","github-json-value","github-json-parse",
                          "github-json-tag?","github-json-field","github-json-items","github-json-escape-cp",
                          "github-json-string","github-json-object"}) {
        std::ifstream input(fs::path(argv[1])/(std::string(name)+".lxs"));
        if (!input) throw Error(std::string("cannot read original definition ")+name);
        source.append(std::istreambuf_iterator<char>{input},{});
        source+='\n';
    }
    source+=R"LAXIS(
    (defn dispatch (event argument edited)
      (set fixture-checks (+ fixture-checks 1))
      (cond
        ((eq? event "field") (github-json-field (github-json-parse argument) "key" "fallback"))
        ((eq? event "items") (github-json-items (github-json-parse argument)))
        ((eq? event "string") (github-json-string argument))
        ((eq? event "object") (github-json-object (list (list "key" argument) (list "empty" ""))))
        (true (github-json-parse argument))))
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
    const auto run=[&](const std::string& event,const std::string& data) {
        const auto old=original.dispatch(event,data,""), now=native.dispatch(event,data,"");
        if (old!=now) throw Error("native JSON data helper differs: "+repr(old)+" vs "+repr(now));
        return now;
    };
    if (run("field",R"JSON({"key":"value"})JSON")!=Value("value"s) ||
        run("field",R"JSON({"other":"value"})JSON")!=Value("fallback"s) ||
        run("field",R"JSON({"key":1,"key":2})JSON")!=Value("fallback"s) ||
        run("field",R"JSON(["key"])JSON")!=Value("fallback"s))
        throw Error("JSON field did not preserve unique-key fallback");
    const auto items=list(run("items","[1,2]"));
    if (items.size()!=2 || items.at(0)!=Value(std::int64_t{1}) ||
        !list(run("items","{}")).empty()) throw Error("array item guard differed");
    const auto label="α\n\"\\end"s;
    const auto encoded=run("string",label);
    const auto serialized=repr(encoded);
    if (serialized.find("u000a")==std::string::npos ||
        run("parse",std::get<Text>(encoded.data).storage->c_str())!=Value(label))
        throw Error("JSON string escaping did not round trip");
    const auto object=run("object",label);
    if (run("field",std::get<Text>(object.data).storage->c_str())!=Value(label))
        throw Error("JSON object serialization did not round trip");
    std::cout << "PASS: original Studio JSON helpers preserve unique fields, array items and serialization\n";
} catch (const std::exception& e) {
    std::cerr << e.what() << '\n';
    return 1;
}

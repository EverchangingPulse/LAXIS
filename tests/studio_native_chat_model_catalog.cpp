// ARM64 native Studio regression; injected local model catalogs only.
#include "ide_host.hpp"
#include "port-files.hpp"
#include <filesystem>
#include <fstream>
#include <iostream>

int main(int argc,char** argv) try {
    using namespace lisp;
    using namespace std::string_literals;
    namespace fs=std::filesystem;
    if (argc!=4) throw Error("pass original studio.lxs, sequence.lxs and a new test workspace");
    const auto read=[](const fs::path& path) {
        std::ifstream input(path);
        if (!input) throw Error("cannot read "+path.string());
        return std::string(std::istreambuf_iterator<char>{input},{});
    };
    const auto studio=read(argv[1]), sequence=read(argv[2]);
    auto source=R"LAXIS(
    (def chat-model "fixture-model")
    (def chat-models nil)
    (def chat-state "Ready")
    )LAXIS"s;
    const auto append=[&](const std::string& bytes,const char* name) {
        const auto key="(defn "+std::string(name)+" ";
        const auto begin=bytes.starts_with(key) ? 0 : bytes.find("\n"+key)+1;
        const auto end=bytes.find("\n(def",begin+1);
        if (!bytes.substr(begin).starts_with(key) || end==std::string::npos)
            throw Error("missing original definition "+std::string(name));
        source+=bytes.substr(begin,end-begin)+"\n";
    };
    append(sequence,"sequence-all?");
    for (const auto* name:{"member?","chat-model-entry?","chat-accept-models"}) append(studio,name);
    source+=R"LAXIS(
    (defn dispatch (event argument edited)
      (let ((data argument))
        (chat-accept-models data)
        (list chat-model chat-models chat-state)))
    )LAXIS";
    const auto deps=[](const std::string& path)->HostLoadSource {throw Error("unexpected dependency "+path);};
    const auto artifact=laxis::aot::compile_file("<entry>",{source,"ide/studio.lxs"},deps);
    const auto root=fs::path(argv[3]);
    if (fs::exists(root)) throw Error("workspace already exists");
    IdeHost original(root/"stock",source,{}, {},{});
    IdeHost native(root/"native",source,{}, {},{},artifact);
    const auto run=[&](const char* input) {
        const auto old=original.dispatch("models",input,""),now=native.dispatch("models",input,"");
        if (old!=now) throw Error("native model catalog state differs: "+repr(old)+" vs "+repr(now));
        return list(now);
    };
    const auto good=run(R"((("Fixture" "fixture-model") ("Other" "other-model")))");
    if (good.at(0)!=Value("fixture-model"s) || good.at(2)!=Value("Connected. Select a model."s) ||
        good.at(1)!=read_one(R"LC((("Auto (Luna screening)" "auto") ("Fixture" "fixture-model") ("Other" "other-model")))LC"))
        throw Error("valid catalog did not preserve the current selection");
    for (const auto* invalid:{"(", "false", R"((("Bad" 7)))", R"((("Bad")))"} ) {
        const auto result=run(invalid);
        if (result.at(0)!=good.at(0) || result.at(1)!=good.at(1) || result.at(2)!=Value("Invalid model catalog"s))
            throw Error("invalid catalog mutated good state");
    }
    const auto replaced=run(R"((("Other" "other-model")))");
    if (replaced.at(0)!=Value(""s) || replaced.at(2)!=good.at(2))
        throw Error("stale model selection was not cleared");
    const auto empty=run("()");
    if (empty.at(0)!=Value(""s) || empty.at(1)!=Value(Nil{}) ||
        empty.at(2)!=Value("Connected, but no eligible models were returned."s))
        throw Error("empty catalog status differs");
    std::cout << "PASS: original native model catalog validation preserves valid, invalid, stale and empty selection behavior\n";
} catch (const std::exception& e) {
    std::cerr << e.what() << '\n';
    return 1;
}

#include "ide_host.hpp"
#include "port-files.hpp"
#include <filesystem>
#include <fstream>
#include <iostream>

int main(int argc,char** argv) try {
    using namespace lisp;
    namespace fs=std::filesystem;
    if (argc!=4) throw Error("pass studio.lxs, sequence.lxs, and a new scratch directory");
    const auto root=fs::path(argv[3]);
    if (!fs::create_directory(root)) throw Error("scratch directory already exists");
    const auto read=[](const char* path) {
        std::ifstream input(path,std::ios::binary);
        if (!input) throw Error("cannot open original LAXIS source");
        return std::string{std::istreambuf_iterator<char>{input},{}};
    };
    const auto studio=read(argv[1]);
    const auto sequence=read(argv[2]);
    const auto exact=[](const std::string& input,std::string_view begin,std::string_view end) {
        const auto first=input.find(begin);
        const auto last=input.find(end,first);
        if (first==std::string::npos || last==std::string::npos)
            throw Error("missing original Studio project predicate");
        return input.substr(first,last-first);
    };
    const auto form=[&](std::string_view begin) {return exact(studio,begin,"\n(def")+"\n";};
    const auto program=";"+std::string(70000,'x')+"\n"+
        exact(sequence,"(defn sequence-all? ","(defn enumerate-step ")+
        form("(defn member? ")+form("(defn ps-field ")+form("(defn ps-unique ")+
        form("(defn ps-valid-version? ")+form("(defn ps-valid-dep? ")+form("(defn ps-source-name? ")+
        form("(defn ps-profile? ")+form("(defn ps-all? ")+form("(defn ps-valid-fields? ")+R"STUDIO(
(defn dispatch (event argument edited)
  unit
  (ps-valid-fields? (at (host-layout-read edited) 1)))
)STUDIO";
    const auto no_deps=[](const std::string&) -> HostLoadSource {throw Error("unexpected dependency");};
    const auto image=laxis::aot::compile_file("<entry>",{program,"ide/studio.lxs"},no_deps);
    IdeHost original(root/"legacy",program);
    IdeHost candidate(root/"native",program,{},{},{},image);
    const std::string valid="(project (name \"example\") (version \"1.2.3\") (entry \"src/main.lxs\") "
        "(sources (\"src/main.lxs\")) (dependencies ((\"other.lxp\" \"1.0.0\"))) (modules (\"local\" \"tools\")) "
        "(profiles ((Debug mixed) (Release interpreted))) (tests (\"test.lxs\")) (exports (main)))";
    const auto validate=[&](const std::string& source,bool expected) {
        if (original.dispatch("validate","",source)!=Value(expected) ||
            candidate.dispatch("validate","",source)!=Value(expected))
            throw Error("project field predicate disagrees: "+source);
    };
    validate(valid,true);
    const auto altered=[&](std::string_view old,std::string_view replacement) {
        auto result=valid;
        const auto position=result.find(old);
        if (position==std::string::npos) throw Error("invalid schema test substitution");
        result.replace(position,old.size(),replacement);
        validate(result,false);
    };
    altered("1.2.3","1.2");
    altered("(modules (\"local\" \"tools\"))","(modules (\"local\" \"local\"))");
    altered("(exports (main))","(exports (\"main\"))");
    altered("(tests (\"test.lxs\"))","(tests (false))");
    altered("\"other.lxp\"","\"modules/local/local.lxd\"");
    std::cout << "PASS: exact native project fields, nine checks and final-test/export diagnostics\n";
} catch (const std::exception& e) {
    std::cerr << e.what() << '\n';
    return 1;
}

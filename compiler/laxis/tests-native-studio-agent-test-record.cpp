#include "ide_host.hpp"
#include "port-files.hpp"
#include <filesystem>
#include <fstream>
#include <iostream>

int main(int argc,char** argv) try {
    using namespace lisp;
    using namespace std::string_literals;
    namespace fs=std::filesystem;
    if (argc!=4) throw Error("pass studio.lxs, sequence.lxs and workspace");
    const auto read=[](const char* path) {
        std::ifstream input(path);
        if (!input) throw Error("cannot read source");
        return std::string(std::istreambuf_iterator<char>{input},{});
    };
    const auto src=read(argv[1]), seq=read(argv[2]);
    const auto exact=[](const std::string& source,const std::string& name) {
        const auto start=source.find("(defn "+name+" "),end=source.find("\n(def",start);
        if (start==std::string::npos || end==std::string::npos) throw Error("missing original "+name);
        return source.substr(start,end-start)+"\n";
    };
    auto program="(def project \"\")\n(def project-prefix \"\")\n"s
        +exact(seq,"sequence-all?");
    for (const auto* name:{"member?","project-files","project-path","kit-line","kit-progress","ps-field",
         "ps-module-name","ps-owner-prefix","ps-test-path","ps-test-paths","ps-entry-path","ps-unique",
         "ps-runtime-sources","ps-all-sources","ps-named-sources","ps-test-prelude","ps-test-result-lines",
         "agent-test-items","agent-test-record"}) program+=exact(src,name);
    program+=R"LAXIS(
(defn dispatch (root plan target) unit
    (agent-test-record root (read plan) target))
)LAXIS";
    const auto no_deps=[](const std::string&) -> HostLoadSource {throw Error("unexpected dependency");};
    const auto artifact=laxis::aot::compile_file("<entry>",{program,"ide/studio.lxs"},no_deps);
    const auto root=fs::path(argv[3]);
    if (!fs::create_directory(root)) throw Error("workspace already exists");
    std::vector<std::string> stock_progress,native_progress;
    IdeHost original(root/"stock",program,{},[&](const auto& text){stock_progress.push_back(text);});
    IdeHost native(root/"native",program,{},[&](const auto& text){native_progress.push_back(text);},{},artifact);
    for (const auto& branch:{root/"stock",root/"native"}) {
        fs::create_directories(branch/"tests");
        fs::create_directories(branch/"src");
        std::ofstream(branch/"src/helper.lxs")<<"(def fixture-base 40)";
        std::ofstream(branch/"src/main.lxs")<<"(error \"entry must not be loaded as prelude\")";
        std::ofstream(branch/"tests/valid.lxs")<<"(+ fixture-base 2)";
        std::ofstream(branch/"tests/failing.lxs")<<"(error \"expected fixture failure\")";
    }
    const auto check=[&](const std::string& plan,const std::string& target,bool ok,std::string_view expected) {
        stock_progress.clear();native_progress.clear();
        const auto want=original.dispatch("sample.lxp",plan,target);
        const auto got=native.dispatch("sample.lxp",plan,target);
        if (want!=got || truth(car(got))!=ok ||
            repr(got).find(expected)==std::string::npos || stock_progress!=native_progress)
            throw Error("different original test result or progress: "+repr(want)+" vs "+repr(got));
    };
    const auto plan=R"LAXIS((("sample.lxp" (project (entry "src/main.lxs") (tests ("tests/valid.lxs" "tests/missing.lxs" "tests/failing.lxs"))) ("src/main.lxs" "src/helper.lxs"))))LAXIS";
    check(plan,"",false,"1/3 test files passed");
    check(plan,"tests/valid.lxs",true,"1/1 test files passed");
    check(plan,"tests/failing.lxs",false,"expected fixture failure");
    check(R"LAXIS((("sample.lxp" (project) ())))LAXIS","",false,"No configured test files");
    if (!native_progress.empty()) throw Error("empty test plan emitted progress");
    std::cout<<"PASS original native test-record behavior, prelude, failure reporting and progress\n";
} catch (const std::exception& e) {std::cerr<<e.what()<<'\n';return 1;}

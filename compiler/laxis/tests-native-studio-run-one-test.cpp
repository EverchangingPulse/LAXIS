#include "ide_host.hpp"
#include "port-files.hpp"
#include <filesystem>
#include <fstream>
#include <iostream>

int main(int argc,char** argv) try {
    using namespace lisp;
    using namespace std::string_literals;
    namespace fs=std::filesystem;
    if (argc!=3) throw Error("pass studio.lxs and workspace");
    std::ifstream input(argv[1]);
    if (!input) throw Error("cannot read original Studio");
    const std::string src(std::istreambuf_iterator<char>{input},{});
    auto program=R"LAXIS((def project "")
(def project-prefix "")
(def test-output "")
(def panel "Output")
(def status "")
)LAXIS"s;
    for (const auto* name:{"member?","project-files","run-one-test"}) {
        const auto start=src.find("(defn "+std::string(name)+" "),end=src.find("\n(def",start);
        if (start==std::string::npos || end==std::string::npos) throw Error("missing original definition");
        program+=src.substr(start,end-start)+"\n";
    }
    program+=R"LAXIS((defn dispatch (event path buffer) unit
        (run-one-test path)
        (list status panel test-output)))LAXIS";
    const auto no_deps=[](const std::string&) -> HostLoadSource {throw Error("unexpected dependency");};
    const auto artifact=laxis::aot::compile_file("<entry>",{program,"ide/studio.lxs"},no_deps);
    const auto root=fs::path(argv[2]);
    if (!fs::create_directory(root)) throw Error("workspace already exists");
    IdeHost original(root/"stock",program);
    IdeHost native(root/"native",program,{},{},{},artifact);
    for (const auto& branch:{root/"stock",root/"native"}) {
        fs::create_directories(branch/"tests");
        std::ofstream(branch/"tests/valid.lxs")<<"(+ 40 2)";
        std::ofstream(branch/"tests/failing.lxs")<<"(error \"expected fixture failure\")";
    }
    for (const auto& [path,status]:std::vector<std::pair<std::string,std::string>>{
             {"tests/valid.lxs","Test passed"},{"tests/failing.lxs","Test failed"},{"tests/missing.lxs","Test file not found"}}) {
        const auto want=original.dispatch("run-one-test",path,"");
        const auto got=native.dispatch("run-one-test",path,"");
        if (want!=got || car(got)!=Value(status)) throw Error("different original result: "+repr(want)+" vs "+repr(got));
    }
    std::cout<<"PASS original native single-test selection, result and panel state\n";
} catch (const std::exception& e) {std::cerr<<e.what()<<'\n';return 1;}

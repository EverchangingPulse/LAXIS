// ARM64 native Studio regression; link with the LAXIS port-enabled lisp_core.
#include "ide_host.hpp"
#include "port-files.hpp"
#include <filesystem>
#include <fstream>
#include <iostream>
#include <regex>

int main(int argc,char** argv) try {
    using namespace lisp;
    using namespace std::string_literals;
    namespace fs=std::filesystem;
    if (argc!=3) throw Error("pass original studio.lxs and a new test workspace");
    std::ifstream input(argv[1]);
    if (!input) throw Error("cannot read original Studio");
    const auto studio=std::string(std::istreambuf_iterator<char>{input},{});
    // A deterministic plan isolates the native test dispatch from the project graph.
    // Test files and the dependency prelude are read and executed by the real host.
    auto source=R"LAXIS(
    (def test-output "")
    (def status "Ready")
    (def panel "Console")
    (def bottom-visible false)
    (defn ps-plan (path)
      (let ((valid (eq? path "projects/demo/demo.lxp")))
        (if valid unit unit)
        (if valid (list true (list (list path '(project (tests ("tests/pass.lxs" "tests/fail.lxs" "tests/missing.lxs"))))))
          (list false "Invalid fixture project"))))
    (defn ps-test-prelude (plan)
      (let ((files (list "projects/demo/src/prelude.lxs")))
        (if (null? plan) unit unit)
        (ps-named-sources files)))
    )LAXIS"s;
    for (const auto* name:{"member?","ps-field","ps-module-name","ps-owner-prefix","ps-test-path",
                           "ps-test-paths","ps-named-sources","ps-test-result-lines","ps-test-plan"}) {
        const auto begin=studio.find("(defn "+std::string(name)+" ");
        const auto end=studio.find("\n(def",begin+1);
        if (begin==std::string::npos || end==std::string::npos)
            throw Error("missing original definition "+std::string(name));
        source+=studio.substr(begin,end-begin)+"\n";
    }
    source+=R"LAXIS(
    (defn dispatch (event path edited)
      (let ((root path))
        (ps-test-plan root)
        (list panel status test-output bottom-visible)))
    )LAXIS";
    const auto deps=[](const std::string& path)->HostLoadSource {throw Error("unexpected dependency "+path);};
    const auto artifact=laxis::aot::compile_file("<entry>",{source,"ide/studio.lxs"},deps);
    const auto root=fs::path(argv[2]);
    if (fs::exists(root)) throw Error("workspace already exists");
    for (const auto* variant:{"stock","native"}) {
        const auto dir=root/variant/"projects/demo";
        fs::create_directories(dir/"tests");
        fs::create_directories(dir/"src");
        std::ofstream(dir/"src/prelude.lxs")<<"(def base 40)";
        std::ofstream(dir/"tests/pass.lxs")<<"(+ base 2)";
        std::ofstream(dir/"tests/fail.lxs")<<"(error \"expected configured test failure\")";
        std::ofstream(dir/"tests/not-configured.lxs")<<"(error \"unexpected extra test\")";
    }
    IdeHost original(root/"stock",source,{}, {},{});
    IdeHost native(root/"native",source,{}, {},{},artifact);
    const auto normalize=[](const Value& outcome) {
        auto out=list(outcome);
        const auto& report=*std::get<Text>(out.at(2).data).storage;
        out[2]=std::regex_replace(report,std::regex(" [(][0-9]+ ms[)]")," (time)");
        return out;
    };
    for (const auto* path:{"projects/missing/missing.lxp","projects/demo/demo.lxp"}) {
        const auto old=normalize(original.dispatch("tests",path,"")), now=normalize(native.dispatch("tests",path,""));
        if (old!=now) throw Error("configured native test outcome differs: "+repr(old)+" vs "+repr(now));
        if (std::string(path)=="projects/missing/missing.lxp") {
            if (now!=list(read_one(R"(("Console" "Invalid fixture project" "" false))")))
                throw Error("invalid project entered test effects");
            continue;
        }
        if (now[0]!=Value("Tests"s) || now[1]!=Value("1/3 configured tests passed"s) || now[3]!=Value(true))
            throw Error("configured test panel differs: "+repr(now));
        const auto& report=*std::get<Text>(now[2].data).storage;
        const auto pass=report.find("PASS projects/demo/tests/pass.lxs"), fail=report.find("FAIL projects/demo/tests/fail.lxs"),
                   missing=report.find("FAIL projects/demo/tests/missing.lxs");
        if (missing==std::string::npos || !(pass<fail && fail<missing) ||
            report.find("42")==std::string::npos || report.find("expected configured test failure")==std::string::npos ||
            report.find("Missing test")==std::string::npos || report.find("unexpected extra test")!=std::string::npos)
            throw Error("missing configured report details: "+report);
    }
    std::cout << "PASS: native configured tests match prelude, order, pass/fail, missing and invalid plan results\n";
} catch (const std::exception& e) {
    std::cerr << e.what() << '\n';
    return 1;
}

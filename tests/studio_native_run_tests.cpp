// ARM64 native Studio regression; link with the LAXIS port-enabled lisp_core.
// Usage: studio-native-run-tests STUDIO_SOURCE EMPTY_WORKSPACE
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
    if (argc!=3) throw Error("pass studio.lxs and a new disposable workspace directory");
    std::ifstream input(argv[1]);
    if (!input) throw Error("cannot read original Studio");
    const auto studio=std::string(std::istreambuf_iterator<char>{input},{});
    auto source=R"LAXIS(
    (def project "")
    (def project-prefix "")
    (def test-output "")
    (def panel "Console")
    (def status "Ready")
    )LAXIS"s;
    for (const auto* name:{"project-files","project-path","run-tests-mode","run-tests"}) {
        const auto start=studio.find("(defn "+std::string(name)+" ");
        if (start==std::string::npos) throw Error("missing original Studio definition");
        const auto end=studio.find("\n(def",start+1);
        source+=studio.substr(start,end-start)+"\n";
    }
    source+=R"LAXIS(
    (defn dispatch (event argument edited)
      (let ((mixed (eq? event "mixed")))
        (run-tests-mode mixed)
        (list panel status test-output)))
    )LAXIS";
    const auto no_deps=[](const std::string&) -> HostLoadSource {throw Error("unexpected dependency");};
    const auto artifact=laxis::aot::compile_file("<entry>",{source,"ide/studio.lxs"},no_deps);
    const auto root=fs::path(argv[2]);
    if (fs::exists(root)) throw Error("workspace already exists");
    IdeHost original(root/"stock",source,{}, {},{});
    IdeHost native(root/"native",source,{}, {},{},artifact);
    const auto check=[&](const std::string& mode,const std::string& status,const std::vector<std::string>& labels) {
        const auto normalize=[](const Value& result) {
            auto values=list(result);
            if (values.size()!=3) throw Error("invalid test results");
            const auto* report=std::get_if<Text>(&values[2].data);
            if (!report) throw Error("missing test report");
            values[2]=std::regex_replace(*report->storage,std::regex(" [(][0-9]+ ms[)]")," (time)");
            return Value(values);
        };
        const auto old=normalize(original.dispatch(mode,"",""));
        const auto now=normalize(native.dispatch(mode,"",""));
        if (old!=now || list(now)[0]!=Value("Tests"s) || list(now)[1]!=Value(status))
            throw Error("test panel or result differs: "+repr(old)+" vs "+repr(now));
        const auto& report=*std::get<Text>(list(now)[2].data).storage;
        for (const auto& text:labels)
            if (report.find(text)==std::string::npos) throw Error("test report data missing: "+text);
    };
    check("ordinary","0/0 test files passed",{});
    for (const auto* variant:{"stock","native"}) {
        const auto workspace=root/variant;
        fs::create_directories(workspace/"tests");
        fs::create_directories(workspace/"src");
        std::ofstream(workspace/"tests/pass.lxs")<<"(+ 40 2)";
        std::ofstream(workspace/"tests/fail.lxs")<<"(error \"expected test failure\")";
        std::ofstream(workspace/"src/excluded.lxs")<<"(error \"unexpected test\")";
    }
    check("ordinary","1/2 test files passed",{"PASS  tests/pass.lxs","42","FAIL  tests/fail.lxs","expected test failure"});
    check("mixed","1/2 test files passed",{"PASS  tests/pass.lxs","42","FAIL  tests/fail.lxs","expected test failure"});
    std::cout << "PASS: exact native Studio test mode preserves filtering, empty, pass/fail and report parity\n";
} catch (const std::exception& e) {
    std::cerr << e.what() << '\n';
    return 1;
}

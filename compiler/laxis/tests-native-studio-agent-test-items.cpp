#include "ide_host.hpp"
#include "port-files.hpp"
#include <filesystem>
#include <fstream>
#include <iostream>

int main(int argc,char** argv) try {
    using namespace lisp;
    using namespace std::string_literals;
    namespace fs=std::filesystem;
    if (argc!=3) throw Error("pass studio.lxs and disposable workspace");
    std::ifstream input(argv[1]);
    if (!input) throw Error("cannot read original Studio");
    const auto src=std::string(std::istreambuf_iterator<char>{input},{});
    const auto exact=[&](const std::string& name) {
        const auto start=src.find("(defn "+name+" "),end=src.find("\n(def",start);
        if (start==std::string::npos || end==std::string::npos) throw Error("missing original "+name);
        return src.substr(start,end-start)+"\n";
    };
    auto program=R"LAXIS((def project "")
(def project-prefix "")
)LAXIS"s;
    for (const auto* name:{"member?","project-files","kit-line","kit-progress","ps-named-sources","agent-test-items"})
        program+=exact(name);
    program+=R"LAXIS(
(defn dispatch (event argument edited) unit
    (let ((paths (read argument)))
        (agent-test-items paths (read edited) 0 (length paths) nil)))
)LAXIS";
    const auto no_deps=[](const std::string&) -> HostLoadSource {throw Error("unexpected dependency");};
    const auto artifact=laxis::aot::compile_file("<entry>",{program,"ide/studio.lxs"},no_deps);
    const auto root=fs::path(argv[2]);
    if (!fs::create_directory(root)) throw Error("workspace already exists");
    std::vector<std::string> stock_progress,native_progress;
    IdeHost original(root/"stock",program,{},[&](const auto& text){stock_progress.push_back(text);});
    IdeHost native(root/"native",program,{},[&](const auto& text){native_progress.push_back(text);},{},artifact);
    const auto first="tests/valid.lxs"s,missing="tests/missing.lxs"s,failed="tests/failing.lxs"s;
    for (const auto& branch:{root/"stock",root/"native"}) {
        fs::create_directories((branch/first).parent_path());
        std::ofstream(branch/first)<<"(+ prelude-value 2)";
        std::ofstream(branch/failed)<<R"LAXIS((error "expected fixture failure"))LAXIS";
    }
    const auto paths=repr(Value(List{first,missing,failed}));
    const auto prelude=R"LAXIS((("src/prelude.lxs" "(def prelude-value 40)")))LAXIS";
    const auto normalize=[](const Value& result) {
        List rows;
        for (const auto& row:list(result)) {
            const auto fields=list(row);
            if (fields.size()!=3 || !std::holds_alternative<std::int64_t>(fields[2].data) ||
                std::get<std::int64_t>(fields[2].data)<0) throw Error("invalid user test duration");
            rows.emplace_back(List{fields[0],fields[1]});
        }
        return rows;
    };
    const auto old=normalize(original.dispatch("run-tests",paths,prelude)),
               now=normalize(native.dispatch("run-tests",paths,prelude));
    if (old!=now || now.size()!=3 || now[0]!=Value(List{true,"42"s}) ||
        now[1]!=Value(List{false,"Missing test file"s}) ||
        truth(list(now[2]).at(0)) || repr(now[2]).find("expected fixture failure")==std::string::npos ||
        stock_progress!=native_progress || native_progress!=std::vector<std::string>{
            "LIVE PHASE TEST tests/valid.lxs\n","PASS tests/valid.lxs\nPROGRESS 1/3\n",
            "LIVE PHASE TEST tests/missing.lxs\n","FAIL tests/missing.lxs\nPROGRESS 2/3\n",
            "LIVE PHASE TEST tests/failing.lxs\n","FAIL tests/failing.lxs\nPROGRESS 3/3\n"})
        throw Error("user test result or progress differs: "+repr(old)+" vs "+repr(now));
    stock_progress.clear(); native_progress.clear();
    if (original.dispatch("run-tests","()","()")!=Value(Nil{}) ||
        native.dispatch("run-tests","()","()")!=Value(Nil{}) ||
        !stock_progress.empty() || !native_progress.empty())
        throw Error("empty user test list invoked test host");
    for (const auto& branch:{root/"stock",root/"native"})
        if (fs::exists(branch/"build-asm") || fs::exists(branch/"build-cache"))
            throw Error("test host fell back to producing build artifacts");
    std::cout << "PASS: exact native test orchestration preserves user interpreter results, isolation and ordered progress\n";
} catch (const std::exception& e) {
    std::cerr << e.what() << '\n';
    return 1;
}

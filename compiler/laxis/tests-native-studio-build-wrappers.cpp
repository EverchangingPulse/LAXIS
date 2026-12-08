#include "module-set.hpp"
#include "artifact.hpp"
#include "laxis-port-compiler.hpp"
#include <fstream>
#include <iostream>

int main(int argc,char** argv) try {
    using namespace lisp;
    if (argc!=2) throw Error("pass original Studio source");
    std::ifstream input(argv[1]);
    const std::string source(std::istreambuf_iterator<char>{input},{});
    Runtime compiler(std::cin,std::cout);
    std::vector<std::string_view> units;
    for (const auto& unit:laxis_port_compiled_units) units.push_back(unit.bytes);
    laxis::aot::install_native_bootstrap(compiler,units);
    for (const auto* name:{"agent-manifest-task","agent-task-core","agent-task","build-project"}) {
        const auto start=source.find(std::string("(defn ")+name+" "),end=source.find("\n(def",start);
        if (start==std::string::npos || end==std::string::npos) throw Error("missing original definition");
        const auto text=source.substr(start,end-start);
        try {
            const auto code=compiler.eval(List{Symbol{"arm64-compile-file-port"},text});
            std::vector<std::uint8_t> bytes;
            for (const auto& byte:list(code)) bytes.push_back(static_cast<std::uint8_t>(integer(byte)));
            const auto checked=laxis::native::verify_pair_file_artifact(bytes);
            if (checked.size()!=1 || checked.front().source!=read_one(text) || checked.front().program.words.empty())
                throw Error("definition not verified");
            std::cout << "PASS " << name << ": " << checked.front().program.words.size() << " ARM64 words\n" << std::flush;
        } catch (const std::exception& e) {std::cerr<<name<<": "<<e.what()<<'\n';return 1;}
    }
} catch (const std::exception& e) {std::cerr<<e.what()<<'\n';return 1;}

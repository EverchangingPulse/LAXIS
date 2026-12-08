#include "ide_host.hpp"
#include "port-files.hpp"
#include <filesystem>
#include <fstream>
#include <iostream>

int main(int argc,char** argv) try {
    using namespace lisp;
    using namespace std::string_literals;
    namespace fs=std::filesystem;
    if (argc!=3) throw Error("pass original assembly definitions and a disposable workspace");
    const auto read=[](const fs::path& path) {
        std::ifstream input(path);
        if (!input) throw Error("cannot read "+path.string());
        return std::string(std::istreambuf_iterator<char>{input},{});
    };
    const auto in=fs::path(argv[1]),root=fs::path(argv[2]);
    if (fs::exists(root)) throw Error("workspace already exists");
    const auto source=read(in/"assembly-form.lxs")+"\n(def fixture-order \"original order\")\n"+
        read(in/"bootstrap-compile.lxs")+"\n"+read(in/"kit-line.lxs")+R"LAXIS(
        (defn dispatch (event argument edited)
          (if (eq? edited "") unit unit)
          (list fixture-order (assembly-form event argument 1)))
        )LAXIS";
    const auto no_deps=[](const std::string& path)->HostLoadSource {throw Error("unexpected dependency "+path);};
    const auto image=laxis::aot::compile_file("<entry>",{source,"ide/studio.lxs"},no_deps);
    std::vector<std::string> progress;
    IdeHost native(root,source,{},[&](const std::string& message){progress.push_back(message);},{},image);
    const auto value=native.dispatch("src/fixture.lxs","(+ 40 2)","");
    const auto path="build-asm/src/fixture.lxs/form-1.lxc"s;
    if (value!=Value(List{"original order"s,Value(List{true,path})}) ||
        progress.size()!=1 || progress.front().find("LIVE PHASE ASSEMBLY")!=0 ||
        read(root/path).find("#42")==std::string::npos)
        throw Error("original assembly route did not use both verified later native declarations: "+repr(value));
    std::cout << "PASS: original assembly route links later compiler and progress declarations in source order\n";
} catch (const std::exception& e) {
    std::cerr << e.what() << '\n';
    return 1;
}

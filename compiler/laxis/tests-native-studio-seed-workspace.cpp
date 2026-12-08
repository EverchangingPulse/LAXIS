#include "ide_host.hpp"
#include "port-files.hpp"
#include <array>
#include <filesystem>
#include <fstream>
#include <iostream>

namespace {
std::string read(const std::filesystem::path& path) {
    std::ifstream input(path,std::ios::binary);
    if (!input) throw lisp::Error("cannot read "+path.filename().string());
    return {std::istreambuf_iterator<char>{input},{}};
}
}

int main(int argc,char** argv) try {
    using namespace lisp;
    namespace fs=std::filesystem;
    if (argc!=3) throw Error("pass original studio.lxs and a new scratch directory");
    const auto root=fs::path(argv[2]);
    if (!fs::create_directory(root)) throw Error("scratch directory already exists");
    const auto studio=read(argv[1]);
    const auto first=studio.find("(defn seed ()");
    const auto call=studio.find("\n(seed)\n",first);
    if (first==std::string::npos || call==std::string::npos) throw Error("missing original workspace seed");
    const auto program=studio.substr(first,call-first+8);
    const auto no_deps=[](const std::string&) -> HostLoadSource {throw Error("unexpected dependency");};
    const auto image=laxis::aot::compile_file("<entry>",{program,"ide/studio.lxs"},no_deps);
    IdeHost original(root/"legacy-empty",program);
    IdeHost native(root/"native-empty",program,{},{},{},image);
    constexpr std::array paths{"src/main.lxs","src/native.lxs","src/collections.lxs","tests/core.lxs"};
    for (const auto* path:paths)
        if (read(root/"legacy-empty"/path)!=read(root/"native-empty"/path)) throw Error("native seed content differs");
    const auto occupied=root/"occupied";
    fs::create_directories(occupied/"src");
    std::ofstream(occupied/"src/main.lxs")<<"; a customized file";
    IdeHost untouched(occupied,program,{},{},{},image);
    if (read(occupied/"src/main.lxs")!="; a customized file" || fs::exists(occupied/"src/native.lxs"))
        throw Error("native seed overwrote an occupied workspace");
    std::cout << "PASS: exact original native workspace seed, no writes in an occupied workspace\n";
} catch (const std::exception& e) {
    std::cerr << e.what() << '\n';
    return 1;
}

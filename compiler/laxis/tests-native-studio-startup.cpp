#include "ide_host.hpp"
#include "port-files.hpp"

#include <filesystem>
#include <fstream>
#include <iostream>
#include <stdexcept>

namespace {
namespace fs=std::filesystem;
void require(bool ok,const char* message) {
    if (!ok) throw std::runtime_error(message);
}
std::string read(const fs::path& path) {
    std::ifstream input(path,std::ios::binary);
    require(bool(input),"cannot read test input");
    return {std::istreambuf_iterator<char>{input},{}};
}
void write(const fs::path& path,std::string_view bytes) {
    fs::create_directories(path.parent_path());
    std::ofstream output(path,std::ios::binary);
    require(bool(output.write(bytes.data(),bytes.size())),"cannot write test input");
}
template<class Action>
void rejects(Action action,std::string_view expected) {
    try { action(); }
    catch (const std::exception& e) {
        require(std::string_view(e.what()).find(expected)!=std::string_view::npos,e.what());
        return;
    }
    throw std::runtime_error("expected rejection");
}
}

int main(int argc,char** argv) try {
    using namespace lisp;
    require(argc==3,"pass the original Android studio.lxs and a fresh scratch path");
    const auto root=fs::path(argv[2]);
    require(fs::create_directory(root),"scratch path already exists");
    constexpr auto destination="src/lib/assistant.lxs";
    std::istringstream studio(read(argv[1]));
    std::string line, predicate, seed;
    while (std::getline(studio,line)) {
        if (line.starts_with("(defn member? (x xs) ")) predicate=line;
        if (line.starts_with("(if (member? \"src/lib/assistant.lxs\" (host-files)) unit (host-write ")) {
            seed=line;
            break;
        }
    }
    require(!predicate.empty()&&!seed.empty(),"missing original Studio fragments");
    const auto expected=*std::get<Text>(list(list(read_one(seed))[3])[2].data).storage;
    require(expected.size()==117862,"unexpected assistant seed length");
    const auto program=predicate+"\n"+seed+"\n";
    const auto no_deps=[](const std::string&) -> HostLoadSource {
        throw Error("unexpected dependency");
    };
    const auto image=laxis::aot::compile_file("<entry>",{program,"ide/studio.lxs"},no_deps);
    const auto activate=[&](const fs::path& path,const std::string& source,std::string_view bytes) {
        IdeHost host(path,source,{},{},{},bytes);
    };

    const auto working=root/"valid";
    write(working/"src/lib/a-unrelated.lxs","; unrelated");
    activate(working,program,image);
    require(read(working/destination)==expected,"native Studio did not install the unchanged seed");
    write(working/destination,"; customized");
    activate(working,program,image);
    require(read(working/destination)=="; customized","native Studio overwrote a customized seed");

    const auto rejected=root/"rejected";
    auto changed=program;
    const auto payload=changed.find("defn ag-take");
    require(payload!=std::string::npos,"missing physical seed prefix");
    changed[payload]='x';
    rejects([&] { activate(rejected,changed,image); },"seed source differs");
    auto altered=image;
    altered.back()^=1;
    rejects([&] { activate(rejected,program,altered); },"seed code does not match");
    rejects([&] { activate(rejected,program,std::string_view{}); },"AOT");
    require(!fs::exists(rejected/destination),"failed native startup evaluated or wrote source");
    IdeHost legacy(root/"legacy",program);
    require(read(root/"legacy"/destination)==expected,"legacy startup was not retained");

    std::cout << "PASS: real IdeHost loaded the original native seed, preserved user edits and failed closed\n";
} catch (const std::exception& e) {
    std::cerr << e.what() << '\n';
    return 1;
}

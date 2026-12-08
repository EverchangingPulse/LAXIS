#include "ide_host.hpp"
#include "port-files.hpp"
#include <filesystem>
#include <fstream>
#include <iostream>

int main(int argc,char** argv) try {
    using namespace lisp;
    namespace fs=std::filesystem;
    if (argc!=3) throw Error("pass original studio.lxs and disposable workspace path");
    const auto read=[](const fs::path& path) {
        std::ifstream input(path,std::ios::binary);
        if (!input) throw Error("cannot read "+path.string());
        return std::string(std::istreambuf_iterator<char>{input},{});
    };
    const auto source=read(argv[1]);
    std::string program;
    for (const auto* name:{"kit-line","bootstrap-compile","assembly-form"}) {
        const auto begin=source.find("(defn "+std::string(name)+" ");
        const auto end=source.find("\n(def",begin);
        if (begin==std::string::npos || end==std::string::npos)
            throw Error("missing original Studio function: "+std::string(name));
        program+=source.substr(begin,end-begin)+"\n";
    }
    program+=R"LAXIS(
(defn dispatch (event argument edited)
    unit
    (assembly-form argument edited (read event)))
)LAXIS";
    const auto no_deps=[](const std::string&) -> HostLoadSource {throw Error("unexpected dependency");};
    const auto artifact=laxis::aot::compile_file("<entry>",{program,"ide/studio.lxs"},no_deps);
    if (artifact.find("!laxis-prepared-ir!")!=std::string::npos)
        throw Error("runtime source unexpectedly had a prepared literal table");
    const auto root=fs::path(argv[2]);
    if (!fs::create_directory(root)) throw Error("workspace already exists");
    const auto old_root=root/"legacy",native_root=root/"native";
    std::vector<std::string> old_progress,native_progress;
    IdeHost original(old_root,program,{},[&](const std::string& line){old_progress.push_back(line);});
    IdeHost native(native_root,program,{},[&](const std::string& line){native_progress.push_back(line);},{},artifact);
    const auto* path="projects/demo/src/example.lxs";
    const std::string expected_file="build-asm/"+std::string(path)+"/form-7.lxc";
    const auto expected=Value(List{true,expected_file});
    if (original.dispatch("7",path,"(+ 6 7)")!=expected || native.dispatch("7",path,"(+ 6 7)")!=expected)
        throw Error("assembly output path differs");
    const auto expected_assembly=read(old_root/expected_file);
    if (read(native_root/expected_file)!=expected_assembly ||
        expected_assembly.find("\nlisp_entry:\n")==std::string::npos ||
        expected_assembly.find("#13")==std::string::npos ||
        native_progress!=old_progress)
        throw Error("native assembly or progress differs");

    const auto expected_refusal=read_one("(false \"Native unsupported: form 8 — Unsupported independent native IR source\")");
    if (native.dispatch("8",path,"(- 9 2)")!=expected_refusal ||
        fs::exists(native_root/("build-asm/"+std::string(path)+"/form-8.lxc")))
        throw Error("unsupported source wrote an assembly artifact");

    const auto failure=[](IdeHost& ide,const std::string& index,const std::string& path) -> Value {
        try { (void)ide.dispatch(index,path,"(+ 6 7)"); }
        catch (const ConditionError& exception) {
            const auto fields=list(exception.condition());
            return List{fields.at(1),fields.at(2),fields.at(3),fields.at(4)};
        }
        throw Error("invalid path or index did not fail");
    };
    for (const auto& [index,bad_path]:std::vector<std::pair<std::string,std::string>>{
            {"7","../outside.lxs"},{"7","/abs.lxs"},{"0",path},{"-1",path},{"true",path}}) {
        const auto before=failure(original,index,bad_path),after=failure(native,index,bad_path);
        if (before!=after) throw Error("assembly validation differs: "+repr(before)+" vs "+repr(after));
    }
    for (const auto& branch:{old_root,native_root}) {
        unsigned files=0;
        for (const auto& entry:fs::recursive_directory_iterator(branch)) if (entry.is_regular_file()) ++files;
        if (files!=1 || read(branch/expected_file)!=expected_assembly)
            throw Error("failed assembly wrote an unrelated file");
    }
    std::cout << "PASS: original assembly-form writes exact live native assembly and preserves path/index guards\n";
} catch (const std::exception& e) {
    std::cerr << e.what() << '\n';
    return 1;
}

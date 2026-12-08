#include "ide_host.hpp"
#include "port-files.hpp"
#include <filesystem>
#include <fstream>
#include <iostream>
#include <tuple>

int main(int argc,char** argv) try {
    using namespace lisp;
    using namespace std::string_literals;
    namespace fs=std::filesystem;
    if (argc!=3) throw Error("pass original studio.lxs and disposable workspace");
    const auto read=[](const fs::path& path) {
        std::ifstream bytes(path,std::ios::binary);
        if (!bytes) throw Error("cannot read "+path.string());
        return std::string(std::istreambuf_iterator<char>{bytes},{});
    };
    const auto source=read(argv[1]);
    const auto start=source.find("(defn ps-parse-source "),end=source.find("\n(def",start);
    if (start==std::string::npos || end==std::string::npos) throw Error("missing original ps-parse-source");
    const auto program=source.substr(start,end-start)+R"LAXIS(
(defn dispatch (event argument edited)
    (if (eq? event "rebound") (set host-forms (fn (text) (error "fake parser ran"))) unit)
    (ps-parse-source argument))
)LAXIS";
    const auto no_deps=[](const std::string&) -> HostLoadSource {throw Error("unexpected dependency");};
    const auto artifact=laxis::aot::compile_file("<entry>",{program,"ide/studio.lxs"},no_deps);
    const auto root=fs::path(argv[2]);
    if (!fs::create_directory(root)) throw Error("workspace already exists");
    const auto old_root=root/"stock",new_root=root/"native";
    IdeHost original(old_root,program),native(new_root,program,{},{},{},artifact);

    const auto write=[](const fs::path& path,const std::string& value) {
        fs::create_directories(path.parent_path());
        std::ofstream out(path); out << value;
        if (!out) throw Error("cannot create disposable fixture");
    };
    for (const auto& [path,bytes,valid]:std::vector<std::tuple<std::string,std::string,bool>>{
            {"src/reader-only.lxs",R"((host-write "src/never.lxs" "unexpected") '("é" . true) (+ 1 2))",true},
            {"src/comments.lxs","; comment only\n",true},
            {"src/invalid.lxs","(+ 1",false}}) {
        for (const auto& branch:{old_root,new_root}) {
            write(branch/path,bytes);
            write(branch/"build-asm"/path/"form-1.lxc","stale fixture");
            write(branch/"build-asm/src/sibling.lxs/form-1.lxc","preserve fixture");
        }
        const auto old=original.dispatch("parse",path,""),now=native.dispatch("parse",path,"");
        if (old!=now || list(now).size()!=3 || list(now)[0]!=Value(path) || list(now)[1]!=Value(valid))
            throw Error("checked reading differs: "+repr(old)+" vs "+repr(now));
        if (valid && list(now)[2]!=read_one(R"LAXIS(((false "Interpreter only (profile)")))LAXIS"))
            throw Error("parse-only profile changed its original status: "+repr(now));
        for (const auto& branch:{old_root,new_root})
            if (read(branch/path)!=bytes || fs::exists(branch/"src/never.lxs") ||
                fs::exists(branch/"build-asm"/path) ||
                read(branch/"build-asm/src/sibling.lxs/form-1.lxc")!="preserve fixture")
                throw Error("parse-only profile evaluated the source or cleared outside its scope");
    }
    const auto failure=[](IdeHost& ide,const std::string& path) -> Value {
        try { (void)ide.dispatch("parse",path,""); }
        catch (const ConditionError& exception) {
            const auto fields=list(exception.condition());
            return List{fields.at(1),fields.at(2),fields.at(3),fields.at(4)};
        }
        throw Error("invalid path accepted");
    };
    for (const auto& invalid:{"../outside.lxs","src/missing.lxs"})
        if (failure(original,invalid)!=failure(native,invalid))
            throw Error("checked read/clear diagnostic differs");
    const auto rebound_artifact=new_root/"build-asm/src/reader-only.lxs/form-2.lxc";
    write(rebound_artifact,"stale fixture");
    bool refused=false;
    try { (void)native.dispatch("rebound","src/reader-only.lxs",""); }
    catch (const ConditionError& exception) {
        const auto result=repr(exception.condition());
        refused=result.find("compiled operation requires its original host-forms binding")!=std::string::npos &&
                result.find("fake parser ran")==std::string::npos;
    }
    if (!refused || fs::exists(rebound_artifact))
        throw Error("replacement reader was not refused after the original clear");
    std::cout << "PASS: original parse-only profile reads without evaluation, matches failures, and clears only its own .lxc artifacts\n";
} catch (const std::exception& e) {
    std::cerr << e.what() << '\n';
    return 1;
}

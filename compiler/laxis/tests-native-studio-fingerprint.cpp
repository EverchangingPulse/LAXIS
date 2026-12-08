#include "ide_host.hpp"
#include "port-files.hpp"
#include <filesystem>
#include <fstream>
#include <iostream>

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
    const auto start=source.find("(defn ps-fingerprint "),end=source.find("\n(def",start);
    if (start==std::string::npos || end==std::string::npos) throw Error("missing original ps-fingerprint");
    const auto program="(def profile 'Debug)\n"+source.substr(start,end-start)+R"LAXIS(
(defn dispatch (event argument edited)
    (if (eq? event "release") (set profile 'Release) unit)
    (if (eq? event "fake-hash") (set host-content-id (fn (pieces) (error "fake hash ran"))) unit)
    (if (eq? event "fake-read") (set host-read (fn (path) (error "fake read ran"))) unit)
    (ps-fingerprint (read argument) (read edited)))
)LAXIS";
    const auto no_deps=[](const std::string&) -> HostLoadSource {throw Error("unexpected dependency");};
    const auto image=laxis::aot::compile_file("<entry>",{program,"ide/studio.lxs"},no_deps);
    const auto root=fs::path(argv[2]);
    if (!fs::create_directory(root)) throw Error("workspace already exists");
    const auto old_root=root/"stock",new_root=root/"native";
    IdeHost original(old_root,program),native(new_root,program,{},{},{},image);
    const auto write=[](const fs::path& path,const std::string& value) {
        fs::create_directories(path.parent_path());
        std::ofstream out(path); out << value;
        if (!out) throw Error("cannot create disposable fixture");
    };
    const auto manifest="projects/seed/seed.lxp"s, first="src/first.lxs"s,second="src/second.lxs"s;
    for (const auto& branch:{old_root,new_root}) {
        write(branch/manifest,"(project (name \"seed\"))");
        write(branch/first,"(def answer 42)\n");
        write(branch/second,"(+ 10 5)\n");
    }
    const auto record=[&](const std::string& path,const Value& files) -> List {return {path,Nil{},files,Nil{}};};
    const auto checked=[&](const std::string& event,const List& input,const Value& previous) {
        const auto old=original.dispatch(event,repr(input),repr(previous));
        const auto now=native.dispatch(event,repr(input),repr(previous));
        if (old!=now || !std::holds_alternative<Text>(now.data))
            throw Error("fingerprint mismatch: "+repr(old)+" vs "+repr(now));
        return now;
    };
    const auto ordered=record(manifest,List{first,second});
    const auto initial=checked("fingerprint",ordered,Nil{});
    if (initial==checked("fingerprint",record(manifest,List{second,first}),Nil{}) ||
        initial==checked("fingerprint",ordered,List{"prior-1"s,"prior-2"s}) ||
        initial==checked("fingerprint",record(manifest,Nil{}),Nil{}))
        throw Error("fingerprint omitted source order, source list, or prior records");
    if (checked("fingerprint",ordered,List{"prior-1"s,"prior-2"s})==
        checked("fingerprint",ordered,List{"prior-2"s,"prior-1"s}))
        throw Error("fingerprint reordered preceding fingerprints");
    if (initial==checked("release",ordered,Nil{})) throw Error("fingerprint omitted build profile");
    const auto before_content=checked("fingerprint",ordered,Nil{});
    for (const auto& branch:{old_root,new_root}) write(branch/second,"(+ 10 6)\n");
    if (before_content==checked("fingerprint",ordered,Nil{}))
        throw Error("fingerprint did not use live file contents");
    const auto failure=[](IdeHost& ide,const std::string& event,const List& input) -> List {
        try { (void)ide.dispatch(event,repr(input),"nil"); }
        catch (const ConditionError& exception) {
            const auto fields=list(exception.condition());
            return {fields.at(1),fields.at(2),fields.at(3),fields.at(4)};
        }
        throw Error("invalid fingerprint request was accepted");
    };
    for (const auto& input:{record("projects/missing/missing.lxp",List{first}),
                            record(manifest,List{"src/missing.lxs"s,first}),
                            record(manifest,List{"../outside.lxs"s}),record(manifest,std::int64_t{71})}) {
        const auto old=failure(original,"fingerprint",input),now=failure(native,"fingerprint",input);
        if (old!=now) throw Error("fingerprint diagnostic differs: "+repr(old)+" vs "+repr(now));
    }
    const auto read_guard=repr(failure(native,"fake-read",ordered));
    if (read_guard.find("compiled operation requires its original host-read binding")==std::string::npos ||
        read_guard.find("fake read ran")!=std::string::npos)
        throw Error("noncanonical read replaced the checked reader");
    const auto hash_guard=repr(failure(native,"fake-hash",record("projects/missing/missing.lxp",List{first})));
    if (hash_guard.find("compiled operation requires its original host-content-id binding")==std::string::npos ||
        hash_guard.find("fake hash ran")!=std::string::npos)
        throw Error("hash authentication did not precede the manifest read");
    for (const auto& branch:{old_root,new_root})
        if (read(branch/first)!="(def answer 42)\n" || read(branch/second)!="(+ 10 6)\n" ||
            fs::exists(branch/"build-asm"))
            throw Error("fingerprinting changed project sources or wrote an artifact");
    std::cout << "PASS: exact Studio fingerprint uses live guarded reads, original order, and canonical callbacks\n";
} catch (const std::exception& e) {
    std::cerr << e.what() << '\n';
    return 1;
}

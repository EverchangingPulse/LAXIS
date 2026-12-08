#include "ide_host.hpp"
#include "port-files.hpp"
#include <algorithm>
#include <filesystem>
#include <fstream>
#include <iostream>

int main(int argc,char** argv) try {
    using namespace lisp;
    using namespace std::string_literals;
    namespace fs=std::filesystem;
    if (argc!=4) throw Error("pass original studio.lxs, sequence.lxs and disposable workspace");
    const auto read=[](const fs::path& path) {
        std::ifstream input(path,std::ios::binary);
        if (!input) throw Error("cannot read "+path.string());
        return std::string(std::istreambuf_iterator<char>{input},{});
    };
    const auto source=read(argv[1]);
    const auto exact=[](const std::string& bytes,const std::string& prefix) {
        const auto start=bytes.find(prefix),end=bytes.find("\n(def",start);
        if (start==std::string::npos || end==std::string::npos) throw Error("missing original "+prefix);
        return bytes.substr(start,end-start)+"\n";
    };
    auto program=exact(read(argv[2]),"(defn sequence-all? ");
    std::vector<std::pair<std::size_t,std::string>> definitions;
    for (const auto* prefix:{"(defn assembly-form ","(defn assembly-file-with-prelude ","(defn build-report-file ",
         "(defn bootstrap-compile ","(defn ps-field ","(def profile ","(defn ps-mode ","(defn ps-fingerprint ",
         "(defn ps-parse-source ","(defn ps-build-source ","(defn ps-build-sources ","(defn ps-build-prelude ",
         "(defn kit-line ","(defn kit-progress ","(defn kit-record-result ","(defn ps-build-records ","(defn ps-unique "})
        definitions.emplace_back(source.find(prefix),exact(source,prefix));
    std::sort(definitions.begin(),definitions.end());
    for (const auto& entry:definitions) program+=entry.second;
    program+=R"LAXIS(
(defn dispatch (event argument edited)
    (if (eq? event "release") (set profile 'Release) unit)
    (ps-build-records (read argument) nil false "begin\n" 0 0))
)LAXIS";
    const auto no_deps=[](const std::string&) -> HostLoadSource {throw Error("unexpected dependency");};
    const auto artifact=laxis::aot::compile_file("<entry>",{program,"ide/studio.lxs"},no_deps);
    const auto root=fs::path(argv[3]);
    if (!fs::create_directory(root)) throw Error("workspace already exists");
    const auto stock_root=root/"stock",native_root=root/"native";
    std::vector<std::string> stock_progress,native_progress;
    IdeHost original(stock_root,program,{},[&](const std::string& p){stock_progress.push_back(p);});
    IdeHost native(native_root,program,{},[&](const std::string& p){native_progress.push_back(p);},{},artifact);

    const auto write=[](const fs::path& path,const std::string& value) {
        fs::create_directories(path.parent_path());
        std::ofstream out(path); out << value;
        if (!out) throw Error("cannot create disposable fixture");
    };
    const auto a="modules/alpha/alpha.lxd"s,b="modules/beta/beta.lxd"s,
               pa="src/alpha.lxs"s,pb="src/beta.lxs"s;
    const auto doc=read_one("(module (profiles ((Debug mixed) (Release interpreted))))");
    const Value ra(List{a,doc,List{pa},Nil{}}),rb(List{b,doc,List{pb},List{Value(List{a,"1.0.0"s})}});
    const auto sibling="build-asm/src/unrelated.lxs/form-1.lxc"s;
    for (const auto& branch:{stock_root,native_root}) {
        write(branch/a,"(lxd (kind module) (name \"alpha\") (payload (module)))");
        write(branch/b,"(lxd (kind module) (name \"beta\") (payload (module)))");
        write(branch/pa,"(defmacro plus-one (n) `(+ ,n 1))\n(+ 6 7)");
        write(branch/pb,"(plus-one 41)");
        write(branch/sibling,"preserve");
    }
    const auto run=[&](const std::string& event,const Value& records) {
        stock_progress.clear(); native_progress.clear();
        const auto old=original.dispatch(event,repr(records),""),now=native.dispatch(event,repr(records),"");
        if (old!=now || stock_progress!=native_progress)
            throw Error("build records differ: "+repr(old)+" vs "+repr(now));
        return list(now);
    };
    if (run("build",Nil{})!=List{true,"begin\n"s,std::int64_t{0},std::int64_t{0}} || !native_progress.empty())
        throw Error("empty record sequence made a callback");
    const auto result=run("build",List{ra,rb});
    if (result.size()!=4 || result[0]!=Value(true) ||
        result[2]!=Value(std::int64_t{2}) || result[3]!=Value(std::int64_t{2}) ||
        repr(result[1]).find("PROGRESS 2/2")==std::string::npos)
        throw Error("build records did not accumulate report and counts: "+repr(result));
    std::vector<std::string> module_order;
    for (const auto& line:native_progress) if (line.starts_with("LIVE PHASE MODULE ")) module_order.push_back(line);
    if (module_order!=std::vector<std::string>{"LIVE PHASE MODULE "+a+"\n","LIVE PHASE MODULE "+b+"\n"})
        throw Error("build records changed dependency order");
    for (const auto& [path,constant]:{std::pair{pa,13},std::pair{pb,42}}) {
        const auto output="build-asm/"+path+"/form-1.lxc";
        const auto bytes=read(native_root/output);
        if (bytes!=read(stock_root/output) || bytes.find("#"+std::to_string(constant))==std::string::npos)
            throw Error("build records did not stage native dependency output: "+path);
    }

    const auto rejected=[](IdeHost& ide,const Value& records) -> List {
        try { (void)ide.dispatch("build",repr(records),""); }
        catch (const ConditionError& exception) {
            const auto fields=list(exception.condition());
            return {fields.at(1),fields.at(2),fields.at(3),fields.at(4)};
        }
        throw Error("missing dependency stamp was accepted");
    };
    stock_progress.clear(); native_progress.clear();
    if (rejected(original,List{rb})!=rejected(native,List{rb}) || stock_progress!=native_progress ||
        native_progress!=std::vector<std::string>{"LIVE PHASE MODULE "+b+"\n"})
        throw Error("missing dependency stamp did not precede fingerprinting");
    const auto parsed=run("release",List{ra,rb});
    if (parsed.size()!=4 || parsed[0]!=Value(false) || parsed[2]!=Value(std::int64_t{1}) ||
        repr(parsed[1]).find("Interpreter only (profile)")==std::string::npos ||
        std::find(native_progress.begin(),native_progress.end(),"LIVE PHASE MODULE "+b+"\n")!=native_progress.end())
        throw Error("parse-only failure did not stop the original traversal");
    for (const auto& branch:{stock_root,native_root})
        if (fs::exists(branch/"build-asm"/pa) ||
            !fs::is_regular_file(branch/"build-asm"/pb/"form-1.lxc") || read(branch/sibling)!="preserve")
            throw Error("failed record altered sibling or prior unrelated outputs");
    std::cout << "PASS: exact Studio build records match dependency order, live fingerprints, progress, counts and guarded native output\n";
} catch (const std::exception& e) {
    std::cerr << e.what() << '\n';
    return 1;
}

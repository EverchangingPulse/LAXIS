#include "ide_host.hpp"
#include "port-files.hpp"
#include <filesystem>
#include <fstream>
#include <iostream>

int main(int argc,char** argv) try {
    using namespace lisp;
    using namespace std::string_literals;
    namespace fs=std::filesystem;
    if (argc!=4) throw Error("pass original sequence.lxs, studio.lxs and disposable workspace");
    const auto read=[](const fs::path& path) {
        std::ifstream input(path,std::ios::binary);
        if (!input) throw Error("cannot read "+path.string());
        return std::string(std::istreambuf_iterator<char>{input},{});
    };
    const auto exact=[](const std::string& source,const std::string& name) {
        const auto begin=source.find("(defn "+name+" "),end=source.find("\n(def",begin);
        if (begin==std::string::npos || end==std::string::npos) throw Error("missing "+name);
        return source.substr(begin,end-begin)+"\n";
    };
    const auto studio=read(argv[2]);
    auto program=exact(read(argv[1]),"sequence-all?");
    for (const auto* name:{"kit-line","bootstrap-compile","assembly-form","assembly-file-with-prelude",
                           "assembly-file","build-report-file","build-files"})
        program+=exact(studio,name);
    program+=R"LAXIS(
(def output "")
(def status "")
(def panel "")
(defn dispatch (event argument edited)
    unit
    (build-files (read edited))
    (list output status panel))
)LAXIS";
    const auto no_deps=[](const std::string&) -> HostLoadSource {throw Error("unexpected dependency");};
    const auto image=laxis::aot::compile_file("<entry>",{program,"ide/studio.lxs"},no_deps);
    const auto root=fs::path(argv[3]);
    if (!fs::create_directory(root)) throw Error("workspace already exists");
    const auto stock_root=root/"stock",native_root=root/"native";
    std::vector<std::string> stock_progress,native_progress;
    IdeHost original(stock_root,program,{},[&](const std::string& text){stock_progress.push_back(text);});
    IdeHost native(native_root,program,{},[&](const std::string& text){native_progress.push_back(text);},{},image);
    const auto first="src/first.lxs"s,second="src/second.lxs"s,broken="src/broken.lxs"s;
    for (const auto& branch:{stock_root,native_root}) {
        fs::create_directories(branch/"src");
        for (const auto& [relative,source]:std::vector<std::pair<std::string,std::string>>{
                {first,"(+ 10 12)"},{second,"(+ 6 7)"},{broken,"(+ 8 9"}}) {
            std::ofstream out(branch/relative);
            out << source;
            if (!out) throw Error("cannot write disposable source");
        }
    }
    const auto run=[&](const List& paths,const std::string& status) {
        const auto input=repr(Value(paths));
        stock_progress.clear(); native_progress.clear();
        const auto before=original.dispatch("build","",input),after=native.dispatch("build","",input);
        if (before!=after || list(after).at(1)!=Value(status) ||
            list(after).at(2)!=Value("Output"s) || stock_progress!=native_progress)
            throw Error("build-files state or progress differs: "+repr(before)+" vs "+repr(after));
        return after;
    };
    (void)run({},"No source files selected");
    if (!native_progress.empty()) throw Error("empty source list invoked file callbacks");
    const auto passed=run({first,second},"Processed 2 source files");
    const auto output=repr(car(passed));
    if (output.find("PASS "+first)==std::string::npos ||
        output.find("PASS "+first)>=output.find("PASS "+second) || native_progress.size()!=8 ||
        native_progress.front()!="LIVE PHASE CLEAR ARTIFACTS "+first+"\n" ||
        native_progress.back()!="LIVE PHASE ASSEMBLY "+second+" form 1\n")
        throw Error("build-files reordered the source list or report");
    for (const auto& name:{first,second}) {
        const auto out="build-asm/"+name+"/form-1.lxc";
        const auto stock=read(stock_root/out),actual=read(native_root/out);
        if (stock!=actual || actual.find("\nlisp_entry:\n")==std::string::npos)
            throw Error("native artifact differs for "+name);
    }
    const auto failed=run({broken},"Native build incomplete");
    if (repr(car(failed)).find("FAIL "+broken)==std::string::npos ||
        fs::exists(native_root/("build-asm/"+broken)))
        throw Error("malformed file produced assembly or no failure");
    const auto failure=[](IdeHost& ide) -> Value {
        try { (void)ide.dispatch("build","","(\"../outside.lxs\")"); }
        catch (const ConditionError& exception) {
            const auto fields=list(exception.condition());
            return List{fields.at(1),fields.at(2),fields.at(3),fields.at(4)};
        }
        throw Error("unsafe build path did not signal");
    };
    const auto before=failure(original),after=failure(native);
    if (before!=after) throw Error("unsafe build error differs: "+repr(before)+" vs "+repr(after));
    std::cout << "PASS: original build-files state, ordered files and native output, malformed input and guarded path\n";
} catch (const std::exception& error) {
    std::cerr << error.what() << '\n';
    return 1;
}

#include "ide_host.hpp"
#include "port-files.hpp"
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
    const auto studio=read(argv[1]);
    const auto exact=[](const std::string& source,const std::string& name) {
        const auto begin=source.find("(defn "+name+" ");
        const auto end=source.find("\n(def",begin);
        if (begin==std::string::npos || end==std::string::npos)
            throw Error("missing original function: "+name);
        return source.substr(begin,end-begin)+"\n";
    };
    auto program=exact(read(argv[2]),"sequence-all?");
    for (const auto* name:{"kit-line","bootstrap-compile","assembly-form","assembly-file-with-prelude",
                           "build-report-file","ps-parse-source","ps-build-source","ps-build-sources","ps-unique"})
        program+=exact(studio,name);
    program+=R"LAXIS(
(defn dispatch (event argument edited)
    unit
    (if (eq? event "empty")
        (ps-build-sources nil "unused-key" false 'mixed '("src/missing-prelude.lxs"))
        (if (eq? event "bounds")
            (ps-build-sources 71 "unused-key" false 'mixed '("src/missing-prelude.lxs"))
            (if (eq? event "parse")
                (ps-build-sources (list argument edited) "unused-key" false 'interpreted '("src/unnecessary-prelude.lxs"))
                (ps-build-sources (list argument edited) "unused-key" false 'mixed
                    (if (eq? event "duplicate") '("src/seed.lxs" "src/seed.lxs") '("src/seed.lxs")))))))
)LAXIS";
    const auto no_deps=[](const std::string&) -> HostLoadSource {throw Error("unexpected dependency");};
    const auto image=laxis::aot::compile_file("<entry>",{program,"ide/studio.lxs"},no_deps);
    if (image.find("!laxis-prepared-ir!")!=std::string::npos)
        throw Error("native build unexpectedly has prepared literal results");
    const auto root=fs::path(argv[3]);
    if (!fs::create_directory(root)) throw Error("workspace already exists");
    const auto candidate=root/"candidate",reference=root/"reference";
    std::vector<std::string> stock_progress,native_progress;
    IdeHost stock(reference,program,{},[&](const std::string& line){stock_progress.push_back(line);});
    IdeHost native(candidate,program,{},[&](const std::string& line){native_progress.push_back(line);},{},image);
    const auto write=[](const fs::path& path,const std::string& text) {
        fs::create_directories(path.parent_path());
        std::ofstream output(path);
        output << text;
        if (!output) throw Error("cannot write fixture");
    };
    const auto seed="src/seed.lxs"s,provider="src/provider.lxs"s,consumer="src/consumer.lxs"s;
    const auto sibling="build-asm/src/sibling.lxs/form-1.lxc"s;
    for (const auto& branch:{reference,candidate}) {
        write(branch/seed,"(defmacro from-initial (n) `(+ ,n 6))");
        write(branch/provider,"(defmacro from-prior (n) `(+ ,n 8))\n(from-initial 10)");
        write(branch/consumer,"(from-prior 27)");
        write(branch/sibling,"preserve");
    }
    const auto run=[&](const std::string& mode) {
        stock_progress.clear(); native_progress.clear();
        const auto before=stock.dispatch(mode,provider,consumer),after=native.dispatch(mode,provider,consumer);
        if (before!=after || stock_progress!=native_progress)
            throw Error("source sequence report or progress differs: "+repr(before)+" vs "+repr(after));
        return after;
    };
    if (!list(run("empty")).empty() || !native_progress.empty())
        throw Error("empty source list attempted a callback");
    const auto rejected_bounds=[&](IdeHost& ide) -> List {
        try { (void)ide.dispatch("bounds","",""); }
        catch (const ConditionError& exception) {
            const auto fields=list(exception.condition());
            return {fields.at(1),fields.at(2),fields.at(3),fields.at(4)};
        }
        throw Error("non-list paths were accepted");
    };
    native_progress.clear(); stock_progress.clear();
    if (rejected_bounds(stock)!=rejected_bounds(native) || !stock_progress.empty() || !native_progress.empty())
        throw Error("path-list validation did not precede the build callback");

    const auto rows=list(run("mixed"));
    if (rows.size()!=2 || !truth(list(rows[0])[0]) || !truth(list(rows[1])[0]))
        throw Error("two supported native source steps did not match: "+repr(rows));
    std::vector<std::string> source_progress;
    for (const auto& line:native_progress)
        if (line.starts_with("LIVE PHASE SOURCE ")) source_progress.push_back(line);
    if (source_progress!=std::vector<std::string>{"LIVE PHASE SOURCE "+provider+"\n","LIVE PHASE SOURCE "+consumer+"\n"})
        throw Error("source callbacks were not in original order");
    for (const auto& [source,constant]:{std::pair{provider,16},std::pair{consumer,35}}) {
        const auto file="build-asm/"+source+"/form-1.lxc";
        const auto assembly=read(candidate/file);
        if (assembly!=read(reference/file) || assembly.find("#"+std::to_string(constant))==std::string::npos)
            throw Error("assembly did not use initial then previous source templates: "+source);
    }
    // The original forwards the initial prelude as-is. The narrow preview deliberately
    // refuses duplicates, but the second call must see the deduplicated accumulated list.
    stock_progress.clear(); native_progress.clear();
    const auto stock_macro=list(stock.dispatch("duplicate",provider,consumer));
    const auto native_macro=list(native.dispatch("duplicate",provider,consumer));
    if (stock_macro.size()!=2 || native_macro.size()!=2 || !truth(list(stock_macro[0])[0]) ||
        truth(list(native_macro[0])[0]) || !truth(list(native_macro[1])[0]) ||
        stock_macro[1]!=native_macro[1] ||
        repr(native_macro[0]).find("Unsupported independent Studio prelude form")==std::string::npos ||
        fs::exists(candidate/"build-asm"/provider))
        throw Error("bounded duplicate refusal or subsequent prelude deduplication changed");
    const auto accumulated="build-asm/"+consumer+"/form-1.lxc";
    if (read(candidate/accumulated)!=read(reference/accumulated) ||
        read(candidate/accumulated).find("#35")==std::string::npos)
        throw Error("the following source did not receive the previous source's macro");
    const auto parsed=list(run("parse"));
    if (parsed.size()!=2 || truth(list(parsed[0])[0]) || truth(list(parsed[1])[0]) ||
        repr(parsed).find("Interpreter only (profile)")==std::string::npos ||
        native_progress!=source_progress)
        throw Error("explicit parse-only profile ran a compiler callback or changed its reports");
    for (const auto& branch:{reference,candidate})
        if (fs::exists(branch/"build-asm"/provider) || fs::exists(branch/"build-asm"/consumer) ||
            read(branch/sibling)!="preserve")
            throw Error("parse-only profile did not preserve sibling isolation");
    std::cout << "PASS: original source sequence preserves ordered prelude, guarded bounds and sibling isolation in explicit modes\n";
} catch (const std::exception& error) {
    std::cerr << error.what() << '\n';
    return 1;
}

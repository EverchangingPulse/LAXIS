#include "ide_host.hpp"
#include "port-files.hpp"
#include <filesystem>
#include <fstream>
#include <iostream>

int main(int argc,char** argv) try {
    using namespace lisp;
    using namespace std::string_literals;
    namespace fs=std::filesystem;
    if (argc!=5) throw Error("pass original studio.lxs, sequence.lxs, disposable workspace and agent-task.lxs");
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
    if (exact(studio,"kit-file-task")!=exact(read(argv[4]),"kit-file-task"))
        throw Error("bundled and standalone file-task definitions differ");
    auto program=exact(read(argv[2]),"sequence-all?");
    program+=R"LAXIS((def project "demo")
(def project-prefix "projects/demo/")
)LAXIS";
    for (const auto* name:{"kit-line","bootstrap-compile","assembly-form","assembly-file-with-prelude","assembly-file",
                           "build-report-file","ps-parse-source","ps-build-source","member?","project-files",
                           "project-path","kit-progress","kit-file-task"})
        program+=exact(studio,name);
    program+=R"LAXIS(
(defn dispatch (event argument edited)
    unit
    (if (eq? event "kit-file") (kit-file-task argument)
    (if (eq? event "prelude") (assembly-file-with-prelude argument (read edited))
        (if (eq? event "build-source")
            (ps-build-source argument "unused-key" true 'mixed (read edited))
            (if (eq? event "parse-source") (ps-build-source argument "unused-key" false 'interpreted nil)
                (assembly-file argument))))))
)LAXIS";
    const auto no_deps=[](const std::string&) -> HostLoadSource {throw Error("unexpected dependency");};
    const auto image=laxis::aot::compile_file("<entry>",{program,"ide/studio.lxs"},no_deps);
    if (image.find("!laxis-prepared-ir!")!=std::string::npos)
        throw Error("native file build unexpectedly has prepared literal results");
    const auto root=fs::path(argv[3]);
    if (!fs::create_directory(root)) throw Error("workspace already exists");
    IdeHost original_studio(root/"full-studio",studio);
    const auto seeded=read(root/"full-studio/src/native.lxs");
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
    const auto main="projects/demo/src/example.lxs"s;
    const auto plain="projects/demo/src/plain.lxs"s;
    const auto malformed="projects/demo/src/malformed.lxs"s;
    for (const auto& branch:{reference,candidate}) {
        write(branch/"src/native.lxs",seeded);
        write(branch/"src/provider.lxs","(defmacro shift (n) `(+ ,n 6))\n(error \"runtime initializer executed\")");
        write(branch/main,"(shift 11)\n(+ 6 7)");
        write(branch/plain,"(+ 10 12)\n(+ 2 3)");
        write(branch/malformed,"(+ 6 7");
        write(branch/("build-asm/"+main+"/form-9.lxc"),"obsolete");
    }
    const auto compare_build=[&](const std::string& event,const std::string& path,const std::string& prelude,
                                  int first,int second) {
        stock_progress.clear(); native_progress.clear();
        const auto before=stock.dispatch(event,path,prelude),after=native.dispatch(event,path,prelude);
        if (before!=after) throw Error("file build response differs: "+repr(before)+" vs "+repr(after));
        const auto prefix="build-asm/"+path+"/form-";
        if (after!=Value(List{path,true,List{List{true,prefix+"1.lxc"},List{true,prefix+"2.lxc"}},std::int64_t{0}}))
            throw Error("unexpected file build response: "+repr(after));
        for (const auto& [index,constant]:{std::pair{1,first},std::pair{2,second}}) {
            const auto file=prefix+std::to_string(index)+".lxc";
            const auto expected=read(reference/file),actual=read(candidate/file);
            if (expected!=actual || actual.find("\nlisp_entry:\n")==std::string::npos ||
                actual.find("#"+std::to_string(constant))==std::string::npos)
                throw Error("generated file differs: "+file);
        }
        const std::vector<std::string> expected_progress{
            "LIVE PHASE CLEAR ARTIFACTS "+path+"\n","LIVE PHASE READ COMPILER SOURCES "+path+"\n",
            "LIVE PHASE EXPAND MACROS "+path+"\n","LIVE PHASE ASSEMBLY "+path+" form 1\n",
            "LIVE PHASE ASSEMBLY "+path+" form 2\n"};
        if (stock_progress!=expected_progress || native_progress!=expected_progress)
            throw Error("file build progress or callback order differs");
    };
    compare_build("prelude",main,"(\"src/native.lxs\" \"src/provider.lxs\")",17,13);
    if (fs::exists(candidate/("build-asm/"+main+"/form-9.lxc")))
        throw Error("stale disposable file was left after guarded cleanup");
    compare_build("wrapper",plain,"",22,5);

    stock_progress.clear(); native_progress.clear();
    const auto before=stock.dispatch("wrapper",malformed,""),after=native.dispatch("wrapper",malformed,"");
    if (before!=after || truth(list(after).at(1)) || stock_progress!=native_progress ||
        fs::exists(candidate/("build-asm/"+malformed)))
        throw Error("malformed file behavior differs: "+repr(before)+" vs "+repr(after));
    const auto compare_source=[&](const std::string& mode,const std::string& path,const std::string& prelude,bool accepted) {
        stock_progress.clear(); native_progress.clear();
        const auto before=stock.dispatch(mode,path,prelude),after=native.dispatch(mode,path,prelude);
        if (before!=after || list(after).size()!=3 ||
            list(after)[0]!=Value(accepted) || list(after)[2]!=Value(std::int64_t{1}) ||
            native_progress!=stock_progress || native_progress.empty() ||
            native_progress.front()!="LIVE PHASE SOURCE "+path+"\n")
            throw Error("named source step differs: "+repr(before)+" vs "+repr(after));
        return repr(after);
    };
    const auto compiled=compare_source("build-source",main,"(\"src/native.lxs\" \"src/provider.lxs\")",true);
    if (compiled.find("PASS ")==std::string::npos || native_progress.size()!=6)
        throw Error("original source success report or progress order changed");
    for (const auto& [index,constant]:{std::pair{1,17},std::pair{2,13}}) {
        const auto file="build-asm/"+main+"/form-"+std::to_string(index)+".lxc";
        const auto bytes=read(candidate/file);
        if (bytes!=read(reference/file) || bytes.find("\nlisp_entry:\n")==std::string::npos ||
            bytes.find("#"+std::to_string(constant))==std::string::npos)
            throw Error("named source step did not deliver original native assembly");
    }
    const auto malformed_report=compare_source("build-source",malformed,"()",false);
    if (malformed_report.find("FAIL")==std::string::npos || fs::exists(candidate/("build-asm/"+malformed)))
        throw Error("named source step wrote assembly for malformed input");
    const auto parsed_report=compare_source("parse-source",plain,"",false);
    if (parsed_report.find("Native compilation incomplete")==std::string::npos ||
        parsed_report.find("Interpreter only (profile)")==std::string::npos ||
        fs::exists(candidate/("build-asm/"+plain)) || native_progress.size()!=1)
        throw Error("explicit parse-only profile tried to compile or changed its report");
    compare_build("wrapper",plain,"",22,5); // Restore the sibling fixture checked below.

    const auto failure=[](IdeHost& ide,const std::string& event,const std::string& target,const std::string& prelude) -> Value {
        try { (void)ide.dispatch(event,target,prelude); }
        catch (const ConditionError& exception) {
            const auto fields=list(exception.condition());
            return List{fields.at(1),fields.at(2),fields.at(3),fields.at(4)};
        }
        throw Error("invalid file build did not signal");
    };
    for (const auto& [event,path,prelude]:std::vector<std::array<std::string,3>>{
            {"wrapper","../outside.lxs",""},{"prelude",main,"(\"missing.lxs\")"}}) {
        const auto orig=failure(stock,event,path,prelude),now=failure(native,event,path,prelude);
        if (orig!=now) throw Error("file guard differs: "+repr(orig)+" vs "+repr(now));
    }
    for (const auto& branch:{reference,candidate}) {
        if (fs::exists(branch/("build-asm/"+main)) ||
            read(branch/"src/native.lxs")!=seeded ||
            !fs::is_regular_file(branch/("build-asm/"+plain+"/form-1.lxc")))
            throw Error("the missing prelude did not preserve the original cleanup and isolation");
    }
    const auto kit_supported="projects/demo/src/kit-file.lxs"s,kit_bad="projects/demo/src/kit-bad.lxs"s;
    for (const auto& branch:{reference,candidate}) {
        write(branch/kit_supported,"(+ 10 40)");
        write(branch/kit_bad,"(+ 10 40");
        write(branch/"projects/demo/src/kit-file.lisp","(+ 999 1)");
        write(branch/"projects/demo/src/kit-file.lxd","(+ 777 1)");
    }
    const auto kit=[&](const std::string& path,bool ok,const std::string& detail) {
        stock_progress.clear(); native_progress.clear();
        const auto old=stock.dispatch("kit-file",path,""),now=native.dispatch("kit-file",path,"");
        if (old!=now || list(now).at(0)!=Value(ok) || repr(now).find(detail)==std::string::npos ||
            stock_progress!=native_progress)
            throw Error("kit-file-task report or progress differs: "+repr(old)+" vs "+repr(now));
    };
    kit("src/missing.lxs",false,"FAIL Source file not found");
    if (!native_progress.empty()) throw Error("missing source triggered writes or progress");
    for (const auto* path:{"src/kit-file.lisp","src/kit-file.lxd","../outside.lxs"}) {
        kit(path,false,"FAIL Source file not found");
        if (!native_progress.empty()) throw Error("invalid file task tried to compile");
    }
    for (const auto& branch:{reference,candidate}) {
        if (read(branch/"projects/demo/src/kit-file.lisp")!="(+ 999 1)" ||
            fs::exists(branch/"build-asm/projects/demo/src/kit-file.lisp") ||
            fs::exists(branch/"build-asm/projects/demo/src/kit-file.lxd"))
            throw Error("non-source file was changed or compiled");
    }
    kit("src/kit-file.lxs",true,"PASS BUILD FILE");
    const auto kit_output="build-asm/"+kit_supported+"/form-1.lxc";
    if (read(candidate/kit_output)!=read(reference/kit_output) || read(candidate/kit_output).find("#50")==std::string::npos)
        throw Error("kit-file-task did not emit equivalent native assembly");
    kit("src/kit-bad.lxs",false,"FAIL BUILD FILE");
    if (fs::exists(candidate/("build-asm/"+kit_bad)) || !fs::exists(candidate/kit_output))
        throw Error("failed kit-file-task altered unrelated artifacts");
    std::cout << "PASS: original file wrapper and prelude callbacks, ascending assembly writes, named file build reporting, kit-file-task and guarded errors\n";
} catch (const std::exception& error) {
    std::cerr << error.what() << '\n';
    return 1;
}

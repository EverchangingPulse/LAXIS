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
    if (argc!=5) throw Error("pass original studio.lxs, sequence.lxs, disposable workspace and agent-task.lxs");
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
    for (const auto* prefix:{"(defn member? ","(defn assembly-form ","(defn assembly-file-with-prelude ",
        "(defn assembly-file ","(defn project-path ","(defn build-files ","(defn build-module ","(defn build-report-file ","(defn bootstrap-compile ","(defn lxd-read ","(defn ps-field ",
        "(defn ps-module-relative-path ","(defn ps-module-path ","(defn ps-project-paths-in ","(defn ps-key ","(def ps-keys ",
        "(defn ps-valid-fields? ","(defn ps-valid-dep? ","(defn ps-valid-version? ","(defn ps-source-name? ",
        "(defn ps-profile? ","(defn ps-all? ","(defn ps-module-name ","(defn ps-valid-doc? ",
        "(defn ps-read-in ","(defn ps-owner-prefix ","(defn ps-listed-sources-in ",
        "(defn ps-entry-path ","(defn ps-source-paths-in ","(defn ps-deps-in ","(defn ps-record-in ",
        "(defn ps-order-deps-in ","(defn ps-visit-in ","(defn ps-plan ","(def profile ","(defn ps-mode ",
        "(defn ps-fingerprint ","(defn ps-parse-source ","(defn ps-build-source ","(defn ps-build-sources ",
        "(defn ps-build-prelude ","(defn kit-line ","(defn kit-progress ","(defn kit-total ",
        "(defn kit-record-result ","(defn ps-build-records ","(defn ps-build ","(defn ps-workspace-read ","(defn ps-build-solution ","(defn ps-unique ","(defn kit-clean-task ","(defn ps-clean ","(defn ps-cache-path ","(defn ps-root "})
        definitions.emplace_back(source.find(prefix),exact(source,prefix));
    std::sort(definitions.begin(),definitions.end());
    // Original independent globals; trimmed so unrelated following top-level data is not included.
    for (const auto* declaration:{R"LAXIS((def project ""))LAXIS",R"LAXIS((def project-prefix ""))LAXIS",R"LAXIS((def panel "Console"))LAXIS",
         "(def bottom-visible true)",R"LAXIS((def output "LAXIS Studio | Ready\n"))LAXIS",
         R"LAXIS((def status "Ready"))LAXIS"}) {
        const auto pos=source.find(declaration);
        if (pos==std::string::npos) throw Error("missing original build state declaration");
        program+=std::string(declaration)+"\n";
    }
    for (const auto& entry:definitions) program+=entry.second;
    program+=R"LAXIS(
(defn dispatch (event argument edited)
    (if (eq? event "release") (set profile 'Release) unit)
    (if (eq? event "workspace") (do (set profile 'Debug) (ps-build-solution)) unit)
    (if (eq? event "clean-default") (do (set project "demo") (set project-prefix "projects/demo/")) unit)
    (if (eq? event "workspace") (list output status panel bottom-visible)
      (if (if (eq? event "clean") true (eq? event "clean-default")) (kit-clean-task argument)
        (let ((built (if (eq? event "module") (build-module argument) (ps-build argument false))))
            (list built output status panel bottom-visible)))))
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
    const auto manifest="projects/demo/demo.lxp"s,dep="projects/demo/modules/base/base.lxd"s;
    const auto begin="projects/demo/src/start.lxs"s,provider="projects/demo/src/lib/base.lxs"s;
    const auto sibling="build-asm/src/unrelated.lxs/form-1.lxc"s;
    for (const auto& branch:{stock_root,native_root}) {
        write(branch/manifest,R"LAXIS((project (name "demo") (version "1.0.0") (entry "src/start.lxs")
            (sources ("src/start.lxs")) (dependencies ()) (modules ("base")) (exports ())
            (profiles ((Debug mixed) (Release interpreted))) (tests ())))LAXIS");
        write(branch/dep,R"LAXIS((lxd (kind module) (name "base") (payload
            (module (name "base") (version "1.0.0") (entry "") (sources ("src/lib/base.lxs"))
                (dependencies ()) (exports ()) (profiles ((Debug mixed) (Release interpreted))) (tests ())))))LAXIS");
        write(branch/begin,"(plus-one 41)");
        write(branch/provider,"(defmacro plus-one (n) `(+ ,n 1))\n(+ 6 7)");
        write(branch/sibling,"preserve");
    }
    const auto run=[&](const std::string& event,const std::string& path,bool ok,std::string_view status) {
        stock_progress.clear(); native_progress.clear();
        const auto old=original.dispatch(event,path,""),now=native.dispatch(event,path,"");
        const auto fields=list(now);
        if (old!=now || stock_progress!=native_progress || fields.size()!=5 || fields[0]!=Value(ok) ||
            fields[2]!=Value(std::string(status)) || fields[3]!=Value("Output"s) || fields[4]!=Value(true))
            throw Error("build result, state or progress differs: "+repr(old)+" vs "+repr(now));
        return repr(fields[1]);
    };
    const auto rejected=run("build","projects/missing/missing.lxp",false,"Build rejected");
    if (rejected.find("Missing manifest")==std::string::npos ||
        native_progress!=std::vector<std::string>{"LIVE PHASE Resolve dependencies\n"})
        throw Error("plan rejection did not stop before build callbacks");
    const auto success=run("build",manifest,true,"Processed 2 source files; rebuilt 2");
    if (success.find("PASS BUILD")==std::string::npos || success.find("PROGRESS 2/2")==std::string::npos)
        throw Error("build did not publish its original success report");
    for (const auto& [path,constant]:{std::pair{provider,13},std::pair{begin,42}}) {
        const auto file="build-asm/"+path+"/form-1.lxc";
        const auto bytes=read(native_root/file);
        if (bytes!=read(stock_root/file) || bytes.find("#"+std::to_string(constant))==std::string::npos)
            throw Error("project did not build original native dependency output: "+path);
    }
    const auto run_module=[&](const std::string& name,const std::string& expected_status) {
        stock_progress.clear(); native_progress.clear();
        const auto old=original.dispatch("module",name,""),now=native.dispatch("module",name,"");
        if (old!=now || stock_progress!=native_progress || list(now)[2]!=Value(expected_status))
            throw Error("module result or status differs: "+repr(old)+" vs "+repr(now));
    };
    for (const auto& branch:{stock_root,native_root}) {
        write(branch/"src/lib/standalone.lxs","(+ 400 20)");
        write(branch/"src/lib/standalone.lisp","(+ 900 99)");
        write(branch/"src/lib/oldonly.lisp","(+ 900 99)");
        write(branch/"src/lib/preferred.lxs","(+ 900 99)");
        write(branch/"src/lib/selected.lxs","(+ 20 1)");
        write(branch/"modules/preferred/preferred.lxd",R"LAXIS((lxd (kind module) (name "preferred") (payload
            (module (name "preferred") (version "1.0.0") (entry "") (sources ("src/lib/selected.lxs"))
                (dependencies ()) (exports ()) (profiles ((Debug mixed) (Release interpreted))) (tests ())))))LAXIS");
    }
    run_module("../outside","Invalid module name");
    if (!native_progress.empty()) throw Error("invalid module started compilation");
    run_module("oldonly","Module not found");
    if (!native_progress.empty() || fs::exists(native_root/"build-asm/src/lib/oldonly.lisp"))
        throw Error("legacy module source was compiled");
    run_module("standalone","Processed 1 source files");
    const auto standalone="build-asm/src/lib/standalone.lxs/form-1.lxc";
    if (read(native_root/standalone)!=read(stock_root/standalone) ||
        read(native_root/standalone).find("#420")==std::string::npos ||
        fs::exists(native_root/"build-asm/src/lib/standalone.lisp") ||
        read(native_root/"src/lib/standalone.lisp")!="(+ 900 99)")
        throw Error("standalone module did not use only .lxs source");
    run_module("preferred","Processed 1 source files; rebuilt 1");
    const auto selected="build-asm/src/lib/selected.lxs/form-1.lxc";
    if (read(native_root/selected)!=read(stock_root/selected) ||
        read(native_root/selected).find("#21")==std::string::npos ||
        fs::exists(native_root/"build-asm/src/lib/preferred.lxs"))
        throw Error("module manifest did not take precedence over standalone source");

    const auto parsed=run("release",manifest,false,"Build failed");
    if (parsed.find("Interpreter only (profile)")==std::string::npos || parsed.find("FAIL BUILD")==std::string::npos)
        throw Error("explicit Release profile did not preserve original failure report");
    for (const auto& branch:{stock_root,native_root})
        if (fs::exists(branch/"build-asm"/provider) ||
            !fs::is_regular_file(branch/"build-asm"/begin/"form-1.lxc") ||
            read(branch/sibling)!="preserve")
            throw Error("failed project build altered unrelated or unvisited files");
    for (const auto& branch:{stock_root,native_root}) {
        for (const auto& path:{begin,provider}) {
            write(branch/"build-asm"/path/"form-1.lxc","disposable output");
            write(branch/"build-cache"/path/"stamp.lisp","legacy stays unchanged");
            write(branch/"build-cache"/path/"stamp.lxd","replace only on clean");
        }
    }
    const auto clean=[&](const std::string& event,const std::string& target) {
        stock_progress.clear(); native_progress.clear();
        const auto old=original.dispatch(event,target,""),now=native.dispatch(event,target,"");
        if (old!=now || stock_progress!=native_progress || !native_progress.empty())
            throw Error("explicit clean result differs: "+repr(old)+" vs "+repr(now));
        return now;
    };
    if (truth(list(clean("clean","projects/missing/missing.lxp")).at(0)))
        throw Error("invalid clean path accepted");
    for (const auto& branch:{stock_root,native_root})
        if (read(branch/"build-asm"/begin/"form-1.lxc")!="disposable output" ||
            read(branch/"build-cache"/begin/"stamp.lxd")!="replace only on clean")
            throw Error("rejected plan changed project outputs");
    if (clean("clean-default","")!=Value(List{true,"PASS Build artifacts cleaned\n"s}))
        throw Error("valid default named-project clean did not succeed");
    for (const auto& branch:{stock_root,native_root}) {
        for (const auto& path:{begin,provider})
            if (fs::exists(branch/"build-asm"/path) ||
                read(branch/"build-cache"/path/"stamp.lxd")!="" ||
                read(branch/"build-cache"/path/"stamp.lisp")!="legacy stays unchanged")
                throw Error("explicit clean missed an owned output or altered a legacy marker");
        if (read(branch/sibling)!="preserve") throw Error("explicit clean removed unrelated output");
    }
    const auto workspace=[&](const std::string& expected) {
        stock_progress.clear(); native_progress.clear();
        const auto old=original.dispatch("workspace","",""),now=native.dispatch("workspace","","");
        const auto fields=list(now);
        if (old!=now || stock_progress!=native_progress || fields.at(1)!=Value(expected))
            throw Error("workspace build state differs: "+repr(old)+" vs "+repr(now));
        return fields;
    };
    workspace("Workspace descriptor missing");
    if (!native_progress.empty()) throw Error("missing workspace entered builds");
    for (const auto& branch:{stock_root,native_root})
        write(branch/"team.lxw",R"((workspace (projects ())))");
    workspace("Workspace has no projects");
    if (!native_progress.empty()) throw Error("empty workspace entered builds");
    const auto second="projects/second/second.lxp"s, second_entry="projects/second/src/start.lxs"s;
    for (const auto& branch:{stock_root,native_root}) {
        write(branch/"team.lxw",R"((workspace (projects ("projects/demo/demo.lxp" "projects/second/second.lxp"))))");
        write(branch/second,R"((project (name "second") (version "1.0.0") (entry "src/start.lxs")
            (sources ("src/start.lxs")) (dependencies (("projects/demo/modules/base/base.lxd" "1.0.0")))
            (modules ()) (exports ()) (profiles ((Debug mixed) (Release interpreted))) (tests ())))");
        write(branch/second_entry,"(plus-one 20)");
    }
    const auto workspace_fields=workspace("Workspace built; processed 3 sources; rebuilt 3");
    if (workspace_fields.at(2)!=Value("Output"s) || workspace_fields.at(3)!=Value(true) ||
        repr(workspace_fields.at(0)).find("PASS WORKSPACE BUILD")==std::string::npos ||
        std::count(native_progress.begin(),native_progress.end(),"LIVE PHASE MODULE "+dep+"\n")!=1)
        throw Error("workspace build report, panel or deduplication differs");
    const auto second_artifact="build-asm/"+second_entry+"/form-1.lxc";
    if (read(native_root/second_artifact)!=read(stock_root/second_artifact) ||
        read(native_root/second_artifact).find("#21")==std::string::npos ||
        read(native_root/sibling)!="preserve")
        throw Error("workspace build did not emit the original consumer output");
    const auto report_definition=exact(source,"(defn kit-report-path ");
    if (report_definition!=exact(read(argv[4]),"(defn kit-report-path "))
        throw Error("bundled and standalone report path definitions diverged");
    const auto report_program=R"LAXIS((def project "")
)LAXIS"+report_definition+R"LAXIS(
(defn dispatch (event argument edited)
    (set project (read argument))
    (kit-report-path))
)LAXIS";
    const auto report_artifact=laxis::aot::compile_file("<entry>",{report_program,"ide/studio.lxs"},no_deps);
    IdeHost report_original(stock_root,report_program);
    IdeHost report_native(native_root,report_program,{},{},{},report_artifact);
    const auto legacy_report="build-cache/projects/dem_o-7/last-build.lisp"s;
    const auto fresh_report="build-cache/projects/dem_o-7/last-build.lxd"s;
    const auto report_value="(true \"PASS latest build\")"s;
    for (const auto& branch:{stock_root,native_root}) write(branch/legacy_report,"unchanged");
    for (const auto& [ide,branch]:{std::pair{&report_original,stock_root},std::pair{&report_native,native_root}}) {
        const auto path=ide->dispatch("report",repr(Value("dem_o-7"s)),"");
        if (path!=Value(fresh_report) || fs::exists(branch/fresh_report))
            throw Error("path resolver migrated the old report or returned its suffix");
        write(branch/fresh_report,report_value);
        if (read(branch/fresh_report)!=report_value || read(branch/legacy_report)!="unchanged")
            throw Error("fresh report lookup changed nonselected data");
        const auto boundary=std::string(40,'a');
        if (ide->dispatch("report",repr(Value(boundary)),"")!=Value("build-cache/projects/"+boundary+"/last-build.lxd"))
            throw Error("maximum-length named project not accepted");
    }
    const auto report_failure=[](IdeHost& ide,const Value& name) -> List {
        try {(void)ide.dispatch("report",repr(name),"");}
        catch (const ConditionError& exception) {
            const auto fields=list(exception.condition());
            return {fields.at(1),fields.at(2),fields.at(3),fields.at(4)};
        }
        throw Error("invalid report project accepted");
    };
    for (const auto& name:{Value(""s),Value("../outside"s),Value("a/b"s),Value(std::string(41,'a')),Value(std::int64_t{7})}) {
        const auto old=report_failure(report_original,name), now=report_failure(report_native,name);
        if (old!=now || (name!=Value(std::int64_t{7}) && repr(now).find("Select a named project")==std::string::npos))
            throw Error("project name diagnostic differs: "+repr(old)+" vs "+repr(now));
    }
    std::cout << "PASS: exact Studio project and module builds preserve reports, native output, manifest precedence, .lxs-only source selection and guarded .lxd reports and scoped project cleanup\n";
} catch (const std::exception& e) {
    std::cerr << e.what() << '\n';
    return 1;
}

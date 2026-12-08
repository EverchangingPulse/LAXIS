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
    if (argc!=4) throw Error("pass original sequence.lxs, studio.lxs and disposable workspace");
    const auto read=[](const fs::path& path) {
        std::ifstream input(path,std::ios::binary);
        if (!input) throw Error("cannot read "+path.string());
        return std::string(std::istreambuf_iterator<char>{input},{});
    };
    const auto exact=[](const std::string& source,const std::string& prefix) {
        const auto begin=source.find(prefix),end=source.find("\n(def",begin);
        if (begin==std::string::npos || end==std::string::npos) throw Error("missing "+prefix);
        return source.substr(begin,end-begin)+"\n";
    };
    const auto studio=read(argv[2]);
    auto program=exact(read(argv[1]),"(defn sequence-all? ");
    // Keep every selected definition in actual Studio order, including forward ps-unique references.
    std::vector<std::pair<std::size_t,std::string>> definitions;
    for (const auto* prefix:{"(defn member? ","(defn lxd-read ","(defn ps-field ",
                             "(defn ps-module-relative-path ","(defn ps-project-paths-in ",
                             "(defn ps-key ","(def ps-keys ","(defn ps-valid-fields? ",
                             "(defn ps-valid-dep? ","(defn ps-valid-version? ","(defn ps-source-name? ",
                             "(defn ps-profile? ","(defn ps-all? ","(defn ps-module-name ","(defn ps-valid-doc? ",
                             "(defn ps-read-in ","(defn ps-owner-prefix ","(defn ps-listed-sources-in ",
                             "(defn ps-entry-path ","(defn ps-source-paths-in ","(defn ps-deps-in ","(defn ps-record-in ",
                             "(defn ps-order-deps-in ","(defn ps-visit-in ","(defn ps-plan ","(defn ps-unique "})
        definitions.emplace_back(studio.find(prefix),exact(studio,prefix));
    std::sort(definitions.begin(),definitions.end());
    for (const auto& definition:definitions) program+=definition.second;
    program+=R"LAXIS(
(defn dispatch (event argument edited)
    (if (eq? event "rebound") (set append (fn (value) value)) unit)
    (if (eq? event "rebound-files") (set host-files (fn () (error "fake files ran"))) unit)
    (if (if (eq? event "plan") true (eq? event "rebound-files")) (ps-plan argument)
    (if (eq? event "validate") (ps-valid-doc? (read edited))
        (let ((pair (read edited)))
            (if (eq? event "visit") (ps-visit-in argument (at pair 0) (at pair 1) (at pair 2) (at pair 3))
            (if (eq? event "paths")
                (ps-source-paths-in argument (at pair 0) (at pair 1))
                (if (eq? event "deps") (ps-deps-in argument (at pair 0) (at pair 1))
                    (if (eq? event "record") (ps-record-in argument (at pair 0) (at pair 1))
                        (ps-listed-sources-in argument (at pair 0) (at pair 1))))))))))
)LAXIS";
    const auto no_deps=[](const std::string&) -> HostLoadSource {throw Error("unexpected dependency");};
    const auto image=laxis::aot::compile_file("<entry>",{program,"ide/studio.lxs"},no_deps);
    const auto root=fs::path(argv[3]);
    if (!fs::create_directory(root)) throw Error("workspace already exists");
    const auto stock_root=root/"stock",native_root=root/"native";
    IdeHost original(stock_root,program),native(native_root,program,{},{},{},image);
    const auto manifest="projects/demo/modules/owned/owned.lxd"s;
    const auto module=R"LAXIS((lxd (kind module) (name "owned") (payload
        (module (name "owned") (version "1.0.0") (entry "")
          (sources ("src/lib/owned.lxs")) (dependencies ()) (exports ())
          (profiles ((Debug mixed) (Release interpreted))) (tests ())))))LAXIS"s;
    for (const auto& branch:{stock_root,native_root}) {
        fs::create_directories((branch/manifest).parent_path());
        std::ofstream out(branch/manifest);
        out << module;
        if (!out) throw Error("cannot create disposable manifest");
    }
    const auto compare=[&](const std::string& manifest_path,const std::string& document,const List& files,const List& expected) {
        const auto input=repr(Value(List{read_one(document),files}));
        const auto old=original.dispatch("sources",manifest_path,input),now=native.dispatch("sources",manifest_path,input);
        if (old!=now || now!=Value(expected))
            throw Error("sources differ: "+repr(old)+" vs "+repr(now)+" expected "+repr(Value(expected)));
    };
    compare(manifest,R"((module (sources ("src/z.lxs" "src/a.lxs"))))",{},
            {"projects/demo/src/z.lxs"s,"projects/demo/src/a.lxs"s});
    compare("modules/top/top.lxd",R"((module (sources ("src/file.lxs"))))",{},{"src/file.lxs"s});
    const List candidates{"projects/demo/src/z.lxs"s,"projects/demo/src/lib/owned.lxs"s,
         "projects/demo/src/legacy.lisp"s,"projects/demo/tests/ignore.lxs"s,
         "projects/other/src/ignore.lxs"s,"projects/demo/src/a.lxs"s,manifest};
    compare("projects/demo/demo.lxp",R"((project (sources auto) (modules ("owned" "missing"))))",
            candidates,{"projects/demo/src/z.lxs"s,"projects/demo/src/a.lxs"s});
    compare("projects/demo/demo.lxp",R"((project (sources auto) (modules ())))",
            candidates,{"projects/demo/src/z.lxs"s,"projects/demo/src/lib/owned.lxs"s,"projects/demo/src/a.lxs"s});
    compare("projects/demo/demo.lxp",R"((project (sources auto) (modules ())))",{}, {});
    if (read(native_root/manifest)!=module || read(stock_root/manifest)!=module)
        throw Error("source discovery changed its manifest");
    const auto paths=[&](const std::string& path,const std::string& document,const List& files,const List& expected) {
        const auto input=repr(Value(List{read_one(document),files}));
        const auto old=original.dispatch("paths",path,input),now=native.dispatch("paths",path,input);
        if (old!=now || now!=Value(expected))
            throw Error("source path resolution differs: "+repr(old)+" vs "+repr(now)+" expected "+repr(Value(expected)));
    };
    paths("projects/demo/demo.lxp",R"((project (entry "src/z.lxs") (sources auto) (modules ("owned"))))",
          candidates,{"projects/demo/src/z.lxs"s,"projects/demo/src/a.lxs"s});
    paths("projects/demo/demo.lxp",R"((project (entry "src/entry.lxs") (sources auto) (modules ("owned"))))",
          candidates,{"projects/demo/src/z.lxs"s,"projects/demo/src/a.lxs"s,"projects/demo/src/entry.lxs"s});
    paths(manifest,R"((module (entry "") (sources ("src/b.lxs" "src/a.lxs"))))",{},
          {"projects/demo/src/b.lxs"s,"projects/demo/src/a.lxs"s});
    paths("projects/demo/demo.lxp",R"((project (entry "") (sources auto) (modules ())))",{},
          {"projects/demo/"s}); // An intermediate stock marker; ps-visit-in subsequently rejects it as a source.
    const std::string valid_prefix=R"((project (name "demo") (version "1.0.0") (sources auto) (dependencies ()) (modules ())
        (exports ()) (profiles ((Debug mixed) (Release interpreted))) (tests ()) (entry )";
    for (const auto& [suffix,valid]:std::vector<std::pair<std::string,bool>>{{"lxs",true},{"lisp",false}}) {
        const auto document=valid_prefix+"\"src/main."+suffix+"\"))";
        if (original.dispatch("validate","",document)!=Value(valid) ||
            native.dispatch("validate","",document)!=Value(valid))
            throw Error("project manifest entry extension validation differs");
    }
    const auto dependencies=[&](const std::string& path,const std::string& document,const List& files,const List& expected) {
        const auto input=repr(Value(List{read_one(document),files}));
        const auto old=original.dispatch("deps",path,input),now=native.dispatch("deps",path,input);
        if (old!=now || now!=Value(expected))
            throw Error("dependency enumeration differs: "+repr(old)+" vs "+repr(now)+" expected "+repr(Value(expected)));
    };
    const auto demo="projects/demo/demo.lxp"s;
    const auto missing_dep="projects/demo/modules/missing/missing.lxd"s;
    const auto shared="projects/shared/shared.lxp"s;
    dependencies(demo,R"((project (dependencies (("projects/shared/shared.lxp" "9.0.0"))) (modules ("missing" "owned"))))",
                 candidates,{List{shared,"9.0.0"s},List{missing_dep,""s},List{manifest,"1.0.0"s}});
    dependencies(demo,R"((project (dependencies (("projects/demo/modules/owned/owned.lxd" "2.0.0"))) (modules ("owned" "missing"))))",
                 candidates,{List{manifest,"2.0.0"s},List{missing_dep,""s}});
    dependencies(manifest,R"((module (dependencies (("projects/shared/shared.lxp" "9.0.0")))))",
                 candidates,{Value(List{shared,"9.0.0"s})});
    dependencies(demo,R"((project (dependencies ()) (modules ())))",{}, {});
    const auto record=[&](const std::string& path,const std::string& document,const List& files,
                          const List& sources,const List& deps) {
        const auto doc=read_one(document);
        const auto input=repr(Value(List{doc,files}));
        const auto old=original.dispatch("record",path,input),now=native.dispatch("record",path,input);
        const auto expected=Value(List{path,doc,sources,deps});
        if (old!=now || now!=expected)
            throw Error("source record differs: "+repr(old)+" vs "+repr(now)+" expected "+repr(expected));
    };
    record(demo,R"((project (entry "src/z.lxs") (sources auto) (modules ("owned" "missing"))
                          (dependencies (("projects/shared/shared.lxp" "9.0.0")))))",
           candidates,{"projects/demo/src/z.lxs"s,"projects/demo/src/a.lxs"s},
           {List{shared,"9.0.0"s},List{manifest,"1.0.0"s},List{missing_dep,""s}});
    record(manifest,R"((module (entry "") (sources ("src/b.lxs" "src/a.lxs")) (dependencies ())))",
           candidates,{"projects/demo/src/b.lxs"s,"projects/demo/src/a.lxs"s},{});
    if (read(native_root/manifest)!=module || read(stock_root/manifest)!=module)
        throw Error("dependency enumeration altered its manifest");

    const auto left="modules/left/left.lxd"s, right="modules/right/right.lxd"s,
               leaf="modules/leaf/leaf.lxd"s, cycle="modules/cycle/cycle.lxd"s;
    std::vector<std::pair<std::string,std::string>> seeded;
    const auto seed=[&](const std::string& path,const std::string& name,
                        const std::string& deps,const std::string& sources="()") {
        const auto bytes="(lxd (kind module) (name \""+name+"\") (payload "
          "(module (name \""+name+"\") (version \"1.0.0\") (entry \"\") (sources "+sources+") (dependencies "+deps+")"
          " (exports ()) (profiles ((Debug mixed) (Release interpreted))) (tests ()))))";
        seeded.emplace_back(path,bytes);
        for (const auto& branch:{stock_root,native_root}) {
            fs::create_directories((branch/path).parent_path());
            std::ofstream out(branch/path); out << bytes;
            if (!out) throw Error("cannot create disposable dependency manifest");
        }
    };
    seed(leaf,"leaf","()");
    seed(right,"right","((\""+leaf+"\" \"1.0.0\"))");
    seed(left,"left","((\""+leaf+"\" \"1.0.0\") (\""+right+"\" \"1.0.0\"))");
    seed(cycle,"cycle","((\""+cycle+"\" \"1.0.0\"))");
    const auto visit=[&](const std::string& path,const std::string& expected,
                         const List& trail,const List& done,const List& files) {
        const auto input=repr(Value(List{expected,trail,done,files}));
        const auto old=original.dispatch("visit",path,input),now=native.dispatch("visit",path,input);
        if (old!=now) throw Error("dependency traversal differs: "+repr(old)+" vs "+repr(now));
        return list(now);
    };
    const List graph{left,right,leaf,cycle};
    const auto ordered=visit(left,"",{}, {}, graph);
    List order;
    if (ordered[0]!=Value(true)) throw Error("diamond traversal rejected: "+repr(ordered));
    for (const auto& item:list(ordered[1])) order.push_back(list(item)[0]);
    if (order!=List{leaf,right,left}) throw Error("incorrect dependency postorder: "+repr(order));
    const auto project=R"LAXIS((project (name "demo") (version "1.0.0") (entry "src/z.lxs")
          (sources ("src/z.lxs")) (dependencies ()) (modules ("owned")) (exports ())
          (profiles ((Debug mixed) (Release interpreted))) (tests ())))LAXIS"s;
    for (const auto& branch:{stock_root,native_root}) {
        std::ofstream out(branch/demo); out << project;
        if (!out) throw Error("cannot create disposable project manifest");
    }
    const auto project_plan=visit(demo,"",{}, {},
        {demo,manifest,"projects/demo/src/z.lxs"s,"projects/demo/src/lib/owned.lxs"s});
    if (project_plan[0]!=Value(true)) throw Error("project closure rejected: "+repr(project_plan));
    const auto project_records=list(project_plan[1]);
    if (project_records.size()!=2 || list(project_records[0])[0]!=Value(manifest) ||
        list(project_records[1])[0]!=Value(demo))
        throw Error("implicit module was not built before its owning project");
    seeded.emplace_back(demo,project);
    const auto mismatch=visit(left,"2.0.0",{}, list(ordered[1]),graph);
    if (mismatch!=List{false,"Version mismatch: "+left+" requires 2.0.0 but found 1.0.0"})
        throw Error("completed path skipped required version check");
    if (visit(cycle,"",{}, {},graph)[0]!=Value(false))
        throw Error("dependency cycle was accepted");
    List deep; for (unsigned i=0;i<65;++i) deep.push_back(leaf);
    if (visit(leaf,"",deep,{}, {})!=List{false,"Dependency graph exceeds 64 levels"s})
        throw Error("depth limit did not take precedence over cycle/read");
    if (visit(leaf,"",{}, {}, {})[0]!=Value(false)) throw Error("missing dependency was accepted");
    const auto missing_source="modules/badsource/badsource.lxd"s;
    seed(missing_source,"badsource","((\""+leaf+"\" \"1.0.0\"))","(\"src/absent.lxs\")");
    if (visit(missing_source,"",{}, {},{missing_source})!=
        List{false,"Missing or invalid source in "+missing_source})
        throw Error("source validation did not precede dependency traversal");

    const auto plan=[&](const std::string& path) {
        const auto old=original.dispatch("plan",path,""),now=native.dispatch("plan",path,"");
        if (old!=now) throw Error("dependency plan differs: "+repr(old)+" vs "+repr(now));
        return list(now);
    };
    if (plan(left)!=ordered) throw Error("live file plan differs from explicit graph");
    if (plan("../modules/leaf/leaf.lxd")!=List{false,"Invalid manifest path: ../modules/leaf/leaf.lxd"s})
        throw Error("plan did not reject an unconfined path");
    if (plan("modules/unlisted/unlisted.lxd")!=List{false,"Missing manifest: modules/unlisted/unlisted.lxd"s})
        throw Error("plan did not check the live file snapshot before reading");
    const auto owned_source="projects/demo/src/lib/owned.lxs"s, demo_source="projects/demo/src/z.lxs"s;
    for (const auto& branch:{stock_root,native_root}) {
        for (const auto& source:{owned_source,demo_source}) {
            fs::create_directories((branch/source).parent_path());
            std::ofstream out(branch/source); out << "(+ 1 2)\n";
            if (!out) throw Error("cannot create disposable project source");
        }
    }
    if (plan(demo)!=project_plan) throw Error("live project plan did not include its owned module");
    const auto conflict_project="projects/owned/owned.lxp"s;
    const auto conflicting=R"LAXIS((project (name "owned") (version "1.0.0") (entry "")
          (sources ()) (dependencies (("projects/demo/demo.lxp" "1.0.0"))) (modules ()) (exports ())
          (profiles ((Debug mixed) (Release interpreted))) (tests ())))LAXIS"s;
    for (const auto& branch:{stock_root,native_root}) {
        fs::create_directories((branch/conflict_project).parent_path());
        std::ofstream out(branch/conflict_project); out << conflicting;
        if (!out) throw Error("cannot create duplicate-name project");
    }
    seeded.emplace_back(conflict_project,conflicting);
    if (plan(conflict_project)!=List{false,"Conflicting module/project names; choose one installed version per name"s})
        throw Error("plan accepted two different manifests with the same name");

    for (const auto& [path,bytes]:seeded)
        for (const auto& branch:{stock_root,native_root})
            if (read(branch/path)!=bytes || fs::exists(branch/"src/absent.lxs"))
                throw Error("dependency traversal wrote to its input workspace");

    // Its declared manifest is absent. A late check would try to read it.
    fs::remove(native_root/manifest);
    const auto input=repr(Value(List{read_one("(project (sources auto) (modules (\"owned\")))"),candidates}));
    bool rebound_refused=false;
    try { (void)native.dispatch("rebound","projects/demo/demo.lxp",input); }
    catch (const ConditionError& exception) {
        rebound_refused=repr(exception.condition()).find("canonical append before reading manifests")!=std::string::npos;
    }
    if (!rebound_refused) throw Error("source listing tried to read a manifest after append was rebound");
    bool files_refused=false;
    try { (void)native.dispatch("rebound-files",left,""); }
    catch (const ConditionError& exception) {
        const auto condition=repr(exception.condition());
        files_refused=condition.find("compiled operation requires its original host-files binding")!=std::string::npos &&
                      condition.find("fake files ran")==std::string::npos;
    }
    if (!files_refused) throw Error("plan ran a replacement host-files callback");
    std::cout << "PASS: original source enumeration and entry paths preserve order and ownership; legacy extension rejected; complete records and dependency postorder, deduplication, versions, cycle and depth precedence preserved; live file plan and duplicate-name rejection verified\n";
} catch (const std::exception& error) {
    std::cerr << error.what() << '\n';
    return 1;
}

#include "ide_host.hpp"
#include "editor_delimiters.hpp"
#include "editor_binding_index.hpp"
#include "editor_change_signature.hpp"
#include "editor_inline.hpp"
#include "editor_safe_delete.hpp"
#include "editor_inspections.hpp"
#include "editor_call_hierarchy.hpp"
#include "editor_structural_search.hpp"
#include "editor_structural_edit.hpp"
#include "editor_live_diagnostics.hpp"
#include "editor_inline_completion.hpp"
#include "editor_voice_code.hpp"
#include "standalone_app.hpp"
#include "editor_debugger.hpp"
#include <thread>
#include "editor_test_explorer.hpp"
#include "editor_implementations.hpp"
#include "editor_macro_preview.hpp"
#include "editor_refactor_service.hpp"
#include "native-pair-bindings.hpp"
#include "native-pair-trace.hpp"
#include "port-files.hpp"

#include <filesystem>
#include <fstream>
#include <iostream>
#include <sstream>
#include <stdexcept>

namespace {
namespace fs=std::filesystem;
constexpr std::size_t limit=1024*1024;

void require(bool condition,const char* message) {
    if (!condition) throw std::runtime_error(message);
}

std::string read(const fs::path& path,std::size_t bound=limit) {
    if (!fs::is_regular_file(path) || fs::file_size(path)>bound)
        throw std::runtime_error("Missing or oversized candidate input: "+path.string());
    std::ifstream input(path,std::ios::binary);
    if (!input) throw std::runtime_error("Cannot read candidate input: "+path.string());
    return {std::istreambuf_iterator<char>{input},{}};
}

std::string read_machine_image(const fs::path& path) {
    auto bytes=read(path,laxis::aot::saved_image_size_limit);
    require(bytes.starts_with("LAXAOT2\n") ||
            (bytes.starts_with("LAXAOT1\n") && bytes.size()<=limit),
            "Android image has the wrong format or legacy size");
    return bytes;
}

void check_startup(const fs::path& source_assets,const fs::path& bundle,const fs::path& scratch) {
    const auto source=read(source_assets/"studio.lxs");
    const auto startup=read_machine_image(bundle/"native-startup/studio.lxc");
    lisp::IdeHost::StartupCompanions companions;
    std::size_t remaining=limit;
    for (const auto& entry:fs::directory_iterator(bundle/"native-startup/src/lib")) {
        const auto location=entry.path();
        require(location.extension()==".lxs" && !entry.is_symlink(),"Invalid Studio startup companion");
        const auto name="src/lib/"+location.filename().generic_string();
        auto bytes=read(location,remaining);
        remaining-=bytes.size();
        companions.emplace(name,std::move(bytes));
    }
    require(!companions.empty() && companions.size()<=128,"Invalid Studio companion count");

    constexpr auto dimensions="(360 780 \"LAXIS native build check\")";
    const auto layout="ide/layout-active.lxd";
    // Each run is a full cold start. Release the reference runtime before
    // opening the candidate so the smoke test never holds two full IDEs.
    const auto expected=[&] {
        lisp::IdeHost original(scratch/"reference",source);
        auto model=lisp::IdeHost::json(original.dispatch("init",dimensions,""));
        return std::pair{std::move(model),read(scratch/"reference"/layout)};
    }();
    {
        lisp::IdeHost candidate(scratch/"candidate",source,{},{},{},std::string_view(startup),companions);
        const auto actual=lisp::IdeHost::json(candidate.dispatch("init",dimensions,""));
        require(actual==expected.first,"Candidate Studio startup model differs from the original");
        require(actual.find("IDE error during init")==std::string::npos,"Cold startup reported an IDE error");
        require(read(scratch/"candidate"/layout)==expected.second,"Candidate Studio wrote a different active layout");
        const auto run=actual.find(R"(▶\u000aRun)");
        const auto search=actual.find(R"(⌕\u000aSearch)");
        const auto tools=actual.find(R"(🔧\u000aTools)");
        require(run<search && search<tools && tools!=std::string::npos,"Header does not render Run, Search and Tools in order");
        const auto files=actual.find(R"(▤\u000aFiles)");
        const auto editor=actual.find(R"(</>\u000aEditor)");
        const auto console=actual.find(R"(λ›\u000aConsole)");
        const auto llm=actual.find(R"(◫\u000aLLM)");
        const auto git_slot=actual.find(R"(⎇\u000aGit)");
        require(files<editor && editor<console && console<llm && llm<git_slot && git_slot!=std::string::npos,
                "Unexpected compact navigation order");
        require(actual.find(R"("◫\u000aLLM","panel","ChatGPT")")!=std::string::npos &&
                actual.find(R"("⎇\u000aGit","panel","Git")")!=std::string::npos,"LLM or Git did not retain its command");
        const auto global_search=lisp::IdeHost::json(candidate.dispatch("adaptive-search","",""));
        require(global_search.find("Workspace Search")!=std::string::npos,"Global Search didn't open its workspace panel");
        const auto files_menu=lisp::IdeHost::json(candidate.dispatch("file-menu","",""));
        require(files_menu.find("Project & Files")!=std::string::npos &&
                files_menu.find("CREATE & OPEN")!=std::string::npos &&
                files_menu.find("@history-drafts")!=std::string::npos &&
                files_menu.find("ide-live-rollback")!=std::string::npos,"Grouped Files menu lost an existing command");
        const auto editor_menu=lisp::IdeHost::json(candidate.dispatch("editor-menu","",""));
        require(editor_menu.find("Editor Actions")!=std::string::npos &&
                editor_menu.find("@editor-rename")!=std::string::npos &&
                editor_menu.find("@editor-extract")!=std::string::npos &&
                editor_menu.find("@editor-compile")!=std::string::npos,"Grouped Editor menu lost a command");
        const auto chat=lisp::IdeHost::json(candidate.dispatch("panel","ChatGPT",""));
        require(chat.find("Project Chat")!=std::string::npos && chat.find("chat-options")!=std::string::npos &&
                chat.find("chat-prompt")!=std::string::npos,"LLM did not preserve the provider and composer");
        const auto chat_options=lisp::IdeHost::json(candidate.dispatch("chat-options","",""));
        require(chat_options.find("Chat options")!=std::string::npos &&
                chat_options.find("chat-history")!=std::string::npos &&
                chat_options.find("show-diffs")!=std::string::npos &&
                chat_options.find("chat-access")!=std::string::npos,"Chat Options lost a named route");
        const auto all_commands=lisp::IdeHost::json(candidate.dispatch("more-menu","",""));
        require(all_commands.find("kit-terminal-check")!=std::string::npos &&
                all_commands.find("ide-live-apply")!=std::string::npos &&
                all_commands.find("chat-access")!=std::string::npos,
                "Preserved All IDE commands lost a legacy route");
        const auto execution=lisp::IdeHost::json(candidate.dispatch("panel","Console",""));
        require(execution.find(R"("Execution")")!=std::string::npos &&
                execution.find(R"("selected","Console","panel","Console")")!=std::string::npos &&
                execution.find(R"("panel","Terminal","panel","Terminal")")!=std::string::npos &&
                execution.find(R"("console-clear")")!=std::string::npos,
                "Execution does not open with independent Console controls");
        const auto evaluated=lisp::IdeHost::json(candidate.dispatch("eval","(+ 34 9)",""));
        require(evaluated.find("(+ 34 9)")!=std::string::npos && evaluated.find(R"(\u000a43)")!=std::string::npos,
                "Execution Console lost the actual expression or its result");
        const auto shell_tab=lisp::IdeHost::json(candidate.dispatch("panel","Terminal",""));
        require(shell_tab.find(R"("selected","Terminal","panel","Terminal")")!=std::string::npos &&
                shell_tab.find(R"("selected","λ›\u000aConsole","panel","Console")")!=std::string::npos &&
                shell_tab.find(R"("terminal-run")")!=std::string::npos &&
                shell_tab.find("(+ 34 9)")==std::string::npos,
                "Terminal did not remain under Console or leaked REPL output");
        const auto sessions=lisp::IdeHost::json(candidate.dispatch("terminal-menu","",""));
        require(sessions.find("New session")!=std::string::npos && sessions.find("Command history…")!=std::string::npos &&
                sessions.find("Stop command")!=std::string::npos && sessions.find("Clear output")!=std::string::npos,
                "Execution Terminal lost shell management actions");
        const auto returned=lisp::IdeHost::json(candidate.dispatch("panel","Console",""));
        require(returned.find("(+ 34 9)")!=std::string::npos,"Switching tabs lost REPL output");
        const auto cleared=lisp::IdeHost::json(candidate.dispatch("console-clear","",""));
        require(cleared.find("(+ 34 9)")==std::string::npos,"Console Clear did not clear the REPL transcript");
        candidate.dispatch("adaptive-editor","","");
        for(const auto query:{"getting-started","quick-start","getting started"}){
            const auto wiki=lisp::IdeHost::json(candidate.dispatch("wiki-search",query,""));
            require(wiki.find("\"wiki-article\"")!=std::string::npos &&
                    wiki.find("Programming is writing instructions for a computer")!=std::string::npos &&
                    wiki.find("a batch of jobs to finish")==std::string::npos &&
                    wiki.find("No Wiki entries found")==std::string::npos,
                    "Packaged graphical Wiki did not open Quick Start for a supported alias");
        }
        const auto ordinary=lisp::IdeHost::json(candidate.dispatch("wiki-search","car",""));
        require(ordinary.find("Returns the first value of a pair")!=std::string::npos &&
                ordinary.find("No Wiki entries found")==std::string::npos,
                "Packaged Wiki catalogue lookup failed outside the Quick Start aliases");
        const auto landscape=lisp::IdeHost::json(candidate.dispatch("window-layout","(780 360)",""));
        require(landscape.find("\"wiki-article\"")!=std::string::npos &&
                landscape.find("Returns the first value of a pair")!=std::string::npos,
                "Changing window size lost the active g-wiki article");
        candidate.dispatch("window-layout","(360 780)","");
        const auto lesson=lisp::IdeHost::json(candidate.dispatch("wiki-search","quick-start-expressions",""));
        require(lesson.find("\"wiki-article\"")!=std::string::npos &&
                lesson.find("Say you finished the laundry")!=std::string::npos,
                "g-wiki link navigation did not keep the rich article renderer");
        const auto back=lisp::IdeHost::json(candidate.dispatch("wiki-back","",""));
        require(back.find("\"wiki-article\"")!=std::string::npos &&
                back.find("Returns the first value of a pair")!=std::string::npos,
                "g-wiki Back did not restore the previous rich article");
        const auto missing=lisp::IdeHost::json(candidate.dispatch("wiki-search","no-such-wiki-topic-qa",""));
        require(missing.find("No Wiki entries found.")!=std::string::npos,
                "Unknown Wiki query did not show an honest empty result");
        candidate.dispatch("wiki-close","","");
        candidate.dispatch("panel","Console","");
        const auto eval=lisp::IdeHost::json(candidate.dispatch("eval","(+ 23 19)",""));
        require(eval.find("> (+ 23 19)\\u000a42")!=std::string::npos &&
                eval.find("> eval\\u000a")==std::string::npos,
                "Packaged Console transcript did not echo the original expression and result");
        candidate.dispatch("eval","(def console-release-fixture 40)","");
        candidate.dispatch("eval","(error \"console-release-error\")","");
        const auto problem=lisp::IdeHost::json(candidate.dispatch("panel","Problems",""));
        require(problem.find("console-release-error")!=std::string::npos,
                "Console errors did not reach the Problems panel");
        candidate.dispatch("panel","Console","");
        const auto retained=lisp::IdeHost::json(candidate.dispatch("eval","(+ console-release-fixture 3)",""));
        require(retained.find("> (+ console-release-fixture 3)\\u000a43")!=std::string::npos &&
                retained.find("> (+ 23 19)\\u000a42")!=std::string::npos &&
                retained.find("console-release-error")!=std::string::npos,
                "Console lost prior transcript or session state after an error");
        const auto custom=lisp::IdeHost::json(candidate.dispatch("eval",
            "(g-wiki \"car\" (fn (topic explanation) (list (list \"Forced Wiki renderer\" \"cdr\" \"heading\"))))",""));
        require(custom.find("\"wiki-article\"")!=std::string::npos &&
                custom.find("[\"Forced Wiki renderer\",\"cdr\",\"heading\"]")!=std::string::npos,
                "g-wiki did not pass the explicitly supplied renderer's styled link");
        const auto automatic=lisp::IdeHost::json(candidate.dispatch("eval","(g-wiki \"car\")",""));
        require(automatic.find("\"wiki-article\"")!=std::string::npos &&
                automatic.find("Returns the first value of a pair")!=std::string::npos &&
                automatic.find("[\"Forced Wiki renderer\",\"cdr\",\"heading\"]")==std::string::npos,
                "g-wiki did not restore the bundled default when no override was supplied");
        const auto nil_renderer=lisp::IdeHost::json(candidate.dispatch("eval","(g-wiki \"car\" nil)",""));
        require(nil_renderer.find("\"wiki-article\"")!=std::string::npos &&
                nil_renderer.find("Returns the first value of a pair")!=std::string::npos,
                "An explicit nil renderer did not use the bundled default");
        candidate.dispatch("wiki-close","","");
        candidate.dispatch("panel","Console","");
        candidate.dispatch("eval","(g-wiki \"car\" 7)","");
        const auto invalid=lisp::IdeHost::json(candidate.dispatch("panel","Problems",""));
        require(invalid.find("g-wiki renderer must be a function")!=std::string::npos &&
                invalid.find("\"wiki-article\"")==std::string::npos,
                "Invalid g-wiki override did not fail cleanly");
        const auto git=lisp::IdeHost::json(candidate.dispatch("show-git","",""));
        require(git.find("\"git-target\"")!=std::string::npos &&
                git.find("\"git-shell\"")!=std::string::npos,
                "Git window has no repository toolbar or native Git shell action");
        const auto no_repo=lisp::IdeHost::json(candidate.dispatch("git-result","$ discovery\n[exit 0]",""));
        require(no_repo.find("No repository resolved.")!=std::string::npos,
                "Empty Git discovery did not show a usable no-repository message");
        // Route the actual Git History events without invoking an external
        // shell. Git output is the only substituted input to this UI gate.
        const std::string first(40,'a'),second(40,'b'),third(40,'c');
        candidate.dispatch("git-target-selected","/tmp/history-fixture","");
        candidate.dispatch("git-result","$ rev-parse\nLAXIS-REPO:/tmp/history-fixture\n[exit 0]","");
        candidate.dispatch("git-history","","");
        const auto history_line=[](const std::string& id,const std::string& title) {
            return "* LAXIS-COMMIT:"+id+" "+char(31)+"2026-12-09 · Fixture (HEAD)"+char(31)+title+"\n";
        };
        const auto git_history=lisp::IdeHost::json(candidate.dispatch("git-result","$ history\n"
            +history_line(first,"Newest")+history_line(second,"Middle | commit")+history_line(third,"Oldest")+"[exit 0]",""));
        require(git_history.find("\"history-link\",\"bbbbbbbb\",\"git-history-copy\",\""+second+"\"")!=std::string::npos
            &&git_history.find("Middle | commit")!=std::string::npos,"Studio did not split the subject and copyable SHA");
        const auto one=lisp::IdeHost::json(candidate.dispatch("git-history-select",second,""));
        require(one.find("history-picked")!=std::string::npos&&one.find("Compare with previous")!=std::string::npos
            &&one.find("Compare to following")!=std::string::npos&&one.find("Compare with latest")!=std::string::npos,
            "Single selection did not surface the available read-only comparisons");
        const auto two=lisp::IdeHost::json(candidate.dispatch("git-history-select",first,""));
        require(two.find("2 / 2 selected")!=std::string::npos&&two.find("Compare with previous")==std::string::npos,
            "Two selections did not lock controls or hide single-commit actions");
        const auto blocked=lisp::IdeHost::json(candidate.dispatch("git-history-select",third,""));
        require(blocked.find("2 / 2 selected")!=std::string::npos,"Third selection escaped the strict two-commit bound");
        const auto comparison=lisp::IdeHost::json(candidate.dispatch("git-history-compare","pair",""));
        require(comparison.find(second+"^{commit}")!=std::string::npos&&comparison.find(first+"^{commit}")!=std::string::npos
            &&comparison.find("diff --name-status")!=std::string::npos,"History did not open the selected read-only diff");
        candidate.dispatch("git-result","$ diff\nM\tREADME.md\n[exit 0]","");
        candidate.dispatch("git-diff-back","","");
        // The actual authenticated Studio project resolver must provide the
        // full ordered scope and reject an open competing source buffer.
        const std::string proof_entry="projects/moveproof/src/project-entry.lxs";
        const std::string proof_origin="projects/moveproof/src/helpers.lxs";
        const std::string proof_manifest="projects/moveproof/moveproof.lxp";
        candidate.dispatch("new-project","moveproof","(score 20)\n");
        const auto place=[&](const std::string& path,std::string_view bytes){
            std::ofstream out(scratch/"candidate"/path,std::ios::binary|std::ios::trunc);
            out.write(bytes.data(),static_cast<std::streamsize>(bytes.size()));
            require(static_cast<bool>(out),"Cannot create the disposable project fixture");
        };
        place(proof_manifest,"(project (name \"moveproof\") (version \"0.1.0\") "
              "(entry \"src/project-entry.lxs\") (sources (\"src/helpers.lxs\" \"src/project-entry.lxs\")) "
              "(profiles ((Debug interpreted) (Release interpreted))) (dependencies ()) "
              "(modules ()) (exports ()) (tests ()))");
        place(proof_origin,"(defn increment (x) (+ x 1))\n(defn score (x) (* (increment x) 2))\n");
        candidate.dispatch("open",proof_origin,"(score 20)\n");
        candidate.dispatch("open",proof_entry,"(defn increment (x) (+ x 1))\n(defn score (x) (* (increment x) 2))\n");
        candidate.dispatch("close","","(score 20)\n");
        const auto opened=lisp::list(candidate.dispatch("open",proof_origin,""));
        require(opened.size()>5&&opened[5]==lisp::Value(proof_origin),
                "Fixture could not select the origin after closing the entry tab");
        const auto lease=lisp::list(candidate.editor_move_scope(proof_origin));
        require(lease.size()==6&&lisp::list(lease[4]).size()==2&&
                lisp::list(lisp::list(lease[4])[0])[0]==lisp::Value(proof_origin),
                "Studio move lease lost the explicit source ordering");
        candidate.dispatch("open",proof_entry,"");
        candidate.dispatch("open",proof_origin,"");
        const auto symbols=lisp::list(candidate.editor_symbol_scope(proof_origin));
        const auto symbol_files=lisp::list(symbols.at(2));
        require(symbol_files.size()==2&&lisp::list(symbol_files[0]).size()==2&&
                lisp::list(symbol_files[1]).at(2)==lisp::Value(std::string("entry")),
                "Checked project symbol scope lost file order or source roles");
        require(lisp::list(candidate.editor_symbol_scope(proof_origin))==symbols,
                "Unchanged symbol project lease is not reproducible");
        bool other_tab_refused=false;
        try{(void)candidate.editor_move_scope(proof_origin);}catch(const lisp::Error&){other_tab_refused=true;}
        require(other_tab_refused,"Move accepted a competing open source tab");
        const std::string proof_test="projects/moveproof/tests/check-project.lxs";
        place(proof_manifest,"(project (name \"moveproof\") (version \"0.1.0\") "
              "(entry \"src/project-entry.lxs\") (sources (\"src/helpers.lxs\" \"src/project-entry.lxs\")) "
              "(profiles ((Debug interpreted) (Release interpreted))) (dependencies ()) "
              "(modules ()) (exports ()) (tests (\"tests/check-project.lxs\")))");
        place(proof_origin,"(defn increment (x) (+ x 1))\n(defn score (x) (* (increment x) 2))\n");
        place(proof_entry,"(score 20)\n");
        place(proof_test,"(defn test-score () (assert-equal 42 (score 20)))\n"
                         "(defn test-fail () (assert-equal 43 (score 20)))\n");
        const auto test_scope=candidate.editor_test_scope();
        const auto scope_fields=lisp::list(test_scope);
        const auto cases=lisp::editor_test_explorer_discover(lisp::list(scope_fields.at(3)));
        require(lisp::list(cases.at(0)).size()==2&&lisp::list(scope_fields[2]).size()==1,
                "Studio Test Explorer did not expose both configured cases or prelude");
        const auto pass=lisp::list(candidate.editor_test_run(test_scope,proof_test+":test-score"));
        const auto fail=lisp::list(candidate.editor_test_run(test_scope,proof_test+":test-fail"));
        require(std::get<bool>(pass.at(0).data)&&!std::get<bool>(fail.at(0).data)&&
                !lisp::list(fail.at(2)).empty(),"A Studio test case did not give its exact result/location");
        fs::remove(scratch/"candidate"/proof_origin);
        const auto undo_view=lisp::list(candidate.editor_refresh_refactor(proof_entry,proof_origin));
        require(undo_view.at(5)==lisp::Value(proof_entry)&&!fs::exists(scratch/"candidate"/proof_origin),
                "Undo refresh recreated the moved file or failed to focus the restored project");
        const auto example=source_assets.parent_path().parent_path().parent_path().parent_path().parent_path()/
            "examples/standalone-counter/src/counter.lxs";
        const std::string app_source=read(example,65536);
        const std::string app_doc=R"((lxd (kind app) (name "counter-proof")
            (payload (standalone-app (id "org.example.counterproof") (name "Counter proof")
                (version "1.0.0") (version-code 1) (assets ()) (permissions ())))))";
        const auto project_app=lisp::list(candidate.standalone_new_project("counter-proof",app_doc,app_source,
            "(assert-equal 3 (+ 1 2))\n","(score 20)\n"));
        require(project_app.at(5)==lisp::Value(std::string("projects/counter-proof/src/project-entry.lxs")),
                "New Android app did not create an editable Counter project in authenticated Studio");
        const auto scope=lisp::list(candidate.standalone_export_scope());
        require(scope.at(0)==lisp::Value(std::string("counter-proof"))&&scope.at(5)==lisp::Value(app_doc),
                "Standalone export did not read the app target owned by the active project");
        auto data=*std::get<lisp::Text>(scope.at(6).data).storage;
        const auto initial=lisp::standalone_app_render(data,"init","","");
        const auto increment=lisp::standalone_app_render(data,"increment","",initial.state);
        const auto restarted=lisp::standalone_app_render(data,"init","",increment.state);
        require(initial.state=="0"&&increment.state=="1"&&restarted.state=="1",
                "The exact exported app source did not cold-start, respond, and restore its durable Counter state");
        const auto image=lisp::standalone_app_compile_native(data);
        const auto upgrade=lisp::standalone_app_render_native(data,image,"init","",increment.state);
        const auto pressed=lisp::standalone_app_render_native(data,image,"increment","",upgrade.state);
        require(upgrade.state=="1"&&pressed.state=="2"&&pressed.node.find("Count: 2")!=std::string::npos,
                "The app's native release did not restore interpreted state and execute the next tap");
        bool stale=false;
        try{(void)lisp::standalone_app_render_native(data+"; changed\n",image,"init","","1");}
        catch(const lisp::Error&){stale=true;}
        require(stale,"A mismatched native app bundle silently ran");




    }
    const auto upgraded=scratch/"upgraded";
    fs::create_directories(upgraded/"ide");
    const auto previous=source+"\n(def old-release-declaration 1)\n";
    { std::ofstream out(upgraded/"ide/studio-active-v239.lxs"); out<<previous; }
    { std::ofstream out(upgraded/"ide/project-user-data.lxd"); out<<"(user-notes \"keep\")\n"; }
    lisp::IdeHost updated(upgraded,source,{},{},{},std::string_view(startup),companions);
    const auto model=lisp::IdeHost::json(updated.dispatch("init",dimensions,""));
    require(model.find("IDE error during init")==std::string::npos &&
            model.find("native reload cannot add or remove declarations")==std::string::npos,
            "Upgrade attempted to hot-load the previous Studio declaration set");
    require(read(upgraded/"ide/studio-active-before-native-upgrade-0.lxs")==previous,
            "Upgrade lost the saved previous IDE source");
    require(read(upgraded/"ide/studio-active-v239.lxs")==source &&
            read(upgraded/"ide/project-user-data.lxd")=="(user-notes \"keep\")\n",
            "Upgrade did not retain the packaged override and unrelated data");
    std::cout << "PASS: exact packaged Studio startup and cold active layout\n";
    std::cout << "PASS: upgraded workspace retains prior source and bundled Quick Start opens\n";
    std::cout << "PASS: packaged Git window exposes the repository toolbar and shell action\n";
    std::cout << "PASS: graphical Wiki entry aliases and actual Console input/output transcript\n";
}

void check_editor(const fs::path& source_assets,const fs::path& bundle) {
    using namespace lisp;
    const auto source=read(source_assets/"docs/editor-delimiters.lxs",64*1024);
    const auto image=read_machine_image(bundle/"compiled/editor-delimiters.lxc");
    std::istringstream input;
    std::ostringstream output;
    Runtime runtime(input,output);
    runtime.bind_host("platform-call",native_pair::CheckedHostPrimitive{"platform-call",
        [](Runtime&,Environment&,const List& args) -> Value {
            require(args.size()==3 && *std::get<Text>(args[0].data).storage=="editor-delimiter-context",
                    "Unexpected editor lexical operation");
            return editor_delimiter_context(*std::get<Text>(args[1].data).storage,integer(args[2]));
        }});
    const auto no_deps=[](const std::string&) -> HostLoadSource {
        throw Error("Unpackaged editor analysis dependency");
    };
    (void)laxis::aot::load_file(runtime,"<entry>",{source,"editor-delimiters.lxs"},no_deps,image);
    auto& root=NativePairTraceAccess::top_level(runtime);
    const auto function=std::get<std::shared_ptr<Function>>(root.get("editor-intelligence").data);
    require(is_verified_pair_callable(*function,root),"Editor analysis is not authenticated native code");
    const auto site=read_one("(editor-intelligence platform-call \"test\" 0 \"  \")");
    const auto run=[&](std::string text,std::int64_t caret,std::string unit) {
        return IdeHost::json(NativePairTraceAccess::invoke_native_multicall(runtime,root,{&site,1},
            *function,{root.get("platform-call"),std::move(text),caret,std::move(unit)}));
    };
    require(run("[(x)]",-1,"  ")=="[[[0,0],[1,1],[3,1],[4,0]],\"\"]",
            "Editor depth colors did not use matching round/square pairs");
    require(run("[(x]",4,"  ")=="[[[0,0],[1,1],[3,-1]],\"    \"]",
            "Unexpected editor response for mismatched brackets");
    require(run("(a ()",4,"  ")=="[[[0,0],[3,1],[4,1]],\"  \"]",
            "Enter did not align a following closing delimiter");
    require(run("[draw",5,"\t")=="[[[0,0]],\"\\u0009\"]",
            "Tab indentation did not follow one open bracket");
    require(run("\"[😀]\" ; )\n(x)",-1,"  ")=="[[[11,0],[13,0]],\"\"]",
            "Editor used byte offsets or colored brackets in comments/strings");
    std::cout << "PASS: authenticated editor lexical context, UTF-16 spans, and Enter indentation\n";
}

void check_editor_refactor(const fs::path& source_assets,const fs::path& bundle) {
    using namespace lisp;
    const auto source=read(source_assets/"docs/editor-refactor-native.lxs",64*1024);
    const auto image=read_machine_image(bundle/"compiled/editor-refactor-native.lxc");
    EditorRefactorService service(source,image);
    const std::string fixture="; café 😀\r\n(defn step (a b) [+ b [* a 2]])";
    const std::string selected="[+ b [* a 2]]";
    const auto begin=fixture.find(selected);
    const auto end=begin+selected.size();
    const auto plan=list(service.preview(fixture,begin,end,"mix-values"));
    require(plan.size()==3&&symbol(plan[0])=="ok"&&plan[1]==Value(List{Symbol{"b"},Symbol{"a"}}),
            "Native Extract Function selection or captured parameters changed");
    const auto edits=list(plan[2]);
    require(edits.size()==2&&list(edits[0])[3]==Value(std::string("[mix-values b a]"))&&
            integer(list(edits[1])[0])==0,
            "Native Extract Function did not preserve the source style and attached comments");
    bool refused=false;
    try{(void)service.preview(fixture,begin,end,"a");}catch(const Error&){refused=true;}
    require(refused,"Native Extract Function accepted a shadowed name");
    std::cout << "PASS: authenticated Extract Function and exact UTF-8 preview\n";
}

void check_other_refactors(const fs::path& source_assets,const fs::path& bundle) {
    using namespace lisp;
    const auto run=[&](const std::string& kind,auto&& check){
        const auto module="editor-refactor-"+kind+"-native";
        const auto source=read(source_assets/"docs"/(module+".lxs"),64*1024);
        const auto image=read_machine_image(bundle/"compiled"/(module+".lxc"));
        EditorRefactorService service(source,image,module+".lxs");
        check(service);
    };
    run("method",[](EditorRefactorService& service){
        const std::string selected="[- (raw-slot a 'n) (raw-slot b 'n)]";
        const std::string methods="(defclass NumberBox () (n))\n"
            "(defclass SmallBox (NumberBox) ())\n(defgeneric delta-code (x y))\n"
            "(defmethod delta-code ((x NumberBox) y) y)\n"
            "[defmethod delta-code [[a NumberBox] [b SmallBox]] "+selected+"]\n";
        const auto begin=methods.find(selected);
        const auto plan=list(service.preview_method(methods,begin,begin+selected.size(),"delta-inner"));
        require(plan.size()==3&&symbol(plan[0])=="ok"&&plan[1]==Value(List{Symbol{"a"},Symbol{"b"}}),
                "Native Extract Method lost dispatch parameters");
    });
    run("class",[](EditorRefactorService& service){
        const std::string selected="[+ x y]";
        const std::string functions="; UTF-8 café\r\n(defn combine (x y) "+selected+")\r\n";
        const auto begin=functions.find(selected);
        const auto plan=list(service.preview_class(functions,begin,begin+selected.size(),"parcel","compute-total"));
        require(plan.size()==3&&symbol(plan[0])=="ok"&&list(plan[2]).size()==2,
                "Native Extract Class did not return a complete preview");
    });
    run("move",[](EditorRefactorService& service){
        const std::string manifest_path="projects/proof/proof.lxp";
        const std::string origin="projects/proof/src/helpers.lxs", entry="projects/proof/src/main.lxs";
        const std::string manifest="(project (name \"proof\") (entry \"src/main.lxs\") "
            "(sources (\"src/helpers.lxs\" \"src/main.lxs\")) (profiles ((Debug interpreted) (Release interpreted))) "
            "(dependencies ()) (modules ()) (exports ()) (tests ()))";
        const std::string selected="(defn score (x) (* (increment x) 2))";
        const std::string content="(defn increment (x) (+ x 1))\n"+selected+"\n";
        const std::string main="(score 20)";
        const Value scope(List{manifest_path,manifest,entry,origin,
            Value(List{Value(List{origin,content}),Value(List{entry,main})}),
            Value(List{manifest_path,origin,entry})});
        const auto begin=content.find(selected);
        const auto plan=list(service.preview_move(scope,content,begin,begin+selected.size(),"scores"));
        require(plan.size()==3&&symbol(plan[0])=="ok"&&list(plan[2]).size()==2,
                "Native Move must retain both source leases");
        const auto edits=list(plan[1]);
        require(edits.size()==3&&list(edits[2])[1]==Value(std::string("projects/proof/src/scores.lxs")),
                "Native Move did not plan all three files");
        const auto first=std::get<Text>(list(edits[0])[3].data).storage;
        const auto moved=std::get<Text>(list(edits[2])[2].data).storage;
        require(*first+"\n"+*moved==content,"Native Move changed the ordered Run Project bytes");
    });
    std::cout << "PASS: authenticated Extract Method, Extract Class, and Move previews\n";
}

void check_symbol_refactors(const fs::path& source_assets,const fs::path& bundle) {
    using namespace lisp;
    const auto source=read(source_assets/"docs/editor-symbol-native.lxs",64*1024);
    const auto image=read_machine_image(bundle/"compiled/editor-symbol-native.lxc");
    EditorRefactorService service(source,image,"editor-symbol-native.lxs");
    std::istringstream input;
    std::ostringstream output;
    Runtime runtime(input,output);
    const auto& stock=NativePairTraceAccess::top_level(runtime);
    const std::string defs="projects/demo/src/helpers.lxs", entry="projects/demo/src/main.lxs",
                      test="projects/demo/tests/core.lxs";
    const std::string before="; café total stays\r\n(defn total (x y) (- x y))\r\n"
                             "(defn shadow (total) (list 'total total))\r\n";
    const std::string body="(total 50 8)";
    const List files{List{defs,before},List{entry,body,std::string("entry")},
        List{test,std::string("(assert-equal 42 (total 50 8))"),std::string("test")}};
    const auto index=editor_binding_index(files,entry,1,6,stock);
    const auto rename=list(service.preview_symbol(4,index,"difference"));
    require(symbol(rename.at(0))=="ok"&&list(rename.at(1)).size()==3,
            "Authenticated rename did not include project and configured test refs");
    const auto collision=list(service.preview_symbol(4,index,"x"));
    require(symbol(collision.at(0))=="error","Rename captured an already used name");
    const auto usages=list(service.preview_symbol(5,index,""));
    require(symbol(usages.at(0))=="ok"&&list(usages.at(1)).size()==3,
            "Find usages lost a checked location");
    const auto definition=list(service.preview_symbol(6,index,""));
    require(list(definition.at(1)).size()==1&&list(list(definition.at(1)).front()).at(0)==Value(defs),
            "Go to definition did not resolve the declaration");
    require(editor_change_signature(files,entry,1,6,"y, x",stock).size()>=3,
            "Change Signature did not see the declaration and both direct calls");
    require(editor_inline(files,entry,0,body.size(),stock).size()==1,
            "Inline did not produce one checked call-site edit");
    const std::string macro="(defmacro twice (x) `(+ ,x ,x))\n(twice 21)";
    require(editor_macro_preview(List{Value(List{entry,macro})},entry,macro.find("(twice 21)"),macro.size(),stock)
            =="(+ 21 21)","Macro preview diverged from the compiler");
    std::cout << "PASS: six packaged symbol actions, cross-file binding and configured tests\n";
}

void check_navigation_tools() {
    using namespace lisp;
    std::istringstream input;
    std::ostringstream output;
    Runtime runtime(input,output);
    const auto& stock=NativePairTraceAccess::top_level(runtime);
    const std::string defs="projects/demo/src/helpers.lxs", entry="projects/demo/src/main.lxs";
    const std::string before="(defn unused (x) x)\n(defn add-one (x) [+ x 1])";
    const std::string body="(add-one 41)";
    const List files{List{defs,before},List{entry,body,std::string("entry")}};
    const auto deletion=editor_safe_delete(files,defs,6,12,stock);
    const auto blocked=editor_safe_delete(files,entry,1,8,stock);
    require(IdeHost::json(deletion).starts_with("[\"ok\",")&&
            IdeHost::json(blocked).starts_with("[\"blocked\","),
            "Safe Delete did not distinguish an edit from live references");
    const auto hierarchy=editor_call_hierarchy(files,entry,1,8,stock);
    require(list(hierarchy.at(1)).size()==1&&list(hierarchy.at(2)).size()==1&&
            IdeHost::json(hierarchy).find("add-one")!=std::string::npos,
            "Call Hierarchy lost callers, callees or the Android payload");
    const List broken{Value(List{entry,std::string("(defn do-thing (x) x) (do-thing missing 2)")})};
    require(editor_inspect(files,stock).empty()&&editor_inspect(broken,stock).size()==2,
            "Inspect Code did not separate healthy source from an unresolved name and wrong arity");
    const List snapshots{List{defs,before},List{entry,body}};
    require(editor_structural_search(snapshots,"(+ _ 1)").size()==1,
            "Structural Search did not match a square-bracket form");
    const std::string classes="(defclass meter () ())\n(defgeneric rate (x))\n"
        "(defmethod rate ((x meter)) 7)\n(defmethod rate (x) 3)";
    const auto start=classes.find("rate");
    const auto methods=editor_implementations(List{Value(List{defs,classes})},defs,start,start+4,stock);
    require(methods.size()==2&&IdeHost::json(methods).find("meter")!=std::string::npos,
            "Go to Implementations lost a declared specialization");
    std::cout << "PASS: five packaged diagnostics, navigation and Safe Delete actions\n";
}

void check_editor_workflows(const fs::path& source_assets,const fs::path& bundle) {
    using namespace lisp;
    const auto source=read(source_assets/"docs/editor-test-explorer-native.lxs",64*1024);
    const auto image=read_machine_image(bundle/"compiled/editor-test-explorer-native.lxc");
    EditorRefactorService policy(source,image,"editor-test-explorer-native.lxs");
    const std::string path="projects/example/tests/check-project.lxs", id=path+":#assert-equal";
    const auto test=editor_test_explorer_discover(List{Value(List{path,std::string("(assert-equal 42 (+ 20 22))")})});
    require(list(test.at(0)).size()==1&&policy.failed_test_ids(list(test.at(0)),List{Value(List{id,false})})==
            Value(List{id}),"Packaged Test Explorer did not select only the failed case");
    const std::string buffer="; é\n(do (+ 1 2) 7)";
    const auto begin=buffer.find("(+");
    const auto selected=list(editor_structural_edit(buffer,begin,begin,"select-enclosing"));
    const auto wrapped=list(editor_structural_edit(buffer,begin,begin+7,"wrap-square"));
    require(symbol(selected.at(0))=="ok"&&integer(selected.at(1))==static_cast<std::int64_t>(begin)&&
            !list(wrapped.at(3)).empty(),"Structural editing changed parser extent or lost the wrap edit");
    std::cout << "PASS: native structural-edit and Test Explorer policy workflows\n";
}

void check_audit_tools(const fs::path& source_assets,const fs::path& bundle) {
    using namespace lisp;
    const auto voice=read(source_assets/"docs/editor-voice-code-native.lxs",64*1024);
    const auto image=read_machine_image(bundle/"compiled/editor-voice-code-native.lxc");
    EditorRefactorService voice_policy(voice,image,"editor-voice-code-native.lxs");
    require(editor_voice_code_result(voice_policy.voice_code_facts(
        editor_voice_code_input("open paren plus number two number three close paren")))=="(+ 2 3)",
        "Packaged code dictation did not use the bounded native policy");
    std::istringstream input;
    std::ostringstream output;
    Runtime runtime(input,output);
    const auto& stock=NativePairTraceAccess::top_level(runtime);
    const std::string file="projects/smoke/src/project-entry.lxs";
    const std::string errors="(defn twice ((x :i64)) :i64 (+ x x))\n(twice true)";
    require(!editor_live_diagnostics(List{Value(List{file,errors})},file,stock).empty(),
        "Typed live diagnostics missed a provable Boolean/i64 mismatch");
    const auto hint=editor_inline_suggestion("(defn",5,{true,"  "});
    require(hint.has_value()&&!hint->insertion.empty()&&hint->caret_byte==5,
        "An eligible local inline scaffold did not emit an exact insertion");
    const std::string code="(defn step-me (n)\n  (+ n 1) (+ n 2)\n  ; skip comment\n  (+ n 3))\n(step-me 4)";
    const List files{Value(List{file,code,std::string("entry")})};
    const auto bound=EditorDebugger::verify_breakpoint(files,file,2);
    require(bound.at(0)==Value(std::string("verified"))&&integer(bound.at(3))==2,
            "The debugger did not bind the exact executable source line");
    require(EditorDebugger::verify_breakpoint(files,file,3).at(0)==Value(std::string("unverified")),
            "The debugger shifted a comment breakpoint to another line");
    EditorDebugger debugger(files,List{Value(List{file,std::int64_t(2)})},false);
    auto wait_pause=[&](std::int64_t line){
        for(int i=0;i<1000;++i){
            const auto state=debugger.snapshot();
            if(state.at(0)==Value(std::string("paused"))&&integer(state.at(3))==line)return;
            std::this_thread::sleep_for(std::chrono::milliseconds(2));
        }
        throw std::runtime_error("Debugger did not pause at expected source line "+std::to_string(line));
    };
    wait_pause(2);
    (void)debugger.resume("step-line");
    wait_pause(4);
    (void)debugger.resume("stop");
    std::cout << "PASS: exact-line debugger, local inline hints, live types and checked code dictation\n";
}

void check_assistant(const fs::path& source_assets,const fs::path& bundle) {
    using namespace lisp;
    const auto source=read(source_assets/"docs/assistant.lxs");
    const auto image=read_machine_image(bundle/"compiled/assistant.lxc");
    std::istringstream input;
    std::ostringstream output;
    Runtime runtime(input,output);
    runtime.bind_host("platform-call",native_pair::CheckedHostPrimitive{"platform-call",
        [](Runtime&,Environment&,const List&) -> Value { throw Error("Unexpected Assistant gateway call"); }});
    const auto no_deps=[](const std::string&) -> HostLoadSource {
        throw Error("Unpackaged Assistant service dependency");
    };
    (void)laxis::aot::load_file(runtime,"<entry>",{source,"assistant.lxs"},no_deps,image);
    auto& root=NativePairTraceAccess::top_level(runtime);
    for (const auto* name:{"agent-goal-view","agent-memory-view","agent-conversations","assistant-develop-optimized"}) {
        const auto target=root.get(name);
        const auto* function=std::get_if<std::shared_ptr<Function>>(&target.data);
        require(function && *function && is_verified_pair_callable(**function,root),
                "A packaged Assistant entry is not authenticated native code");
    }
    const auto target=root.get("agent-goal-view");
    const auto function=std::get<std::shared_ptr<Function>>(target.data);
    const auto site=read_one("(agent-goal-view platform-call \"\")");
    const auto result=NativePairTraceAccess::invoke_native_multicall(runtime,root,{&site,1},
        *function,{root.get("platform-call"),Value(std::string{})});
    require(result==Value(List{Value(std::string("No saved goal for this conversation."))}),
            "Candidate Assistant returned the wrong empty-goal state");
    std::cout << "PASS: packaged Assistant native service bindings and empty-goal result\n";
}
}

int main(int argc,char** argv) try {
    if(argc==4&&std::string_view(argv[3])=="--symbols-only"){check_symbol_refactors(argv[1],argv[2]);check_navigation_tools();check_editor_workflows(argv[1],argv[2]);check_audit_tools(argv[1],argv[2]);return 0;}
    require(argc==4,"pass the original Android asset directory, staged native assets and a new scratch path");
    const fs::path scratch=argv[3];
    require(fs::create_directory(scratch),"Native Android scratch already exists");
    check_startup(argv[1],argv[2],scratch);
    check_assistant(argv[1],argv[2]);
    check_editor(argv[1],argv[2]);
    check_editor_refactor(argv[1],argv[2]);
    check_other_refactors(argv[1],argv[2]);
    check_symbol_refactors(argv[1],argv[2]);
    check_navigation_tools();
    check_editor_workflows(argv[1],argv[2]);
    check_audit_tools(argv[1],argv[2]);
    return 0;
} catch (const std::exception& error) {
    std::cerr << error.what() << '\n';
    return 1;
}

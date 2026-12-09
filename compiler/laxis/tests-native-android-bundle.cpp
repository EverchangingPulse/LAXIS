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
            require(args.size()==3 &
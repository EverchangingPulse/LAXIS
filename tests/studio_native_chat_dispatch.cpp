// ARM64 native Studio regression; checks action data only, no API or shell calls.
#include "ide_host.hpp"
#include "port-files.hpp"
#include <filesystem>
#include <fstream>
#include <iostream>

int main(int argc,char** argv) try {
    using namespace lisp;
    using namespace std::string_literals;
    namespace fs=std::filesystem;
    if (argc!=4) throw Error("pass original studio.lxs, sequence.lxs and a new test workspace");
    const auto read=[](const fs::path& path) {
        std::ifstream input(path);
        if (!input) throw Error("cannot read "+path.string());
        return std::string(std::istreambuf_iterator<char>{input},{});
    };
    const auto studio=read(argv[1]), sequence=read(argv[2]);
    auto source=R"LAXIS(
    (def project "demo")
    (def active "projects/demo/src/main.lxs")
    (def git-target "fixture-branch")
    (def panel "Console")
    (def bottom-visible false)
    (def chat-shell false)
    (def build-action nil)
    (def chat-working false)
    (def chat-budget-expanded false)
    (def chat-budget-expanded-path "ide/assistant-budget-expanded.lxd")
    (def chat-budget-path "ide/assistant-budget.lisp")
    (def chat-token-budget 0)
    (def chat-optimization-profile "balanced")
    (def chat-optimization-path "ide/assistant-optimization.lxd")
    (def chat-access-path "ide/assistant-access.lxd")
    (def chat-history nil)
    (def chat-model "")
    (def chat-models '(("Fixture model" "fixture")))
    (def chat-agent "assistant")
    (def chat-agents '(fixture))
    (def chat-state "Ready")
    (def chat-draft "")
    (def chat-answer "")
    (def chat-usage "")
    (def chat-attachment-label "")
    (def changes-output "")
    (def storage-state "Workspace")
    (def chat-opened false)
    (def chat-focused false)
    (defn choose-action (title event choices) (set build-action (list title event choices)))
    (defn chat-agent-command (event arg) (do (if (eq? event "") unit unit) unit))
    (defn chat-agent-local-command (route) (set chat-state "Local fixture"))
    (defn chat-save-access (mode) (set chat-shell (not (eq? mode "read"))))
    (defn ag-chat-route (graph id message)
      (let ((route (list "send" id message ""))) (if (null? graph) unit unit) route))
    (defn ag-profile (graph id)
      (let ((p (list id "Fixture" "inherit"))) (if (null? graph) unit unit) p))
    )LAXIS"s;
    const auto append=[&](const std::string& bytes,const char* name) {
        const auto key="(defn "+std::string(name)+" ";
        const auto begin=bytes.starts_with(key) ? 0 : bytes.find("\n"+key)+1;
        const auto end=bytes.find("\n(def",begin+1);
        if (!bytes.substr(begin).starts_with(key) || end==std::string::npos)
            throw Error("missing original definition "+std::string(name));
        source+=bytes.substr(begin,end-begin)+"\n";
    };
    append(sequence,"drop");
    append(sequence,"sequence-all?");
    for (const auto* name:{"member?","chat-access-document","chat-add","ag-model","chat-flush",
                          "chat-observe","chat-open","chat-model-entry?","chat-accept-models","chat-command"})
        append(studio,name);
    source+=R"LAXIS(
    (defn dispatch (event argument edited)
      (set build-action nil)
      (chat-command event argument)
      (list build-action chat-state chat-model chat-working chat-history chat-token-budget))
    )LAXIS";
    const auto deps=[](const std::string& path)->HostLoadSource {throw Error("unexpected dependency "+path);};
    const auto artifact=laxis::aot::compile_file("<entry>",{source,"ide/studio.lxs"},deps);
    const auto root=fs::path(argv[3]);
    if (fs::exists(root)) throw Error("workspace already exists");
    IdeHost original(root/"stock",source,{}, {},{});
    IdeHost native(root/"native",source,{}, {},{},artifact);
    const auto run=[&](const char* event,const char* arg="") {
        const auto old=original.dispatch(event,arg,""),now=native.dispatch(event,arg,"");
        if (old!=now) throw Error(std::string(event)+" native Chat dispatch differs: "+repr(old)+" vs "+repr(now));
        return list(now);
    };
    for (const auto& route:{std::pair{"/goal","chat-goal-view"},std::pair{"/status","chat-diagnostics-view"},
                           std::pair{"/fork","chat-fork"}})
        if (run("chat-prompt",route.first).at(0)!=Value(List{std::string(route.second),"demo"s,false}))
            throw Error("slash command did not use updated local event");
    if (run("chat-prompt","Fixture prompt").at(0)!=Value(Nil{}))
        throw Error("missing model did not prevent send action");
    if (run("chat-model-selected","fixture").at(2)!=Value("fixture"s))
        throw Error("fixture model could not be selected");
    if (run("chat-budget-selected","25000").at(5)!=Value(std::int64_t{25000}) ||
        read(root/"stock/ide/assistant-budget.lisp")!=read(root/"native/ide/assistant-budget.lisp"))
        throw Error("budget preference write differs");
    const auto send=run("chat-prompt","Fixture prompt");
    if (send.at(0)!=read_one(R"LC(("chat-send" "fixture" "Fixture prompt" "demo" "projects/demo/src/main.lxs" false 25000 "(fixture)" "assistant" "fixture-branch" "balanced"))LC") ||
        send.at(3)!=Value(true))
        throw Error("wide send action data or busy state differs: "+repr(send));
    if (run("chat-attach").at(0)!=Value(Nil{}) || run("chat-prompt","/fork").at(0)!=Value(Nil{}))
        throw Error("busy Chat did not gate competing actions");
    if (run("chat-stop").at(0)!=read_one(R"(("chat-stop"))") ||
        run("chat-answer","Synthetic answer").at(3)!=Value(false) ||
        run("chat-clear").at(4)!=Value(Nil{}))
        throw Error("stop, answer or clear state differs");
    (void)run("chat-attachment-result","local-note.lxs");
    const auto attached=list(run("chat-prompt").at(0));
    if (attached.at(2)!=Value("Please examine the attached files."s))
        throw Error("attachment-only prompt did not use updated local argument");
    std::cout << "PASS: original native main Chat dispatcher preserves local slash routing, busy gates and inert send payload\n";
} catch (const std::exception& e) {
    std::cerr << e.what() << '\n';
    return 1;
}

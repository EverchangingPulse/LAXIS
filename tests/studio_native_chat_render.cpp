// ARM64 native Studio regression; checks local UI models, not network or device rendering.
#include "ide_host.hpp"
#include "port-files.hpp"
#include <filesystem>
#include <fstream>
#include <iostream>

int main(int argc,char** argv) try {
    using namespace lisp;
    using namespace std::string_literals;
    namespace fs=std::filesystem;
    if (argc!=4) throw Error("pass original studio.lxs, ui.lxs and a new test workspace");
    const auto read=[](const fs::path& path) {
        std::ifstream input(path);
        if (!input) throw Error("cannot read "+path.string());
        return std::string(std::istreambuf_iterator<char>{input},{});
    };
    const auto studio=read(argv[1]), ui=read(argv[2]);
    auto source=R"LAXIS(
    (def chat-usage "")
    (def chat-budget-expanded false)
    (def chat-token-budget 0)
    (def chat-optimization-profile "balanced")
    (def chat-working false)
    (def chat-draft "draft")
    (def chat-history '(("user" "first") ("assistant" "second")))
    (def chat-attachment-label "")
    (def chat-agent "assistant")
    (def chat-agent-proposal nil)
    (def chat-state "Ready")
    (def storage-state "Workspace")
    (def chat-shell false)
    (def chat-model "")
    )LAXIS"s;
    const auto append=[&](const std::string& bytes,const char* name) {
        const auto key="(defn "+std::string(name)+" ";
        const auto begin=bytes.starts_with(key) ? 0 : bytes.find("\n"+key)+1;
        const auto end=bytes.find("\n(def",begin+1);
        if (!bytes.substr(begin).starts_with(key) || end==std::string::npos)
            throw Error("missing original definition "+std::string(name));
        source+=bytes.substr(begin,end-begin)+"\n";
    };
    const auto group_end=ui.find("(defn label ");
    if (group_end==std::string::npos) throw Error("missing original UI container macro group");
    source+=ui.substr(0,group_end);
    for (const auto* name:{"label","button"}) append(ui,name);
    for (const auto* name:{"chat-message-node","chat-budget-digits","chat-budget-percent","chat-budget-bar",
            "chat-budget-summary","chat-budget-detail-lines","chat-budget-details","chat-navigation",
            "chat-composer-row","chat-text","chat-body"})
        append(studio,name);
    source+=R"LAXIS(
    (defn dispatch (event usage edited)
      (set chat-usage usage)
      (set chat-budget-expanded (not (eq? event "collapsed")))
      (set chat-working (eq? event "busy"))
      (set chat-attachment-label (if (eq? event "busy") "Attached" ""))
      (set chat-agent-proposal (if (eq? event "busy") '("assistant" "format" "Format local notes.") nil))
      (chat-body 1))
    )LAXIS";
    const auto deps=[](const std::string& path)->HostLoadSource {throw Error("unexpected dependency "+path);};
    const auto artifact=laxis::aot::compile_file("<entry>",{source,"ide/studio.lxs"},deps);
    const auto root=fs::path(argv[3]);
    if (fs::exists(root)) throw Error("workspace already exists");
    IdeHost original(root/"stock",source,{}, {},{});
    IdeHost native(root/"native",source,{}, {},{},artifact);
    const auto run=[&](const char* event,const char* usage) {
        const auto old=original.dispatch(event,usage,""),now=native.dispatch(event,usage,"");
        if (old!=now) throw Error(std::string(event)+" native Chat render model differs");
        return repr(now);
    };
    constexpr auto usage="Task 202 remaining (75%)\nAPI | Session";
    const auto collapsed=run("collapsed",usage);
    if (collapsed.find("75% left")==std::string::npos || collapsed.find("Manage ChatGPT usage")!=std::string::npos)
        throw Error("collapsed budget model differs");
    const auto expanded=run("expanded",usage);
    const auto task=expanded.find("Task 202 remaining (75%)"), api=expanded.find("API"), session=expanded.find("Session");
    if (session==std::string::npos || !(task<api && api<session) ||
        expanded.find("Next task: Unlimited")==std::string::npos)
        throw Error("expanded budget detail order differs");
    const auto busy=run("busy","local limit disabled");
    for (const auto* snippet:{"No local cap","Attached","Review proposed #format","Steer active task","first","second","draft"})
        if (busy.find(snippet)==std::string::npos) throw Error("missing original Chat UI data "+std::string(snippet));
    std::cout << "PASS: original native Chat budget and transcript UI models match across expanded, collapsed and busy states\n";
} catch (const std::exception& e) {
    std::cerr << e.what() << '\n';
    return 1;
}

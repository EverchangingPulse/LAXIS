// ARM64 native Studio regression; configuration only, no calls or agents run.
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
    (def chat-state "")
    (def chat-history nil)
    (def chat-working false)
    (def chat-models nil)
    (def build-action nil)
    (defn choose-action (title event choices)
      (let ((action (list title event choices)))
        (if (null? choices) unit unit)
        (set build-action action)))
    (defn prompt-action (title hint event value)
      (set build-action (list title hint event value)))
    )LAXIS"s;
    const auto append=[&](const std::string& bytes,const char* name,const char* kind="defn") {
        const auto key="("+std::string(kind)+" "+name+" ";
        const auto begin=bytes.starts_with(key) ? 0 : bytes.find("\n"+key)+1;
        const auto end=bytes.find("\n(def",begin+1);
        if (!bytes.substr(begin).starts_with(key) || end==std::string::npos)
            throw Error("missing original definition "+std::string(name));
        source+=bytes.substr(begin,end-begin)+"\n";
    };
    append(sequence,"drop");
    for (const auto* name:{"member?","lxd-read","chat-add","ag-take","ag-member?","ag-all?","ag-id?",
            "ag-coordinate?","ag-command-name?","ag-command?","ag-commands","ag-commands?","ag-profile?",
            "ag-default","ag-profiles","ag-edges","ag-ids","ag-profile","ag-unique?","ag-edge?",
            "ag-targets","ag-reachable?","ag-valid?","ag-with-profile","ag-command","ag-with-commands",
            "ag-with-command","ag-without-command","ag-with-edge","ag-without-edge","ag-without-profile","ag-move"})
        append(studio,name);
    for (const auto* name:{"chat-agents-path","chat-agents","chat-agent-selection-path","chat-agent","chat-agent-edit","chat-agent-new","chat-agent-command-name","chat-agent-proposal"})
        append(studio,name,"def");
    for (const auto* name:{"chat-agent-select-id","chat-agent-save","chat-agent-update-field",
                          "chat-agent-config-result","chat-agent-save-report","chat-agent-local-command","chat-agent-propose",
                          "chat-agent-selector","chat-agent-flow","chat-agent-menu","chat-agent-command-menu","chat-agent-command"})
        append(studio,name);
    source+=R"LAXIS(
    (defn dispatch (event argument edited)
      (set chat-agent-edit "reader")
      (if (eq? event "select") (chat-agent-select-id argument) unit)
      (if (eq? event "role") (chat-agent-update-field 1 argument) unit)
      (if (eq? event "reset") (chat-agent-save-report (ag-default) argument) unit)
      (if (member? event '("define" "commands" "remove"))
        (chat-agent-local-command (list event "assistant" argument edited)) unit)
      (if (eq? edited "menu") (do (set build-action nil) (chat-agent-command event argument)) unit)
      (if (eq? event "fixture-busy") (set chat-working (eq? argument "true")) unit)
      (list chat-agent chat-agents chat-state chat-history build-action chat-agent-proposal))
    )LAXIS";
    const auto deps=[](const std::string& path)->HostLoadSource {throw Error("unexpected dependency "+path);};
    const auto artifact=laxis::aot::compile_file("<entry>",{source,"ide/studio.lxs"},deps);
    const auto root=fs::path(argv[3]);
    if (fs::exists(root)) throw Error("workspace already exists");
    constexpr auto registry="ide/assistant-agents.lxd", selection="ide/assistant-agent-selection.lxd";
    const auto write=[](const fs::path& file,const char* contents) {
        fs::create_directories(file.parent_path());
        std::ofstream(file)<<contents;
    };
    for (const auto* variant:{"stock","native"}) {
        write(root/variant/registry,R"((lxd (kind agent-registry) (name "assistant-agents")
          (payload (1 (("assistant" "General assistant" "inherit" "inherit" 20 20)
                       ("reader" "Read local notes" "inherit" "read" 40 40)) ()))))");
        write(root/variant/selection,R"((lxd (kind agent-selection) (name "assistant-agent-selection") (payload ("reader"))))");
    }
    IdeHost original(root/"stock",source,{}, {},{});
    IdeHost native(root/"native",source,{}, {},{},artifact);
    const auto run=[&](const char* event,const char* arg="",const char* edited="") {
        const auto old=original.dispatch(event,arg,edited),now=native.dispatch(event,arg,edited);
        if (old!=now || read(root/"stock"/registry)!=read(root/"native"/registry) ||
            read(root/"stock"/selection)!=read(root/"native"/selection))
            throw Error(std::string(event)+" graph state differs: "+repr(old)+" vs "+repr(now));
        return list(now);
    };
    if (run("check").at(0)!=Value("reader"s)) throw Error("saved selection not cold-loaded");
    const auto prior=read(root/"native"/registry);
    if (repr(run("role","").at(2)).find("rejected")==std::string::npos ||
        read(root/"native"/registry)!=prior)
        throw Error("invalid empty role mutated the stored graph");
    if (run("role","Read specifications").at(0)!=Value("reader"s) ||
        read(root/"native"/registry).find("Read specifications")==std::string::npos)
        throw Error("valid edit was not saved");
    if (run("select","missing").at(0)!=Value("reader"s) ||
        run("select","assistant").at(0)!=Value("assistant"s) ||
        run("select","reader").at(0)!=Value("reader"s))
        throw Error("agent selection validation differs");
    const auto reset=run("reset","Saved default");
    if (reset.at(0)!=Value("assistant"s) || reset.at(2)!=Value("Saved default"s) ||
        reset.at(3)!=read_one(R"((("activity" "Saved default")))") ||
        read(root/"native"/selection).find("reader")!=std::string::npos)
        throw Error("reset did not select default and report activity");
    for (const auto* variant:{"bad-stock","bad-native"}) {
        write(root/variant/registry,R"((lxd (kind agent-registry) (name "assistant-agents") (payload (7 ()))))");
        write(root/variant/selection,R"((lxd (kind agent-selection) (name "assistant-agent-selection") (payload ("missing"))))");
    }
    IdeHost bad_old(root/"bad-stock",source,{}, {},{});
    IdeHost bad_now(root/"bad-native",source,{}, {},{},artifact);
    const auto fallback=bad_now.dispatch("check","","");
    if (fallback!=bad_old.dispatch("check","","") || list(fallback).at(0)!=Value("assistant"s) ||
        list(fallback).at(1)!=reset.at(1))
        throw Error("malformed registry did not fall back without saving");
    const auto default_bytes=read(root/"native"/registry);
    if (repr(run("define","invalid name","Format local notes.").at(2)).find("Rejected:")==std::string::npos ||
        read(root/"native"/registry)!=default_bytes)
        throw Error("invalid saved command was persisted");
    if (run("define","format","Format local notes.").at(2)!=Value("Saved @assistant #format"s) ||
        read(root/"native"/registry).find("Format local notes.")==std::string::npos)
        throw Error("saved command is missing from local registry");
    const auto listed=run("commands");
    const auto latest=list(list(listed.at(3)).back()).at(1);
    if (repr(latest).find("#format — Format local notes.")==std::string::npos)
        throw Error("saved command not listed in order");
    if (run("remove","format").at(2)!=Value("Removed @assistant #format"s) ||
        read(root/"native"/registry).find("Format local notes.")!=std::string::npos)
        throw Error("saved command remained in registry");
    const auto after_remove=read(root/"native"/registry);
    if (run("remove","format").at(2)!=Value("Rejected: Command does not exist"s) ||
        read(root/"native"/registry)!=after_remove)
        throw Error("missing command removal mutated registry");
    const auto menu=[&](const char* event,const char* argument="") {
        const auto old=original.dispatch(event,argument,"menu"),now=native.dispatch(event,argument,"menu");
        if (old!=now || read(root/"stock"/registry)!=read(root/"native"/registry))
            throw Error(std::string(event)+" agent menu differs: "+repr(old)+" vs "+repr(now));
        return list(now);
    };
    const auto before_review=read(root/"native"/registry);
    if (menu("chat-command-proposal","wrong").at(5)!=Value(Nil{}))
        throw Error("non-list proposal was accepted");
    const auto proposal=R"(("assistant" "format" "Format local notes."))";
    if (menu("chat-command-proposal",proposal).at(5)!=read_one(proposal) ||
        read(root/"native"/registry)!=before_review)
        throw Error("proposal did not remain inert until approval");
    const auto review=list(menu("chat-agent-review").at(4));
    if (review.at(1)!=Value("chat-agent-review-result"s) ||
        review.at(2)!=read_one(R"((("Approve" "yes") ("Discard" "no")))"))
        throw Error("review must offer explicit approve and discard");
    run("fixture-busy","true");
    if (menu("chat-agent-review-result","yes").at(5)!=read_one(proposal) ||
        read(root/"native"/registry)!=before_review)
        throw Error("busy Chat saved a command proposal");
    run("fixture-busy","false");
    if (menu("chat-agent-review-result","no").at(5)!=Value(Nil{}) ||
        read(root/"native"/registry)!=before_review)
        throw Error("discard changed the registry");
    menu("chat-command-proposal",proposal);
    if (menu("chat-agent-review-result","yes").at(5)!=Value(Nil{}) ||
        read(root/"native"/registry).find("Format local notes.")==std::string::npos)
        throw Error("explicitly approved proposal was not saved");
    std::cout << "PASS: original native agent menu preserves explicit review, discard, busy and approval gates\n";
} catch (const std::exception& e) {
    std::cerr << e.what() << '\n';
    return 1;
}

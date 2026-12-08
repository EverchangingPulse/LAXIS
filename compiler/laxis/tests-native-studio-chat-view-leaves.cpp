#include "ide_host.hpp"
#include "port-files.hpp"
#include <filesystem>
#include <tuple>
#include <fstream>
#include <iostream>

int main(int argc,char** argv) try {
    using namespace lisp;
    namespace fs=std::filesystem;
    if (argc!=4) throw Error("pass original studio.lxs, ui.lxs, and a new scratch directory");
    const auto root=fs::path(argv[3]);
    if (!fs::create_directory(root)) throw Error("scratch directory already exists");
    const auto read=[](const char* path) {
        std::ifstream input(path,std::ios::binary);
        if (!input) throw Error("cannot open original LAXIS source");
        return std::string{std::istreambuf_iterator<char>{input},{}};
    };
    const auto studio=read(argv[1]);
    const auto ui=read(argv[2]);
    const auto form=[&](std::string_view begin) {
        const auto first=studio.find(begin);
        const auto end=studio.find("\n(def",first);
        if (first==std::string::npos || end==std::string::npos) throw Error("missing original Chat view dependency");
        return studio.substr(first,end-first)+"\n";
    };
    std::string program=";"+std::string(70000,'x')+"\n(load \"src/lib/ui.lxs\")\n";
    for (const std::string_view name:{
            "(def chat-state ", "(def storage-state ", "(def chat-model ", "(def chat-shell ",
            "(def chat-history ", "(def chat-draft ", "(def chat-working ", "(def chat-usage ",
            "(def chat-attachment-label ", "(def chat-agent-proposal ", "(defn chat-text ",
            "(defn chat-message-node ", "(defn chat-budget-digits ", "(defn chat-budget-percent ",
            "(defn chat-budget-bar ", "(defn chat-budget-summary ",
            "(defn chat-navigation ", "(defn chat-composer-row "})
        program+=form(name);
    program+=R"STUDIO(
(def chat-budget-expanded false)
(def chat-token-budget 0)
(def chat-optimization-profile "Balanced")
(def chat-agent "assistant")
(defn dispatch (event argument edited)
  (set chat-usage argument)
  (set chat-budget-expanded (not (eq? event "quiet")))
  (set chat-working (eq? event "active"))
  (set chat-history '(("user" "Hello")))
  (set chat-draft (if chat-working edited ""))
  (set chat-attachment-label (if chat-working "Attachment: example.lxs" ""))
  (set chat-agent-proposal (if chat-working '(proposal 7) nil))
  (list (chat-budget-summary) (chat-budget-percent chat-usage)
      (chat-message-node (list "assistant" chat-draft)) (chat-navigation) (chat-composer-row)))
)STUDIO";
    const auto resolve=[&](const std::string& path) -> HostLoadSource {
        if (path!="src/lib/ui.lxs") throw Error("unexpected library");
        return {ui,path};
    };
    const auto image=laxis::aot::compile_file("<entry>",{program,"ide/studio.lxs"},resolve);
    for (const auto* branch:{"legacy","native"}) {
        const auto directory=root/branch/"src/lib";
        fs::create_directories(directory);
        std::ofstream(directory/"ui.lxs")<<ui;
    }
    IdeHost original(root/"legacy",program);
    IdeHost candidate(root/"native",program,{},{},{},image);
    for (const auto& sample:{std::tuple{"active","Task 142 tokens remaining (42%)\nLimit | Extra",42,"42% left"},
                            std::tuple{"quiet","local limit disabled",-1,"No local cap"},
                            std::tuple{"invalid","Task remaining (x%)\nInvalid usage",-1,"—% left"}}) {
        const auto [event,input,number,expected_label]=sample;
        const auto actual=candidate.dispatch(event,input,"Draft message");
        const auto expected=original.dispatch(event,input,"Draft message");
        const auto items=list(actual);
        const auto widgets=lisp::repr(actual);
        if (actual!=expected || lisp::integer(items.at(1))!=number ||
            widgets.find(expected_label)==std::string::npos ||
            (widgets.find("Draft message")!=std::string::npos)!=(std::string_view(event)=="active"))
            throw Error("exact native Studio Chat display leaves or budget changed");
    }
    std::cout << "PASS: exact native Studio Chat display leaves for active, unlimited and malformed budgets\n";
} catch (const std::exception& e) {
    std::cerr << e.what() << '\n';
    return 1;
}

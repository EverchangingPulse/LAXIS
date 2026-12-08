// ARM64 native Studio regression; only local synthetic messages are used.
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
    auto source=R"LAXIS(
    (def chat-history nil)
    (def project "demo")
    (def chat-shell false)
    (def chat-draft "")
    (def chat-usage "")
    (def chat-state "Ready")
    (def chat-attachment-label "")
    (def chat-answer "")
    (def chat-working true)
    (def changes-output "")
    )LAXIS"s;
    const auto append=[&](const std::string& bytes,const char* name) {
        const auto begin=bytes.find("(defn "+std::string(name)+" ");
        const auto end=bytes.find("\n(def",begin+1);
        if (begin==std::string::npos || end==std::string::npos)
            throw Error("missing original definition "+std::string(name));
        source+=bytes.substr(begin,end-begin)+"\n";
    };
    append(read(argv[2]),"drop");
    const auto studio=read(argv[1]);
    for (const auto* name:{"chat-add","chat-flush","chat-observe"}) append(studio,name);
    source+=R"LAXIS(
    (defn dispatch (role message edited)
      (if (eq? edited "observe")
        (do (chat-observe role message)
          (list chat-history chat-draft chat-usage chat-state chat-answer chat-working changes-output chat-attachment-label))
        (let ((entry message)) (chat-add role entry) chat-history)))
    )LAXIS";
    const auto no_deps=[](const std::string& path)->HostLoadSource {throw Error("unexpected dependency "+path);};
    const auto artifact=laxis::aot::compile_file("<entry>",{source,"ide/studio.lxs"},no_deps);
    const auto root=fs::path(argv[3]);
    if (fs::exists(root)) throw Error("workspace already exists");
    IdeHost original(root/"stock",source,{}, {},{});
    IdeHost native(root/"native",source,{}, {},{},artifact);
    List expected;
    const auto dispatch=[&](const std::string& role,const std::string& message) {
        if (!message.empty()) {
            expected.emplace_back(List{role,message});
            if (expected.size()>120) expected.erase(expected.begin());
        }
        const auto old=original.dispatch(role,message,""), now=native.dispatch(role,message,"");
        if (old!=now || now!=Value(expected))
            throw Error("native history differs for command "+std::to_string(expected.size()));
    };
    dispatch("user","");
    for (unsigned n=0;n<124;++n) {
        dispatch(n%2 ? "assistant" : "user","δοκιμή "+std::to_string(n));
        if (n==119 || n==120) dispatch("user","");
    }
    dispatch("assistant","repeat");
    dispatch("assistant","repeat");
    const auto observe=[&](const std::string& event,const std::string& argument) {
        const auto old=original.dispatch(event,argument,"observe");
        const auto now=native.dispatch(event,argument,"observe");
        if (old!=now) throw Error(event+" native observer state differs");
        return list(now);
    };
    observe("chat-delta","α");
    const auto draft=observe("chat-delta","β");
    if (draft.at(1)!=Value("αβ"s) ||
        observe("chat-memory-result",R"(("other" false (("assistant" "other")) "wrong"))")!=draft ||
        observe("chat-memory-result",R"(("demo" true (("assistant" "other scope")) "wrong"))")!=draft ||
        observe("chat-memory-result","(")!=draft)
        throw Error("Chat memory scoping or incomplete draft differs");
    const auto segment=observe("chat-segment","");
    if (segment.at(1)!=Value(""s) || list(segment.at(0)).back()!=Value(List{"assistant"s,"αβ"s}))
        throw Error("streamed segment was not flushed exactly once");
    const auto restored=observe("chat-memory-result",R"(("demo" false (("assistant" "restored")) "10 tokens"))");
    if (restored.at(0)!=read_one(R"((("assistant" "restored")))") || restored.at(2)!=Value("10 tokens"s))
        throw Error("valid project memory did not restore original state");
    const auto paused=observe("chat-answer","Task paused: fixture");
    if (paused.at(3)!=Value("Task paused. Review the saved checkpoint."s) ||
        paused.at(4)!=Value("Task paused: fixture"s) || paused.at(5)!=Value(false))
        throw Error("paused response did not settle busy state");
    observe("chat-attachment-result","Fixture attached");
    const auto diff=observe("chat-diff","old"+std::string(64000,'x'));
    if (diff.at(6)!=Value(std::string(64000,'x')) || diff.at(7)!=Value("Fixture attached"s))
        throw Error("diff tail or attachment notice differs");
    std::cout << "PASS: original native Chat observer keeps project/scope memory boundaries, streaming, pause and diff limits\n";
} catch (const std::exception& e) {
    std::cerr << e.what() << '\n';
    return 1;
}

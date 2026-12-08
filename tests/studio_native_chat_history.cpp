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
    auto source="(def chat-history nil)\n"s;
    const auto append=[&](const std::string& bytes,const char* name) {
        const auto begin=bytes.find("(defn "+std::string(name)+" ");
        const auto end=bytes.find("\n(def",begin+1);
        if (begin==std::string::npos || end==std::string::npos)
            throw Error("missing original definition "+std::string(name));
        source+=bytes.substr(begin,end-begin)+"\n";
    };
    append(read(argv[2]),"drop");
    append(read(argv[1]),"chat-add");
    source+=R"LAXIS(
    (defn dispatch (role message edited)
      (let ((entry message)) (chat-add role entry) chat-history))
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
    std::cout << "PASS: native original Chat history matches empty input, Unicode, duplicate entries and 120-entry trimming\n";
} catch (const std::exception& e) {
    std::cerr << e.what() << '\n';
    return 1;
}

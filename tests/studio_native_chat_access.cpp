// ARM64 native Studio regression; uses only disposable preference files.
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
    (def chat-shell false)
    (def chat-access-path "ide/assistant-access.lxd")
    )LAXIS"s;
    const auto append=[&](const std::string& bytes,const char* name) {
        const auto begin=bytes.find("(defn "+std::string(name)+" ");
        const auto end=bytes.find("\n(def",begin+1);
        if (begin==std::string::npos || end==std::string::npos)
            throw Error("missing original definition "+std::string(name));
        source+=bytes.substr(begin,end-begin)+"\n";
    };
    append(sequence,"sequence-all?");
    for (const auto* name:{"member?","lxd-read","chat-access-document","chat-remembered","chat-load-access","chat-save-access"})
        append(studio,name);
    source+=R"LAXIS(
    (defn dispatch (event argument edited)
      (set project argument)
      (if (eq? event "load") (chat-load-access) (chat-save-access event))
      (list chat-shell (chat-remembered)))
    )LAXIS";
    const auto deps=[](const std::string& path)->HostLoadSource {throw Error("unexpected dependency "+path);};
    const auto artifact=laxis::aot::compile_file("<entry>",{source,"ide/studio.lxs"},deps);
    const auto root=fs::path(argv[3]);
    if (fs::exists(root)) throw Error("workspace already exists");
    constexpr auto access="ide/assistant-access.lxd";
    for (const auto* variant:{"stock","native"}) {
        const auto file=root/variant/access;
        fs::create_directories(file.parent_path());
        std::ofstream(file)<<R"((lxd (kind assistant-access) (name "assistant-access") (payload ("other"))))";
    }
    IdeHost original(root/"stock",source,{}, {},{});
    IdeHost native(root/"native",source,{}, {},{},artifact);
    const auto parity=[&](const char* event,const char* project,const char* expected) {
        const auto old=original.dispatch(event,project,""), now=native.dispatch(event,project,"");
        if (old!=now || now!=read_one(expected) || read(root/"stock"/access)!=read(root/"native"/access))
            throw Error(std::string(event)+" preference differs: "+repr(old)+" vs "+repr(now));
    };
    parity("load","demo",R"((false ("other")))");
    parity("load","other",R"((true ("other")))");
    parity("remember","demo",R"((true ("demo" "other")))");
    parity("remember","demo",R"((true ("demo" "other")))");
    parity("session","demo",R"((true ("other")))");
    parity("load","demo",R"((false ("other")))");
    parity("read","other",R"((false ()))");
    for (const auto* variant:{"stock","native"})
        std::ofstream(root/variant/access)<<R"((lxd (kind assistant-access) (name "assistant-access") (payload ("demo" 7))))";
    parity("load","demo",R"((false ()))");
    std::cout << "PASS: native original Chat access preferences match project scope, persistence and malformed-file rejection\n";
} catch (const std::exception& e) {
    std::cerr << e.what() << '\n';
    return 1;
}

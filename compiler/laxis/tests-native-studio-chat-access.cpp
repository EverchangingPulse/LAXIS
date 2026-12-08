#include "ide_host.hpp"
#include "port-files.hpp"
#include <filesystem>
#include <fstream>
#include <iostream>

namespace {
std::string read(const std::filesystem::path& path) {
    std::ifstream input(path,std::ios::binary);
    if (!input) throw lisp::Error("cannot read original source");
    return {std::istreambuf_iterator<char>{input},{}};
}
std::string slice(const std::string& source,std::string_view begin,std::string_view end) {
    const auto first=source.find(begin);
    const auto last=source.find(end,first);
    if (first==std::string::npos || last==std::string::npos) throw lisp::Error("original declaration is missing");
    return source.substr(first,last-first);
}
}

int main(int argc,char** argv) try {
    using namespace lisp;
    namespace fs=std::filesystem;
    if (argc!=4) throw Error("pass original studio.lxs, sequence.lxs and a new scratch directory");
    const auto root=fs::path(argv[3]);
    if (!fs::create_directory(root)) throw Error("scratch directory already exists");
    const auto studio=read(argv[1]);
    const auto sequence=read(argv[2]);
    const auto member_start=studio.find("(defn member? (x xs)");
    const auto member_end=studio.find('\n',member_start);
    if (member_start==std::string::npos || member_end==std::string::npos) throw Error("missing original member?");
    auto prefix=studio.substr(member_start,member_end-member_start)+"\n";
    prefix+=slice(sequence,"(defn sequence-all?","\n(defn enumerate-step");
    prefix+="\n"+slice(studio,"(defn lxd-read (source)","\n(defn ps-field ");
    prefix+="\n(def project \"demo\")\n"+
        slice(studio,"(def chat-shell false)","\n(defn chat-access-document");
    prefix+="\n"+slice(studio,"(defn chat-remembered ()","\n(defn chat-save-access");
    prefix+="\n;"+std::string(70000,'x')+"\n(chat-load-access)\n";
    const auto unavailable=[](const std::string&) -> HostLoadSource {throw Error("unexpected dependency");};
    const auto load=[&](const std::string& name,std::optional<std::string_view> data,bool allowed) {
        const auto program=prefix+(allowed ? "(if chat-shell unit (error \"expected saved permission\"))"
                                          : "(if chat-shell (error \"unexpected saved permission\") unit)");
        const auto asset=laxis::aot::compile_file("<entry>",{program,"ide/studio.lxs"},unavailable);
        for (const auto* mode:{"native","reference"}) {
            const auto directory=root/name/mode;
            fs::create_directories(directory/"ide");
            if (data) std::ofstream(directory/"ide/assistant-access.lxd")<<*data;
            if (std::string_view(mode)=="native") {
                IdeHost runtime(directory,program,{},{},{},asset);
            } else {
                IdeHost runtime(directory,program);
            }
        }
    };
    load("allowed","(lxd (kind assistant-access) (name \"assistant-access\") (payload (\"other\" \"demo\")))",true);
    load("unlisted","(lxd (kind assistant-access) (name \"assistant-access\") (payload (\"other\")))",false);
    load("invalid","(lxd (kind assistant-access) (name \"assistant-access\") (payload (\"demo\" 4)))",false);
    load("missing",{},false);
    std::cout << "PASS: original Studio native startup restores only valid saved shell permission\n";
} catch (const std::exception& e) {
    std::cerr << e.what() << '\n';
    return 1;
}

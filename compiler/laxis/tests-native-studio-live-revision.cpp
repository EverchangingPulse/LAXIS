#include "ide_host.hpp"
#include "port-files.hpp"
#include <filesystem>
#include <fstream>
#include <iostream>

int main(int argc,char** argv) try {
    using namespace lisp;
    namespace fs=std::filesystem;
    if (argc!=3) throw Error("pass original studio.lxs and a new scratch directory");
    const auto root=fs::path(argv[2]);
    if (!fs::create_directory(root)) throw Error("scratch directory already exists");
    std::ifstream input(argv[1],std::ios::binary);
    if (!input) throw Error("cannot read original studio.lxs");
    const std::string source{std::istreambuf_iterator<char>{input},{}};
    const auto start=source.find("\n(defn ide-live-chat-current? ");
    const auto end=source.find("\n(defn ide-live-activate ",start);
    if (start==std::string::npos || end==std::string::npos) throw Error("missing original revision predicate");
    const auto program=source.substr(start,end-start)+R"STUDIO(
(defn dispatch (event argument edited)
  unit
  (ide-live-chat-current? edited))
)STUDIO";
    const auto reject=[](const std::string&) -> HostLoadSource {throw Error("unexpected dependency");};
    const auto image=laxis::aot::compile_file("<entry>",{program,"ide/studio.lxs"},reject);
    IdeHost original(root/"legacy",program);
    IdeHost candidate(root/"native",program,{},{},{},image);
    if (original.dispatch("inspect","",source)!=Value(true) ||
        candidate.dispatch("inspect","",source)!=Value(true))
        throw Error("unchanged Studio revision tuple was rejected");
    for (const auto* marker:{"(def ide-chat-controls-revision 3)",
                             "(def ide-git-panel-revision 13)",
                             "(def ide-recovery-revision 11)"}) {
        auto stale=source;
        const auto first=stale.find(marker);
        if (first==std::string::npos) throw Error("missing original Studio revision marker");
        stale.erase(first,std::string_view(marker).size());
        // Remove all remaining references (including the checker itself).
        for (auto next=stale.find(marker);next!=std::string::npos;next=stale.find(marker))
            stale.erase(next,std::string_view(marker).size());
        if (original.dispatch("inspect","",stale)!=Value(false) ||
            candidate.dispatch("inspect","",stale)!=Value(false))
            throw Error("stale revision string was accepted");
    }
    std::cout << "PASS: exact native Studio live-revision checking; no staged reload\n";
} catch (const std::exception& e) {
    std::cerr << e.what() << '\n';
    return 1;
}

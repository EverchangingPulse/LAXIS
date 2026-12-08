// Git path validation uses only local, synthetic Git porcelain text.
#include "ide_host.hpp"
#include "port-files.hpp"
#include <filesystem>
#include <fstream>
#include <iostream>

int main(int argc,char** argv) try {
    using namespace lisp;
    using namespace std::string_literals;
    namespace fs=std::filesystem;
    if (argc!=3) throw Error("pass original definition directory and a new test workspace");
    auto source="(def parsed nil)\n"s;
    for (const auto* name:{"member?","git-lines","git-result-lines","git-branch-ref?","git-history-choices",
                          "git-valid-file?","git-decode-quoted-path","git-decode-path","git-change-entry","git-change-choices"}) {
        std::ifstream input(fs::path(argv[1])/(std::string(name)+".lxs"));
        if (!input) throw Error(std::string("cannot read original definition ")+name);
        source.append(std::istreambuf_iterator<char>{input},{});
        source+='\n';
    }
    source+=R"LAXIS(
    (defn dispatch (event argument edited)
      (set parsed (if (eq? event "refs") (git-history-choices argument)
        (if (eq? event "changes") (git-change-choices argument) (git-change-entry argument))))
      (list parsed))
    )LAXIS";
    const auto deps=[](const std::string& path)->HostLoadSource {throw Error("unexpected dependency "+path);};
    const auto artifact=laxis::aot::compile_file("<entry>",{source,"ide/studio.lxs"},deps);
    const auto root=fs::path(argv[2]);
    if (fs::exists(root)) throw Error("workspace already exists");
    IdeHost original(root/"stock",source,{}, {},{});
    IdeHost native(root/"native",source,{}, {},{},artifact);
    const auto run=[&](const std::string& event,const std::string& data) {
        const auto old=original.dispatch(event,data,""), now=native.dispatch(event,data,"");
        if (old!=now) throw Error("native Git path result differs: "+repr(old)+" vs "+repr(now));
        return list(now).at(0);
    };
    const auto refs=list(run("refs","header\nrefs/tags/v1\nrefs/heads/main\nrefs/remotes/origin/HEAD\nrefs/remotes/origin/main\n[exit 0]"));
    if (refs.size()!=4 || list(refs.at(2)).at(1)!=Value("refs/heads/main"s) ||
        list(refs.at(3)).at(1)!=Value("refs/remotes/origin/main"s))
        throw Error("branch and remote results were not filtered");
    for (const auto& [input,expected]:{
        std::pair{" M src/α.lxs"s,"src/α.lxs"s},
        std::pair{R"(?? "some/\"profile\".lxs")"s,R"(some/"profile".lxs)"s},
        std::pair{R"(?? "unsupported/\x")"s,""s},
        std::pair{" M ../outside"s,""s}, std::pair{" M /absolute"s,""s},
        std::pair{" M folder/line\rbreak"s,""s}}) {
        if (list(run("path",input)).at(1)!=Value(expected))
            throw Error("unexpected Git path validation result");
    }
    if (run("path","short")!=Value(Nil{}) ||
        list(run("changes","header\n M src/α.lxs\nnot status\n[exit 0]")).size()!=1)
        throw Error("non-status text did not get filtered");
    std::cout << "PASS: original Git branch and path handling preserves filters, quoting and path rejection\n";
} catch (const std::exception& e) {
    std::cerr << e.what() << '\n';
    return 1;
}

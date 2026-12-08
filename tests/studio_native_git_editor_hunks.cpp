// Original Git editor hunk markers from synthetic local text.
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
    auto source=R"LAXIS(
    (load "src/lib/sequence.lxs")
    (def buffer "")
    (def lines nil)
    )LAXIS"s;
    for (const auto* name:{"member?","min","max","git-lines","git-join-lines","ag-next-token",
                          "ag-tail","ag-skip-space","ag-trim-start","ag-split-first","git-editor-first-prefixed",
                          "git-editor-section","git-editor-section-lines","git-editor-number","git-editor-range",
                          "git-editor-hunk-mark","git-editor-marker-text"}) {
        std::ifstream input(fs::path(argv[1])/(std::string(name)+".lxs"));
        if (!input) throw Error(std::string("cannot read original definition ")+name);
        source.append(std::istreambuf_iterator<char>{input},{});
        source+='\n';
    }
    source+=R"LAXIS(
    (defn dispatch (event argument edited)
      (set buffer edited)
      (set lines (git-lines argument))
      (list (git-editor-marker-text lines) (git-editor-first-prefixed lines "META:") (git-editor-section lines "BEGIN" "END")))
    )LAXIS";
    const auto lib=fs::path(argv[1])/"sequence.lxs";
    std::ifstream seq(lib);
    if (!seq) throw Error("cannot read original Sequence module");
    const std::string sequence(std::istreambuf_iterator<char>{seq},{});
    const auto deps=[&](const std::string& path)->HostLoadSource {
        if (path!="src/lib/sequence.lxs") throw Error("unexpected dependency "+path);
        return {sequence,path};
    };
    const auto artifact=laxis::aot::compile_file("<entry>",{source,"ide/studio.lxs"},deps);
    const auto root=fs::path(argv[2]);
    if (fs::exists(root)) throw Error("workspace already exists");
    for (const auto* side:{"stock","native"}) {
        const auto dest=root/side/"src/lib";
        fs::create_directories(dest);
        fs::copy_file(lib,dest/"sequence.lxs");
    }
    IdeHost original(root/"stock",source,{}, {},{});
    IdeHost native(root/"native",source,{}, {},{},artifact);
    const auto run=[&](const std::string& data,const std::string& buffer) {
        const auto old=original.dispatch("marker",data,buffer), now=native.dispatch("marker",data,buffer);
        if (old!=now) throw Error("native Git editor marker differs: "+repr(old)+" vs "+repr(now));
        return list(now);
    };
    const auto marks=run("META:α\nBEGIN\nβ\nEND\n@@ -1,0 +1,2 @@\n@@ -3,1 +3 @@\n@@ -4,1 +4,0 @@\n@@ -1,x +90000,1 @@","1\n2\n3\n4\n5");
    if (marks.at(0)!=Value("1:A\n2:A\n3:M\n5:D\n"s) || marks.at(1)!=Value("α"s) ||
        marks.at(2)!=Value(List{"β"s}))
        throw Error("editor hunk marker data is incorrect");
    if (run("@@ -1,x +3 @@\n@@ ???","abc").at(0)!=Value(""s))
        throw Error("malformed hunk produced editor markers");
    std::cout << "PASS: original Git editor hunk markers preserve insertions, changes, deletions and bounds\n";
} catch (const std::exception& e) {
    std::cerr << e.what() << '\n';
    return 1;
}

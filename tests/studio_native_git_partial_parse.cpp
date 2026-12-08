// Check original partial patch parser with local synthetic data only.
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
    (def git-partial-op "stage")
    (def git-partial-hash "")
    (def git-partial-header nil)
    (def git-partial-hunks nil)
    (def git-patch "")
    (def git-operation-notice "")
    (def git-output "")
    (def build-action nil)
    (def fixture-current true)
    (def fixture-checks 0)
    (defn git-partial-target-current? ()
      (set fixture-checks (+ fixture-checks 1))
      fixture-current)
    (defn choose-action (title event choices) (set build-action (list title event choices)))
    )LAXIS"s;
    for (const auto* name:{"member?","git-lines","git-result-lines",
                          "git-capped?","git-shell-ok?","git-valid-sha?","git-partial-prefix-lines",
                          "git-partial-body-line?","git-partial-hunks-step","git-partial-is-header?",
                          "git-partial-regular-metadata?","git-partial-parse-hash","git-partial-changed-line?","git-partial-load"}) {
        std::ifstream input(fs::path(argv[1])/(std::string(name)+".lxs"));
        if (!input) throw Error(std::string("cannot read original definition ")+name);
        source.append(std::istreambuf_iterator<char>{input},{});
        source+='\n';
    }
    source+=R"LAXIS(
    (defn dispatch (event argument edited)
      (set build-action nil)
      (set fixture-current (not (eq? event "stale")))
      (git-partial-load argument)
      (list build-action git-operation-notice git-partial-hash git-partial-header git-partial-hunks))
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
    const auto run=[&](const std::string& event,const std::string& data="") {
        const auto old=original.dispatch(event,data,""), now=native.dispatch(event,data,"");
        if (old!=now) throw Error("native partial Git target differs: "+repr(old)+" vs "+repr(now));
        return list(now);
    };
    const std::string hash="0123456789abcdef0123456789abcdef01234567";
    const std::string prefix="header\nLAXIS-PATCH-HASH:"+hash+"\n";
    const std::string patch="diff --git a/file b/file\nindex 1234567..abcdef1 100644\n--- a/file\n+++ b/file\n@@ -1 +1 @@\n-α\n+β\n[exit 0]";
    const auto valid=run("load",prefix+patch);
    if (list(valid.at(0)).at(1)!=Value("git-partial-hunk-selected"s) ||
        valid.at(2)!=Value(hash) || list(valid.at(3)).size()!=3 || list(valid.at(4)).size()!=1)
        throw Error("valid textual hunk did not produce original choices");
    const auto link=run("load",prefix+"new file mode 120000\n"+patch);
    if (link.at(0)!=Value(Nil{}) || repr(link.at(1)).find("No supported textual hunks")==std::string::npos)
        throw Error("symlink metadata did not block partial editing");
    if (run("load",prefix+"old mode 100755\n"+patch).at(0)!=Value(Nil{}) ||
        run("load",prefix+"LAXIS-PATCH-HASH:"+hash+"\n"+patch).at(0)!=Value(Nil{}) ||
        run("load",prefix+"\r\n"+patch).at(0)!=Value(Nil{}))
        throw Error("ambiguous hash, CRLF or mode changes were accepted");
    const auto stale=run("stale",prefix+patch);
    if (stale.at(0)!=Value(Nil{}) || stale.at(1)!=Value("Cannot load current partial changes."s))
        throw Error("stale partial target accepted a patch");
    std::cout << "PASS: original Git partial patch parser preserves textual hunks and refusal gates\n";
} catch (const std::exception& e) {
    std::cerr << e.what() << '\n';
    return 1;
}

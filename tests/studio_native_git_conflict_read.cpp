// Verify conflict stage reads using inert requests and synthetic metadata only.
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
    (def git-conflict-active false)
    (def git-conflict-path "")
    (def git-conflict-hash "")
    (def git-conflict-base "")
    (def git-conflict-ours "")
    (def git-conflict-theirs "")
    (def git-conflict-worktree "")
    (def git-conflict-view-mode "sides")
    (def git-conflict-stages nil)
    (def git-output "")
    (def git-ready true)
    (def git-admin-root "")
    (def git-admin-kind "")
    (def git-target "/fixture")
    (def build-action nil)
    (def choices nil)
    (def text-body "")
    (defn git-admin-begin (kind) (set git-admin-kind kind) (set git-admin-root git-target))
    (defn git-admin-read (kind command) (set build-action (list "inert" kind command)))
    )LAXIS"s;
    for (const auto* name:{"member?","git-shell-quote","git-valid-file?","git-valid-sha?","git-lines","git-result-lines",
                          "git-capped?","git-shell-ok?","git-decode-quoted-path","git-decode-path","git-change-entry",
                          "git-change-choices","git-entry-status","git-conflict-status?","git-partial-parse-hash",
                          "git-partial-snapshot-command","git-partial-hash-expression","git-admin-current?",
                          "git-conflict-reset","git-conflict-menu","git-conflict-choices","git-conflict-fingerprint",
                          "git-conflict-snapshot","git-conflict-stage-number","git-conflict-stage-line?",
                          "git-conflict-current?","git-conflict-load-stage","git-shell-body",
                          "git-conflict-snapshot-result","git-conflict-load-worktree"}) {
        std::ifstream input(fs::path(argv[1])/(std::string(name)+".lxs"));
        if (!input) throw Error(std::string("cannot read original definition ")+name);
        source.append(std::istreambuf_iterator<char>{input},{});
        source+='\n';
    }
    source+=R"LAXIS(
    (defn dispatch (event argument edited)
      (set build-action nil)
      (if (eq? event "menu") (git-conflict-menu)
        (if (eq? event "snapshot") (git-conflict-snapshot argument)
          (if (eq? event "result") (git-conflict-snapshot-result argument)
            (if (eq? event "choices") (set choices (git-conflict-choices argument))
              (if (eq? event "body") (set text-body (git-shell-body argument))
                (git-conflict-load-worktree))))))
      (list build-action git-conflict-path (git-conflict-current?) git-conflict-stages git-output choices text-body))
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
    if (list(run("menu","").at(0)).at(1)!=Value("conflict-list"s) ||
        run("snapshot","../outside").at(0)!=Value(Nil{}))
        throw Error("unsafe conflict path was accepted");
    const auto choices=run("choices","header\nUU file α\n M ordinary\nUU ../outside\n[exit 0]");
    if (list(choices.at(5)).size()!=1 || list(list(choices.at(5)).at(0)).at(1)!=Value("file α"s))
        throw Error("conflicts did not filter unsafe and unconflicted paths");
    const auto snapshot=run("snapshot","file α");
    if (list(snapshot.at(0)).at(1)!=Value("conflict-snapshot"s) || snapshot.at(1)!=Value("file α"s))
        throw Error("safe path did not generate inert conflict snapshot action");
    const std::string hash="0123456789abcdef0123456789abcdef01234567";
    const auto valid=run("result","header\nLAXIS-PATCH-HASH:"+hash+"\n100644 abcdef 1\tfile α\n100755 abcdef 3\tfile α\n[exit 0]");
    if (list(valid.at(0)).at(1)!=Value("conflict-base"s) || valid.at(2)!=Value(true) ||
        valid.at(3)!=Value(List{"1"s,"3"s}))
        throw Error("regular conflict stages were not admitted");
    if (run("result","header\nLAXIS-PATCH-HASH:"+hash+"\n120000 abcdef 1\tfile α\n[exit 0]").at(0)!=Value(Nil{}))
        throw Error("symlink conflict metadata was accepted");
    if (run("body","header\nText α\n[exit 0]").at(6)!=Value("Text α"s))
        throw Error("conflict stage body did not preserve text");
    std::cout << "PASS: original Git conflict stage reader preserves path, metadata and local text guards\n";
} catch (const std::exception& e) {
    std::cerr << e.what() << '\n';
    return 1;
}

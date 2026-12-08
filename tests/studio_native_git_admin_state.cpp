// Verify reset of original Studio state, with no commands or outside services.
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
    (def git-admin-kind "bisect") (def git-admin-source "source") (def git-admin-root "old")
    (def git-admin-command "inert") (def git-admin-description "old") (def git-admin-choices '(1))
    (def git-admin-target "old") (def git-report-kind "old") (def git-report-items '(1))
    (def git-history-ref "old") (def git-history-filter "old") (def git-history-filter-value "old")
    (def git-history-mode "old") (def git-history-page 3) (def git-history-more true)
    (def git-conflict-active true) (def git-conflict-path "old") (def git-conflict-hash "old")
    (def git-conflict-base "old") (def git-conflict-ours "old") (def git-conflict-theirs "old")
    (def git-conflict-worktree "old") (def git-conflict-view-mode "old") (def git-conflict-stages '(1))
    (def git-rebase-base "old") (def git-rebase-head "old") (def git-rebase-branch "old")
    (def git-rebase-rows '(1)) (def git-rebase-selected 3)
    (def git-bisect-head "old") (def git-bisect-branch "old")
    (def git-bisect-fingerprint "old") (def git-bisect-good "old")
    (def git-stash-entries '(1)) (def git-stash-selected-ref "old") (def git-stash-selected-sha "old")
    (def github-repository "old") (def github-mode "old") (def github-page 3) (def github-request "old")
    (def github-entries '(1)) (def github-selected "old") (def github-head "old")
    (def github-draft '(1)) (def github-confirmation '(1)) (def github-active-request "old")
    (def github-request-sequence 23) (def git-target "/fixture")
    )LAXIS"s;
    for (const auto* name:{"git-conflict-reset","git-rebase-reset","git-bisect-reset-state",
                          "git-stash-reset-state","github-reset","git-admin-reset"}) {
        std::ifstream input(fs::path(argv[1])/(std::string(name)+".lxs"));
        if (!input) throw Error(std::string("cannot read original definition ")+name);
        source.append(std::istreambuf_iterator<char>{input},{});
        source+='\n';
    }
    source+=R"LAXIS(
    (defn dispatch (event argument edited)
      (git-admin-reset)
      (cons (cons git-admin-kind (cons git-admin-source (cons git-admin-root (cons git-admin-command (cons git-admin-description (cons git-admin-choices (cons git-admin-target nil)))))))
        (cons (cons git-report-kind (cons git-report-items (cons git-history-ref (cons git-history-filter (cons git-history-filter-value (cons git-history-mode (cons git-history-page (cons git-history-more nil))))))))
        (cons (cons git-conflict-active (cons git-conflict-path (cons git-conflict-hash (cons git-conflict-base (cons git-conflict-ours (cons git-conflict-theirs (cons git-conflict-worktree (cons git-conflict-view-mode (cons git-conflict-stages nil)))))))))
        (cons (cons git-rebase-base (cons git-rebase-head (cons git-rebase-branch (cons git-rebase-rows (cons git-rebase-selected nil)))))
        (cons (list git-bisect-head git-bisect-branch git-bisect-fingerprint git-bisect-good)
        (cons (list git-stash-entries git-stash-selected-ref git-stash-selected-sha)
        (cons (cons github-repository (cons github-mode (cons github-page (cons github-request (cons github-entries (cons github-selected (cons github-head (cons github-draft (cons github-confirmation (cons github-active-request nil))))))))))
        (cons (list github-request-sequence git-target)
        nil)))))))))
    )LAXIS";
    const auto artifact=laxis::aot::compile_file("<entry>",{source,"ide/studio.lxs"},{});
    const auto root=fs::path(argv[2]);
    if (fs::exists(root)) throw Error("workspace already exists");
    fs::create_directories(root/"stock");
    fs::create_directories(root/"native");
    IdeHost original(root/"stock",source,{}, {},{});
    IdeHost native(root/"native",source,{}, {},{},artifact);
    for (int i=0;i<2;++i) {
        const auto old=original.dispatch("reset","",""), now=native.dispatch("reset","","");
        if (old!=now) throw Error("native admin reset differs: "+repr(old)+" vs "+repr(now));
        const auto values=list(now);
        const auto retained=list(values.at(7));
        if (list(values.at(1)).at(2)!=Value("all"s) ||
            list(values.at(3)).at(4)!=Value(std::int64_t{-1}) ||
            list(values.at(6)).at(1)!=Value("pulls"s) ||
            retained.at(0)!=Value(std::int64_t{23}) || retained.at(1)!=Value("/fixture"s))
            throw Error("invalid reset or repo/request sequence not retained");
    }
    std::cout << "PASS: original Git admin reset clears session state, preserves target/sequence, and is idempotent\n";
} catch (const std::exception& e) {
    std::cerr << e.what() << '\n';
    return 1;
}

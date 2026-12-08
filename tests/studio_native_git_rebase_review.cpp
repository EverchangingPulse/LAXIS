// Verify rebase review and guarded confirmation records; no mutation or command execution.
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
    (def git-ready true) (def git-target "/fixture") (def git-admin-root "/fixture")
    (def git-admin-kind "interactive-rebase") (def git-admin-command "inert")
    (def git-admin-source "") (def git-admin-target "") (def git-admin-description "") (def git-admin-choices nil)
    (def git-rebase-base "abcd") (def git-rebase-head "ef01") (def git-rebase-branch "refs/heads/topic")
    (def git-rebase-rows '(("pick" "0123" "first") ("edit" "4567" "second")))
    (def git-rebase-selected -1)
    (def git-output "") (def build-action nil)
    (defn choose-action (title event choices) (set build-action (list title event choices)))
    (defn prompt-action (title hint event initial) (set build-action (list title hint event initial)))
    (defn git-admin-read (kind command) (set build-action (list "inert" kind command)))
    )LAXIS"s;
    for (const auto* name:{"member?","git-shell-quote","git-admin-current?","git-admin-confirm",
                          "git-admin-clean-guard","git-sequencer-idle-guard","git-rebase-reset",
                          "git-rebase-current?","git-rebase-plan-menu","git-rebase-plan-valid?",
                          "git-rebase-todo","git-rebase-sequence-editor","git-rebase-guard",
                          "git-rebase-backup-command","git-rebase-review","git-rebase-selection"}) {
        std::ifstream input(fs::path(argv[1])/(std::string(name)+".lxs"));
        if (!input) throw Error(std::string("cannot read original definition ")+name);
        source.append(std::istreambuf_iterator<char>{input},{});
        source+='\n';
    }
    source+=R"LAXIS(
    (defn dispatch (event argument edited)
      (set build-action nil)
      (cond
        ((eq? event "selection") (git-rebase-selection argument))
        ((eq? event "invalid") (set git-rebase-rows '(("squash" "0123" "first"))) (set git-admin-command ""))
        ((eq? event "stale") (set git-admin-root "/different") (set git-admin-command "")))
      (list build-action git-admin-command git-output git-rebase-selected))
    )LAXIS";
    const auto artifact=laxis::aot::compile_file("<entry>",{source,"ide/studio.lxs"},{});
    const auto root=fs::path(argv[2]);
    if (fs::exists(root)) throw Error("workspace already exists");
    fs::create_directories(root/"stock");
    fs::create_directories(root/"native");
    IdeHost original(root/"stock",source,{}, {},{});
    IdeHost native(root/"native",source,{}, {},{},artifact);
    const auto run=[&](const std::string& event,const std::string& data="") {
        const auto old=original.dispatch(event,data,""), now=native.dispatch(event,data,"");
        if (old!=now) throw Error("native admin UI differs: "+repr(old)+" vs "+repr(now));
        return list(now);
    };
    const auto selected=run("selection","1");
    if (list(selected.at(0)).at(1)!=Value("git-rebase-edit"s) ||
        selected.at(3)!=Value(std::int64_t{1}))
        throw Error("valid plan entry did not open its edit menu");
    if (run("selection","999").at(0)!=Value(Nil{})) throw Error("invalid index opened edit menu");
    const auto review=run("selection","start");
    const auto record=repr(review.at(1));
    if (list(review.at(0)).at(1)!=Value("git-admin-confirm"s) ||
        record.find("HEAD or branch changed")==std::string::npos ||
        record.find("refs/heads/laxis/recovery-ef01")==std::string::npos)
        throw Error("rebase must be confirmed with checkout guard and recovery reference");
    (void)run("invalid");
    const auto invalid=run("selection","start");
    if (invalid.at(1)!=Value(""s) || list(invalid.at(0)).at(1)!=Value("git-rebase-selection"s))
        throw Error("invalid plan was offered a confirmation");
    (void)run("selection","cancel");
    if (run("selection","start").at(0)!=Value(Nil{})) throw Error("cancel did not close plan");
    (void)run("stale");
    if (run("selection","start").at(0)!=Value(Nil{})) throw Error("stale plan was offered confirmation");
    std::cout << "PASS: original Git rebase review preserves current checkout and recovery confirmation gates\n";
} catch (const std::exception& e) {
    std::cerr << e.what() << '\n';
    return 1;
}

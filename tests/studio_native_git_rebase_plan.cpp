// Verify rebase plan parsing and editing; never execute a command.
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
    (load "src/lib/math.lxs")
    (def git-ready true) (def git-target "/fixture") (def git-admin-root "/fixture")
    (def git-admin-kind "interactive-rebase") (def git-admin-command "inert")
    (def git-admin-source "") (def git-admin-target "") (def git-admin-description "") (def git-admin-choices nil)
    (def git-rebase-base "") (def git-rebase-head "") (def git-rebase-branch "")
    (def git-rebase-rows nil) (def git-rebase-selected -1)
    (def git-output "") (def build-action nil)
    (defn choose-action (title event choices) (set build-action (list title event choices)))
    (defn prompt-action (title hint event initial) (set build-action (list title hint event initial)))
    (defn git-admin-read (kind command) (set build-action (list "inert" kind command)))
    )LAXIS"s;
    for (const auto* name:{"member?","git-shell-quote","git-lines","git-result-lines","git-capped?","git-shell-ok?",
                          "git-admin-begin","git-admin-current?","git-admin-clean-guard","git-sequencer-idle-guard",
                          "git-valid-sha?","git-rebase-reset","git-rebase-current?","git-rebase-plan-menu",
                          "git-rebase-start","git-rebase-base-selected","git-rebase-marker","git-rebase-plan-result",
                          "git-report-commit","git-rebase-plan-valid?","git-rebase-todo","git-rebase-swap","git-rebase-edit"}) {
        std::ifstream input(fs::path(argv[1])/(std::string(name)+".lxs"));
        if (!input) throw Error(std::string("cannot read original definition ")+name);
        source.append(std::istreambuf_iterator<char>{input},{});
        source+='\n';
    }
    source+=R"LAXIS(
    (defn dispatch (event argument edited)
      (set build-action nil)
      (cond
        ((eq? event "start") (git-rebase-start))
        ((eq? event "base") (git-rebase-base-selected argument))
        ((eq? event "results") (git-rebase-plan-result argument))
        ((eq? event "first") (set git-rebase-selected 0) (git-rebase-edit argument))
        ((eq? event "second") (set git-rebase-selected 1) (git-rebase-edit argument)))
      (list build-action git-output (git-rebase-plan-valid?) (git-rebase-todo)))
    )LAXIS";
    const auto lib=fs::path(argv[1])/"sequence.lxs";
    std::ifstream seq(lib);
    if (!seq) throw Error("cannot read original Sequence module");
    const std::string sequence(std::istreambuf_iterator<char>{seq},{});
    std::ifstream math_input(fs::path(argv[1])/"math.lxs");
    if (!math_input) throw Error("cannot read original Math module");
    const std::string math(std::istreambuf_iterator<char>{math_input},{});
    const auto deps=[&](const std::string& path)->HostLoadSource {
        if (path=="src/lib/math.lxs") return {math,path};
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
        fs::copy_file(fs::path(argv[1])/"math.lxs",dest/"math.lxs");
    }
    IdeHost original(root/"stock",source,{}, {},{});
    IdeHost native(root/"native",source,{}, {},{},artifact);
    const auto run=[&](const std::string& event,const std::string& data="") {
        const auto old=original.dispatch(event,data,""), now=native.dispatch(event,data,"");
        if (old!=now) throw Error("native admin UI differs: "+repr(old)+" vs "+repr(now));
        return list(now);
    };
    const auto start=run("start");
    if (list(start.at(0)).at(2)!=Value("git-rebase-base"s))
        throw Error("rebase start did not request base commit");
    if (run("base","not a sha").at(0)!=Value(Nil{})) throw Error("invalid base generated request");
    if (list(run("base","abcd").at(0)).at(1)!=Value("interactive-rebase-plan"s))
        throw Error("valid base did not request an inert plan");
    const auto records="fixture\nLAXIS-BASE:abcd\nLAXIS-HEAD:ef01\nLAXIS-BRANCH:refs/heads/topic\n"s;
    const auto commits="LAXIS-COMMIT:abcd11 first change\nLAXIS-COMMIT:ef0122 second change\n[exit 0]"s;
    const auto good=run("results",records+commits);
    if (list(good.at(0)).at(1)!=Value("git-rebase-selection"s) ||
        good.at(2)!=Value(true) || good.at(3)!=Value("pick abcd11\npick ef0122\n"s))
        throw Error("valid plan did not preserve original order");
    if (run("first","squash").at(2)!=Value(false)) throw Error("first retained squash was valid");
    if (run("first","edit").at(2)!=Value(true)) throw Error("first retained edit was invalid");
    if (run("second","up").at(3)!=Value("pick ef0122\nedit abcd11\n"s))
        throw Error("plan did not swap exact entries");
    (void)run("start");
    const auto invalid=run("results",records+"LAXIS-BASE:ffff\n"+commits);
    if (invalid.at(0)!=Value(Nil{}) || invalid.at(2)!=Value(false))
        throw Error("duplicate base marker produced a plan");
    std::cout << "PASS: original Git rebase plans preserve parsing, validation, ordering and editing\n";
} catch (const std::exception& e) {
    std::cerr << e.what() << '\n';
    return 1;
}

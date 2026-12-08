// Compare original tab lifecycle with inert changes and refresh fixtures.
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
    (def git-file "α.lxs")
    (def git-files '((set fixture-protected 99)))
    (def git-files-visible true)
    (def git-change-view true)
    (def git-diff-mode "staged")
    (def git-diff-style "split")
    (def git-patch "original")
    (def git-output "output")
    (def git-compare-kind "")
    (def git-compare-left "left")
    (def git-compare-right "right")
    (def git-compare-options '("one" "two"))
    (def git-file-filter "staged")
    (def git-operation-notice "")
    (def git-diff-tab "tab-1")
    (def git-diff-tabs '(("tab-1" "Initial" nil)))
    (def git-report-kind "History")
    (def git-report-items '(item))
    (def git-conflict-active true)
    (def git-diff-focused false)
    (def chat-focused true)
    (def fixture-protected 7)
    (def git-diff-next 1)
    (def panel "Console")
    (def bottom-visible false)
    (def adaptive-destination "")
    (def adaptive-prefer "")
    (def fixture-action "")
    (defn git-changes-menu () (set fixture-action "changes"))
    (defn git-compare-refresh () (set fixture-action "compare"))
    )LAXIS"s;
    for (const auto* name:{"git-diff-state-keys","git-tab-title","git-tab-save","git-tab-restore","git-tab-reset","git-tab-new","git-tabs-clear","git-tab-close","git-tab-back","git-tab-command"}) {
        std::ifstream input(fs::path(argv[1])/(std::string(name)+".lxs"));
        if (!input) throw Error(std::string("cannot read original definition ")+name);
        source.append(std::istreambuf_iterator<char>{input},{});
        source+='\n';
    }
    source+=R"LAXIS(
    (defn dispatch (event argument edited)
      (set fixture-action "")
      (if (eq? event "clear") (git-tabs-clear)
        (if (eq? event "seed") (do (set git-diff-focused true) (set git-file argument))
          (git-tab-command event argument)))
      (list git-file git-diff-tab git-diff-tabs git-diff-focused panel fixture-action))
    )LAXIS";
    const auto deps=[](const std::string& path)->HostLoadSource {throw Error("unexpected dependency "+path);};
    const auto artifact=laxis::aot::compile_file("<entry>",{source,"ide/studio.lxs"},deps);
    const auto root=fs::path(argv[2]);
    if (fs::exists(root)) throw Error("workspace already exists");
    IdeHost original(root/"stock",source,{}, {},{});
    IdeHost native(root/"native",source,{}, {},{},artifact);
    const auto run=[&](const std::string& event,const std::string& data="") {
        const auto old=original.dispatch(event,data,""), now=native.dispatch(event,data,"");
        if (old!=now) throw Error("native Git tab state differs: "+repr(old)+" vs "+repr(now));
        return list(now);
    };
    (void)run("seed","α.lxs");
    const auto created=run("git-diff-new");
    if (created.at(1)!=Value("2"s) || list(created.at(2)).size()!=2 || created.at(5)!=Value("changes"s))
        throw Error("new native tab did not preserve original action and identifiers");
    (void)run("seed","β.lxs");
    const auto selected=run("git-diff-tab","tab-1");
    if (selected.at(0)!=Value("α.lxs"s) || selected.at(1)!=Value("tab-1"s))
        throw Error("switching tabs did not restore original selection");
    const auto closed=run("git-diff-close");
    if (closed.at(0)!=Value("β.lxs"s) || closed.at(1)!=Value("2"s) || list(closed.at(2)).size()!=1)
        throw Error("closing native tab did not select remaining tab");
    const auto back=run("git-diff-back");
    if (back.at(3)!=Value(false) || back.at(4)!=Value("Git"s))
        throw Error("back did not return to the Git panel");
    const auto clear=run("clear");
    if (clear.at(1)!=Value(""s) || clear.at(2)!=Value(Nil{}) || clear.at(3)!=Value(false))
        throw Error("tab clear did not reset the model");
    std::cout << "PASS: original Git tab controls preserve creation, switching, closing and clearing\n";
} catch (const std::exception& e) {
    std::cerr << e.what() << '\n';
    return 1;
}

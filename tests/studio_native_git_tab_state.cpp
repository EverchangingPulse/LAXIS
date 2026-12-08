// Verify the original tab snapshot operations without interpreter fallback.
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
    )LAXIS"s;
    for (const auto* name:{"git-diff-state-keys","git-tab-title","git-tab-save","git-tab-restore"}) {
        std::ifstream input(fs::path(argv[1])/(std::string(name)+".lxs"));
        if (!input) throw Error(std::string("cannot read original definition ")+name);
        source.append(std::istreambuf_iterator<char>{input},{});
        source+='\n';
    }
    source+=R"LAXIS(
    (defn dispatch (event argument edited)
      (if (eq? event "save") (git-tab-save)
        (if (eq? event "restore") (git-tab-restore argument)
          (if (eq? event "mutate")
            (do (set git-file "changed") (set git-files nil) (set git-diff-style "unified"))
            (if (eq? event "unknown-key")
              (do (set git-diff-tabs '(("bad" "Bad" ((fixture-protected 99)))))
                (git-tab-restore "bad")) unit))))
      (list git-file git-files git-diff-style git-diff-tabs git-diff-focused chat-focused fixture-protected))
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
    const auto saved=list(list(run("save").at(3)).at(0));
    if (saved.at(1)!=Value("α.lxs"s) || list(saved.at(2)).size()!=14)
        throw Error("tab snapshot did not capture all original keys");
    (void)run("mutate");
    const auto restored=run("restore","tab-1");
    if (restored.at(0)!=Value("α.lxs"s) || restored.at(1)!=read_one("((set fixture-protected 99))") ||
        restored.at(2)!=Value("split"s) || restored.at(4)!=Value(true) ||
        restored.at(5)!=Value(false) || restored.at(6)!=Value(std::int64_t{7}))
        throw Error("tab restore did not preserve original data without evaluating a quoted value");
    (void)run("restore","missing");
    bool rejected=false;
    try { (void)native.dispatch("unknown-key","",""); }
    catch (const std::exception& e) { rejected=std::string(e.what()).find("unsupported native Git tab state key")!=std::string::npos; }
    if (!rejected || list(native.dispatch("inspect","","")).at(6)!=Value(std::int64_t{7}))
        throw Error("unrecognized tab snapshot key was not rejected before assignment");
    std::cout << "PASS: original Git tab snapshots round-trip known state and reject an out-of-scope key without eval\n";
} catch (const std::exception& e) {
    std::cerr << e.what() << '\n';
    return 1;
}

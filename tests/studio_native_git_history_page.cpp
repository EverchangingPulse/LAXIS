// Git history paging and rendering use inert records only, no Git command or device.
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
    (def git-ready true)
    (def git-history-mode "history") (def git-history-page 0) (def git-history-more false)
    (def git-history-ref "all") (def git-history-filter "") (def git-history-filter-value "")
    (def git-report-items '(("Branch graph" "") ("Example commit" "abcd")))
    (def git-report-kind "History") (def build-action nil)
    (defn git-admin-read (kind command) (set build-action (list "inert" kind command)))
    )LAXIS"s;
    const auto read=[&](const std::string& name){
        std::ifstream input(fs::path(argv[1])/(name+".lxs"));
        if (!input) throw Error("cannot read original definition "+name);
        return std::string(std::istreambuf_iterator<char>{input},{});
    };
    const auto ui=read("ui-original");
    const auto group_end=ui.find("(defn label ");
    if (group_end==std::string::npos) throw Error("missing original UI container macro group");
    source+=ui.substr(0,group_end);
    source+=read("label")+read("button");
    for (const auto* name:{"member?","git-shell-quote","git-history-page-size","git-history-paged?",
                          "git-report-page-controls","git-report-row","git-report-view","git-history-page-options",
                          "git-history-browser-command","git-history-file-command","git-reflog-command",
                          "git-history-load-page","git-history-browser","git-history-page-event"}) {
        source+=read(name);
        source+='\n';
    }
    source+=R"LAXIS(
    (defn dispatch (event argument edited)
      (set build-action nil)
      (cond
        ((eq? event "open") (git-history-browser))
        ((eq? event "page") (git-history-page-event argument))
        ((eq? event "mode") (set git-history-mode argument) (set git-history-page 0) (git-history-load-page))
        ((eq? event "has-more") (set git-history-more true))
        ((eq? event "file-filter") (set git-history-filter "file") (set git-history-filter-value argument))
        ((eq? event "render") (set build-action (git-report-view 1))))
      (list build-action git-history-page git-history-mode))
    )LAXIS";
    const auto deps=[](const std::string& path)->HostLoadSource {throw Error("unexpected dependency "+path);};
    const auto artifact=laxis::aot::compile_file("<entry>",{source,"ide/studio.lxs"},deps);
    const auto root=fs::path(argv[2]);
    if (fs::exists(root)) throw Error("workspace already exists");
    IdeHost original(root/"stock",source,{}, {},{});
    IdeHost native(root/"native",source,{}, {},{},artifact);
    const auto run=[&](const std::string& mode,const std::string& data) {
        const auto old=original.dispatch(mode,data,""), now=native.dispatch(mode,data,"");
        if (old!=now) throw Error("native Git render differs: "+repr(old)+" vs "+repr(now));
        return list(now);
    };
    const auto normal=run("open","");
    if (list(normal.at(0)).at(1)!=Value("history-browser"s) ||
        repr(normal.at(0)).find("--skip=0 -n 51")==std::string::npos)
        throw Error("history first page record differs");
    if (run("page","next").at(0)!=Value(Nil{})) throw Error("disabled next page generated an action");
    (void)run("has-more","");
    const auto next=run("page","next");
    if (next.at(1)!=Value(std::int64_t{1}) || repr(next.at(0)).find("--skip=50 -n 51")==std::string::npos)
        throw Error("next page offset is wrong");
    const auto view=repr(run("render","").at(0));
    if (view.find("Page 2")==std::string::npos || view.find("Example commit")==std::string::npos ||
        view.find("Branch graph")==std::string::npos) throw Error("history report lost page or rows");
    if (run("page","previous").at(1)!=Value(std::int64_t{0}))
        throw Error("previous page did not return to first page");
    (void)run("file-filter","file α.lxs");
    const auto file=run("mode","file");
    if (repr(file.at(0)).find("--follow")==std::string::npos ||
        repr(file.at(0)).find("file α.lxs")==std::string::npos)
        throw Error("file mode lost its path");
    if (list(run("mode","reflog").at(0)).at(1)!=Value("reflog-browser"s))
        throw Error("reflog did not return its own request kind");
    std::cout << "PASS: original Git history paging preserves offsets, view and request records\n";
} catch (const std::exception& e) {
    std::cerr << e.what() << '\n';
    return 1;
}

// Compare choices preserve original path/ref validation and inert prompts.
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
    (def parsed nil)
    (def build-action nil)
    (def git-compare-kind "files")
    (def git-compare-left "")
    (def git-compare-right "")
    (def git-compare-options nil)
    (def git-output "")
    (defn choose-action (title event choices) (set build-action (list title event choices)))
    (defn prompt-action (title hint event initial) (set build-action (list title hint event initial)))
    (defn git-compare-refresh () (set build-action (list "fixture-refresh" git-compare-left git-compare-right)))
    )LAXIS"s;
    for (const auto* name:{"member?","sequence-all?","ps-unique","git-shell-quote","git-lines","git-result-lines",
                          "git-branch-ref?","git-history-choices","git-valid-file?","git-valid-sha?",
                          "git-decode-quoted-path","git-decode-path","git-compare-choice-list","git-compare-pick",
                          "git-compare-valid?","git-compare-select","git-compare-revision-args","git-compare-status-entry"}) {
        std::ifstream input(fs::path(argv[1])/(std::string(name)+".lxs"));
        if (!input) throw Error(std::string("cannot read original definition ")+name);
        source.append(std::istreambuf_iterator<char>{input},{});
        source+='\n';
    }
    source+=R"LAXIS(
    (defn dispatch (event argument edited)
      (set build-action nil)
      (if (eq? event "mode") (set git-compare-kind argument)
        (if (eq? event "choices") (set git-compare-options (git-compare-choice-list argument))
          (if (eq? event "entry") (set parsed (git-compare-status-entry argument))
            (if (eq? event "args") (set parsed (git-compare-revision-args))
              (git-compare-select event argument)))))
      (list git-compare-options build-action git-output git-compare-left git-compare-right parsed))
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
        return list(now);
    };
    auto choices=list(run("choices","header\nfile α\nfile α\n/absolute\n../parent\n[exit 0]").at(0));
    if (choices.size()!=2 || list(choices.at(0)).at(1)!=Value("file α"s))
        throw Error("file comparison choices did not filter or deduplicate");
    if (list(run("before","!manual").at(1)).at(2)!=Value("git-compare-before-value"s))
        throw Error("manual file picker did not emit original prompt");
    if (run("before","../parent").at(1)!=Value(Nil{}))
        throw Error("unsafe comparison was accepted");
    const auto selected=run("before","file α");
    if (selected.at(3)!=Value("file α"s) || list(selected.at(1)).at(1)!=Value("git-compare-after"s))
        throw Error("before selection did not offer after options");
    if (list(run("after","file β").at(1)).at(0)!=Value("fixture-refresh"s))
        throw Error("after selection did not request comparison");
    (void)run("mode","branches");
    choices=list(run("choices","header\nrefs/heads/main\nrefs/remotes/origin/HEAD\nrefs/tags/v1\n[exit 0]").at(0));
    if (choices.size()!=1 || list(choices.at(0)).at(1)!=Value("refs/heads/main"s))
        throw Error("branch comparison choices differ");
    (void)run("mode","commits");
    choices=list(run("choices","header\nabcdef1 label\nnot-a-sha label\n[exit 0]").at(0));
    if (choices.size()!=2 || list(choices.at(0)).at(1)!=Value("abcdef1"s))
        throw Error("commit comparison choices differ");
    (void)run("before","abcdef1");
    (void)run("after","bcd0123");
    if (run("args","").at(5)!=Value("'abcdef1^{commit}' 'bcd0123^{commit}'"s))
        throw Error("revision argument quoting differs");
    if (list(run("entry","M\tfile α").at(5)).at(1)!=Value("file α"s))
        throw Error("comparison status path was lost");
    std::cout << "PASS: original Git comparison choices preserve filters, validation and prompts\n";
} catch (const std::exception& e) {
    std::cerr << e.what() << '\n';
    return 1;
}

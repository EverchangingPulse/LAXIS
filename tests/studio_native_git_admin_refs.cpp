// Verify inert remote and tag prompts with HTTPS validation; never confirm a live mutation.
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
    (def git-ready true) (def git-target "/fixture") (def git-admin-root "/fixture")
    (def git-admin-kind "") (def git-admin-command "")
    (def git-admin-source "") (def git-admin-target "") (def git-admin-description "") (def git-admin-choices nil)
    (def git-output "") (def build-action nil)
    (defn choose-action (title event choices) (set build-action (list title event choices)))
    (defn prompt-action (title hint event initial) (set build-action (list title hint event initial)))
    (defn git-admin-read (kind command) (set build-action (list "inert" kind command)))
    )LAXIS"s;
    for (const auto* name:{"member?","git-shell-quote","git-lines","git-result-lines",
                          "git-admin-begin","git-admin-current?","git-admin-confirm",
                          "git-admin-name?","git-admin-short-ref","git-admin-ref-list",
                          "git-admin-remote-menu","git-admin-remote-action","git-admin-remote-selected",
                          "git-admin-url?","git-admin-url","git-admin-tag-menu","git-admin-tag-action",
                          "git-admin-tag-selected","git-admin-name"}) {
        std::ifstream input(fs::path(argv[1])/(std::string(name)+".lxs"));
        if (!input) throw Error(std::string("cannot read original definition ")+name);
        source.append(std::istreambuf_iterator<char>{input},{});
        source+='\n';
    }
    source+=R"LAXIS(
    (defn dispatch (event argument edited)
      (set build-action nil)
      (cond
        ((eq? event "refs") (set build-action (git-admin-ref-list argument "refs/tags/")))
        ((eq? event "remotes") (git-admin-remote-menu))
        ((eq? event "remote-action") (git-admin-remote-action argument))
        ((eq? event "remote-selected") (git-admin-remote-selected argument))
        ((eq? event "url") (git-admin-url argument))
        ((eq? event "tags") (git-admin-tag-menu))
        ((eq? event "tag-action") (git-admin-tag-action argument))
        ((eq? event "tag-selected") (git-admin-tag-selected argument))
        ((eq? event "name") (git-admin-name argument)))
      (list build-action git-admin-command git-admin-source git-output))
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
        if (old!=now) throw Error("native admin UI differs: "+repr(old)+" vs "+repr(now));
        return list(now);
    };
    const auto refs=run("refs","fixture output\nrefs/heads/main\nrefs/tags/v1\n[exit 0]");
    if (repr(refs.at(0))!="((\"v1\" \"refs/tags/v1\"))") throw Error("wrong tag reference parsing");
    if (list(run("remotes").at(0)).at(1)!=Value("git-admin-remote-action"s))
        throw Error("remote menu did not preserve event key");
    if (list(run("remote-action","add").at(0)).at(2)!=Value("git-admin-name"s))
        throw Error("add remote did not request a name");
    if (list(run("name","safe-origin").at(0)).at(2)!=Value("git-admin-url"s))
        throw Error("add remote did not request HTTPS URL");
    for (const auto* bad:{"http://example.invalid/r","https://u@example.invalid/r","https://example.invalid/has space",
                         "https://example.invalid/r?q=v","https://"}) {
        if (run("url",bad).at(0)!=Value(Nil{})) throw Error("unsupported remote URL prompted mutation");
    }
    const auto url=run("url","https://example.invalid/repo");
    if (list(url.at(0)).at(1)!=Value("git-admin-confirm"s) ||
        repr(url.at(1)).find("https://example.invalid/repo")==std::string::npos)
        throw Error("valid URL did not remain behind confirmation");
    (void)run("remote-action","url");
    if (run("remote-selected","bad remote").at(0)!=Value(Nil{}))
        throw Error("invalid remote was selectable");
    if (list(run("remote-selected","origin").at(0)).at(2)!=Value("git-admin-url"s))
        throw Error("remote edit did not require a replacement URL");
    if (list(run("tags").at(0)).at(1)!=Value("git-admin-tag-action"s))
        throw Error("tag menu did not preserve its event key");
    (void)run("tag-action","delete-tag");
    if (run("tag-selected","refs/heads/topic").at(0)!=Value(Nil{}))
        throw Error("invalid tag ref prompted mutation");
    if (list(run("tag-selected","refs/tags/v1").at(0)).at(1)!=Value("git-admin-confirm"s))
        throw Error("deleting local tag did not prompt confirmation");
    std::cout << "PASS: original Git refs, remote and tag menus preserve guarded UI\n";
} catch (const std::exception& e) {
    std::cerr << e.what() << '\n';
    return 1;
}

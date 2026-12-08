// Verify editor routing and memory report with local fixture files.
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
    (load "src/lib/editor.lxs")
    (def active "src/fixture.lxs") (def buffer "hello hello") (def tabs '("src/fixture.lxs" "src/other.lxs"))
    (def status "") (def build-action nil)
    (def editor-undo-list nil) (def editor-redo-list nil)
    (def editor-last-find "") (def editor-find-offset 0) (def editor-find-path "") (def editor-replace-needle "")
    (def fixture-switches 0)
    (defn project-files () (set fixture-switches (+ fixture-switches 1)) nil)
    (defn path-options (paths) (set fixture-switches (+ fixture-switches 1)) paths)
    (defn prompt-action (title hint event initial) (set build-action (list title hint event initial)))
    (defn choose-action (title event choices) (set build-action (list title event choices)))
    )LAXIS"s;
    const auto read=[](const fs::path& path) {
        std::ifstream input(path);
        if (!input) throw Error("cannot read original source "+path.string());
        return std::string(std::istreambuf_iterator<char>{input},{});
    };
    for (const auto* name:{"member?","editor-record","editor-undo-redo","editor-select","editor-next",
                          "editor-menu","editor-commands","ide-memory-report"}) {
        source+=read(fs::path(argv[1])/(std::string(name)+".lxs"));
        source+='\n';
    }
    source+=R"LAXIS(
    (defn dispatch (event argument edited)
      (set build-action nil)
      (if (eq? event "fixture-memory") (set build-action (ide-memory-report)) (editor-commands event argument))
      (list build-action buffer status tabs))
    )LAXIS";
    const auto lib=fs::path(argv[1])/"editor.lxs";
    const auto alien=read(lib);
    const auto deps=[&](const std::string& path)->HostLoadSource {
        if (path!="src/lib/editor.lxs") throw Error("unexpected dependency "+path);
        return {alien,path};
    };
    const auto artifact=laxis::aot::compile_file("<entry>",{source,"ide/studio.lxs"},deps);
    const auto root=fs::path(argv[2]);
    if (fs::exists(root)) throw Error("workspace already exists");
    for (const auto* side:{"stock","native"}) {
        const auto dest=root/side/"src/lib";
        fs::create_directories(dest);
        fs::copy_file(lib,dest/"editor.lxs");
    }
    bool fail_memory=false;
    const Function::Native device=[&](Runtime&,Environment&,const List& args)->Value {
        if (args.empty() || args.front()!=Value("memory-info"s)) throw Error("unexpected fixture device call");
        if (fail_memory) throw Error("fixture memory response unavailable");
        return List{std::int64_t{1048576},std::int64_t{2097152},std::int64_t{0},
                    std::int64_t{0},std::int64_t{0},false};
    };
    IdeHost original(root/"stock",source,{}, {},device);
    IdeHost native(root/"native",source,{}, {},device,artifact);
    const auto run=[&](const std::string& event,const std::string& data="") {
        const auto old=original.dispatch(event,data,""), now=native.dispatch(event,data,"");
        if (old!=now) throw Error("native Alien session differs: "+repr(old)+" vs "+repr(now));
        return list(now);
    };
    if (list(run("editor-menu").at(0)).at(1)!=Value("file-command"s))
        throw Error("editor menu did not preserve event key");
    const auto first=run("editor-find-value","hello");
    const auto next=run("editor-find-next");
    if (list(first.at(0)).at(0)!=Value("select-range"s) ||
        list(next.at(0)).at(1)==list(first.at(0)).at(1))
        throw Error("find next did not advance to the next match");
    if (run("editor-replace-needle","").at(0)!=Value(Nil{}))
        throw Error("empty replace search offered a prompt");
    (void)run("editor-replace-needle","hello");
    const auto replaced=run("editor-replace-value","fixed");
    if (replaced.at(1)!=Value("fixed fixed"s) || run("editor-undo").at(1)!=Value("hello hello"s) ||
        run("editor-redo").at(1)!=Value("fixed fixed"s))
        throw Error("editor replace/undo/redo did not preserve buffer");
    const auto memory=run("fixture-memory");
    if (repr(memory.at(0)).find("Java heap in use: 1 MiB")==std::string::npos)
        throw Error("memory info did not preserve MiB conversion");
    fail_memory=true;
    if (repr(run("fixture-memory").at(0)).find("fixture memory response unavailable")==std::string::npos)
        throw Error("memory report did not display the caught device error");
    std::cout << "PASS: original editor actions and memory report preserve buffer and error handling\n";
} catch (const std::exception& e) {
    std::cerr << e.what() << '\n';
    return 1;
}

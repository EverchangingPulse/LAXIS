// Git diff alignment operates on synthetic local patch text.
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
    auto source="(def parsed nil)\n"s;
    for (const auto* name:{"member?","git-lines","git-result-lines","git-patch-lines-step",
                          "git-patch-lines","git-line-sign?","git-pair-lines","git-align-lines"}) {
        std::ifstream input(fs::path(argv[1])/(std::string(name)+".lxs"));
        if (!input) throw Error(std::string("cannot read original definition ")+name);
        source.append(std::istreambuf_iterator<char>{input},{});
        source+='\n';
    }
    source+=R"LAXIS(
    (defn dispatch (event argument edited)
      (set parsed (git-patch-lines argument))
      (list parsed (git-align-lines parsed nil nil nil)))
    )LAXIS";
    const auto deps=[](const std::string& path)->HostLoadSource {throw Error("unexpected dependency "+path);};
    const auto artifact=laxis::aot::compile_file("<entry>",{source,"ide/studio.lxs"},deps);
    const auto root=fs::path(argv[2]);
    if (fs::exists(root)) throw Error("workspace already exists");
    IdeHost original(root/"stock",source,{}, {},{});
    IdeHost native(root/"native",source,{}, {},{},artifact);
    const auto run=[&](const std::string& data) {
        const auto old=original.dispatch("patch",data,""), now=native.dispatch("patch",data,"");
        if (old!=now) throw Error("native Git patch differs: "+repr(old)+" vs "+repr(now));
        return list(now);
    };
    const auto result=run("header\ndiff --git a/a b/a\n--- a/a\n+++ b/a\n@@ -1,3 +1,2 @@\n keep\n-α\n-β\n+γ\n\\ no newline\ndiff --git a/b b/b\n--- a/b\n+++ b/b\n@@ -1 +1,2 @@\n end\n+😀\n[exit 0]");
    const auto expected=Value(List{Value(List{" keep"s," keep"s}),Value(List{"-α"s,"+γ"s}),
        Value(List{"-β"s,""s}),Value(List{" end"s," end"s}),Value(List{""s,"+😀"s})});
    if (result.at(1)!=expected) throw Error("incorrect side-by-side rows: "+repr(result.at(1)));
    const auto parsed=list(result.at(0));
    if (parsed.size()!=7 || parsed.at(4)!=Value("\\ no newline"s))
        throw Error("unexpected patch hunk extraction");
    if (run("header\n--- a/a\n+++ b/a\n[exit 0]").at(1)!=Value(Nil{}))
        throw Error("header-only patch produced visible rows");
    std::cout << "PASS: original Git diff hunk filtering and side-by-side alignment match\n";
} catch (const std::exception& e) {
    std::cerr << e.what() << '\n';
    return 1;
}

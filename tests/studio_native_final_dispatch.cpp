// ARM64 test of the original top-level Studio dispatcher using inert endpoints.
#include "ide_host.hpp"
#include "port-files.hpp"
#include <filesystem>
#include <fstream>
#include <iostream>

int main(int argc,char** argv) try {
    using namespace lisp;
    using namespace std::string_literals;
    namespace fs=std::filesystem;
    if (argc!=3) throw Error("pass original definitions and a new fixture workspace");
    const auto read=[](const fs::path& path) {
        std::ifstream input(path);
        if (!input) throw Error("cannot read "+path.string());
        return std::string(std::istreambuf_iterator<char>{input},{});
    };
    auto source=R"LAXIS(
    (def active "ide/original.lxs") (def buffer "") (def observer-dirty false)
    (def build-action nil) (def layout-message "") (def ide-last-condition nil)
    (defn view ()
      (if observer-dirty unit unit)
      (list active buffer observer-dirty build-action layout-message))
    (defn dispatch-unsafe (event argument edited)
      (set active "ide/changed.lxs")
      (if (eq? event "normal") (list argument edited) (car argument)))
    )LAXIS"s;
    for (const auto* name:{"member?","dispatch"})
        source+=read(fs::path(argv[1])/(std::string(name)+".lxs"))+"\n";
    const auto no_deps=[](const std::string& path)->HostLoadSource {throw Error("unexpected dependency "+path);};
    const auto image=laxis::aot::compile_file("<entry>",{source,"ide/studio.lxs"},no_deps);
    const auto root=fs::path(argv[2]);
    if (fs::exists(root)) throw Error("workspace already exists");
    for (const auto* branch:{"stock","native"}) fs::create_directories(root/branch/"ide");
    IdeHost original(root/"stock",source,{}, {},{});
    IdeHost native(root/"native",source,{}, {},{},image);
    for (auto* engine:{&original,&native})
        if (engine->dispatch("normal","ok","typed")!=Value(List{"ok"s,"typed"s}))
            throw Error("ordinary result changed");
    const auto check_present=[](const std::string& text,const std::string& token) {
        if (text.find(token)==std::string::npos) throw Error("missing "+token+" in "+text);
    };
    const auto check_restored=[&](const std::string& label) {
        const auto stock=original.dispatch("fixture",label,"edited");
        const auto compiled=native.dispatch("fixture",label,"edited");
        const auto a=list(stock), b=list(compiled);
        if (List(a.begin(),a.begin()+4)!=List(b.begin(),b.begin()+4) ||
            b[0]!=Value("ide/changed.lxs"s) || b[1]!=Value("edited"s) ||
            b[2]!=Value(true) || b[3]!=Value(Nil{}))
            throw Error("dispatch did not restore original editor state");
        for (const auto* value:{&a[4],&b[4]}) {
            const auto render=repr(*value);
            check_present(render,"IDE error during fixture: car requires a list or pair");
            check_present(render,"dispatch-unsafe");
        }
    };
    check_restored("fixture failure");
    const auto report=root/"native/ide/.laxis-last-condition.lisp";
    const auto reference=read(root/"stock/ide/.laxis-last-condition.lisp");
    const auto actual=read(report);
    constexpr auto marker="Lisp trace:";
    if (reference.substr(0,reference.find(marker))!=actual.substr(0,actual.find(marker)))
        throw Error("condition diagnostic name/message/data/cause changed");
    check_present(actual,"dispatch-unsafe");
    // Make the report path a directory in our disposable workspace so
    // the inner catch must leave the outer recovery path running.
    for (const auto* branch:{"stock","native"}) {
        const auto path=root/branch/"ide/.laxis-last-condition.lisp";
        fs::remove(path);
        fs::create_directory(path);
    }
    check_restored("fixture report write denied");
    for (auto* engine:{&original,&native}) {
        bool rethrown=false;
        try { engine->dispatch("agent-task","agent fixture condition",""); }
        catch (const Error& e) { rethrown=std::string(e.what()).find("car requires a list or pair")!=std::string::npos; }
        if (!rethrown) throw Error("agent condition was swallowed");
    }
    std::cout << "PASS: native original top-level dispatch returns, restores, handles report failure and rethrows\n";
} catch (const std::exception& e) {
    std::cerr << e.what() << '\n';
    return 1;
}

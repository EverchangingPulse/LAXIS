#include "ide_host.hpp"
#include "port-files.hpp"
#include <filesystem>
#include <fstream>
#include <iostream>

int main(int argc,char** argv) try {
    using namespace lisp;
    namespace fs=std::filesystem;
    if (argc!=3) throw Error("pass original studio.lxs and a new scratch directory");
    const auto root=fs::path(argv[2]);
    if (!fs::create_directory(root)) throw Error("scratch directory already exists");
    std::ifstream input(argv[1],std::ios::binary);
    if (!input) throw Error("cannot open original studio.lxs");
    const std::string studio{std::istreambuf_iterator<char>{input},{}};
    const auto exact=[&](std::string_view begin,std::string_view end) {
        const auto first=studio.find(begin);
        const auto last=studio.find(end,first);
        if (first==std::string::npos || last==std::string::npos)
            throw Error("missing original Studio declaration");
        return studio.substr(first,last-first);
    };
    const auto program=";"+std::string(70000,'x')+"\n"+exact("(defn member? ","\n(defn ")+"\n"+
        "(def layout-default-source \"(root (row 2))\")\n"+
        exact("(def layout-embedded-source ","(def layout-v238-source ")+
        exact("(defn layout-load-bundled ","(defn layout-start ")+R"STUDIO(
(defn dispatch (event argument edited)
  (layout-load-bundled)
  (list layout-default-source layout-default-origin
      (layout-data-equal? '(a (b . c)) '(a (b . c)))
      (layout-data-equal? '(a (b . c)) '(a (b . d)))
      (layout-data-equal? '(a (b . c)) 'a)))
)STUDIO";
    const auto no_deps=[](const std::string&) -> HostLoadSource {throw Error("unexpected dependency");};
    const auto image=laxis::aot::compile_file("<entry>",{program,"ide/studio.lxs"},no_deps);
    IdeHost original(root/"legacy",program);
    IdeHost candidate(root/"native",program,{},{},{},image);
    const auto verify=[&](const char* description) {
        const Value expected=List{std::string("(root (row 2))"),std::string(description),true,false,false};
        if (original.dispatch("render","","")!=expected || candidate.dispatch("render","","")!=expected)
            throw Error(std::string("layout loader differs for ")+description);
    };
    verify("running Lisp IDE source");
    const auto write_asset=[&](std::string_view bytes) {
        for (const auto* variant:{"legacy","native"}) {
            const auto directory=root/variant/"ide";
            fs::create_directories(directory);
            std::ofstream out(directory/"layout-bundled.lxd",std::ios::binary);
            if (!(out<<bytes)) throw Error("cannot write layout fixture");
        }
    };
    write_asset("; Equivalent file with different formatting\n(root  (row 2))");
    verify("running Lisp IDE source");
    write_asset("(root (row 3))");
    verify("running Lisp IDE source (different adapter asset ignored)");
    write_asset("(");
    verify("running Lisp IDE source (different adapter asset ignored)");
    if (!image.starts_with("LAXAOT2\n")) throw Error("expected compact late Studio image");
    std::istringstream guarded_input;
    std::ostringstream guarded_output;
    Runtime guarded(guarded_input,guarded_output);
    bool unexpectedly_called=false;
    guarded.bind_host("host-files",[&](Runtime&,Environment&,const List&) -> Value {
        unexpectedly_called=true;
        return Nil{};
    });
    laxis::aot::load_file(guarded,"<entry>",{program,"ide/studio.lxs"},no_deps,image);
    bool rejected=false;
    try {
        guarded.eval(read_one("(layout-load-bundled)"));
    } catch (const Error& e) {
        rejected=std::string_view(e.what()).find("original host-files binding")!=std::string_view::npos;
    }
    if (!rejected || unexpectedly_called) throw Error("unverified host-files was not refused");
    std::cout << "PASS: exact native layout equality and load; absent, equal, different, malformed real assets\n";
} catch (const std::exception& e) {
    std::cerr << e.what() << '\n';
    return 1;
}

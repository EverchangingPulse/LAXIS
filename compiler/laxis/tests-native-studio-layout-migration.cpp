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
    const auto read=[](const fs::path& path) {
        std::ifstream input(path,std::ios::binary);
        if (!input) throw Error("cannot read "+path.string());
        return std::string{std::istreambuf_iterator<char>{input},{}};
    };
    const auto studio=read(argv[1]);
    const auto exact=[&](std::string_view begin) {
        const auto first=studio.find(begin);
        const auto last=studio.find("\n(def",first);
        if (first==std::string::npos || last==std::string::npos)
            throw Error("missing original Studio declaration");
        return studio.substr(first,last-first)+"\n";
    };
    constexpr auto default_source="(lxd (kind layout) (name \"new\") (payload (layout replacement)))";
    const auto seed="(def layout-default-source "+repr(Value(std::string(default_source)))+")\n";
    const auto legacy_decl=exact("(def layout-v238-source ");
    const auto v239_decl=exact("(def layout-v239-stock-source ");
    const auto v239_payload=std::get<Text>(list(read_one(v239_decl))[2].data).storage;
    const auto old_payload=std::get<Text>(list(read_one(legacy_decl))[2].data).storage;
    const auto wraps=[](std::string_view source) {
        return "(lxd (kind layout) (name \"old\") (payload\n"+std::string(source)+"))";
    };
    const auto program=";"+std::string(70000,'x')+"\n"+seed+
        exact("(defn member? ")+exact("(defn lxd-read ")+exact("(defn layout-data-equal? ")+
        exact("(def layout-v12-source ")+exact("(def layout-v13-source ")+exact("(def layout-v15-source ")+
        exact("(def layout-v21-source ")+exact("(def layout-v221-source ")+exact("(def layout-v222-source ")+
        legacy_decl+v239_decl+exact("(defn layout-stock-legacy? ")+exact("(defn layout-migrate-stock ")+R"STUDIO(
(defn dispatch (event argument edited)
  (layout-migrate-stock argument)
  true)
)STUDIO";
    const auto no_deps=[](const std::string&) -> HostLoadSource {throw Error("unexpected dependency");};
    const auto image=laxis::aot::compile_file("<entry>",{program,"ide/studio.lxs"},no_deps);
    IdeHost original(root/"legacy",program);
    IdeHost candidate(root/"native",program,{},{},{},image);
    const auto stock=wraps(*old_payload),custom=wraps("(layout (root (part 2 editor)))");
    const auto check=[&](IdeHost& ide,const fs::path& path) {
        fs::create_directories(path/"ide");
        std::ofstream(path/"ide/stock.lxd")<<stock;
        std::ofstream(path/"ide/stock-v239.lxd")<<wraps(*v239_payload);
        std::ofstream(path/"ide/custom.lxd")<<custom;
        std::ofstream(path/"ide/malformed.lxd")<<"(";
        for (const auto* kind:{"stock","stock-v239","custom","malformed","absent"})
            (void)ide.dispatch("migrate",std::string("ide/")+kind+".lxd","");
        if (read(path/"ide/stock.lxd")!=default_source ||
            read(path/"ide/stock-v239.lxd")!=default_source || read(path/"ide/custom.lxd")!=custom ||
            read(path/"ide/malformed.lxd")!="(" || fs::exists(path/"ide/absent.lxd"))
            throw Error("migration changed an unrecognized file or failed to migrate recognized stock");
    };
    check(original,root/"legacy");
    check(candidate,root/"native");
    std::cout << "PASS: exact native stock migration; custom, malformed and absent assets untouched\n";
} catch (const std::exception& e) {
    std::cerr << e.what() << '\n';
    return 1;
}

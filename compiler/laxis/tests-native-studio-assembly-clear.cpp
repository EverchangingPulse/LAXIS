#include "ide_host.hpp"
#include "port-files.hpp"
#include <filesystem>
#include <fstream>
#include <iostream>

int main(int argc,char** argv) try {
    using namespace lisp;
    namespace fs=std::filesystem;
    if (argc!=3) throw Error("pass original studio.lxs and disposable workspace path");
    std::ifstream input(argv[1],std::ios::binary);
    if (!input) throw Error("cannot read original Studio source");
    const std::string source(std::istreambuf_iterator<char>{input},{});
    const auto kit=source.find("(defn kit-line ");
    const auto end_kit=source.find("\n(def",kit);
    const auto file=source.find("(defn assembly-file-with-prelude ");
    const auto prefix=source.find('\n',file);
    const auto end_prefix=source.find("    (host-progress (kit-line \"LIVE PHASE\" (text+ \"READ COMPILER SOURCES",prefix);
    if (kit==std::string::npos || end_kit==std::string::npos ||
        prefix==std::string::npos || end_prefix==std::string::npos)
        throw Error("missing the original Studio cleanup prefix");
    const auto program=source.substr(kit,end_kit-kit)+R"LAXIS(
(defn dispatch (event argument edited)
    unit
    (let ((path argument))
        (do)LAXIS"+source.substr(prefix,end_prefix-prefix)+")))";
    const auto no_deps=[](const std::string&) -> HostLoadSource {throw Error("unexpected dependency");};
    const auto artifact=laxis::aot::compile_file("<entry>",{program,"ide/studio.lxs"},no_deps);

    const auto root=fs::path(argv[2]);
    if (!fs::create_directory(root)) throw Error("workspace already exists");
    const auto old_root=root/"legacy",native_root=root/"native";
    std::vector<std::string> old_progress,native_progress;
    IdeHost original(old_root,program,{},[&](const std::string& line){old_progress.push_back(line);});
    IdeHost native(native_root,program,{},[&](const std::string& line){native_progress.push_back(line);},{},artifact);

    const auto target=fs::path("build-asm/projects/demo/src/remove.lxs");
    const auto sibling=fs::path("build-asm/projects/demo/src/keep.lxs/form-1.lxc");
    const auto source_file=fs::path("projects/demo/src/remove.lxs");
    const auto symlink_source=fs::path("projects/demo/src/link.lxs");
    const auto artifact_symlink=fs::path("build-asm/projects/demo/src/blocked.lxs");
    const auto write=[](const fs::path& path) {
        fs::create_directories(path.parent_path());
        std::ofstream out(path);
        out << "disposable fixture";
        if (!out) throw Error("cannot create disposable fixture");
    };
    write(root/"outside/keep.lxc");
    for (const auto& branch:{old_root,native_root}) {
        for (const auto& file:{target/"form-1.lxc",target/"nested/form-2.lxc",sibling,source_file})
            write(branch/file);
        fs::create_symlink(root/"outside/keep.lxc",branch/symlink_source);
        fs::create_directory_symlink(root/"outside",branch/artifact_symlink);
        fs::create_symlink(root/"outside/keep.lxc",branch/(target/"external-link"));
    }

    for (int pass=0;pass<2;++pass)
        if (original.dispatch("clear",source_file.string(),"")!=Value(true) ||
            native.dispatch("clear",source_file.string(),"")!=Value(true))
            throw Error("cleanup acknowledgement differs");
    const auto error=[](IdeHost& ide,const std::string& path) -> Value {
        try { (void)ide.dispatch("clear",path,""); }
        catch (const ConditionError& exception) {
            const auto fields=list(exception.condition());
            return List{fields.at(1),fields.at(2),fields.at(3),fields.at(4)};
        }
        throw Error("cleanup unexpectedly accepted an invalid project path");
    };
    for (const std::string& invalid:{std::string("../outside.lxs"),std::string("/abs.lxs"),
                                     symlink_source.string(),std::string("projects/demo/src/blocked.lxs")}) {
        const auto before=error(original,invalid),after=error(native,invalid);
        if (before!=after) throw Error("cleanup diagnostic differs: "+repr(before)+" vs "+repr(after));
    }
    for (const auto& branch:{old_root,native_root}) {
        if (fs::exists(branch/target) || !fs::is_regular_file(branch/sibling) ||
            !fs::is_regular_file(branch/source_file) || !fs::is_symlink(branch/artifact_symlink) ||
            !fs::is_symlink(branch/symlink_source) || !fs::is_regular_file(root/"outside/keep.lxc"))
            throw Error("cleanup changed a file outside the disposable artifact scope");
    }
    if (native_progress!=old_progress || native_progress.size()!=6 ||
        native_progress.front()!="LIVE PHASE CLEAR ARTIFACTS "+source_file.string()+"\n")
        throw Error("cleanup progress behavior differs");
    std::cout << "PASS: original cleanup prefix preserves guarded, disposable assembly cleanup\n";
} catch (const std::exception& e) {
    std::cerr << e.what() << '\n';
    return 1;
}

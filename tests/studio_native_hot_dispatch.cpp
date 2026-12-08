// Whole unchanged Studio native smoke test. All workspace writes are disposable.
#include "ide_host.hpp"
#include <algorithm>
#include <filesystem>
#include <fstream>
#include <iostream>

int main(int argc,char** argv) try {
    using namespace lisp;
    using namespace std::string_literals;
    namespace fs=std::filesystem;
    if (argc!=5) throw Error("pass original Studio source, checked image, library directory, fresh workspace");
    const auto read=[](const fs::path& path) {
        std::ifstream input(path,std::ios::binary);
        if (!input) throw Error("cannot read "+path.string());
        return std::string(std::istreambuf_iterator<char>{input},{});
    };
    const auto write=[](const fs::path& path,const std::string& data) {
        fs::create_directories(path.parent_path());
        if (!std::ofstream(path,std::ios::binary).write(data.data(),static_cast<std::streamsize>(data.size())))
            throw Error("cannot write fixture "+path.string());
    };
    const auto source=read(argv[1]), image=read(argv[2]);
    const auto root=fs::path(argv[4]);
    if (fs::exists(root)) throw Error("workspace already exists");
    for (const auto* name:{"alien-git","math","sequence","editor","ui","bytecode"}) {
        const auto file=std::string(name)+".lxs";
        write(root/"src/lib"/file,read(fs::path(argv[3])/file));
    }
    std::vector<std::string> progress;
    std::cerr << "Opening the verified full Studio image\n";
    IdeHost studio(root,source,{},[&](const std::string& x){progress.push_back(x);},{},image);
    std::cerr << "Dispatching the real Studio initialization\n";
    const auto initial=studio.dispatch("init","legacy","");
    if (!is_list(initial) || list(initial).size()<5 || !is_list(list(initial)[1]))
        throw Error("initial native view has an invalid shape");
    if (fs::exists(root/"ide/.laxis-last-condition.lisp"))
        throw Error(read(root/"ide/.laxis-last-condition.lisp"));
    std::cerr << "PASS: unchanged Studio cold-load and initialization\n";
    const auto project="projects/nativefixture/"s;
    const auto manifest=project+"nativefixture.lxp";
    const auto entry=project+"src/main.lxs";
    write(root/manifest,R"LAXIS((project (name "nativefixture") (version "1.0.0") (entry "src/main.lxs")
       (sources ("src/main.lxs")) (dependencies ()) (modules ()) (exports ())
       (profiles ((Debug mixed) (Release interpreted))) (tests ())))LAXIS");
    write(root/entry,"(+ 40 2)");
    studio.dispatch("switch-project","nativefixture","");
    if (fs::exists(root/"ide/.laxis-last-condition.lisp"))
        throw Error(read(root/"ide/.laxis-last-condition.lisp"));
    std::cerr << "Dispatching the real Build Project event\n";
    progress.clear();
    const auto model=studio.dispatch("build-project","","(+ 40 2)");
    if (fs::exists(root/"ide/.laxis-last-condition.lisp"))
        throw Error(read(root/"ide/.laxis-last-condition.lisp"));
    const auto artifact=root/"build-asm"/entry/"form-1.lxc";
    if (!fs::is_regular_file(artifact) || read(artifact).find("#42")==std::string::npos ||
        std::none_of(progress.begin(),progress.end(),[](const auto& notice){return notice.find("LIVE PHASE")!=std::string::npos;}) ||
        repr(model).find("PASS BUILD")==std::string::npos)
        throw Error("Build Project did not publish its native artifact and success report");
    const auto live=root/"ide/studio-live.lxs";
    const auto active=root/"ide/studio-active-v239.lxs";
    const auto prior=root/"ide/studio-previous-v239.lxs";
    if (read(live)!=source || read(active)!=source) throw Error("missing original live source");
    const auto original_line=R"LAXIS((defn kit-line (kind message) (text+ kind " " message "\n")))LAXIS"s;
    const auto changed_line=R"LAXIS((defn kit-line (kind message) (text+ kind " [NATIVE-RELOAD] " message "\n")))LAXIS"s;
    auto revised=source;
    const auto pos=revised.find(original_line);
    if (pos==std::string::npos) throw Error("missing original kit-line declaration");
    revised.replace(pos,original_line.size(),changed_line);
    write(live,revised);
    const auto accepted=repr(studio.dispatch("ide-live-apply","","(+ 40 2)"));
    if (accepted.find("PASS Live IDE activated")==std::string::npos || read(active)!=revised || read(prior)!=source)
        throw Error("single function was not activated through Studio: "+accepted.substr(accepted.size()>1400?accepted.size()-1400:0));
    const auto built_after=repr(studio.dispatch("build-project","","(+ 40 2)"));
    if (built_after.find("[NATIVE-RELOAD]")==std::string::npos)
        throw Error("Build Project did not use the replacement function");
    auto bad=revised;
    bad.replace(pos,changed_line.size(),"(defn kit-line (kind) (text+ kind))");
    write(live,bad);
    const auto refused=repr(studio.dispatch("ide-live-apply","","(+ 40 2)"));
    if (refused.find("FAIL IDE reload rejected")==std::string::npos || read(active)!=revised || read(prior)!=source)
        throw Error("failed function update did not preserve the current and previous checkpoints");
    if (repr(studio.dispatch("build-project","","(+ 40 2)")).find("[NATIVE-RELOAD]")==std::string::npos)
        throw Error("failed update removed the active native replacement");
    if (repr(studio.dispatch("ide-live-rollback","","(+ 40 2)")).find("PASS Live IDE activated")==std::string::npos ||
        read(active)!=source || read(prior)!=revised)
        throw Error("native Studio rollback did not restore original source");
    if (repr(studio.dispatch("build-project","","(+ 40 2)")).find("[NATIVE-RELOAD]")!=std::string::npos)
        throw Error("rolled-back Build Project still used the candidate");
    std::cout << "PASS: real native Studio function hot swap, signature rejection and rollback without restart\n";
} catch (const std::exception& e) {
    std::cerr << e.what() << '\n';
    return 1;
}

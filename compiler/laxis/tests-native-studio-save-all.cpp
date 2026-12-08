#include "ide_host.hpp"
#include "port-files.hpp"
#include <algorithm>
#include <filesystem>
#include <fstream>
#include <iostream>

int main(int argc,char** argv) try {
    using namespace lisp;
    namespace fs=std::filesystem;
    if (argc!=3) throw Error("pass original studio.lxs and a new scratch path");
    const auto read=[](const fs::path& path) {
        std::ifstream input(path,std::ios::binary);
        if (!input) throw Error("cannot read "+path.string());
        return std::string{std::istreambuf_iterator<char>{input},{}};
    };
    const auto source=read(argv[1]);
    const auto root=fs::path(argv[2]);
    if (!fs::create_directory(root)) throw Error("scratch already exists");
    const auto form=[&](std::string_view begin) {
        const auto first=source.find(begin);
        const auto last=source.find("\n(def",first+1);
        if (first==std::string::npos || last==std::string::npos) throw Error("missing original Studio declaration");
        return source.substr(first,last-first)+"\n";
    };
    const auto program=form("(def active ")+form("(def tabs ")+form("(def buffer ")+form("(def status ")+
        form("(defn save-buffer ")+form("(defn save-all ")+R"STUDIO(
(defn dispatch (event argument edited)
  (if (eq? event "inspect") unit
      (do (set active argument) (set buffer edited)
          (set tabs (list active "src/other.lxs"))
          (if (eq? event "all") (save-all) (save-buffer))))
  (list status active buffer tabs))
)STUDIO";
    const auto no_deps=[](const std::string&) -> HostLoadSource {throw Error("unexpected dependency");};
    const auto image=laxis::aot::compile_file("<entry>",{program,"ide/studio.lxs"},no_deps);
    constexpr auto active_path="src/main.lxs";
    constexpr auto other_path="src/other.lxs";
    constexpr auto blocked_path="src/blocked.lxs";
    constexpr std::string_view other_text="; other saved tab\n";
    constexpr std::string_view blocked_text="; untouched active file\n";
    const auto legacy=root/"legacy",native=root/"native";
    for (const auto& branch:{legacy,native}) {
        fs::create_directories(branch/"src");
        std::ofstream(branch/active_path)<<"(print 0)\n";
        std::ofstream(branch/other_path)<<other_text;
        std::ofstream(branch/blocked_path)<<blocked_text;
        fs::create_symlink(branch/other_path,branch/"src/blocked.lxs.tmp");
    }
    IdeHost original(legacy,program);
    IdeHost candidate(native,program,{},{},{},image);
    const auto compare=[&](const std::string& event,const std::string& contents,const std::string& expected) {
        const auto old=original.dispatch(event,active_path,contents);
        const auto now=candidate.dispatch(event,active_path,contents);
        if (old!=now || car(now)!=Value(expected) ||
            read(native/active_path)!=contents || read(legacy/active_path)!=contents ||
            read(native/other_path)!=other_text || read(legacy/other_path)!=other_text)
            throw Error("save output, text, or untouched tab differs: "+repr(now)+" vs "+repr(old));
    };
    compare("buffer","(print 41)\n","Saved src/main.lxs");
    compare("all","(print 42)\n","Saved all 2 open tabs (other tabs autosaved)");
    const auto fixture_begin=program.find("(defn dispatch ");
    const auto fixture_line=std::count(program.begin(),program.begin()+fixture_begin,'\n')+1;
    const auto failure=[fixture_line](IdeHost& host,const std::string& event) {
        try { (void)host.dispatch(event,blocked_path,"attempted overwrite"); }
        catch (const ConditionError& exception) {
            auto fields=list(exception.condition());
            List trace;
            // The synthetic dispatcher executes through different outer trace bridges.
            // Keep every frame from the real save-buffer/save-all source.
            for (const auto& frame:list(fields.back())) {
                const auto fields=list(frame);
                if (fields[0]!=Value(std::string("dispatch")) && integer(fields[2])<fixture_line)
                    trace.push_back(frame);
            }
            fields.back()=trace;
            return fields;
        }
        throw Error("save did not refuse the disposable temporary-file symlink");
    };
    for (const auto* event:{"buffer","all"}) {
        const auto old=failure(original,event),now=failure(candidate,event);
        if (old!=now || now.at(2)!=Value(std::string("symlink not permitted")))
            throw Error("save failure condition or original source trace differs: "+repr(now)+" vs "+repr(old));
        const auto old_state=original.dispatch("inspect","",""),new_state=candidate.dispatch("inspect","","");
        if (old_state!=new_state || car(new_state)!=Value(std::string("Saved all 2 open tabs (other tabs autosaved)")))
            throw Error("failed save changed the existing status");
        for (const auto& branch:{legacy,native})
            if (read(branch/active_path)!="(print 42)\n" || read(branch/blocked_path)!=blocked_text ||
                read(branch/other_path)!=other_text || !fs::is_symlink(branch/"src/blocked.lxs.tmp"))
                throw Error("failed save changed a disposable file or symlink");
    }
    std::cout << "PASS: native original save-buffer and save-all match status, content and guarded failure\n";
} catch (const std::exception& e) {
    std::cerr << e.what() << '\n';
    return 1;
}

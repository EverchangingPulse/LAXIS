// Exercise the real Studio dispatch and authenticated companion closure.
// No generated command is executed: Git frames are inert fixture input.
#include "ide_host.hpp"
#include <filesystem>
#include <fstream>
#include <iostream>
#include <stdexcept>
#include <string_view>

namespace {
namespace fs=std::filesystem;
std::string read(const fs::path& path) {
    std::ifstream input(path,std::ios::binary);
    if(!input)throw std::runtime_error("missing fixture "+path.string());
    return {std::istreambuf_iterator<char>{input},{}};
}
void expect(const std::string& model,std::string_view text) {
    if(model.find(text)==std::string::npos)
        throw std::runtime_error("expected model to contain: "+std::string(text)+"\n"+model.substr(0,2000));
}
void absent(const std::string& model,std::string_view text) {
    if(model.find(text)!=std::string::npos)
        throw std::runtime_error("unexpected generated action: "+std::string(text));
}
}
int main(int argc,char** argv) try {
    if(argc!=4)throw std::runtime_error("usage: source.lxs native-stage-or-dash disposable-root");
    const auto source=read(argv[1]);
    std::optional<std::string> bytes;
    lisp::IdeHost::StartupCompanions companions;
    if(std::string_view(argv[2])!="-"){
        const fs::path stage(argv[2]);
        bytes=read(stage/"studio.lxc");
        for(const auto& item:fs::directory_iterator(stage/"src/lib"))
            companions.emplace("src/lib/"+item.path().filename().string(),read(item.path()));
    }
    const fs::path workspace(argv[3]);
    if(fs::exists(workspace))throw std::runtime_error("fixture requires a new workspace");
    lisp::IdeHost host(workspace,source,{},{},{},
        bytes?std::optional<std::string_view>{*bytes}:std::nullopt,companions);
    if(fs::exists(workspace/"src/lib/alien-git-scoped-merge.lxs"))
        throw std::runtime_error("Studio wrote the audited companion into the project");
    auto dispatch=[&](std::string_view event,std::string_view value=""){
        return lisp::IdeHost::json(host.dispatch(std::string(event),std::string(value),""));
    };
    auto git_result=[&](std::string_view lines){
        return dispatch("git-result","$ inert fixture\n"+std::string(lines)+"\n[exit 0]");
    };
    dispatch("init","(360 780 \"scoped Compose\")");
    expect(dispatch("git-target-selected","/fixture/repository"),"git-shell");
    expect(git_result("LAXIS-REPO:/fixture/repository"),"git-shell");
    git_result("## fixture");
    const std::string a(40,'1'), b(40,'2'), c(40,'3');
    const std::string p="P:src/demo.lxs\nM:100644\n";
    auto open_review=[&](bool shifted=false){
        expect(dispatch("alien-compose","(\"review\" \"left\" \"right\")"),"git-shell");
        expect(git_result("absent\nabsent\nabsent\n"+a),"git-shell");
        expect(git_result(a+"\n2\n(depends (line \"right\" \"src/demo.lxs\" \""+a+
                           "\" 2 \"beta\"))"),"git-shell");
        expect(git_result(b+"\n1\n(depends)"),"merge-base --all");
        expect(git_result("T:"+c+"\n"+p+"B:"+a+"\nN:17\nL:alpha\nL:beta\nL:gamma"),"git-shell");
        expect(git_result("T:"+a+"\n"+p+"B:"+a+
            (shifted?"\nN:16\nL:beta\nL:gamma\nL:next":"\nN:17\nL:ALPHA\nL:beta\nL:gamma")),"git-shell");
        expect(git_result("T:"+b+"\n"+p+"B:"+b+"\nN:17\nL:alpha\nL:BETA\nL:gamma"),"merge-tree");
        auto review=git_result("C:"+a+"\nO:"+b+"\nT:"+c+"\nS:1\nP:src/demo.lxs");
        if(shifted){
            expect(review,"ambiguous-line-alignment");
            absent(review,"unpack-objects");
            absent(dispatch("alien-confirm","yes"),"unpack-objects");
            return;
        }
        expect(review,"No workspace changes were made");
        expect(review,"alpha => ALPHA");
        expect(review,"beta => BETA");
        expect(review,"alien-confirm");
        absent(review,"unpack-objects");
    };
    open_review();
    absent(dispatch("alien-confirm","no"),"unpack-objects");
    absent(dispatch("alien-confirm","yes"),"unpack-objects");
    open_review();
    auto approved=dispatch("alien-confirm","yes");
    expect(approved,"unpack-objects");
    expect(approved,"update-ref --stdin");
    absent(dispatch("alien-confirm","yes"),"unpack-objects");
    open_review(true);
    std::cout<<"PASS: actual Studio scoped Compose preview, Cancel, one explicit apply, and shifted-anchor refusal (inert Git)\n";
    return 0;
} catch(const std::exception& e){std::cerr<<e.what()<<'\n';return 1;}

#include "ide_host.hpp"
#include <chrono>
#include <filesystem>
#include <cstring>
#include <fstream>
#include <iostream>
using namespace lisp;
namespace fs=std::filesystem;
static void save(const fs::path& path,const std::string& value){fs::create_directories(path.parent_path());std::ofstream out(path,std::ios::binary);out<<value;if(!out)throw Error("cannot write test fixture");}
static std::string contents(const fs::path& path){std::ifstream in(path,std::ios::binary);return {std::istreambuf_iterator<char>(in),{}};}
int main(int argc,char** argv){
    if(argc!=2)return 2;
    auto root=fs::temp_directory_path()/("lisp-live-"+std::to_string(std::chrono::steady_clock::now().time_since_epoch().count()));
    try{
        auto source=contents(argv[1]);
        IdeHost host(root,source);
        Value model;
        auto send=[&](const std::string& event,const std::string& arg="",const std::string& edit="\x01"){
            auto buffer=edit=="\x01"?(is_list(model)&&list(model).size()>3?*std::get<Text>(list(model)[3].data).storage:std::string{}):edit;
            model=host.dispatch(event,arg,buffer);return IdeHost::json(model);
        };
        int checks=0;
        auto expect=[&](const std::string& output,const std::string& text){if(output.find(text)==std::string::npos)throw Error("expected "+text+"; model status: "+(list(model).size()>11?repr(list(model)[11]):"no reload report"));++checks;};
        save(root/"ide/studio-live.lisp", "(def old-custom-code 77)\n");
        save(root/"ide/studio-active-v237.lisp", "(def old-active-code 88)\n");
        send("init","(360 780 \"APK test\")");
        if(contents(root/"ide/studio-live-before-v239.lisp")!="(def old-custom-code 77)\n"||contents(root/"ide/studio-live.lisp")!=source)throw Error("cumulative upgrade lost previous IDE draft");++checks;
        expect(send("device-menu"),"Grant / revoke device permissions");
        expect(send("device-list"),"Unix epoch milliseconds");
        expect(send("device-permissions"),"device-permissions");
        send("new-project","Demo");
        send("eval","(def persisted 71)");
        send("chat-models-result","((\"Model\" \"test-model\"))");
        send("chat-model-selected","test-model");
        send("chat-access-selected","shell");
        send("chat-focus");
        expect(send("chat-attach"),"chat-attach");
        expect(send("chat-attachment-result","📎 screenshot.png"),"📎 screenshot.png");
        expect(send("chat-attachments-clear"),"chat-attachments-clear");
        send("chat-attachment-result","");
        expect(send("chat-agent-select"),"+ Create new agent");
        expect(send("chat-agent-selected","!create"),"Unique name");
        expect(send("chat-agent-new-id","builder"),"Role for @builder");
        expect(send("chat-agent-new-role","Build and verify"),"Agent @builder");
        expect(send("chat-prompt","#define build Compile and run tests"),"Saved @builder #build");
        expect(send("chat-agent-selected","!create"),"Unique name");
        send("chat-agent-new-id","reviewer");send("chat-agent-new-role","Review changes");
        expect(send("chat-prompt","#define verify Verify evidence"),"Saved @reviewer #verify");
        {const auto registry=contents(root/"ide/assistant-agents.lxd");expect(registry,"(lxd (kind agent-registry) (name \"assistant-agents\") (payload ");expect(registry,"\"reviewer\"");}
        send("chat-agent-selected","builder");
        if(contents(root/"ide/assistant-agent-selection.lxd")!="(lxd (kind agent-selection) (name \"assistant-agent-selection\") (payload (\"builder\")))")throw Error("agent selection data envelope mismatch");++checks;
        expect(send("chat-agent-flow"),"agent-flow");
        expect(send("chat-agent-edge","(\"builder\" \"reviewer\")"),"agent-flow");
        expect(send("chat-agent-edge","(\"reviewer\" \"builder\")"),"cyclic delegation");
        expect(send("chat-prompt","#build Release"),"Invoke saved agent command #build");
        {auto action=list(list(model).at(2));if(repr(action.at(8))!="\"builder\"")throw Error("selector did not route command");++checks;}
        send("chat-answer","Build done");
        expect(send("chat-prompt","@reviewer #verify"),"Invoke saved agent command #verify");
        {auto action=list(list(model).at(2));if(repr(action.at(8))!="\"reviewer\"")throw Error("explicit mention did not override selector");++checks;}
        send("chat-answer","Review done");
        expect(send("chat-prompt","#verify"),"Unknown command #verify for @builder");
        expect(send("chat-prompt","@missing Check"),"Unknown agent @missing");
        expect(send("chat-command-proposal","(\"builder\" \"analyze\" \"Analyze dependencies\")"),"Review proposed #analyze");
        send("chat-agent-review");expect(send("chat-agent-review-result","yes"),"Approved command saved");
        expect(send("chat-prompt","#analyze"),"Invoke saved agent command #analyze");send("chat-answer","Analysis done");
        expect(send("chat-usage","Task 100/100000 tokens | 99900 remaining (99%)"),"99% left");
        expect(send("chat-budget-toggle"),"Next task:");
        expect(contents(root/"ide/assistant-budget-expanded.lxd"),"(lxd (kind assistant-budget-display) (name \"assistant-budget-expanded\") (payload true))");
        send("chat-budget-selected","0");
        expect(send("chat-usage","Task 100 accounted tokens | local limit disabled"),"No local cap");
        expect(IdeHost::json(model),"Next task: Unlimited");
        expect(send("chat-manage-usage"),"chat-manage-usage");
        expect(send("chat-optimization"),"Maximum quality");
        expect(send("chat-optimization-selected","economy"),"Optimization: economy");
        expect(contents(root/"ide/assistant-optimization.lxd"),"(lxd (kind assistant-optimization) (name \"assistant-optimization\") (payload \"economy\"))");
        expect(send("chat-scroll","previous"),"chat-scroll");
        expect(send("chat-prompt","/goal"),"chat-goal-view");
        expect(send("chat-prompt","/status"),"chat-diagnostics-view");
        expect(send("chat-fork"),"chat-fork");
        expect(send("chat-history"),"chat-history");
        expect(send("chat-history-result","((\"Saved chat\" \"0\"))"),"Saved chat");
        expect(send("chat-history-selected","0"),"chat-history-open");
        send("chat-prompt","Please edit IDE");
        expect(send("chat-steer","Use Lisp implementation"),"chat-steer");
        expect(send("chat-steer-accepted","Use Lisp implementation"),"Steering: Use Lisp implementation");
        send("chat-progress","Earlier tool receipt");
        send("chat-delta","Partial α…😀");
        auto draft=root/"ide/studio-live.lisp";
        auto active=root/"ide/studio-active-v239.lisp";
        auto previous=root/"ide/studio-previous-v239.lisp";
        auto modified=contents(draft); auto at=modified.find("(def ide-release \"0.23.9\")");if(at==std::string::npos)throw Error("test fixture version missing");modified.replace(at,strlen("(def ide-release \"0.23.9\")"),"(def ide-release \"Live fixture\")");
        save(draft,modified);
        auto result=send("chat-ide-agent-reload","apply","(def unsaved 123)");
        expect(result,"PASS Live IDE activated");expect(result,"Live fixture");expect(result,"Please edit IDE");expect(result,"@builder");expect(result,"Review done");expect(result,"Earlier tool receipt");expect(result,"Partial α…😀");expect(result,"Next task:");expect(result,"Steering: Use Lisp implementation");expect(result,"test-model");expect(result,"(def unsaved 123)");expect(result,"projects/Demo/src/main.lisp");
        if(!std::get<bool>(list(model)[4].data))throw Error("running chat lost");++checks;
        if(contents(active)!=modified||contents(previous)!=source)throw Error("checkpoint mismatch");++checks;
        result=send("chat-delta"," continued");expect(result,"Partial α…😀 continued");
        result=send("chat-answer","Completed after reload");expect(result,"Completed after reload");if(std::get<bool>(list(model)[4].data))throw Error("chat did not finish");++checks;
        send("chat-focus");send("panel","Console");
        result=send("eval","(+ persisted 1)");expect(result,"72");
        save(draft,modified+"\n(def broken (");
        result=send("chat-ide-agent-reload","apply");expect(result,"FAIL IDE reload rejected");expect(result,"Live fixture");if(contents(active)!=modified)throw Error("failed stage replaced checkpoint");++checks;
        save(draft,modified+"\n(host-write \"src/forbidden.lisp\" \"(def x 1)\")\n");
        result=send("chat-ide-agent-reload","apply");expect(result,"side effect not allowed");if(fs::exists(root/"src/forbidden.lisp"))throw Error("validation wrote to workspace");++checks;
        save(draft,modified+"\n(defn view () (list true (list \"bogus\" 1 \"panel\" \"\" \"\" \"\" nil) nil buffer chat-working active \"compact\" \"\" nil nil true))\n");
        result=send("chat-ide-agent-reload","apply");expect(result,"invalid Android view tree");
        save(draft,modified);save(root/"ide/live-modules.lisp","(\"ide/modules/title.lisp\")");save(root/"ide/modules/title.lisp","(set ide-release \"Module fixture\")");
        result=send("chat-ide-agent-reload","apply");expect(result,"PASS Live IDE activated");expect(result,"Module fixture");
        save(root/"ide/modules/title.lisp","(set ide-release \"Changed but not applied\")");
        IdeHost restarted(root,source);expect(IdeHost::json(restarted.dispatch("init","(360 780 \"APK test\")","")),"Module fixture");
        result=send("chat-ide-agent-reload","rollback");expect(result,"PASS Live IDE activated");expect(result,"Live fixture");
        result=send("chat-focus");expect(result,"Completed after reload");
        fs::remove_all(root);std::cout<<checks<<" live IDE reload checks passed\n";
    }catch(const std::exception& e){std::cerr<<e.what()<<"\n";fs::remove_all(root);return 1;}
}

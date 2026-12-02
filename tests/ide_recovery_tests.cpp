#include "ide_host.hpp"
#include <chrono>
#include <filesystem>
#include <fstream>
#include <iostream>

using namespace lisp;
int main(int argc,char** argv) {
    if(argc!=2)return 2;
    std::ifstream source(argv[1]);
    std::string program{std::istreambuf_iterator<char>(source),{}};
    auto root=std::filesystem::temp_directory_path()/("laxis-recovery-"+std::to_string(std::chrono::steady_clock::now().time_since_epoch().count()));
    try {
        IdeHost host(root,program);
        host.dispatch("init","legacy","");
        auto model=list(host.dispatch("new","../escape.lisp","(print 42)"));
        auto json=IdeHost::json(model);
        if(json.find("IDE error during new")==std::string::npos)throw Error("missing recoverable failure");
        if(json.find("(print 42)")==std::string::npos)throw Error("editor buffer was not retained");
        if(!list(model.at(2)).empty())throw Error("failed event left an action pending");
        std::ifstream report(root/"ide/.laxis-last-condition.lisp");
        std::string text{std::istreambuf_iterator<char>(report),{}};
        if(text.find("LAXIS event: new")==std::string::npos||text.find("Lisp trace:")==std::string::npos||text.find("Message:")==std::string::npos)throw Error("missing Lisp diagnostic details");
        if(IdeHost::json(host.dispatch("memory-status","","(print 42)")).find("memory-status")==std::string::npos)throw Error("memory action unavailable after failure");
        for (const auto* event : {"agent-task", "agent-export-plan"}) {
            bool rejected=false;
            try {host.dispatch(event,"(","");} catch(const Error& e) {rejected=true;if(std::string(e.what()).find("invalid task result")!=std::string::npos)throw Error("task error was replaced");}
            if(!rejected)throw Error(std::string(event)+" returned an IDE view instead of the original failure");
        }
        host.dispatch("show-chat","","(print 42)");
        std::string history="(";
        for(int i=0;i<125;i++)history+="(\"activity\" \"record-"+std::to_string(i)+"#\") ";
        history+=")";
        host.dispatch("chat-restored",history,"(print 42)");
        auto progress=IdeHost::json(host.dispatch("chat-progress","latest-progress-marker","(print 42)"));
        if(progress.find("IDE error during chat-progress")!=std::string::npos)throw Error("chat progress entered recovery");
        if(progress.find("latest-progress-marker")==std::string::npos)throw Error("new progress missing");
        if(progress.find("record-0#")!=std::string::npos||progress.find("record-5#")!=std::string::npos)throw Error("old entries not trimmed");
        if(progress.find("record-6#")==std::string::npos||progress.find("record-124#")==std::string::npos)throw Error("recent history lost");
        {
            auto layoutRoot=root/"layout-perf-fixture";
            IdeHost layoutHost(layoutRoot,program);
            layoutHost.dispatch("init","legacy","");
            auto path=layoutRoot/"ide/layout.lisp";
            std::ifstream input(path);
            std::string layout{std::istreambuf_iterator<char>(input),{}};
            std::string marker="(tool-launcher (scroll 1";
            auto position=layout.find(marker);
            if(position==std::string::npos)throw Error("layout benchmark fixture missing section");
            std::string nodes;
            for(int i=0;i<200;++i)nodes+=" (button -32 \"panel\" \"BULK-"+std::to_string(i)+"#\" \"save\" \"\")";
            layout.insert(position+marker.size(),nodes);
            layoutHost.dispatch("layout-edit","","");
            auto view=IdeHost::json(layoutHost.dispatch("layout-designer","",layout));
            if(view.find("layout-designer")==std::string::npos || view.find("BULK-0#")==std::string::npos || view.find("BULK-199#")==std::string::npos){std::ifstream diagnostic(layoutRoot/"ide/.laxis-last-condition.lisp");std::string detail{std::istreambuf_iterator<char>(diagnostic),{}};throw Error("large layout designer lost rows: "+detail+"; view tail: "+view.substr(view.size()>1800?view.size()-1800:0));}
            auto edited=IdeHost::json(layoutHost.dispatch("layout-resize-node","((tool-launcher 2) -30)",layout));
            std::ifstream updated(path);std::string changed{std::istreambuf_iterator<char>(updated),{}};
            if(changed.find("(button -30 \"panel\" \"BULK-0#\" \"save\" \"\")")==std::string::npos || changed.find("BULK-199#")==std::string::npos)throw Error("large layout resize lost nodes or changed target");
        }
        std::filesystem::remove_all(root);
        std::cout<<"Lisp event recovery, retained buffer, condition report and chat history limit passed\n";
        return 0;
    } catch(const std::exception& e) {std::cerr<<e.what()<<'\n';std::filesystem::remove_all(root);return 1;}
}

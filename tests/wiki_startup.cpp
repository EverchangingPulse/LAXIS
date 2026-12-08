#include "ide_host.hpp"
#include <filesystem>
#include <cstdlib>
#include <fstream>
#include <iostream>
#include <stdexcept>
#include <string>

namespace fs=std::filesystem;
static const char* dims="(393 800 \"APK startup test\")";

static void need(bool condition,const char* message) {
    if (!condition) throw std::runtime_error(message);
}
static std::string read(const fs::path& path) {
    std::ifstream input(path,std::ios::binary);
    need(static_cast<bool>(input),"Cannot read Studio source");
    return {std::istreambuf_iterator<char>(input),{}};
}
static std::string run(lisp::IdeHost& host,const char* event,const char* argument) {
    return lisp::IdeHost::json(host.dispatch(event,argument,""));
}
int main(int argc,char** argv) {
    if(argc!=5)return 2;
    const auto fixed=read(argv[1]);
    const fs::path catalogue=argv[4];
    const bool check_upgrade=std::string(argv[2])!="--no-upgrade-fixture";
    const auto previous=check_upgrade?read(argv[2]):fixed;
    auto pattern=(fs::path(argv[3])/"wiki-startup-XXXXXX").string();
    auto* directory=mkdtemp(pattern.data());
    need(directory!=nullptr,"Cannot create isolated startup test directory");
    const fs::path root=directory;
    struct Cleanup {
        fs::path root;
        ~Cleanup(){std::error_code result;fs::remove_all(root,result);}
    } cleanup{root};

    fs::create_directories(root/"upgrade/ide");
    if (check_upgrade) std::ofstream(root/"upgrade/ide/studio-active-v239.lxs",std::ios::binary)<<previous;
    int loads=0;
    auto provider=[&](lisp::Runtime&,lisp::Environment&,const lisp::List& arguments)->lisp::Value {
        need(arguments.size()==2,"Unexpected startup device request");
        const auto text=[](const lisp::Value& v) { return *std::get<lisp::Text>(v.data).storage; };
        need(text(arguments[0])=="studio-wiki-data","Expected only the dedicated Wiki bridge");
        const auto name=text(arguments[1]);
        need(name=="wiki-entries" || name=="wiki-terms" || name=="wiki-learning","Unknown Wiki component");
        ++loads;
        return read(catalogue/(name + ".lxd"));
    };
    lisp::IdeHost upgraded(root/"upgrade",fixed,{}, {}, provider);
    const auto initial=run(upgraded,"init",dims);
    need(initial.find("\"editor\"")!=std::string::npos,"Upgraded Studio did not draw the initial editor");
    need(read(root/"upgrade/ide/studio-active-v239.lxs")==fixed,"Exact previous source not upgraded");
    if (check_upgrade) need(read(root/"upgrade/ide/studio-before-startup-fix.lxs")==previous,"Previous source not backed up");
    need(loads==0,"Catalogue read before the editor opened");
    const auto guide=run(upgraded,"eval","(g-wiki 'quick-start)");
    need(guide.find("Your First Steps with LAXIS")!=std::string::npos,"Deferred Quick Start did not open");

    need(guide.find("Count three chores")!=std::string::npos,"Friendly first lesson not linked");
    need(run(upgraded,"wiki-search","quick-start-expressions").find("laundry")!=std::string::npos,
         "First Quick Start lesson did not open");

    need(loads==3,"Wiki should read each asset once on first use");
    run(upgraded,"wiki-search","cons");
    need(loads==3,"Wiki search reread the assets while the panel was open");
    run(upgraded,"wiki-close","");
    run(upgraded,"eval","(g-wiki 'quick-start)");
    need(loads==6,"Closing the Wiki did not release its index");
    auto badProvider=[&](lisp::Runtime& rt,lisp::Environment& env,const lisp::List& args)->lisp::Value {
        auto body=provider(rt,env,args);
        auto& payload=*std::get<lisp::Text>(body.data).storage;
        auto corrupt=payload;
        const auto position=corrupt.find("(kind wiki-learning)");
        if (position!=std::string::npos)corrupt.replace(position,sizeof("(kind wiki-learning)")-1,"(kind invalid)");
        return corrupt;
    };
    lisp::IdeHost corrupt(root/"corrupt",fixed,{}, {}, badProvider);
    const int before=loads;
    need(run(corrupt,"init",dims).find("\"editor\"")!=std::string::npos,"Bad docs blocked the editor");
    need(loads==before,"Boot read a malformed Wiki asset eagerly");
    need(run(corrupt,"wiki-search","quick-start").find("Wiki could not load")!=std::string::npos,
         "Bad docs did not provide a friendly message");
    need(run(corrupt,"wiki-close","").find("\"editor\"")!=std::string::npos,
         "Bad docs prevented returning to the editor");

    fs::create_directories(root/"custom/ide");
    const auto custom=previous+"\n; User authored customization\n";
    std::ofstream(root/"custom/ide/studio-active-v239.lxs",std::ios::binary)<<custom;
    lisp::IdeHost two(root/"custom",fixed);
    run(two,"init",dims);
    need(read(root/"custom/ide/studio-active-v239.lxs")==custom,"Unrecognized user source was overwritten");
    std::cout<<"PASS Android-sized editor, deferred graphical Quick Start, corrupt Wiki recovery, and custom-source preservation\n";
}

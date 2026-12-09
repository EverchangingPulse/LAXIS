#include "standalone_app.hpp"
#include <filesystem>
#include <fstream>
#include <iostream>
#include <iterator>

namespace {
std::string read(const std::filesystem::path& path) {
    std::ifstream input(path,std::ios::binary);
    if(!input)throw lisp::Error("Cannot read Counter source: "+path.string());
    return {std::istreambuf_iterator<char>(input),{}};
}

void check(const lisp::standalone_app::Result& result,const std::string& count) {
    const auto model=R"x(["column",[["label","LAXIS Counter"],["label","Count: )x"+count+
        R"x("],["button","Increment","increment",""]]])x";
    if(result.state!=count||result.node!=model)
        throw lisp::Error("Expected Counter state and view "+count+" but got "+result.json());
}
}

int main(int argc,char** argv)try{
    if(argc!=2)throw lisp::Error("Pass the standalone-counter project directory");
    const std::filesystem::path project=argv[1];
    const auto bundle=read(project/"src/counter.lxs")+"\n"+read(project/"src/project-entry.lxs");
    const lisp::standalone_app::Program v1(bundle);
    auto state=v1.render("init","","");check(state,"0");
    if(state.json()!=lisp::standalone_app_render(bundle,"init","","").json())
        throw lisp::Error("Export preflight differs from the app startup model");
    state=v1.render("increment","",state.state);check(state,"1");
    state=v1.render("increment","",state.state);check(state,"2");
    const lisp::standalone_app::Program relaunched(bundle);
    state=relaunched.render("init","",state.state);check(state,"2");
    // A real v2 export changes only app.lxd metadata; new process and new
    // Program see the same saved bytes. Disk I/O is tested on Android.
    const lisp::standalone_app::Program v2(bundle);
    state=v2.render("init","",state.state);check(state,"2");
    state=v2.render("increment","",state.state);check(state,"3");
    state=v2.render("init","",state.state);check(state,"3");
    std::cout<<"Standalone Counter: 8 exact bundled-runtime checks passed\n";
    return 0;
}catch(const std::exception& failure){
    std::cerr<<failure.what()<<'\n';
    return 1;
}

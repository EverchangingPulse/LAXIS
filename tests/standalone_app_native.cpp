#include "standalone_app.hpp"
#include <fstream>
#include <iostream>

using namespace lisp;
using namespace lisp::standalone_app;
static int checks;
static void check(bool valid,const char* why) {
    if(!valid)throw std::runtime_error(why);
    ++checks;
}
static std::string read_input(const char* file) {
    std::ifstream input(file,std::ios::binary);
    if(!input)throw std::runtime_error(std::string("Cannot open fixture ")+file);
    return {std::istreambuf_iterator<char>(input),std::istreambuf_iterator<char>()};
}
template<class Run>
static void rejected(Run&& fn,std::string_view expected) {
    try{fn();}
    catch(const Error& error){
        if(std::string_view(error.what()).find(expected)==std::string_view::npos)
            throw std::runtime_error(std::string("Wrong native refusal: ")+error.what());
        ++checks;
        return;
    }
    throw std::runtime_error("Expected standalone native refusal; interpreter fallback must never run");
}
int main(int argc,char** argv) try {
    if(argc!=3)throw std::runtime_error("Pass exact app.lxs and raw LAXAOT image");
    const auto source=read_input(argv[1]);
    const auto raw=read_input(argv[2]);
    check(raw.starts_with("LAXAOT2\n"),"native Counter must use checked LAXAOT2");
    const auto image=standalone_app_seal_native(source,raw);
    check(image.starts_with("LAXAOT2\n")&&checked_laxaot(source,image)==raw,
          "container must carry the unchanged verifier input");
    NativeProgram installed(source,image);
    check(installed.matches(source,image)&&!installed.matches(source,"wrong"),"exact cache lease missing");
    // Match genuine stock Interpreter but run native in the app route.
    for(const auto& [event,old,want]:{std::tuple{"init","","0"},
                              std::tuple{"increment","0","1"},
                              std::tuple{"increment","1","2"},
                              std::tuple{"init","2","2"},
                              std::tuple{"increment","9223372036854775807","9223372036854775807"},
                              std::tuple{"unknown","(0 1)","0"},
                              std::tuple{"init","-8","0"}}) {
        const auto compiled=installed.render(event,"",old);
        const auto reference=standalone_app_render(source,event,"",old);
        check(compiled.state==want&&compiled.json()==reference.json(),
              "native counter and interpreted state/model are not identical");
    }
    const auto launched=standalone_app_render_native(source,image,"init","","8");
    check(launched.state=="8"&&launched.node.find("Count: 8")!=std::string::npos,
          "checked startup must reload prior durable state");

    rejected([&]{(void)standalone_app_render_native(source,"","init","","");},"native image");
    rejected([&]{(void)standalone_app_render_native(source,raw,"init","","");},"unsealed");
    rejected([&]{(void)standalone_app_render_native(source,image.substr(0,image.size()-1),"init","","");},"unsealed");
    rejected([&]{(void)standalone_app_render_native(source+";comment after last form\n",image,"init","","");},"exact bundled");
    auto same_length=source;
    same_length.at(2)=same_length.at(2)=='Z'?'X':'Z';
    rejected([&]{(void)standalone_app_render_native(same_length,image,"init","","");},"exact bundled");
    rejected([&]{(void)standalone_app_render_native(source+"\n",image,"init","","");},"exact bundled");
    auto damaged=raw;
    damaged.back()^=1;
    const auto forged=standalone_app_seal_native(source,damaged);
    rejected([&]{(void)standalone_app_render_native(source,forged,"init","","");},"");
    auto changed=source;
    const auto title=changed.find("LAXIS Counter");
    check(title!=std::string::npos,"expected example title in native source");
    changed.replace(title,13,"LAXIS Spoofed");
    const auto relabelled=standalone_app_seal_native(changed,raw);
    rejected([&]{(void)standalone_app_render_native(changed,relabelled,"init","","");},"");
    // Run the real export helper, not just load a fixture produced elsewhere.
    const auto new_release=standalone_app_compile_native(changed);
    check(raw_laxaot(new_release)&&checked_laxaot(changed,new_release).starts_with("LAXAOT2\n"),
          "native export helper did not generate authenticated app.lxc");
    const auto restored=standalone_app_render_native(changed,new_release,"init","","8");
    check(restored.state=="8"&&restored.node.find("LAXIS Spoofed")!=std::string::npos,
          "a real newly compiled version did not restore existing app state");
    rejected([&]{(void)installed.render("init","","(eval 'foreign)");},"proper lists of data");
    rejected([&]{(void)installed.render("Bad","","0");},"Invalid standalone");
    rejected([&]{(void)installed.render("init","unexpected","0");},"does not take an argument");
    check(installed.render("increment","","7").state=="8","failed native event corrupted subsequent durable state");

    for(const auto* opaque:{"(defn dispatch (e a s) (do (loop true s)))",
         "(defn dispatch (e a s) (do (dispatch e a s)))",
         "(defn dispatch (e a s) (do (apply list (list s '(label)))))",
         "(defn dispatch (e a s) (do (let ((f (fn (x) x))) (f s))))",
         "(defn dispatch (e a s) (do (set s 1) (list s (list \"label\" \"x\"))))",
         "(def data 1) (defn dispatch (e a s) (do (list data (list \"label\" \"x\"))))",
         "(defn dispatch (e a s) (do (helper s))) (defn helper (s) (do (list s (list \"label\" \"x\"))))"}) {
        const auto labelled=standalone_app_seal_native(opaque,raw);
        rejected([&]{(void)standalone_app_render_native(opaque,labelled,"init","","0");},"Native Release");
    }
    std::string oversized="(defn helper-a (x) (do x))\n";
    for(char index='b';index<'u';++index){
        const auto prior="helper-"+std::string(1,index-1);
        oversized+="(defn helper-"+std::string(1,index)+" (x) (do ("+prior+" x) ("+prior+" x)))\n";
    }
    oversized+="(defn dispatch (e a s) (do (list (helper-t s) (list \"label\" \"x\"))))";
    const auto too_much=standalone_app_seal_native(oversized,raw);
    rejected([&]{(void)standalone_app_render_native(oversized,too_much,"init","","0");},"static work bound");
    std::cout<<"PASS: "<<checks<<" verified standalone Native Release checks\n";
} catch(const std::exception& failure) {
    std::cerr<<failure.what()<<'\n';return 1;
}

#include "standalone_app.hpp"
#include <fstream>
#include <iostream>

using namespace lisp;
using namespace lisp::standalone_app;
static int checks;

static void check(bool result,const char* why) {
    if(!result)throw std::runtime_error(why);
    ++checks;
}
template<class Run>
static void rejected(Run&& run,std::string_view expected) {
    try{run();}
    catch(const Error& failure){
        if(std::string_view(failure.what()).find(expected)==std::string_view::npos)
            throw std::runtime_error(std::string("Wrong failure: ")+failure.what());
        ++checks;
        return;
    }
    throw std::runtime_error("Expected app rejection");
}

static std::string app(std::string_view result) {
    return "(defn dispatch (event argument state) "+std::string(result)+")";
}
static std::string counter(std::string_view caption) {
    // Helper and constant precede the entry as they do in a bundled project.
    return "(def default-count 0)\n"
           "(defn next-count (event argument state)\n"
           "  (let ((count (if (null? state) default-count state)))\n"
           "    (if (eq? event \"increase\") (+ count (if (eq? argument \"double\") 2 1)) count)))\n"
           "(defn dispatch (event argument state)\n"
           "  (let ((count (next-count event argument state)))\n"
           "    (list count (list \"column\"\n"
           "      (list (list \"label\" (text+ \""+std::string(caption)+"\" count))\n"
           "            (list \"button\" \"Increment\" \"increase\" \"\"))))))\n";
}

static std::string read_example(const std::string& path) {
    std::ifstream input(path,std::ios::binary);
    if(!input)throw std::runtime_error("Cannot read exact Counter example: "+path);
    return {std::istreambuf_iterator<char>(input),std::istreambuf_iterator<char>()};
}

int main(int argc,char** argv) {
    try {
        const auto first=counter("Count: ");
        const Program v1(first);
        check(v1.matches(first)&&!v1.matches(first+" "),"program caching must bind exact bundled bytes");
        const auto opened=v1.render("init","","");
        check(opened.state=="0"&&opened.node==R"lx(["column",[["label","Count: 0"],["button","Increment","increase",""]]])lx",
              "first app startup didn't run the LAXIS model");
        check(opened.json()==R"lx([true,["column",[["label","Count: 0"],["button","Increment","increase",""]]],"0"])lx",
              "installer and Android must share the exact envelope");
        const auto pressed=v1.render("increase","",opened.state);
        check(pressed.state=="1"&&pressed.node.find("Count: 1")!=std::string::npos,"tap did not run real dispatch");
        const auto next=v1.render("increase","double",pressed.state);
        check(next.state=="3"&&next.node.find("Count: 3")!=std::string::npos,"button argument was not forwarded");
        const Program v2(counter("Upgraded: "));
        const auto upgraded=v2.render("init","",next.state);
        check(upgraded.state=="3"&&upgraded.node.find("Upgraded: 3")!=std::string::npos,
              "APK source upgrade must reuse durable state");
        check(v2.render("increase","",upgraded.state).state=="4","tap after upgrade lost previous state");
        check(standalone_app_render(first,"init","","").json()==opened.json(),"package preflight differs from APK startup");

        const Program pure("(def transient 0)\n"+
           app("(do (set transient (+ transient 1)) (list (+ state transient) (list \"label\" argument)))"));
        check(pure.render("tap","same","7").json()==pure.render("tap","same","7").json(),
              "failed UI/disk commits must not leave hidden global event state");
        const auto typed=Program(app("(list state (list \"label\" argument))"));
        const auto state=typed.render("tap","章 😀\n\"","(true false -2 \"wa\\t😀\" () (() 0))");
        check(state.state=="(true false -2 \"wa\\t😀\" () (() 0))"&&
              state.node==R"lx(["label","章 😀\u000a\""])lx","UTF-8 and safe state encoding did not roundtrip");
        check(typed.render("init","","").state=="()","nil state must use a nonempty durable spelling");
        check(typed.render("tap","","-9223372036854775808").state=="-9223372036854775808",
              "full signed int64 state must roundtrip");

        const auto codes={
            "(eval '(list 1 (list \"label\" \"escape\")))",
            "(load \"outside.lxs\")",
            "(read-text-file \"outside.lxs\")",
            "(open-socket \"outside\")",
            "(platform-call \"request\")",
            "(parallel (list 1 (list \"label\" \"branch\")))",
            "(defmacro hidden () 1)"};
        for(const auto* opaque:codes)
            rejected([&]{(void)Program(app(opaque));},"");
        rejected([&]{(void)Program("(defn dispatch (state) state)");},"three plain parameters");
        rejected([&]{(void)Program("(defn helper (state) state)");},"Missing standalone dispatch");
        rejected([&]{(void)Program(first+first);},"one standalone");
        rejected([&]{(void)Program("(defn unrelated (x) x)\n(+ 1 2)\n"+first);},"top-level def or defn");
        rejected([&]{(void)v1.render("UPPER","","");},"Invalid standalone");
        rejected([&]{(void)v1.render("init","arg","");},"does not take an argument");
        rejected([&]{(void)v1.render("increase",std::string(argument_limit+1,'x'),"0");},"Invalid standalone");
        rejected([&]{(void)v1.render("increase","","42 ; stale");},"invalid data encoding");
        rejected([&]{(void)v1.render("increase","","42 43");},"invalid data encoding");
        rejected([&]{(void)v1.render("increase","","(load \"bad\")");},"proper lists of data");
        rejected([&]{(void)v1.render("increase","",std::string(state_limit+1,'9'));},"state is invalid");
        rejected([&]{(void)v1.render("increase",std::string("\xc0\xbf",2),"0");},"Invalid standalone");
        rejected([&]{(void)v1.render("increase",std::string("x\0z",3),"0");},"Invalid standalone");

        rejected([&]{(void)Program(app("(list false \"legacy model\" nil)")).render("init","","");},"Standalone dispatch must return");
        rejected([&]{(void)Program(app("(list 0 (list \"link\" \"external\"))")).render("init","","");},"only column, label, and button");
        rejected([&]{(void)Program(app("(list 0 (list \"button\" \"bad\" \"init\" \"\"))")).render("init","","");},"other than init");
        rejected([&]{(void)Program(app("(list 0 (list \"button\" \" \\t\" \"tap\" \"\"))")).render("init","","");},"caption must contain visible text");
        rejected([&]{(void)Program(app("(list 0 (list \"column\" '(\"bad\" . \"tail\")))")).render("init","","");},"Standalone UI node");
        rejected([&]{(void)Program(app("(list 0 (list \"label\" nil))")).render("init","","");},"must be text");
        rejected([&]{(void)Program(app("(list (fn () 2) (list \"label\" \"good\"))")).render("init","","");},"proper lists of data");
        rejected([&]{(void)Program(app("(list '(0 . 1) (list \"label\" \"good\"))")).render("init","","");},"proper lists of data");
        rejected([&]{(void)Program(app("(loop true unit)")).render("init","","");},"evaluation budget");

        auto many=[&](int size){
            return Program(app("(let ((items nil) (i 0))\n"
                               " (loop (< i "+std::to_string(size)+")\n"
                               "  (set items (cons (list \"label\" \"row\") items)) (set i (+ i 1)))\n"
                               " (list 0 (list \"column\" items)))"));
        };
        check(many(511).render("init","","").state=="0","512 total nodes should fit");
        rejected([&]{(void)many(512).render("init","","");},"model is too complex");
        check(error_json("bad \"argument\"\n")==R"lx([false,"bad \"argument\"\u000a"])lx","JSON diagnostic escaping failed");

        // Deliberately fail one transition after it has computed new state;
        // the next call still sees the exact old state supplied by Java.
        const Program invalid_transition(app("(if (eq? event \"broken\")\n"
            " (list (+ state 1) (list \"unsupported\"))\n"
            " (list (+ state 1) (list \"label\" (text+ state))))"));
        rejected([&]{(void)invalid_transition.render("broken","","9");},"only column, label, and button");
        check(invalid_transition.render("tap","","9").state=="10",
              "rejected native transition left advanced state hidden in the runtime");
        check(Program("(def buffer-alpha \""+std::string(40960,'a')+"\")\n"+
                      "(def buffer-beta \""+std::string(40960,'b')+"\")\n"+first)
                  .render("init","","").state=="0",
              "bounded source blocks over 64 KiB must keep project order");
        rejected([&]{(void)Program(std::string(source_limit+1,' '));},"256 KiB");
        if(argc==2) {
            const auto directory=std::string(argv[1]);
            const auto original=read_example(directory+"/src/counter.lxs")+"\n"+
                                read_example(directory+"/src/project-entry.lxs");
            const auto before=standalone_app_render(original,"init","","");
            check(before.state=="0"&&before.node.find("LAXIS Counter")!=std::string::npos,
                  "exact shipped sample did not validate");
            const auto press=standalone_app_render(original,"increment","",before.state);
            check(press.state=="1"&&press.node.find("Count: 1")!=std::string::npos,
                  "exact shipped sample did not consume the button event");
            const auto after=standalone_app_render(original,"init","",press.state);
            check(after.state==press.state&&after.node==press.node,
                  "exact shipped sample did not restore persisted Counter state");
        }
        std::cout<<"PASS: "<<checks<<" isolated standalone app checks\n";
    } catch(const std::exception& failure){std::cerr<<failure.what()<<'\n';return 1;}
}

// Focused benign end-to-end Wiki smoke, using a disposable workspace.
#include "ide_host.hpp"
#include <chrono>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <sstream>
#include <stdexcept>
namespace fs = std::filesystem;
int main(int argc, char** argv) {
    try {
        if (argc != 3) throw std::runtime_error("expected Studio source and temporary parent");
        const auto root=fs::path(argv[2])/("wiki-studio-"+std::to_string(std::chrono::steady_clock::now().time_since_epoch().count()));
        if (!fs::create_directory(root)) throw std::runtime_error("cannot create workspace");
        struct Cleanup { fs::path p; ~Cleanup(){std::error_code ec; fs::remove_all(p,ec);} } cleanup{root};
        std::ifstream file(argv[1]); std::ostringstream program; program << file.rdbuf();
        if (!file && !file.eof()) throw std::runtime_error("cannot read Studio");
        lisp::IdeHost host(root,program.str());
        auto event=[&](const char* e,const char* a){return lisp::IdeHost::json(host.dispatch(e,a,""));};
        auto contains=[&](const std::string& output,const char* value,const char* label){if(output.find(value)==std::string::npos) throw std::runtime_error(std::string(label)+": "+output.substr(0,500)); std::cout << "PASS " << label << '\n';};
        event("init","");
        contains(event("eval","(g-wiki 'cons)"),"Constructs a pair","console symbol and data startup");
        contains(event("wiki-topic","car"),"first value of a pair","linked navigation");
        contains(event("wiki-back",""),"Constructs a pair","back navigation");
        event("wiki-close","");
        contains(event("eval","(g-wiki \"FIFO buffer\")"),"fixed capacity","console string search");
        event("wiki-close","");
        auto failed=event("eval","(do (g-wiki 'cons) (error \"intentional failure\"))");
        if(failed.find("Constructs a pair")!=std::string::npos) throw std::runtime_error("failed run opened Wiki");
        auto next=event("eval","(+ 1 2)");
        if(next.find("Constructs a pair")!=std::string::npos) throw std::runtime_error("failed run retained Wiki request");
        std::cout << "PASS failed requests cleared\n";
        lisp::IdeHost workerHost(root / "worker", "(defn dispatch (event argument source) (host-run source true))");
        auto parallel=lisp::IdeHost::json(workerHost.dispatch("run", "", "(parallel (g-wiki 'cons) 1)"));
        contains(parallel,"Wiki requests are console-only","worker rejection");
        lisp::IdeHost textHost(root / "text", program.str());
        textHost.dispatch("init", "", "");
        auto textEvent=[&](const char* e,const char* a,const char* buffer){
            return lisp::IdeHost::json(textHost.dispatch(e,a,buffer));
        };
        contains(textEvent("run", "", "(wiki 'cons)"),"Constructs a pair","text Wiki from editor Run");
        contains(textEvent("eval", "(wiki \"FIFO buffer\")", ""),"fixed capacity","text Wiki from Console");
        contains(textEvent("eval", "(wiki 42)", ""),"expects a symbol or a search string","text Wiki invalid query");
        contains(textEvent("run-mixed", "", "(wiki 'cons)"),"Constructs a pair","text Wiki from Mixed Run");
        contains(textEvent("run-mixed", "", "(g-wiki 'cons)"),"Search Wiki","graphical Wiki from Mixed Run");
        contains(textEvent("wiki-topic", "car", ""),"first value of a pair","Mixed Wiki linked navigation");
        lisp::Runtime standalone;
        std::istringstream query{"(wiki 'cons)"};
        contains(lisp::repr(standalone.execute(query)),"Constructs a pair","standalone text Wiki");
        contains(event("file-command","wiki-open"),"Search for a LAXIS symbol or feature.","Wiki menu");
        contains(event("wiki-search","condition handler"),"before unwinding","new keyword feature search");
        event("wiki-close","");
        contains(event("eval","(g-wiki 'restart-case)"),"dynamically scoped restarts","new keyword symbol lookup");
        event("wiki-close","");
        contains(event("eval","(g-wiki 'unquote-splicing)"),"list-element position","quotation symbol lookup");
        contains(event("wiki-search","hygienic template"),"inside a macro transformer","quotation feature search");
        event("wiki-close","");
        contains(event("eval","(g-wiki 'let-values)"),"Counts must match","binding symbol lookup");
        contains(event("wiki-search","lexical scope"),"surrounding environment","binding feature search");
        event("wiki-close","");
        contains(event("eval","(g-wiki 'defcompiler-macro)"),"not ordinary runtime","metaprogramming symbol lookup");
        contains(event("wiki-search","reader extension"),"before reading","metaprogramming feature search");
        event("wiki-close","");
        contains(event("eval","(g-wiki 'for/list)"),"where clause","comprehension symbol lookup");
        contains(event("wiki-search","generic dispatch"),"specialize its arguments","generic feature search");
        contains(event("wiki-topic","defmethod"),"class specializers","generic linked navigation");
        contains(event("wiki-back",""),"specialize its arguments","generic back navigation");
        contains(event("wiki-search","split work across workers"),"worker isolation","parallel capability search");
        contains(event("wiki-search","unknown-wiki-term"),"No Wiki entries found.","unmatched capability search");
        event("wiki-close","");
        contains(event("eval","(g-wiki 'where)"),"filters the current combination","clause symbol lookup");
        contains(event("wiki-topic","for/list"),"list comprehension","clause linked navigation");
        contains(event("wiki-back",""),"filters the current combination","clause back navigation");
        contains(event("wiki-search","pattern macro"),"ordered rules","library syntax feature search");
        event("wiki-close","");
        contains(event("eval","(g-wiki 'with-contract)"),"evaluates its expression once","library contract symbol lookup");
        contains(event("wiki-search","resource cleanup"),"cleanup function","library resource feature search");
        contains(event("wiki-topic","unwind-protect"),"cleanup forms","library resource linked navigation");
        event("wiki-close","");
        contains(event("eval","(g-wiki 'defschema)"),"slot accessor functions","schema symbol lookup");
        contains(event("wiki-search","language descriptor"),"ordered source passes","language feature search");
        contains(event("wiki-topic","defcompiler-pass"),"source pass","language linked navigation");
        event("wiki-close","");
        contains(event("eval","(g-wiki 'defcoroutine)"),"specific statement positions","coroutine symbol lookup");
        contains(event("wiki-search","apply attributes"),"attribute transformations","attribute feature search");
        contains(event("wiki-topic","defattribute"),"attribute transformation function","attribute linked navigation");
        event("wiki-close","");
        contains(event("eval","(g-wiki '&rest)"),"remaining operand forms","rest marker symbol lookup");
        contains(event("wiki-search",":f64"),"not f64","float marker string lookup");
        contains(event("wiki-search","syntax phase"),"syntax exports","phase feature search");
        event("wiki-close","");
        contains(event("eval","(g-wiki '...)"),"repetition marker","ellipsis symbol lookup");
        contains(event("wiki-search","yield"),"certain statement positions","yield string lookup");
        contains(event("wiki-search","default handler"),"matches all condition types","default selector search");
        event("wiki-close","");
        contains(event("eval","(g-wiki ':integer)"),"signed 64-bit","pattern class symbol lookup");
        contains(event("wiki-search","error selector"),"not general condition or warning","error selector search");
        event("wiki-close","");
        contains(event("wiki-search","nil"),"empty list","literal string lookup");
        contains(event("wiki-search","dotted pair"),"single final tail","dotted pair topic search");
        contains(event("wiki-search","reader tag"),"registered reader-extension","reader tag topic search");
        contains(event("wiki-search","#@"),"registered reader-extension","reader punctuation lookup");
        contains(event("wiki-search","."),"single final tail","dotted-pair punctuation lookup");
    } catch (const std::exception& e) { std::cerr << e.what() << '\n'; return 1; }
}

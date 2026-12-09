#include "editor_call_hierarchy.hpp"
#include "native-pair-trace.hpp"
#include <iostream>
#include <sstream>

using namespace lisp;
using editor_hierarchy_detail::text;
static int checks;
static void check(bool result,const char* why) {
    if(!result)throw std::runtime_error(why);
    ++checks;
}
static List source(std::string path,std::string bytes,std::string role={}) {
    if(role.empty())return {std::move(path),std::move(bytes)};
    return {std::move(path),std::move(bytes),std::move(role)};
}
static List select(const List& files,const Environment& stock,const std::string& path,
                   std::string_view name,std::size_t offset=0) {
    for(const auto& item:files) {
        const auto row=list(item);
        if(text(row[0])!=path)continue;
        const auto begin=text(row[1]).find(name,offset);
        if(begin!=std::string::npos)
            return editor_call_hierarchy(files,path,begin,begin+name.size(),stock);
    }
    throw std::runtime_error("Missing selection in test fixture");
}
static List find_row(const List& rows,std::string_view label) {
    for(const auto& item:rows) {
        const auto fields=list(item);
        if(text(fields[3])==label)return fields;
    }
    throw std::runtime_error("Missing hierarchy row: "+std::string(label));
}
static void check_location(const List& result,const List& files,std::string_view expected,std::size_t at=0) {
    for(const auto& value:files) {
        const auto file=list(value);
        if(text(file[0])!=text(result[at]))continue;
        const auto begin=static_cast<std::size_t>(integer(result[at+1]));
        const auto end=static_cast<std::size_t>(integer(result[at+2]));
        check(text(file[1]).substr(begin,end-begin)==expected,"Hierarchy location is not an exact token span");
        return;
    }
    throw std::runtime_error("Hierarchy referenced missing source path");
}
static void rejected(const List& files,const Environment& stock,const std::string& path,
                     std::string_view name,std::string_view detail,std::size_t offset=0) {
    try { (void)select(files,stock,path,name,offset); }
    catch(const Error& error) {
        if(std::string(error.what()).find(detail)==std::string::npos)
            throw std::runtime_error(std::string("Expected error containing '")+std::string(detail)+
                                     "' but got "+error.what());
        ++checks;
        return;
    }
    throw std::runtime_error("Unsafe hierarchy input was accepted");
}

int main() {
    try {
        std::istringstream input;
        std::ostringstream output;
        Runtime runtime(input,output);
        const auto& stock=NativePairTraceAccess::top_level(runtime);
        const std::string lib="; 😀 café \r\n"
          "[defn helper [x] [+ x 2]]\r\n"
          "[defn countdown [x] [if [= x 0] [helper x] [countdown [- x 1]]]]\r\n"
          "[def tally [fn [x] [countdown x]]]\r\n"
          "[defn namesake [countdown] [countdown 2]]\r\n"
          "[defn factory [] [fn [x] [countdown x]]]\r\n"
          "[defn handler [items] [map countdown items]]\r\n"
          "[defn lexical [x] [let [[on-value [fn [n] [countdown n]]]] [on-value x]]]\r\n"
          "'[countdown 99]\r\n";
        const List files{source("lib.lxs",lib),
            source("entry.lxs","(countdown 5)","entry"),
            source("check.lxs","(assert-equal 2 (countdown 3))","test")};
        auto hierarchy=select(files,stock,"entry.lxs","countdown");
        check(text(hierarchy[0])=="countdown","Wrong selection identity");
        const auto incoming=list(hierarchy[1]),outgoing=list(hierarchy[2]);
        check(incoming.size()==6,"Wrong number of incoming statically named calls");
        check(outgoing.size()==4,"Wrong number of outgoing calls, including built-ins");
        check(integer(hierarchy[3])==1&&integer(hierarchy[4])==0&&
              !std::get<bool>(hierarchy[5].data),"Callback or quote was treated as direct");
        check_location(find_row(incoming,"tally"),files,"countdown");
        check_location(find_row(incoming,"tally"),files,"tally",4);
        check_location(find_row(incoming,"countdown"),files,"countdown",4);
        check_location(find_row(incoming,"anonymous fn in factory"),files,"fn",4);
        check_location(find_row(incoming,"on-value"),files,"on-value",4);
        check_location(find_row(incoming,"project entry"),files,"countdown");
        check_location(find_row(incoming,"configured test"),files,"countdown");
        check_location(find_row(outgoing,"helper"),files,"helper");
        check_location(find_row(outgoing,"helper"),files,"helper",4);
        check_location(find_row(outgoing,"countdown"),files,"countdown",4);
        check_location(find_row(outgoing,"= (built-in)"),files,"=");
        check(std::holds_alternative<Nil>(find_row(outgoing,"- (built-in)")[4].data),
              "Built-in must not invent a project definition");

        auto factory=select(files,stock,"lib.lxs","factory");
        check(list(factory[2]).empty(),"Constructing closure is not execution of its authored body");
        auto resolver=select(files,stock,"lib.lxs","lexical");
        check(list(resolver[2]).size()==1,"An inner fn body was assigned to its lexical parent as caller");
        check_location(find_row(list(resolver[2]),"on-value"),files,"on-value");
        auto local=select(files,stock,"lib.lxs","on-value");
        check(text(local[0])=="on-value"&&list(local[1]).size()==1&&list(local[2]).size()==1,
              "Named let initializer is missing graph edges");
        auto handler=select(files,stock,"lib.lxs","handler");
        check(integer(handler[4])==1&&list(handler[2]).size()==1,
              "Known callback-taking primitive must report the unknown indirect target");
        check_location(find_row(list(handler[2]),"map (built-in; callback may vary)"),files,"map");
        rejected(files,stock,"lib.lxs","countdown","declared function",lib.find("namesake"));

        const List rebound{Value(source("main.lxs","(defn answer (x) x)"
          "(defn coordinator (x) (do (answer x) (funcall answer x) ((fn (a) a) x)))"
          "(set answer (fn (x) (+ x 1)))"
          "(coordinator 8)"))};
        const auto answer=select(rebound,stock,"main.lxs","answer");
        check(std::get<bool>(answer[5].data)&&integer(answer[3])==2,
              "Writes and bare references must not be certified as direct calls");
        check_location(find_row(list(answer[1]),"coordinator (target may be rebound)"),rebound,"answer");
        const auto coordinator=select(rebound,stock,"main.lxs","coordinator");
        check(integer(coordinator[4])==3,"Rebound, computed, and callback targets must be reported");
        const auto unstable=find_row(list(coordinator[2]),"answer (target may be rebound)");
        check(std::holds_alternative<Nil>(unstable[4].data),"Rebound target must not claim certainty");
        check_location(find_row(list(coordinator[2]),"Anonymous function (indirect target)"),rebound,"(fn (a) a)");

        const List shadow{Value(source("main.lxs","(defn target [n] n)"
            "(defn use [target n] [target n])"
            "(defn outer [n] [let [[target [fn [x] [+ x 1]]]] [target n]])"
            "(use target 8)"))};
        const auto global=select(shadow,stock,"main.lxs","target");
        check(list(global[1]).empty()&&integer(global[3])==1,"Shadowed calls were incorrectly attached to global");
        const auto use=select(shadow,stock,"main.lxs","use");
        check(integer(use[4])==1,"Calling a parameter must be classified as indirect");

        const List effect_scope{Value(source("main.lxs","(defn run (x) x) (eval '(run 8))"))};
        rejected(effect_scope,stock,"main.lxs","run","unsupported reference eval");
        const List quote_scope{Value(source("main.lxs","(defn run (x) x) '(run 8)"))};
        rejected(quote_scope,stock,"main.lxs","run","Select exactly one declared project symbol",18);
        std::cout<<"PASS: "<<checks<<" checked editor Call Hierarchy assertions\n";
    } catch(const std::exception& error) {std::cerr<<"after "<<checks<<" checks: "<<error.what()<<'\n';return 1;}
}

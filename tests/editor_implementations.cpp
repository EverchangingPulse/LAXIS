#include "editor_implementations.hpp"
#include "native-pair-trace.hpp"
#include <iostream>
#include <sstream>
#include <string>
#include <string_view>

using namespace lisp;
namespace {
int checked=0;
void expect(bool condition) {
    if(!condition)throw Error("Go to Implementations case "+std::to_string(checked+1));
    ++checked;
}
template<class Check> void rejects(Check check,std::string_view reason) {
    bool rejected=false;
    try{check();}
    catch(const Error& e){rejected=std::string_view(e.what()).find(reason)!=std::string_view::npos;}
    expect(rejected);
}
Value file(std::string path,std::string source,std::string role={}) {
    if(role.empty())return List{std::move(path),std::move(source)};
    return List{std::move(path),std::move(source),std::move(role)};
}
Value row(std::string path,std::size_t begin,List specializers) {
    return List{std::move(path),std::int64_t(begin),std::int64_t(begin+4),Value(std::move(specializers))};
}
}

int main() try {
    std::istringstream input;
    std::ostringstream output;
    Runtime rt(input,output);
    auto& stock=NativePairTraceAccess::top_level(rt);
    const auto initial_output=output.str();
    const std::string defs=
        "; 🚲 classes and a generic\r\n"
        "(defclass Box () (name))\r\n"
        "[defclass SmallBox [Box] []]\r\n"
        "(defgeneric sell (product market))\r\n"
        "(defn wrapper ((amount :i64)) :i64 (+ amount 1))\r\n";
    const std::string methods=
        "'(defmethod sell (a b) :fake)\n"
        "[defmethod sell [[obj SmallBox] market] (raw-slot obj 'name)]\n"
        "(defmethod sell (product (area Box)) (raw-slot area 'name))\n"
        "(defmethod sell (a b) a)\n";
    const std::string entry=
        "(let ((sell (fn (x y) y))) (sell 1 2))\n"
        "(let ((g (sell (new Box \"book\") 2))) (print g))\n";
    const std::string tests="(assert-equal \"book\" (sell (new SmallBox \"book\") 2))";
    const List project{file("defs.lxs",defs),file("methods.lxs",methods),
                       file("entry.lxs",entry,"entry"),file("tests.lxs",tests,"test")};
    const auto symbol_after=[](const std::string& bytes,std::string_view start){
        return bytes.find(start)+start.size();
    };
    const auto declared=symbol_after(defs,"(defgeneric ");
    const auto specialized=symbol_after(methods,"[defmethod ");
    const auto second=methods.find("sell (product");
    const auto fallback=methods.find("sell (a b) a");
    const List expected{row("methods.lxs",specialized,List{std::string("SmallBox"),std::string("")}),
                        row("methods.lxs",second,List{std::string(""),std::string("Box")}),
                        row("methods.lxs",fallback,List{std::string(""),std::string("")})};
    expect(editor_implementations(project,"defs.lxs",declared,declared+4,stock)==expected);
    expect(editor_implementations(project,"methods.lxs",specialized,specialized+4,stock)==expected);
    expect(editor_implementations(project,"methods.lxs",second,second+4,stock)==expected);
    expect(editor_implementations(project,"methods.lxs",fallback,fallback+4,stock)==expected);
    expect(editor_implementations(project,"methods.lxs",specialized-1,specialized+5,stock)==expected);
    const auto entry_call=entry.find("(sell (new");
    const auto entry_call_last=entry.find(" 2))) (print")+3;
    expect(editor_implementations(project,"entry.lxs",entry_call+1,entry_call+5,stock)==expected);
    expect(editor_implementations(project,"entry.lxs",entry_call,entry_call_last,stock)==expected);
    const auto test_call=tests.find("(sell (new");
    expect(editor_implementations(project,"tests.lxs",test_call+1,test_call+5,stock)==expected);
    const std::string entry_method="(defmethod sell ((a Box) b) b)\n"+entry;
    const List with_entry_method{file("defs.lxs",defs),file("methods.lxs",methods),
                                 file("entry.lxs",entry_method,"entry"),file("tests.lxs",tests,"test")};
    expect(editor_implementations(with_entry_method,"defs.lxs",declared,declared+4,stock).size()==4);
    expect(editor_implementations(with_entry_method,"tests.lxs",test_call+1,test_call+5,stock)==expected);
    const auto shadowed=entry.find("(sell 1 2)")+1;
    rejects([&]{(void)editor_implementations(project,"entry.lxs",shadowed,shadowed+4,stock);},"select a declared generic");
    const auto quoted=methods.find("sell (a b) :fake");
    rejects([&]{(void)editor_implementations(project,"methods.lxs",quoted,quoted+4,stock);},"select a declared generic");
    rejects([&]{(void)editor_implementations(project,"defs.lxs",declared,declared+3,stock);},"select a declared generic");
    rejects([&]{(void)editor_implementations(project,"missing.lxs",0,1,stock);},"not in the project");

    const List none{file("defs.lxs","(defgeneric sell (product market))")};
    expect(editor_implementations(none,"defs.lxs",12,16,stock).empty());
    const List generic_value{file("defs.lxs","(defgeneric sell ()) (let ((x sell)) (list x))")};
    expect(editor_implementations(generic_value,"defs.lxs",30,34,stock).empty());

    const List parent_order{file("defs.lxs","(defclass Child (Box) ()) (defclass Box () ()) (defgeneric sell ())")};
    rejects([&]{(void)editor_implementations(parent_order,"defs.lxs",0,1,stock);},"earlier named class");
    const List unconfigured_test{
        file("entry.lxs","(defgeneric sell ())","entry"),
        file("test.lxs","(sell)","test")
    };
    rejects([&]{(void)editor_implementations(unconfigured_test,"test.lxs",1,5,stock);},"unsupported reference sell");
    const List test_local{
        file("defs.lxs","(defgeneric sell ())"),
        file("test.lxs","(defmethod sell () 5)","test")
    };
    rejects([&]{(void)editor_implementations(test_local,"defs.lxs",12,16,stock);},"test-local method installation");
    const auto invalid=[&](std::string body,std::string_view reason){
        rejects([&]{(void)editor_implementations(List{file("defs.lxs",defs),file("body.lxs",std::move(body))},
                                               "defs.lxs",declared,declared+4,stock);},reason);
    };
    invalid("(add-method sell '(nil nil) (fn (a b) a))","unsupported reference add-method");
    invalid("(let ((maker add-method)) (maker sell '(nil nil) (fn (a b) a)))","unsupported reference add-method");
    invalid("(set sell (fn (a b) a))","global rebinding");
    invalid("(do (defmethod sell (a b) a))","unsupported syntax defmethod");
    invalid("(defmacro install () '(defmethod sell (a b) b))","unsupported syntax defmacro");
    invalid("(eval '(defmethod sell (a b) a))","unsupported reference eval");
    invalid("#@plugin (defmethod sell (a b) a)","reader extension unavailable");
    invalid("(defmethod sell (a) a)","must match the arity");
    invalid("(defmethod sell ((a Unknown) b) a)","earlier named class");
    invalid("(defmethod sell (a a) a)","duplicate parameter");
    invalid("(defmethod sell (a b) a) (defmethod sell (x y) y)","duplicate dispatch signature");
    invalid("(defn sell (a b) a)","duplicate declaration");
    invalid("(sell 1)","incorrect arity");
    invalid("(defmethod sell (a b) (register-dispatch-policy sell (fn (x y) x)))","unsupported reference register-dispatch-policy");
    invalid("(defn mutate () (def sell 7))","unsupported syntax def");
    invalid("(defclass Box () ())","duplicate declaration");

    const std::string unicode="(defgeneric café ())\r\n(defmethod café () 7)\r\n";
    const auto unicode_decl=unicode.find("café");
    const auto unicode_impl=unicode.rfind("café");
    const auto unicode_matches=editor_implementations(List{file("π.lxs",unicode)},"π.lxs",unicode_decl,unicode_decl+5,stock);
    const List unicode_expected{Value(List{std::string("π.lxs"),std::int64_t(unicode_impl),
                                          std::int64_t(unicode_impl+5),Value(List{})})};
    expect(unicode_matches==unicode_expected);
    expect(output.str()==initial_output); // Even admitted (print ...) stays unexecuted.
    Environment rebound=stock;
    rebound.bindings["add-method"]=std::int64_t(0);
    rejects([&]{(void)editor_implementations(project,"defs.lxs",declared,declared+4,rebound);},"binding: add-method");
    std::cout<<"PASS: "<<checked<<" Go to Implementations lookup, safety and rejection cases\n";
} catch(const Error& e) {
    std::cerr<<e.what()<<'\n';
    return 1;
}

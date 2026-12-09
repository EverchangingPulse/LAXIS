#include "editor_live_diagnostics.hpp"
#include "native-pair-trace.hpp"
#include <iostream>
#include <sstream>

using namespace lisp;
static const std::string& text(const Value& value){return *std::get<Text>(value.data).storage;}
static Value entry(std::string path,std::string source,std::string role={}){
    List record{std::move(path),std::move(source)};
    if(!role.empty())record.emplace_back(std::move(role));
    return Value(std::move(record));
}

int main() try {
    std::istringstream input;
    std::ostringstream output;
    Runtime runtime(input,output);
    auto& stock=NativePairTraceAccess::top_level(runtime);
    int assertions=0;
    auto check=[&](bool ok,const std::string& why){
        if(!ok)throw std::runtime_error(why);
        ++assertions;
    };
    auto live=[&](std::string code,bool complete=true){
        return editor_live_diagnostics(List{entry("entry.lxs",std::move(code),"entry")},"entry.lxs",stock,complete);
    };
    auto reports=[&](const List& findings,std::string_view severity,std::string_view message,
                     std::string_view code,std::string_view token,std::string_view path="entry.lxs"){
        for(const auto& item:findings){
            const auto row=list(item);
            if(text(row[0])!=path||text(row[3])!=severity||text(row[4]).find(message)==std::string::npos)continue;
            const auto from=integer(row[1]),through=integer(row[2]);
            check(from>=0&&through>=from&&std::size_t(through)<=code.size()&&code.substr(from,through-from)==token,
                "unexpected source span for "+std::string(message)+": "+std::to_string(from)+"-"+std::to_string(through));
            return;
        }
        throw std::runtime_error("missing diagnostic: "+std::string(message)+" in "+repr(Value(findings)));
    };
    auto errors=[](const List& rows){
        std::size_t result=0;
        for(const auto& row:rows)if(text(list(row)[3])=="error")++result;
        return result;
    };
    check(live("(defn add1 ((x :i64)) :i64 (+ x 1)) (add1 11)").empty(),"typed numeric program should be clean");
    check(live("(defn yes ((x :bool)) :bool x) (yes false)").empty(),"exact Boolean supported");
    check(live("(defn pi-plus ((x :f64)) :f64 (+ x 3.14)) (pi-plus 1.0)").empty(),"exact f64 supported");
    check(live("(= \"word\" 'symbol)").empty(),"generic equality must not demand numeric operands");
    check(live("(length '(1 2)) (car nil) (cdr '(1 . 2)) (at (list 1 2) 1)").empty(),"valid proper/dotted lists");
    {
        const std::string code="; café 😀\r\n(defn n ((x :i64)) :i64 x)\r\n(n \"α\")";
        const auto result=live(code);
        reports(result,"error","n argument 1 expects i64",code,"\"α\"");
        check(errors(result)==1,"one precise typed call error");
    }
    {
        const std::string code="(defn a ((x :f64)) :f64 (sqrt x)) (a 4)";
        reports(live(code),"error","a argument 1 expects f64",code,"4");
    }
    {
        const std::string code="(defn a ((x :bool)) :bool x) (a 0)";
        reports(live(code),"error","a argument 1 expects Boolean",code,"0");
    }
    {
        const std::string code="(defn a () :i64 \"not a number\")";
        reports(live(code),"error","a must return i64",code,"\"not a number\"");
    }
    {
        const std::string code="(defn a ((x :f64)) :bool (+ x 4))";
        reports(live(code),"error","a must return Boolean",code,"(+ x 4)");
    }
    {
        const std::string code="(defn a ((x :bool)) :i64 (if x false \"no\"))";
        reports(live(code),"error","a must return i64",code,"(if x false \"no\")");
    }
    check(errors(live("(defn a ((x :bool)) :i64 (if x 1 \"no\"))"))==0,
          "uncertain conditional return is not a guaranteed mismatch");
    check(live("(defn a () :i64 (if false \"no\" 1))").empty(),"known dead branch doesn't change result type");
    check(live("(defn a ((x :i64)) :i64 x) (if false (a \"no\") 1) "
               "(if true 1 (a false)) (if nil (a 1.0) 1)").empty(),"literal dead branches are not type errors");
    check(live("(if false (fn () :i64 \"unreachable\") 1)").empty(),"dead function body not diagnosed");
    {
        const std::string code="(defn a ((x :bool)) (+ x 5))\n(a true)";
        reports(live(code),"error","+ argument 1 expects number",code,"x");
    }
    {
        const std::string code="(defn a ((x :i64)) :bool (< \"bad\" x))\n(a 0)";
        reports(live(code),"error","< argument 1 expects number",code,"\"bad\"");
    }
    {
        const std::string code="(defn a ((x :i64)) :i64 (< \"bad\" x))";
        const auto result=live(code);
        reports(result,"error","< argument 1 expects number",code,"\"bad\"");
        check(errors(result)==1,"invalid subexpression created cascading return error");
    }
    {
        const std::string code="(sqrt 10n) (/ 10n 1.0)";
        const auto result=live(code);
        reports(result,"error","sqrt argument 1 expects i64 or f64",code,"10n");
        reports(result,"error","mixes bigint and f64",code,"(/ 10n 1.0)");
    }
    {
        const std::string code="(length '(1 . 2)) (car 2) (at (list 1) false)";
        const auto result=live(code);
        reports(result,"error","length argument 1 expects proper list",code,"'(1 . 2)");
        reports(result,"error","car argument 1 expects pair or nil",code,"2");
        reports(result,"error","at argument 2 expects i64",code,"false");
    }
    {
        const std::string code="(def typed (fn ((x :i64)) :i64 x)) (typed \"no\") "
            "(let ((local (fn ((x :bool)) :bool x))) (local \"invalid\")) "
            "((fn ((x :f64)) :f64 x) \"not float\")";
        const auto result=live(code);
        reports(result,"error","typed argument 1 expects i64",code,"\"no\"");
        reports(result,"error","local argument 1 expects Boolean",code,"\"invalid\"");
        reports(result,"error","Anonymous function argument 1 expects f64",code,"\"not float\"");
    }
    {
        const std::string code="(defn stable ((x :i64)) :i64 x) "
            "(let ((stable (fn ((s :bool)) :bool s))) (stable \"x\"))";
        const auto result=live(code);
        reports(result,"error","stable argument 1 expects Boolean",code,"\"x\"");
        check(errors(result)==1,"shadowed global arity/type leaked into local callable");
    }
    {
        const std::string code="(defn f ((x :i64)) :i64 x) (let ((x \"hi\")) (f x))";
        reports(live(code),"error","f argument 1 expects i64",code,"x");
    }
    {
        const std::string code="(defn n ((x :i64)) :i64 x) (defn text-result () :f64 1.0) (n (text-result))";
        reports(live(code),"error","n argument 1 expects i64",code,"(text-result)");
    }
    {
        const std::string code="(defn f ((x :i64)) :i64 (do (set x \"hi\") x))";
        check(errors(live(code))==0,"a mutable typed parameter must not be inferred after assignment");
    }
    {
        const std::string code="(defn original ((x :i64)) x) (set original (fn ((x :bool)) x)) (original true)";
        check(errors(live(code))==0,"a reassigned function must not retain its old annotation");
    }
    {
        const std::string code="(defn f ((x :i64)) :i64 x) (def sample \"text\") "
            "(set sample 2) (f sample)";
        check(errors(live(code))==0,"a mutable global must not retain its initializer type");
    }
    check(live("(let ((+ (fn (a b) a))) (+ \"allowed\" 1))").empty(),"shadowed primitive incorrectly typed");
    {
        const std::string helpers="(defn f ((x :i64)) :i64 x)";
        const std::string code="(f true)";
        const auto result=editor_live_diagnostics(List{entry("helpers.lxs",helpers),entry("entry.lxs",code,"entry")},
                                                   "entry.lxs",stock,true);
        reports(result,"error","f argument 1 expects i64",code,"true");
        const auto partial=editor_live_diagnostics(List{entry("entry.lxs",code,"entry")},"entry.lxs",stock,false);
        reports(partial,"unsupported","Syntax only",code,"");
        check(errors(partial)==0,"out-of-project references must not be called unbound");
    }
    {
        const std::string code="(defn f ((x :i64)) x) (f) (unknown 5)";
        const auto result=live(code);
        reports(result,"error","f expects 1 argument",code,"f");
        reports(result,"error","Unbound symbol: unknown",code,"unknown");
    }
    {
        const std::string partial="; 😀\r\n(add1 2";
        reports(live(partial,false),"error","unclosed list",partial,"");
        const auto result=editor_live_diagnostics(List{entry("helpers.lxs","[1)"),entry("entry.lxs",partial,"entry")},
                                                   "entry.lxs",stock,true);
        check(errors(result)==2,"reader reports across all incomplete files without semantic guesses");
    }
    {
        const std::string code="(+ \"bad\" 2) (defmacro local () 5)";
        const auto result=live(code);
        reports(result,"unsupported","unsupported syntax defmacro",code,"(defmacro local () 5)");
        check(errors(result)==0,"opaque syntax must suppress core type claims");
    }
    {
        const auto token=std::string(4097,'9');
        const auto result=live(token+"n");
        reports(result,"unsupported","tokens longer",token,"");
        check(live("\""+token+"\" ; "+token).empty(),"text and comment length are not numeric token cost");
    }
    {
        const std::string code="(defn f ((x :i64)) :i64 x) (+ \"bad\" 7)";
        stock.assign("+",Value(std::int64_t(2)));
        const auto result=live(code);
        reports(result,"unsupported","non-stock primitive +",code,"+");
        check(errors(result)==0,"non-canonical primitive must not inherit stock typing");
    }
    check(output.str().empty(),"diagnostics must not execute the analyzed program");
    std::cout<<"PASS: "<<assertions<<" live diagnostics type/scope/span/bounds assertions\n";
} catch(const std::exception& e){std::cerr<<e.what()<<'\n';return 1;}

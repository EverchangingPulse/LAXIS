#include "editor_inspections.hpp"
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
    int count=0;
    auto check=[&](bool ok,const std::string& why){
        if(!ok)throw std::runtime_error(why);
        ++count;
    };
    auto inspect=[&](std::string code){
        return editor_inspect(List{entry("entry.lxs",std::move(code),"entry")},stock);
    };
    auto finding=[&](const List& findings,std::size_t nth,std::string_view severity,
                     std::string_view message,std::string_view code,std::string_view token,
                     std::string_view path="entry.lxs"){
        check(nth<findings.size(),"expected "+std::string(message));
        const auto row=list(findings[nth]);
        const auto from=integer(row[1]),through=integer(row[2]);
        check(text(row[0])==path&&text(row[3])==severity&&text(row[4]).find(message)!=std::string::npos,
            "unexpected diagnostic: "+text(row[4]));
        check(from>=0&&through>=from&&static_cast<std::size_t>(through)<=code.size()&&code.substr(from,through-from)==token,
            "unexpected diagnostic byte range: "+std::to_string(from)+"-"+std::to_string(through));
    };
    check(inspect("(defn total (x y) (+ x y))\n(total 1 2)").empty(),"valid project not clean");
    check(inspect("(defn total ((x :i64) y) :i64 (+ x y))\n(total 1 2)").empty(),"typed function not clean");
    check(inspect("'(missing (car 1 2))\n\"(unknown 42)\"\n; (more-unknown)\n(list 3 4)").empty(),"literal data inspected");
    check(inspect("(defn give-back (x) (later x)) (defn later (x) x) (give-back 5)").empty(),"forward function reference not resolved");
    check(inspect("(let-values (((x y) (values 1 2))) (+ x y))").empty(),"let-values parameters unresolved");
    {
        const std::string code="; café 😀\r\n(defn score (points) (+ points κ))\r\n(missing 1)\r\n";
        const auto result=inspect(code);
        check(result.size()==2,"did not collect both unresolved symbols");
        finding(result,0,"error","Unbound symbol: κ",code,"κ");
        finding(result,1,"error","Unbound symbol: missing",code,"missing");
    }
    {
        const std::string code="(let ((x 1) (y x)) y) (set loose 9)";
        const auto result=inspect(code);
        check(result.size()==2,"did not check parallel let initializer or assignment");
        finding(result,0,"error","Unbound symbol: x",code,"x");
        finding(result,1,"error","Cannot set unbound symbol loose",code,"loose");
    }
    {
        const std::string code="(defn total (x y) (+ x y)) (total 1) (car 1 2) ((fn (a) a) 1 2)";
        const auto result=inspect(code);
        check(result.size()==3,"expected three statically known wrong counts");
        finding(result,0,"error","total expects 2 arguments",code,"total");
        finding(result,1,"error","car expects 1 argument",code,"car");
        finding(result,2,"error","Anonymous function expects 1 argument",code,"(fn (a) a)");
    }
    {
        const std::string code="(def unary (fn (x) x)) (unary 1 2) (let ((+ (fn (x) x))) (+ 1 2))";
        const auto result=inspect(code);
        check(result.size()==2,"expected declared initializer arity with stock-name shadowing");
        finding(result,0,"error","unary expects 1 argument",code,"unary");
        finding(result,1,"error","+ expects 1 argument",code,"+");
    }
    {
        const std::string code="(defn f (x) x) (set f (fn (x y) y)) (f 1 2)";
        const auto result=inspect(code);
        check(result.size()==1,"rebound function should have unverified call");
        finding(result,0,"unsupported","static argument count",code,"f");
    }
    {
        const std::string code="(defn run (cb) (cb 1) (cb 2)) (run 0)";
        const auto result=inspect(code);
        check(result.size()==1,"unverified calls should be consolidated");
        finding(result,0,"unsupported","static argument count",code,"cb");
    }
    {
        const std::string code="(defn f () 1) (funcall) (funcall f)";
        const auto result=inspect(code);
        check(result.size()==2,"forwarding checks should separate wrapper from target");
        finding(result,0,"error","expects at least 1 argument",code,"funcall");
        finding(result,1,"unsupported","static argument count",code,"funcall");
    }
    {
        const std::string code="(missing 1) (defmacro macro-provided () 2) (macro-provided)";
        const auto result=inspect(code);
        check(result.size()==1,"unsupported transformers must suppress partial lexical claims");
        finding(result,0,"unsupported","unsupported syntax defmacro",code,"(defmacro macro-provided () 2)");
    }
    {
        const std::string code="(eval '(def imported 1)) (imported)";
        const auto result=inspect(code);
        check(result.size()==1,"eval must invalidate lexical analysis");
        finding(result,0,"unsupported","unsupported reference eval",code,"eval");
    }
    {
        const std::string code="(net-request \"https://example.test/\")";
        const auto result=inspect(code);
        finding(result,0,"unsupported","unsupported Studio host reference net-request",code,"net-request");
    }
    {
        const std::string code="; café 😀\r\n[+ 1 2)";
        const auto result=inspect(code);
        check(result.size()==1&&integer(list(result[0])[1])==code.size()-1,"delimiter position not exact UTF-8 byte");
        finding(result,0,"error","mismatched list delimiter",code,")");
    }
    {
        const std::string code="(list 1\n 2";
        const auto result=inspect(code);
        finding(result,0,"error","unclosed list",code,"");
        check(std::size_t(integer(list(result[0])[1]))==code.size(),"EOF was not navigable");
    }
    {
        const std::string code="#@custom (1 2)";
        const auto result=inspect(code);
        finding(result,0,"unsupported","Reader extensions are not executed",code,"#@custom");
    }
    {
        const std::string code="(if true)";
        const auto result=inspect(code);
        finding(result,0,"error","malformed if",code,code);
    }
    {
        const std::string library="(defn twice (x) (+ x x))", code="(def entry-value 4) (twice 1)";
        const std::string test="(assert-equal (twice 2 3) entry-value)";
        const auto result=editor_inspect(List{entry("helpers.lxs",library),entry("entry.lxs",code,"entry"),entry("suite.lxs",test,"test")},stock);
        check(result.size()==2,"test must see library signatures, but not entry bindings");
        finding(result,0,"error","twice expects 1 argument",test,"twice","suite.lxs");
        finding(result,1,"error","Unbound symbol: entry-value",test,"entry-value","suite.lxs");
    }
    {
        const std::string code="(missing 1)";
        const auto result=editor_inspect(List{entry("bad.lxs","[bad)"),entry("entry.lxs",code,"entry")},stock);
        check(result.size()==1,"invalid source must suppress incomplete lexical analysis");
        finding(result,0,"error","mismatched list delimiter","[bad)",")","bad.lxs");
    }
    {
        std::string many;
        for(int i=0;i<270;++i)many+="missing-"+std::to_string(i)+"\n";
        const auto result=inspect(many);
        check(result.size()==256&&text(list(result.back())[3])=="unsupported","bounded result lacks visible truncation");
    }
    {
        bool refused=false;
        try{(void)editor_binding_index(List{entry("entry.lxs","(let ((x 1)) (+ x missing))")},
                                       "entry.lxs",18,19,stock);}
        catch(const Error& e){refused=std::string_view(e.what()).find("unsupported reference missing")!=std::string_view::npos;}
        check(refused,"inspection mode weakened the strict refactor index");
    }
    check(output.str().empty(),"project output was executed");
    std::cout<<"PASS: "<<count<<" inspected capability, scope, location and safety assertions\n";
} catch(const std::exception& e){std::cerr<<e.what()<<'\n';return 1;}

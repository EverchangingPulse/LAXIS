#include "editor_macro_preview.hpp"
#include <iostream>
#include <stdexcept>

using namespace lisp;
namespace {
const std::string path="projects/demo/src/project-entry.lxs";
int cases=0;
void expect(bool success) {
    ++cases;
    if(!success)throw std::runtime_error("Macro preview case "+std::to_string(cases));
}
std::string preview(const Environment& stock,const std::string& source,std::string_view selection,
                    List prefix={}) {
    const auto offset=source.rfind(selection);
    if(offset==std::string::npos)throw std::runtime_error("Missing selection in test");
    prefix.emplace_back(List{path,source});
    return editor_macro_preview(prefix,path,offset,offset+selection.size(),stock);
}
void rejects(const Environment& stock,const std::string& source,std::string_view selection,
             std::string_view reason={}){
    try{(void)preview(stock,source,selection);}
    catch(const std::exception& failure){
        if(!reason.empty()&&std::string_view(failure.what()).find(reason)==std::string_view::npos)
            throw std::runtime_error("Macro preview case "+std::to_string(cases+1)+": "+failure.what());
        expect(true);
        return;
    }
    expect(false);
}
}

int main() try {
    Runtime stock_runtime;
    const auto& stock=NativePairTraceAccess::top_level(stock_runtime);
    const auto twice=std::string("(defmacro twice [x] `[+ ,x ,x])\n");
    expect(preview(stock,twice+"(twice 21)","(twice 21)")=="(+ 21 21)");
    expect(repr(expand_macro_source(twice+"(twice 21)").back())==preview(stock,twice+"(twice 21)","(twice 21)"));
    expect(preview(stock,twice+"(twice (error \"must not run\"))","(twice (error \"must not run\"))")==
           "(+ (error \"must not run\") (error \"must not run\"))");
    expect(preview(stock,twice+"(twice (twice 1))","(twice (twice 1))")=="(+ (twice 1) (twice 1))");
    rejects(stock,twice+"(twice (twice 1))","(twice 1)","outer macro");
    expect(preview(stock,twice+"(defn calc (x) (if true (twice x) 0))","(twice x)")=="(+ x x)");
    expect(preview(stock,twice+"(defn calc ((x :i64)) :i64 (+ 1 (twice x)))","(twice x)")=="(+ x x)");
    expect(preview(stock,twice+"(let ((twice (twice 2))) twice)","(twice 2)")=="(+ 2 2)");
    expect(preview(stock,twice+"(let-values (((twice) (list (twice 2)))) twice)","(twice 2)")=="(+ 2 2)");
    expect(preview(stock,twice+"(do true (twice 2))","(twice 2)")=="(+ 2 2)");
    expect(preview(stock,twice+"(defn calc () (do true (twice 2)))","(twice 2)")=="(+ 2 2)");
    expect(preview(stock,twice+"\n  [twice 2] \r\n","  [twice 2] \r\n")=="(+ 2 2)");
    expect(preview(stock,twice+"; 🦎 Unicode\r\n(twice \"è🥭\")","(twice \"è🥭\")")==
           "(+ \"è🥭\" \"è🥭\")");
    expect(preview(stock,twice+"(defmacro twice (x) `(- 0 ,x))\n(twice 2)","(twice 2)")=="(- 0 2)");
    expect(preview(stock,"(defmacro unless (predicate &body body) `(if ,predicate nil (do ,@body)))\n"
                         "(unless false (one) (two))","(unless false (one) (two))")=="(if false () (do (one) (two)))");
    expect(preview(stock,"(defmacro raw (expression) expression)\n(raw (+ 1 2))","(raw (+ 1 2))")=="(+ 1 2)");
    expect(preview(stock,"(defmacro literal () '(error \"not run\"))\n(literal)","(literal)")=="(error \"not run\")");
    expect(preview(stock,"(twice 4)","(twice 4)",List{Value(List{std::string("projects/demo/src/helper.lxs"),twice})})=="(+ 4 4)");
    expect(preview(stock,"(defmacro unsafe () (error \"not run\"))\n"+twice+"(twice 1)","(twice 1)")=="(+ 1 1)");
    rejects(stock,twice+"(let ((twice (fn (x) x))) (twice 2))","(twice 2)","does not resolve");
    rejects(stock,twice+"(defn test (twice) (twice 2))","(twice 2)","does not resolve");
    rejects(stock,twice+"(defn twice (x) (twice 2))","(twice 2)","does not resolve");
    rejects(stock,twice+"(defn twice (x) x)\n(twice 2)","(twice 2)","does not resolve");
    rejects(stock,twice+"(def twice 1)\n(twice 2)","(twice 2)","does not resolve");
    rejects(stock,twice+"'(twice 2)","(twice 2)","quoted data");
    rejects(stock,twice+"`(twice 2)","(twice 2)","quoted data");
    rejects(stock,twice+"(if true (twice 2) 0)","twice 2","entire macro call");
    rejects(stock,twice+"(for/list ((x '(1 2))) (twice x))","(twice x)","enclosing form");
    rejects(stock,twice+"(do (set twice 3) (twice 2))","(twice 2)","earlier do expression");
    rejects(stock,twice+"(let ((twice (macro () 2))) (twice))","(twice)","local transformer");
    rejects(stock,twice+"(def alias (eval '(set twice 4)))\n(twice 2)","(twice 2)","initializer");
    rejects(stock,"(compile-time (error \"do not run\"))\n"+twice+"(twice 2)","(twice 2)","executable top-level");
    rejects(stock,"(defreader x (form) form)\n"+twice+"(twice 2)","(twice 2)","executable top-level");
    rejects(stock,"(defcompiler-macro twice (form) form)\n"+twice+"(twice 2)","(twice 2)","executable top-level");
    rejects(stock,"(defmacro if (x) x)\n(if 2)","(if 2)","declaration name");
    rejects(stock,"(defmacro + (x) x)\n(+ 2)","(+ 2)","shadowed stock");
    rejects(stock,"(defmacro bad (x) (error \"should not run\"))\n(bad 2)","(bad 2)","does not run macro code");
    rejects(stock,"(defmacro bad (x) `(+ ,(error \"must not run\") ,x))\n(bad 2)","(bad 2)","never runs unquote code");
    rejects(stock,"(defmacro bad (x) `(a unquote (error \"must not run\")))\n(bad 2)","(bad 2)","never runs unquote code");
    rejects(stock,"(defmacro bad (x) `(a ,@(error \"must not run\")))\n(bad 2)","(bad 2)","never runs unquote code");
    rejects(stock,"(defmacro bad (x) `(a `(b ,x)))\n(bad 2)","(bad 2)","nested quotation");
    rejects(stock,"(defmacro bad (x) (hygienic-quote (+ ,x 1)))\n(bad 2)","(bad 2)","does not run macro code");
    const auto effect=std::string("(defmacro effect () (set twice 3))\n");
    rejects(stock,twice+effect+"(defn earlier () (effect))\n(twice 2)","(twice 2)","earlier transformer");
    rejects(stock,twice+effect+"(if (effect) (twice 2) 0)","(twice 2)","earlier transformer");
    rejects(stock,twice+effect+"(defn later () (effect) (twice 2))","(twice 2)","earlier transformer");
    rejects(stock,twice+effect+"(let ((a (effect))) (twice 2))","(twice 2)","earlier transformer");
    expect(!stock.bindings.contains("twice"));
    rejects(stock,twice+"(twice)","(twice)","incorrect macro argument count");
    rejects(stock,twice+"(twice #@extension 9)","(twice #@extension 9)","reader extension unavailable");
    const auto huge=std::string("(twice \"")+std::string(35000,'z')+"\")";
    rejects(stock,twice+huge,huge,"result exceeds");
    std::cout<<cases<<" macro preview checks passed\n";
    return 0;
}catch(const std::exception& error){
    std::cerr<<"After case "<<cases<<": "<<error.what()<<'\n';
    return 1;
}

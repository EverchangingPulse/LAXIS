#include "editor_inline_completion.hpp"

#include <iostream>
#include <stdexcept>

namespace {
std::size_t checks=0;
void must(bool okay,const char* message) {
    ++checks;
    if(!okay)throw std::runtime_error(message);
}
std::optional<lisp::EditorInlineSuggestion> offer(std::string source,std::string indent="  ",bool enabled=true) {
    const auto at=source.find('|');
    if(at==std::string::npos)throw std::runtime_error("Missing cursor fixture marker");
    source.erase(at,1);
    return lisp::editor_inline_suggestion(source,at,{enabled,std::move(indent)});
}
void absent(std::string source) {
    const auto message="Unexpected suggestion for: "+source;
    must(!offer(std::move(source)),message.c_str());
}
}
int main() try {
    using Kind=lisp::EditorInlineSuggestion::Kind;
    auto function=offer("(defn|");
    must(function&&function->kind==Kind::scaffold,"missing defn scaffold");
    must(function->caret_byte==5&&function->insertion==" function-name (value)\n  value)","unexpected function scaffold");
    must(function->insertion.substr(function->selection_from_byte,
             function->selection_to_byte-function->selection_from_byte)=="function-name","name placeholder");
    auto paired=offer("[defn|]");
    must(paired&&paired->insertion==" function-name [value]\n  value","paired bracket wrongly duplicated");
    auto macro=offer("[defmacro|]");
    must(macro&&macro->insertion==" macro-name [form]\n  form","macro scaffold");
    auto cls=offer("(defclass|");
    must(cls&&cls->insertion==" class-name ()\n  (value))","class scaffold");
    auto binding=offer("(let|)");
    must(binding&&binding->insertion==" ((value nil))\n  value","let scaffold");
    must(binding->insertion.substr(binding->selection_from_byte,
             binding->selection_to_byte-binding->selection_from_byte)=="nil","let selects initializer, without invalidating the body read");
    auto cond=offer("; π 😀\r\n(defn render (source)\r\n\t[if|])","\t");
    must(cond&&cond->insertion==" true\r\n\t\tnil\r\n\t\tnil","nested CRLF/indent style");
    must(cond->caret_byte==std::string("; π 😀\r\n(defn render (source)\r\n\t[if").size(),"UTF-8 byte caret");
    auto fresh=offer("(defn function-name (value) value)\n(defn|)");
    must(fresh&&fresh->insertion==" function-name-2 (value-2)\n  value-2","fresh placeholders");
    auto suffix=offer("(defn render (render-input) (+ re| 1))");
    must(suffix&&suffix->kind==Kind::lexical&&suffix->insertion=="nder-input","lexical name suffix");
    must(suffix->selection_from_byte==suffix->insertion.size()
          &&suffix->selection_to_byte==suffix->insertion.size(),"lexical acceptance keeps caret at end");
    auto let_visible=offer("[defn scan [raw-input] [let [[prefix-name raw-input]] [list pre|]]]");
    must(let_visible&&let_visible->insertion=="fix-name","let binding visible in body");
    auto shadow=offer("(defn render (source) (let ((source 42)) (+ so| 1)))");
    must(shadow&&shadow->insertion=="urce","nested shadow deduplicated");
    auto fn=offer("(fn (inlet) (+ in| 1))");
    must(fn&&fn->insertion=="let","anonymous function parameter");
    auto declared=offer("(defn map-two (x) x)\n(defn render (input) (map-two in|))");
    must(declared&&declared->insertion=="put","ordinary known function argument");
    auto open=offer("(defn render (input) (+ in|");
    must(open&&open->insertion=="put","incomplete enclosing expression");
    must(!offer("(defn|","  ",false),"off setting must suppress offer");
    must(!offer("(defn|","auto"),"indent accepts only bounded whitespace");
    absent("de|");
    absent("(defn |)");
    absent("(def|n)");
    absent("(defn| broken)");
    absent("(if| [oops)");
    absent("(if| ; keep comment\n)");
    for(const auto* input:{
        "; (defn|)", R"code("(defn|)")code", "'(defn|)", "`(defn|)", "#@x(defn|)",
        "(quote (defn|))", "(defn wrapper () (defn|))", "(list\n  (if|))",
        "(defn wrap (input-output input-other) (+ in| 1))",
        "(defn wrap (in input-other) (+ in| 1))",
        "(defn wrap (input) (+ in|put 1))",
        "(defn wrap (in|) in)",
        "(let ((input 1) (value in|)) value)",
        "(defn wrap (input) (mystery in|))",
        "(defmacro list (form) form)\n(defn wrap (input) (list in|))",
        "(defn wrap (input) (quote (+ in| 1)))",
        "(defn wrap (input) '(+ in| 1))",
        "(defn wrap (input) (+ #@x in| 1))",
        R"code((defn wrap (input) (+ "escaped \" text in|" 1)))code",
        "(defn wrap (input) (+ 1 ; blah in| \r more",
        "(defn wrap (input) (+ in| 1]",
        "(defn wrap ((input :i64)) :i64 (+ in| 1))",
        "(defmethod wrap ((input Thing)) (+ in| 1))"
    }) absent(input);
    must(!lisp::editor_inline_suggestion("😀(defn",2,{true,"  "}),"split UTF-8 caret rejected");
    must(!lisp::editor_inline_suggestion("(defn\xff",5,{true,"  "}),"invalid UTF-8 rejected");
    const auto huge=std::string(65537,' ')+ "(defn";
    must(!lisp::editor_inline_suggestion(huge,huge.size(),{true,"  "}),"big snapshot rejected");
    const auto deep=std::string(200,'(')+"defn";
    must(!lisp::editor_inline_suggestion(deep,deep.size(),{true,"  "}),"excessive nesting rejected");
    std::cout<<"Editor inline completion: "<<checks<<" checks passed\n";
    return 0;
} catch(const std::exception& e) {
    std::cerr<<e.what()<<'\n';return 1;
}

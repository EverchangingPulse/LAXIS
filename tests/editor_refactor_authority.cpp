#include "editor_refactor_authority.hpp"
#include "native-pair-trace.hpp"
#include <iostream>
#include <sstream>
#include <stdexcept>
#include <string>

int main() try {
    using namespace lisp;
    std::istringstream input;
    std::ostringstream output;
    Runtime runtime(input,output);
    auto& stock=NativePairTraceAccess::top_level(runtime);
    const auto test=[&](std::string_view source,std::string_view expression) {
        const auto start=source.find(expression);
        if(start==std::string_view::npos)throw std::runtime_error("invalid test selection");
        return editor_refactor_function_facts(source,start,start+expression.size(),stock);
    };
    const auto rejects=[&](std::string_view source) {
        try{(void)test(source,"(+ x 1)");}
        catch(const Error&){return;}
        throw std::runtime_error("unknown or rebound behavior accepted");
    };
    std::string source="(defn earlier (x) x)\r\n; café 😀\r\n[defn plus-one [x] (+ x 1)]\r\n";
    auto accepted=test(source,"(+ x 1)");
    if(accepted.forms.size()!=2||accepted.stable.size()!=6||accepted.reserved.size()<50||
       accepted.selected.body_index!=3||accepted.insertion!=source.find(";"))
        throw std::runtime_error("unexpected closed binding facts or doc-comment anchor");
    (void)test("(defn alpha (x) (+ x 1)) (defn beta (x) (alpha x))","(+ x 1)");
    rejects("(defn alpha (x) (+ x 1)) (defn beta (x) (set + x))");
    rejects("(defn + (x) (+ x 1))");
    rejects("(defn alpha (x) (+ x 1)) (defn hidden (x) (outside x))");
    rejects("(defn alpha (x) (+ x 1)) (eval 'alpha)");
    rejects("(defn alpha (+ x) (+ x 1))");
    rejects("(defn alpha (x) (+ x 1)) (defn alpha (x) x)");
    rejects("(defn alpha (x) (+ x 1)) (defmacro shadow () 0)");
    rejects("(load \"extra.lxs\") (defn alpha (x) (+ x 1))");
    rejects("(defn alpha (x) (+ x 1)) (defn hidden (x) y)");
    stock.assign("+",Value(std::int64_t(0)));
    rejects("(defn alpha (x) (+ x 1))");
    std::cout<<"PASS: 12 standalone Extract Function authority cases\n";
} catch(const std::exception& e){std::cerr<<e.what()<<'\n';return 1;}

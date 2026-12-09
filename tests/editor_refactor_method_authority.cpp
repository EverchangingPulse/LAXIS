#include "editor_refactor_method_authority.hpp"
#include "native-pair-trace.hpp"
#include <iostream>
#include <sstream>
#include <stdexcept>
#include <string>

using namespace lisp;
namespace {
int checked=0;
void expect(bool condition) {
    if(!condition)throw std::runtime_error("Extract Method authority case "+std::to_string(checked+1));
    ++checked;
}
template<class F> void rejects(F run) {
    bool rejected=false;
    try{run();}catch(const Error&){rejected=true;}
    expect(rejected);
}
constexpr std::string_view selected="[+ (raw-slot a 'age) (raw-slot b 'age)]";
const std::string checked_source=
    "(defclass Animal () (age))\r\n(defclass Dog (Animal) (name))\r\n"
    "(defclass Cat (Animal) ())\r\n(defgeneric play (a b))\r\n"
    "(defmethod play ([a Dog] [b Cat])\r\n  "+
    std::string(selected)+")\r\n"
    "(defmethod play ([a Animal] b) (raw-slot a 'age))\r\n";
EditorRefactorMethodFacts facts(const Environment& stock,const std::string& source=checked_source,
        std::string_view expression=selected,std::string_view helper="total-ages") {
    const auto at=source.find(expression);
    if(at==std::string::npos)throw std::runtime_error("No test expression");
    return editor_refactor_method_facts(source,at,at+expression.size(),helper,stock);
}
std::string altered(std::string_view before,std::string_view after) {
    auto source=checked_source;
    const auto at=source.find(before);
    if(at==std::string::npos)throw std::runtime_error("No test text to change");
    return source.replace(at,before.size(),after);
}
bool has(const List& names,std::string_view name) {
    for(const auto& item:names)if(symbol(item)==name)return true;
    return false;
}
}

int main() try {
    std::istringstream input;
    std::ostringstream output;
    Runtime runtime(input,output);
    const auto stock=NativePairTraceAccess::top_level(runtime);
    const auto qualified=facts(stock);
    expect(qualified.forms.size()==6);
    expect(qualified.selected.body_index==3);
    const auto param_span=qualified.selected.parameter_span;
    expect(checked_source.substr(param_span.begin,param_span.end-param_span.begin)=="([a Dog] [b Cat])");
    expect(qualified.selected.region().size()==8);
    expect(qualified.ordered_parameters==List{Symbol{"a"},Symbol{"b"}});
    expect(has(qualified.stable,"raw-slot")&&!has(qualified.stable,"slot"));
    expect(has(qualified.reserved,"play")&&has(qualified.reserved,"Dog"));
    expect(qualified.planner_inputs(checked_source,"total-ages").size()==8);
    expect(qualified.planner_inputs()==qualified.planner_inputs(checked_source,"total-ages"));
    rejects([&]{qualified.planner_inputs(checked_source+";", "total-ages");});
    rejects([&]{qualified.planner_inputs(checked_source, "changed-helper");});
    expect(!stock.bindings.contains("play")&&!stock.bindings.contains("Dog")&&output.str().empty());

    rejects([&]{facts(stock,checked_source,selected,"a");}); // parameter
    rejects([&]{facts(stock,checked_source,selected,"raw-slot");}); // stock
    rejects([&]{facts(stock,checked_source,selected,"play");}); // existing generic
    rejects([&]{facts(stock,checked_source,selected,"TotalAges");}); // invalid name
    rejects([&]{facts(stock,altered("(Animal) (name)","(Future) (name)"));}); // class order
    rejects([&]{facts(stock,altered("(Animal) (name)","(Animal) (age)"));}); // inherited slot duplicate
    rejects([&]{facts(stock,altered("[a Dog]","[a Missing]"));}); // undeclared class
    rejects([&]{facts(stock,altered("(defgeneric play (a b))","(defgeneric play (a))"));}); // arity
    rejects([&]{facts(stock,altered("(defgeneric play (a b))","(defgeneric away (a b))"));});
    rejects([&]{facts(stock,altered("(defgeneric play (a b))","(defgeneric play (a a))"));});
    rejects([&]{facts(stock,altered("([a Dog] [b Cat])","([a Dog] [a Cat])"));}); // duplicate parameter
    rejects([&]{facts(stock,altered("([a Dog] [b Cat])","(a b)"));}); // no specialized parameter
    rejects([&]{facts(stock,altered("([a Animal] b) (raw-slot a 'age)","([a Dog] [b Cat]) 0"));}); // duplicate signature
    rejects([&]{facts(stock,altered("([a Animal] b) (raw-slot a 'age)","([a Animal] b) (slot a 'age)"));});
    rejects([&]{facts(stock,altered("([a Animal] b) (raw-slot a 'age)","(a [b Cat]) (raw-slot a 'age)"));});
    rejects([&]{facts(stock,altered("([a Animal] b) (raw-slot a 'age)","([a Animal] b) (raw-slot a 'missing)"));});
    rejects([&]{facts(stock,checked_source+"(set play 9)");});
    rejects([&]{facts(stock,checked_source+"(defn other (a) (set a 9))");});
    rejects([&]{facts(stock,checked_source+"(defn other (+) (+ 2 3))");});
    rejects([&]{facts(stock,checked_source+"(defn other (a) '(total-ages . a))");}); // name in dotted syntax
    rejects([&]{facts(stock,checked_source+"(defmacro macro () 1)");});
    rejects([&]{facts(stock,checked_source+"(defn other (a) #@user a)");});

    auto forged=stock;
    auto impostor=std::make_shared<Function>();
    impostor->native=[](Runtime&,Environment&,const List&)->Value{return 0;};
    forged.bindings["raw-slot"]=impostor;
    rejects([&]{facts(forged);});
    forged=stock;
    forged.bindings["+"]=impostor;
    rejects([&]{facts(forged);});
    forged=stock;
    forged.bindings["class"]=impostor;
    rejects([&]{facts(forged);});
    forged=stock;
    impostor->macro=true;
    forged.bindings["quote"]=impostor;
    rejects([&]{facts(forged);});

    std::cout<<"PASS: "<<checked<<" closed Extract Method authority cases\n";
} catch(const std::exception& e) {
    std::cerr<<e.what()<<'\n';
    return 1;
}

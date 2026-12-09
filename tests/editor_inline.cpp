#include "editor_inline.hpp"
#include "native-pair-trace.hpp"
#include <iostream>
#include <sstream>

using namespace lisp;

static void check(bool result,const char* why) {
    if(!result)throw std::runtime_error(why);
}

static List records(const std::string& entry,const std::string& earlier) {
    List files;
    if(!earlier.empty())files.emplace_back(List{std::string{"helpers.lxs"},earlier});
    files.emplace_back(List{std::string{"entry.lxs"},entry});
    return files;
}

static std::pair<Value,std::string> run(const List& files) {
    std::istringstream input;
    std::ostringstream output;
    Runtime runtime(input,output);
    Value end;
    for(const auto& file:files){
        Reader reader{editor_inline_detail::text(list(file)[1])};
        while(auto form=reader.next())end=runtime.eval(*form);
    }
    return {end,output.str()};
}

int main() try {
    std::istringstream input;
    std::ostringstream output;
    Runtime runtime(input,output);
    auto& stock=NativePairTraceAccess::top_level(runtime);
    int passed=0;

    auto checked=[&](const std::string& entry,const std::string& selected,
                     const std::string& prior,const std::string& wanted,bool last=false){
        const auto start=last?entry.rfind(selected):entry.find(selected);
        check(start!=std::string::npos,"missing successful test selection");
        const auto files=records(entry,prior);
        const auto edits=editor_inline(files,"entry.lxs",start,start+selected.size(),stock);
        check(edits.size()==1,"expected one Inline source edit");
        const auto row=list(edits[0]);
        const auto first=integer(row[1]),last_byte=integer(row[2]);
        const auto before=editor_inline_detail::text(row[3]),after=editor_inline_detail::text(row[4]);
        check(editor_inline_detail::text(row[0])=="entry.lxs","wrong changed file");
        check(entry.substr(first,last_byte-first)==before,"old source span mismatches");
        check(after==wanted,"unexpected generated Inline text");
        auto updated=entry;
        updated.replace(first,last_byte-first,after);
        check(run(files)==run(records(updated,prior)),"evaluation changed after Inline");
        ++passed;
    };

    auto rejects=[&](const std::string& entry,const std::string& selected,std::string_view reason={}){
        const auto start=entry.rfind(selected);
        check(start!=std::string::npos,"missing rejection test selection");
        try {(void)editor_inline(records(entry,""),"entry.lxs",start,start+selected.size(),stock);}
        catch(const Error& e){
            if(!reason.empty()&&std::string_view(e.what()).find(reason)==std::string_view::npos)
                throw std::runtime_error(std::string("wrong refusal for ")+entry+": "+e.what());
            ++passed;
            return;
        }
        throw std::runtime_error("unsafe Inline accepted");
    };

    checked("; café 😀\r\n(defn triple (x) (* x 3))\r\n[triple 5]\r\n","[triple 5]","",
            "(let ((inline-argument-1 5)) (* inline-argument-1 3))");
    checked("(twice 9)","twice","(defn twice (n) (+ n n))",
            "(let ((inline-argument-1 9)) (+ inline-argument-1 inline-argument-1))");
    checked("(defn forty-two () 42) (forty-two)","(forty-two)","","(let () 42)");
    checked("(defn pick-first (first-arg ignore-me) (+ first-arg first-arg))\n"
            "(let ((x 0)) (list (pick-first (do (set x (+ x 1)) (print x) x) "
            "(do (set x (+ x 2)) (print x) x)) x))","pick-first","",
            "(let ((inline-argument-1 (do (set x (+ x 1)) (print x) x)) "
            "(inline-argument-2 (do (set x (+ x 2)) (print x) x))) "
            "(+ inline-argument-1 inline-argument-1))",true);
    checked("(defn abs-small (x) [if (< x 0) (- 0 x) x])\n"
            "(let ((inline-argument-1 -5)) (abs-small inline-argument-1))","abs-small","",
            "(let ((inline-argument-2 inline-argument-1)) "
            "[if (< inline-argument-2 0) (- 0 inline-argument-2) inline-argument-2])",true);
    checked("(defn twice (n) (+ n ; body comment\r\n n))\r\n(twice (+ 1 ; nested comment\r\n 2))",
            "twice","","(let ((inline-argument-1 (+ 1 ; nested comment\r\n 2))) "
            "(+ inline-argument-1 ; body comment\r\n inline-argument-1))",true);
    checked("(let ((number-value 7)) (let ((number-value 8)) (+ number-value 1)))",
            "number-value","","8",true);
    checked("(let ((number-value 7)) (do (let ((number-value 8)) (set number-value 0)) number-value))",
            "number-value","","7",true);
    checked("(let ((number-value 7)) (list 'number-value number-value))","number-value","","7",true);
    checked("(let ((text-value \"café😀\")) (eq? text-value text-value))","text-value","","\"café😀\"",true);
    checked("(let ((thing ())) (list thing))","thing","","()",true);
    checked("(let ((item true)) (let ((changed item)) changed))","item","","true",true);
    rejects("(let ((x 3)) (do (set x 4) (+ x 1)))","x","reassigned");
    rejects("(let ((x (+ 1 2))) (+ x 5))","x","scalar literal");
    rejects("(let ((x '(1 2))) (list x))","x","scalar literal");
    rejects("(defn f (x) x)\n(f ; arg\n 5)","f","commentary");
    rejects("(defn f (x) x)\n(f 5 ; arg\n )","f","commentary");
    rejects("(defn f (x) x)\n(f)","(f)","different number");
    rejects("(defn f ((x :i64)) x)\n(f 5)","(f 5)","untyped");
    rejects("(defn f (x) :i64 x)\n(f 5)","(f 5)","one body");
    rejects("(defn f (x) (f x))\n(f 5)","(f 5)","arithmetic binding");
    rejects("(f 5)\n(defn f (x) x)","(f 5)","precede");
    rejects("(defn f (x) x)\n(set f (fn (x) (+ x 1)))\n(f 5)","(f 5)","reassigned");
    rejects("(def amount 2) (defn f (x) (+ x amount)) (f 5)","(f 5)","without free");
    rejects("(defn f (x) (+ x 1)) (let ((+ (fn (a b) (- a b)))) (f 5))","(f 5)","arithmetic binding");
    rejects("(defn f (+ x) (+ x 1)) (f 6 5)","(f 6 5)","arithmetic binding");
    rejects("(defn f (x) x) (funcall f 1)","f","reference or a direct");
    rejects("(defn f (x) x) (do (eval '(set f 0)) (f 5))","(f 5)","unsupported reference");
    rejects("(defn f (x) x)","f","Select the use");
    std::cout<<"PASS: "<<passed<<" Inline parity and refusal cases\n";
} catch(const std::exception& e){std::cerr<<e.what()<<'\n';return 1;}

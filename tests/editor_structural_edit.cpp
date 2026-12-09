#include "editor_structural_edit.hpp"
#include <iostream>
#include <stdexcept>

using namespace lisp;
namespace {
int checked=0;
void expect(bool success) {
    ++checked;
    if(!success)throw std::runtime_error("Structural editing case "+std::to_string(checked));
}
struct Output {
    std::string source;
    std::size_t begin,end;
    std::size_t edits;
    std::string_view selected()const{return std::string_view(source).substr(begin,end-begin);}
};
std::size_t at(std::string_view source,std::string_view snippet){
    const auto offset=source.find(snippet);
    if(offset==std::string_view::npos)throw std::runtime_error("Expected fixture text missing");
    return offset;
}
Output plan(std::string_view source,std::size_t begin,std::size_t end,std::string_view action){
    const auto result=editor_structural_edit(source,begin,end,action);
    const auto edits=list(result[3]);
    Output out{std::string(source),std::size_t(integer(result[1])),std::size_t(integer(result[2])),edits.size()};
    if(symbol(result[0])!="ok"||edits.size()>1)throw std::runtime_error("Unexpected keyboard reply");
    for(const auto& item:edits){
        const auto row=list(item);
        const auto first=std::size_t(integer(row[0])), last=std::size_t(integer(row[1]));
        const auto& original=*std::get<Text>(row[2].data).storage;
        const auto& replacement=*std::get<Text>(row[3].data).storage;
        if(first>last||last>source.size()||source.substr(first,last-first)!=original)
            throw std::runtime_error("The structural edit is not leased to exact source bytes");
        out.source.replace(first,last-first,replacement);
    }
    if(out.begin>out.end||out.end>out.source.size())
        throw std::runtime_error("Invalid post-edit selection");
    return out;
}
Output on(std::string_view source,std::string_view target,std::string_view action){
    const auto begin=at(source,target);
    return plan(source,begin,begin+target.size(),action);
}
void rejects(const auto& run,std::string_view part={}){
    try{run();}
    catch(const Error& error){
        if(!part.empty()&&std::string_view(error.what()).find(part)==std::string_view::npos)
            throw std::runtime_error("Case "+std::to_string(checked+1)+": "+error.what());
        expect(true);
        return;
    }
    expect(false);
}
}

int main()try{
    const std::string nesting="; 🇮🇹 note\r\n(defn f (x) [list x [one \"🥭; [ish]\"]])";
    const auto cursor=at(nesting,"one")+1;
    auto active=plan(nesting,cursor,cursor,"select-enclosing");
    expect(active.selected()=="one"&&active.edits==0&&active.source==nesting);
    active=plan(nesting,active.begin,active.end,"select-enclosing");
    expect(active.selected()=="[one \"🥭; [ish]\"]");
    active=plan(nesting,active.begin,active.end,"select-enclosing");
    expect(active.selected()=="[list x [one \"🥭; [ish]\"]]");
    active=plan(nesting,active.begin,active.end,"select-enclosing");
    expect(active.selected().starts_with("(defn f"));
    rejects([&]{(void)plan(nesting,active.begin,active.end,"select-enclosing");},"No larger enclosing");
    const auto fruit=at(nesting,"🥭");
    expect(plan(nesting,fruit,fruit,"select-enclosing").selected()=="\"🥭; [ish]\"");
    rejects([&]{(void)plan(nesting,fruit+1,fruit+1,"select-enclosing");},"source range");
    expect(plan(nesting,nesting.size(),nesting.size(),"select-enclosing").selected().starts_with("(defn f"));
    expect(on("(list a b)","a b","select-enclosing").selected()=="(list a b)");
    expect(on("a (x)","a (x)","wrap-square").source=="[a (x)]");

    auto wrap=on("(list a ; 🍋 keep this\r\n b)","a ; 🍋 keep this\r\n b","wrap-round");
    expect(wrap.source=="(list (a ; 🍋 keep this\r\n b))");
    expect(wrap.selected()=="(a ; 🍋 keep this\r\n b)");
    wrap=on("(list a b )"," a b ","wrap-square");
    expect(wrap.selected()=="[a b]");
    expect(on("'word","word","wrap-square").source=="'[word]");
    expect(on("(list \"🥭\" 5)"," \"🥭\" ","wrap-round").source=="(list (\"🥭\") 5)");
    expect(plan("(list a 2)",6,6,"wrap-round").source=="(list (a) 2)");
    expect(on("(list a [2])","[2]","wrap-round").selected()=="([2])");
    rejects([]{(void)on("(list ab cd)","b c","wrap-round");},"complete sibling forms");
    rejects([]{(void)on("(let ((x 1) (y 2)) x)","(x 1) (y 2)","wrap-round");},"expression sequence");
    rejects([]{(void)on("(if true 1 2)","1 2","wrap-round");},"expression sequence");

    auto move=on("(defn f () (+ 1 2) [list 3 4])","(+ 1 2)","move-down");
    expect(move.source=="(defn f () [list 3 4] (+ 1 2))"&&move.selected()=="(+ 1 2)");
    auto back=plan(move.source,move.begin,move.end,"move-up");
    expect(back.source=="(defn f () (+ 1 2) [list 3 4])"&&back.selected()=="(+ 1 2)");
    move=on("(list \"🥭\" alpha 2)","alpha","move-up");
    expect(move.source=="(list alpha \"🥭\" 2)"&&move.selected()=="alpha");
    move=plan("(list x x)",6,7,"move-down");
    expect(move.source=="(list x x)"&&move.begin==8&&move.end==9&&move.edits==0);
    move=on("(defn use () (let ((x (+ 1 2))) x))","2","move-up");
    expect(move.source=="(defn use () (let ((x (+ 2 1))) x))"&&move.selected()=="2");
    move=on("(defn f (a b) (+ a b))\n(f 1 2)","2","move-up");
    expect(move.source=="(defn f (a b) (+ a b))\n(f 2 1)"&&move.selected()=="2");
    rejects([]{(void)on("(defn f () :i64 4 5)"," 4 ","move-up");},"binding position");
    rejects([]{(void)on("(defn f (a b c) 4)","b","move-up");},"fixed");
    rejects([]{(void)on("(let ((x 1) (y 2)) x)","(y 2)","move-up");},"fixed");
    rejects([]{(void)on("(if true (a) (b))","(b)","move-up");},"fixed");
    rejects([]{(void)on("(list a b)","a","move-up");},"binding position");
    rejects([]{(void)on("(list a b)","list","move-down");},"fixed");
    rejects([]{(void)on("(list a b)","a b","move-down");},"one complete form");
    rejects([]{(void)on("'[x y]","y","move-up");},"fixed");
    rejects([]{(void)on("(opaque x y)","y","move-up");},"fixed");
    rejects([]{(void)on("(defmacro list (a b) a)\n(list 11 22)","22","move-up");},"fixed");
    rejects([]{(void)on("(list(x)y)","(x)","move-down");},"neighboring tokens");

    const std::string comments="; a docs 🍎\r\n(a) ; a side\r\n\r\n; b docs 🍌\r\n(b) ; b side\r\n";
    move=on(comments,"(b)","move-up");
    expect(move.source=="; b docs 🍌\r\n(b) ; b side\r\n\r\n; a docs 🍎\r\n(a) ; a side\r\n");
    expect(move.selected()=="(b)");
    expect(plan(move.source,move.begin,move.end,"move-down").source==comments);
    const std::string nested="(do\n  ; docs for first\n  (first)\n  ; docs for second\n  (second)\n)";
    move=on(nested,"(first)","move-down");
    expect(move.source=="(do\n  ; docs for second\n  (second)\n  ; docs for first\n  (first)\n)");
    expect(move.selected()=="(first)");
    rejects([]{(void)on("(do\n   (a)\n   ; detached\n\n   (b))","(a)","move-down");},"ambiguous");
    rejects([]{(void)on("(do\n   (a)\n  ; appears detached\n   (b))","(a)","move-down");},"align");
    rejects([]{(void)on("(do (a)\n  ; b docs\n  (b))","(b)","move-up");},"indented");
    rejects([]{(void)on("(do (a) (b) ; b only\n)","(b)","move-up");},"neighboring tokens");
    expect(on("(do\n (a) ; note\n (b)\n)","(b)","move-up").source=="(do\n (b)\n (a) ; note\n)");
    rejects([]{(void)on("(do\n (a) ; note\n (b))","(b)","move-up");},"neighboring tokens");
    const std::string comment_caret="(do (a) ; note fake )\n (b))";
    const auto note=at(comment_caret,"note")+1;
    rejects([&]{(void)plan(comment_caret,note,note,"wrap-round");},"not in a comment");
    expect(plan(comment_caret,note,note,"select-enclosing").selected()==comment_caret);
    expect(on("(list a . b)","b","select-enclosing").selected()=="(list a . b)");
    rejects([]{(void)on("(list a . b)","b","wrap-round");},"dotted");
    expect(on("(list a . b)","(list a . b)","wrap-round").source=="((list a . b))");
    rejects([]{(void)plan("(list)",99,99,"select-enclosing");},"source range");
    rejects([]{(void)plan("(list)",4,1,"wrap-round");},"source range");
    rejects([]{(void)plan("(list",4,4,"wrap-round");},"unclosed list");
    rejects([]{(void)plan("#@import (x)",0,0,"select-enclosing");},"reader extension unavailable");
    rejects([]{(void)plan(std::string(4097,'9'),0,0,"select-enclosing");},"token over 4096");
    rejects([]{(void)plan(std::string(256*1024+1,' '),0,0,"select-enclosing");},"256 KiB");
    std::cout<<checked<<" structural editing checks passed\n";
    return 0;
}catch(const std::exception& failure){
    std::cerr<<"After case "<<checked<<": "<<failure.what()<<'\n';
    return 1;
}

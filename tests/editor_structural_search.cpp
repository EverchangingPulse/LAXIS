#include "editor_structural_search.hpp"
#include <iostream>
#include <string>
#include <string_view>

using namespace lisp;
namespace {
int checked=0;
void expect(bool condition) {
    if(!condition)throw Error("Structural Search case "+std::to_string(checked+1));
    ++checked;
}
template<class Check> void rejects(Check check,std::string_view reason) {
    bool rejected=false;
    try{check();}
    catch(const Error& e){rejected=std::string_view(e.what()).find(reason)!=std::string_view::npos;}
    expect(rejected);
}
Value file(std::string path,std::string source) {return List{std::move(path),std::move(source)};}
Value row(std::string path,std::size_t begin,std::size_t end) {
    return List{std::move(path),std::int64_t(begin),std::int64_t(end)};
}
}

int main() try {
    const std::string first=
        "; 🚲 comment (+ x 2)\r\n"
        "(defn mémo [a] [+ a ; 😀\r\n 2])\r\n"
        "(print \"(+ a 2)\")\r\n"
        "'(+ a 2)\r\n"
        "(+ (+ 1 2) 2)\r\n"
        "(+ a 20)\r\n";
    const std::string second="[+ foo 2]\n; another match (+ x 2) not in code";
    const List project{file("one.lxs",first),file("two.lxs",second)};
    const auto bracket=first.find("[+ a");
    const auto outer=first.find("(+ (+");
    const auto inner=first.find("(+ 1 2)");
    expect(editor_structural_search(project,"(+ _ 2)")==
        List{row("one.lxs",bracket,first.find("2])",bracket)+2),
             row("one.lxs",outer,outer+13),row("one.lxs",inner,inner+7),row("two.lxs",0,9)});
    expect(editor_structural_search(project,"[+ _ 2]")==editor_structural_search(project,"(+ _ 2)"));
    expect(editor_structural_search(project,"(+ _ 20)")==
        List{row("one.lxs",first.find("(+ a 20)"),first.find("(+ a 20)")+8)});
    expect(editor_structural_search(project,"\"(+ a 2)\"")==
        List{row("one.lxs",first.find("\"(+ a 2)\""),first.find("\"(+ a 2)\"")+9)});
    const auto quoted=first.find("'(+ a 2)");
    expect(editor_structural_search(project,"'( + a 2 )")==List{row("one.lxs",quoted,quoted+8)});
    expect(editor_structural_search(project,"(quote [+ a 2])")==List{row("one.lxs",quoted,quoted+8)});
    expect(editor_structural_search(project,"'( + _ 2 )").empty());
    expect(editor_structural_search(project,"mémo")==
        List{row("one.lxs",first.find("mémo"),first.find("mémo")+5)});

    const std::string data="(a . b) (a b) (a . [b c]) \"_\" \n(quote _) (quote y) `(hello _)";
    const List literals{file("data.lxs",data)};
    expect(editor_structural_search(literals,"(a . b)")==List{row("data.lxs",0,7)});
    expect(editor_structural_search(literals,"(a _)")==List{row("data.lxs",8,13)});
    const auto dot=data.find("[b c]");
    expect(editor_structural_search(literals,"(b c)")==List{row("data.lxs",dot,dot+5)});
    expect(editor_structural_search(literals,"\"_\"")==
        List{row("data.lxs",data.find("\"_\""),data.find("\"_\"")+3)});
    expect(editor_structural_search(literals,"'_")==
        List{row("data.lxs",data.find("(quote _)"),data.find("(quote _)")+9)});
    expect(editor_structural_search(literals,"`(hello _)")==
        List{row("data.lxs",data.find("`("),data.size())});
    expect(editor_structural_search(List{file("p","(list quote a) (list quote _)")}, "(list quote _)").size()==2);
    expect(editor_structural_search(List{file("p","[left right]")}, "(left right)").size()==1);
    expect(editor_structural_search(List{file("p","[left right]")}, "(right)").empty());
    expect(editor_structural_search(List{file("p","(quote a) (list a)")}, "(_ _)")==
           List{row("p",10,18)});
    expect(editor_structural_search(List{file("p","\r\n\"🙂\" \"\\uD83D\\uDE42\"")}, "\"🙂\"").size()==2);
    expect(editor_structural_search(List{file("p","0x2 2 2.0 2n")}, "2").size()==2);
    expect(editor_structural_search(List{file("p","(a (a x))")}, "_").size()==5);
    expect(editor_structural_search(List{file("p","; text only")}, "_").empty());

    rejects([&]{(void)editor_structural_search(project,"");},"4096");
    rejects([&]{(void)editor_structural_search(project,"; comment only");},"exactly one");
    rejects([&]{(void)editor_structural_search(project,"x y");},"exactly one");
    rejects([&]{(void)editor_structural_search(project,"[a)");},"mismatched");
    rejects([&]{(void)editor_structural_search(project,"#@unknown a");},"reader extension unavailable");
    rejects([&]{(void)editor_structural_search(List{file("invalid.lxs","[a)")}, "_");},"invalid.lxs:");
    rejects([&]{(void)editor_structural_search(List{file("invalid.lxs","#@unknown a")}, "_");},"reader extension unavailable");
    rejects([&]{(void)editor_structural_search(List{file("invalid.lxs",std::string("\xFF"))}, "_");},"UTF-8");
    rejects([&]{(void)editor_structural_search(List{file("dup","x"),file("dup","y")}, "_");},"duplicate");
    rejects([&]{(void)editor_structural_search(List{file("p",std::string(4097,'9')+"n")}, "_");},"token over");
    rejects([&]{(void)editor_structural_search(List{file("p","x")},std::string(4097,'a'));},"4096");
    rejects([&]{(void)editor_structural_search(List{file("p1",std::string(1024*1024,' ')),
            file("p2",std::string(1024*1024,' ')),file("p3","a")},"_");},"2 MiB");
    List many;
    for(int i=0;i<65;++i)many.push_back(file(std::to_string(i),"x"));
    rejects([&]{(void)editor_structural_search(many,"_");},"at most 64");
    std::string crowded;
    for(int i=0;i<1025;++i)crowded+="x ";
    rejects([&]{(void)editor_structural_search(List{file("p",crowded)},"_");},"more than 1024");
    std::string start, finish;
    for(int i=0;i<110;++i){ start+="(a "; finish+=")"; }
    std::string hostile;
    for(int i=0;i<512;++i)hostile+=start+"a"+finish+'\n';
    rejects([&]{(void)editor_structural_search(List{file("p",hostile)},start+"b"+finish);},"work limit");
    std::cout<<"PASS: "<<checked<<" structural search and rejection cases\n";
} catch(const Error& e) {
    std::cerr<<e.what()<<'\n';
    return 1;
}

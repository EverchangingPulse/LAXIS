#include "editor_change_signature.hpp"
#include "native-pair-trace.hpp"
#include <iostream>
#include <sstream>

using namespace lisp;

static int checks;
static void check(bool result,const char* why) {
    if(!result)throw std::runtime_error(why);
    ++checks;
}
static std::string text_value(const Value& value) {
    return *std::get<Text>(value.data).storage;
}
static List project(std::string lib,std::string app) {
    return {List{std::string("lib.lxs"),std::move(lib)},List{std::string("app.lxs"),std::move(app)}};
}
static List preview(const List& files,const Environment& stock,const std::string& path,
                    std::string_view selected,std::string_view request,std::size_t offset=0) {
    for(const auto& item:files) {
        const auto row=list(item);
        if(text_value(row[0])!=path)continue;
        const auto begin=text_value(row[1]).find(selected,offset);
        if(begin==std::string::npos)throw std::runtime_error("Missing selection in test fixture");
        return editor_change_signature(files,path,begin,begin+selected.size(),request,stock);
    }
    throw std::runtime_error("Missing file in test fixture");
}
static List rewrite(List files,const List& patches) {
    for(auto& item:files) {
        const auto row=list(item);
        const auto path=text_value(row[0]);
        auto bytes=text_value(row[1]);
        std::size_t last=bytes.size();
        for(auto it=patches.rbegin();it!=patches.rend();++it) {
            const auto patch=list(*it);
            if(text_value(patch[0])!=path)continue;
            const auto first=static_cast<std::size_t>(integer(patch[1]));
            const auto end=static_cast<std::size_t>(integer(patch[2]));
            check(first<end&&end<=last&&bytes.substr(first,end-first)==text_value(patch[3]),
                  "Expected-byte lease or nonoverlap check failed");
            bytes.replace(first,end-first,text_value(patch[4]));
            last=first;
        }
        auto updated=row;
        updated[1]=Value(std::move(bytes));
        item=Value(std::move(updated));
    }
    return files;
}
static std::pair<std::string,std::string> run(const List& files) {
    std::istringstream input;
    std::ostringstream output;
    Runtime runtime(input,output);
    Value last;
    for(const auto& item:files) {
        const auto row=list(item);
        const auto bytes=text_value(row[1]);
        Reader reader(bytes,text_value(row[0]));
        while(auto form=reader.next())last=runtime.eval(*form);
    }
    return {repr(last),output.str()};
}
static void rejected(const List& files,const Environment& stock,std::string_view request,
                     std::string_view detail,std::string_view target="combine") {
    try {
        (void)preview(files,stock,"lib.lxs",target,request);
    } catch(const Error& error) {
        if(std::string(error.what()).find(detail)==std::string::npos)
            throw std::runtime_error(std::string("Expected error containing '")+std::string(detail)+
                                     "' but got "+error.what());
        ++checks;
        return;
    }
    throw std::runtime_error(std::string("Unsafe signature accepted: ")+std::string(detail));
}
int main() {
    try {
        std::istringstream input;
        std::ostringstream output;
        Runtime runtime(input,output);
        const auto& stock=NativePairTraceAccess::top_level(runtime);
        const std::string basic="(defn combine (left right) (- left right))\n";
        const std::string library="; café 字 😀\r\n"
          "[defn combine [left right] [do 'left \"left\""
          " [let [[left 2]] [assert-equal 2 left]] [- left right]]]\r\n"
          "[defn caller [a b] [combine a b]]\r\n"
          "[defn untouched [combine x y] [combine x y]]\r\n";
        const std::string entry="; 😀\r\n(do (caller 9 2) (combine (combine 7 3) 2))\r\n";
        const auto files=project(library,entry);
        const auto patches=preview(files,stock,"app.lxs","combine","right = rhs, left = lhs");
        const auto changed=rewrite(files,patches);
        const auto new_library=text_value(list(changed[0])[1]),new_entry=text_value(list(changed[1])[1]);
        check(new_library.find("[defn combine [rhs lhs]")!=std::string::npos,"declaration reordered");
        check(new_library.find("[do 'left \"left\"")!=std::string::npos,"quoted data or string was rewritten");
        check(new_library.find("[let [[left 2]] [assert-equal 2 left]] [- lhs rhs]")!=std::string::npos,
              "only the captured references should be renamed");
        check(new_library.find("[defn caller [a b] [combine b a]]")!=std::string::npos,"local read swap failed");
        check(new_library.find("[defn untouched [combine x y] [combine x y]]")!=std::string::npos,
              "same-name local call was rewritten");
        check(new_library.starts_with("; café 字 😀\r\n"),"UTF-8 or CRLF prefix changed");
        check(new_entry=="; 😀\r\n(do (caller 9 2) (combine 2 (combine 3 7)))\r\n",
              "nested call patches were not composed");
        check(run(files)==run(changed),"cross-file signature changed underlying program result");

        const auto configured=List{
            List{std::string("lib.lxs"),basic},
            List{std::string("entry.lxs"),std::string("(defn entry-helper (n) n) (combine 7 3)"),std::string("entry")},
            List{std::string("verify.lxs"),std::string("(assert-equal 3 (combine 7 4))"),std::string("test")}};
        const auto configured_changed=rewrite(configured,
            preview(configured,stock,"verify.lxs","combine","right left"));
        check(text_value(list(configured_changed[1])[1])=="(defn entry-helper (n) n) (combine 3 7)",
              "authenticated entry call did not change");
        check(text_value(list(configured_changed[2])[1])=="(assert-equal 3 (combine 4 7))",
              "configured test call did not change");
        check(run({configured[0],configured[2]})==run({configured_changed[0],configured_changed[2]}),
              "library and configured test no longer have equal behavior");

        const auto effect=project(basic,
            "(do (combine (do (print \"first\") 8) 1) (combine 5 (do (print \"second\") 2)))\n");
        const auto effect_changed=rewrite(effect,preview(effect,stock,"lib.lxs","combine","right left"));
        check(!run(effect).second.empty(),"effects fixture did not print");
        check(run(effect)==run(effect_changed),"known inert crossings changed output or print effects");

        const auto recursive=project("(defn combine (left right) "
          "(if (= left 0) right (combine 0 left)))\n", "(combine 7 3)\n");
        const auto recursive_changed=rewrite(recursive,preview(recursive,stock,"lib.lxs","combine","right left=lhs"));
        check(text_value(list(recursive_changed[0])[1]).find("(combine lhs 0)")!=std::string::npos,
              "renamed parameter inside a reordered recursive call was lost");
        check(run(recursive)==run(recursive_changed),"recursive signature changed behavior");

        const auto higher_order=project(basic,"(let ((alias combine)) (alias 8 4))\n");
        const auto rename=rewrite(higher_order,preview(higher_order,stock,"lib.lxs","combine","left=lhs right"));
        check(run(higher_order)==run(rename),"name-only change broke higher-order alias");
        check(text_value(list(rename[1])[1])==text_value(list(higher_order[1])[1]),"name-only change touched calls");
        const auto mutation=project("(defn combine (left right) (do (set left (+ left 2)) (- left right)))",
                                    "(combine 8 4)");
        const auto mutation_changed=rewrite(mutation,preview(mutation,stock,"app.lxs","combine","left=lhs right"));
        check(run(mutation)==run(mutation_changed),"assignment target did not rename");

        rejected(higher_order,stock,"right left","used as a value");
        rejected(project(basic,"(set combine (fn (left right) left)) (combine 3 5)"),
                 stock,"right left","used as a value");
        rejected(project(basic,"(combine (do (print 1) 2) (do (print 3) 4))"),
                 stock,"right left","whose effects cannot be proven safe");
        rejected(project(basic,"(def value 1) (let ((p 7)) (combine value p))"),
                 stock,"right left","whose effects cannot be proven safe");
        rejected(project(basic,"(combine 4)"),stock,"right left","arity");
        rejected(project(basic,"(combine 1 ; first argument\n 4)"),stock,"right left","with whitespace");
        rejected(project(basic,"(combine; first argument\n 1 4)"),stock,"right left","plainly delimited");
        rejected(project(basic,"(combine 1 4 ; last argument\n)"),stock,"right left","plainly delimited");
        rejected(project(basic,"(combine(do 1) 4)"),stock,"right left","plainly delimited");
        rejected(project(basic,"(combine (do 1)4)"),stock,"right left","with whitespace");
        rejected(project("(defn combine (left ; description\n right) (- left right))","(combine 4 2)"),
                 stock,"right left","with whitespace");
        rejected(project("(defn combine ((left :i64) right) (- left right))","(combine 4 2)"),
                 stock,"right left","distinct plain parameter names");
        rejected(project("(defn combine (left right) :i64 (- left right))","(combine 4 2)"),
                 stock,"right left","typed functions");
        const auto vanilla=project(basic,"(combine 4 2)");
        rejected(vanilla,stock,"left right","unchanged");
        rejected(vanilla,stock,"left","every existing parameter");
        rejected(vanilla,stock,"left right third","every existing parameter");
        rejected(vanilla,stock,"left left","Unknown or repeated");
        rejected(vanilla,stock,"left other","Unknown or repeated");
        rejected(vanilla,stock,"left=right right","already exists");
        rejected(vanilla,stock,"left=if right","already exists");
        rejected(vanilla,stock,"left=right right=left","already exists");
        rejected(vanilla,stock,"left=4 right","lowercase new parameter");
        rejected(vanilla,stock,"left=, right","lowercase new parameter");
        rejected(vanilla,stock,"left=new=other, right","one '='");
        rejected(vanilla,stock,"left right,","Missing parameter");
        rejected(vanilla,stock,",left right","List each old parameter");
        rejected(vanilla,stock,"left right","top-level defn","left");
        rejected(project(basic,"(eval '(combine 1 2))"),stock,"right left","unsupported reference eval");
        std::cout<<"PASS: "<<checks<<" checked editor Change Signature assertions\n";
    } catch(const std::exception& error) {std::cerr<<error.what()<<'\n';return 1;}
}

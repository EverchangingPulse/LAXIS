#include "editor_binding_index.hpp"
#include "native-pair-trace.hpp"
#include <iostream>
#include <sstream>
#include <vector>

using namespace lisp;

static int cases;
static void check(bool result,const char* why) {
    if(!result)throw std::runtime_error(why);
    ++cases;
}

static std::string text_value(const Value& value) {
    return *std::get<Text>(value.data).storage;
}

static List project(std::string a,std::string b) {
    return {List{std::string("lib.lxs"),std::move(a)},List{std::string("main.lxs"),std::move(b)}};
}

static List select(const List& files,const std::string& path,std::size_t start,
                   std::string_view word,const Environment& stock) {
    return editor_binding_index(files,path,start,start+word.size(),stock);
}

static List only_targets(const List& index) {
    List results;
    for(const auto& row:list(index[1]))
        if(list(row)[0]==index[0])results.push_back(row);
    return results;
}

static void rejected(const List& files,const std::string& path,std::size_t start,
                     std::string_view word,const Environment& stock,const char* why) {
    try {
        (void)select(files,path,start,word,stock);
    } catch(const Error&) {++cases;return;}
    throw std::runtime_error(why);
}

static std::string rewrite(std::string source,const List& target,std::string_view path,std::string_view name) {
    std::vector<std::pair<std::size_t,std::size_t>> edits;
    for(const auto& item:target) {
        const auto row=list(item);
        if(text_value(row[1])==path)edits.emplace_back(integer(row[2]),integer(row[3]));
    }
    std::sort(edits.rbegin(),edits.rend());
    for(const auto& [first,last]:edits)source.replace(first,last-first,name);
    return source;
}

static std::string evaluate(const std::string& a,const std::string& b) {
    std::istringstream input;
    std::ostringstream output;
    Runtime runtime(input,output);
    Value result;
    for(const auto* source:{&a,&b}) {
        Reader reader(*source);
        while(const auto form=reader.next())result=runtime.eval(*form);
    }
    return output.str()+repr(result);
}

int main() {
    try {
        std::istringstream input;
        std::ostringstream output;
        Runtime runtime(input,output);
        auto& root=NativePairTraceAccess::top_level(runtime);
        const std::string a=
          "; café 字 😀 poll not code\r\n"
          "(defn poll (x) [if (= x 0) 0 (poll (- x 1))])\r\n"
          "(def reference poll)\r\n"
          "(defn hidden (poll) [if true poll (quote poll)])\r\n"
          "(defn shadow (x) (let ((poll poll)) (poll x)))\r\n";
        const std::string b=
          "(assert-equal 0 (poll 4))\r\n"
          "(reference 3)\r\n"
          "'(poll \"poll\")\r\n";
        auto files=project(a,b);
        auto indexed=select(files,"main.lxs",b.find("poll"),"poll",root);
        auto found=only_targets(indexed);
        check(found.size()==5,"global poll should resolve declaration, recursion, alias, outer let value, another file");
        using Expected = std::pair<std::string,std::size_t>;
        std::vector<Expected> expected={
            {"lib.lxs",a.find("defn poll")+5},
            {"lib.lxs",a.find("(poll (-")+1},
            {"lib.lxs",a.find("reference poll")+10},
            {"lib.lxs",a.find("poll poll")+5},
            {"main.lxs",b.find("poll")}};
        int definitions=0;
        for(std::size_t i=0;i<found.size();++i) {
            const auto row=list(found[i]);
            check(text_value(row[1])==expected[i].first&&integer(row[2])==static_cast<std::int64_t>(expected[i].second)&&
                  integer(row[3])-integer(row[2])==4&&text_value(row[4])=="poll","wrong path or UTF-8 token extent");
            definitions+=std::get<bool>(row[5].data);
        }
        check(definitions==1,"global index must have exactly one definition");
        const auto linked_a=rewrite(a,found,"lib.lxs","renamed-poll");
        const auto linked_b=rewrite(b,found,"main.lxs","renamed-poll");
        check(evaluate(a,b)==evaluate(linked_a,linked_b),
              "checked cross-file references should preserve exact runtime output");
        check(linked_a.find("(let ((poll renamed-poll)) (poll x))")!=std::string::npos&&
              linked_a.find("poll not code")!=std::string::npos&&
              linked_b.ends_with("'(poll \"poll\")\r\n"),"edits should preserve unrelated bytes");
        const auto via_declaration=select(files,"lib.lxs",a.find("defn poll")+5,"poll",root);
        check(via_declaration[0]==indexed[0],"definition and use must have stable same ID");
        const auto local=select(files,"lib.lxs",a.find("true poll")+5,"poll",root);
        check(local[0]!=indexed[0]&&only_targets(local).size()==2,"function shadow should resolve independently");
        const auto outer=select(files,"lib.lxs",a.find("poll poll")+5,"poll",root);
        const auto inner=select(files,"lib.lxs",a.find("(poll x)")+1,"poll",root);
        check(outer[0]==indexed[0]&&inner[0]!=outer[0]&&inner[0]!=local[0]&&only_targets(inner).size()==2,
              "let initializer is outer and let body has independent lexical binding");
        rejected(files,"lib.lxs",a.find("café"),"café",root,"comments must not resolve symbols");
        rejected(files,"main.lxs",b.find("\"poll\"")+1,"poll",root,"strings must not resolve symbols");
        rejected(files,"main.lxs",b.find("'(poll")+2,"poll",root,"quoted data must not resolve symbols");
        rejected(files,"main.lxs",b.find("poll")+1,"oll",root,"partial identifier must be rejected");
        const auto names=list(indexed[2]);
        auto reserved=[&](std::string needle) {
            return std::find(names.begin(),names.end(),Value(std::move(needle)))!=names.end();
        };
        check(reserved("poll")&&reserved("hidden")&&reserved("x")&&reserved("defn")&&reserved("nil")&&
              reserved("assert-equal")&&reserved("eval")&&!reserved("never-used-name"),"capture guards incomplete");

        const std::string scoped="(defn calc ((first :i64) (second :i64)) :i64\n"
          " (let-values (((p q) (values first second)))"
          "  (let ((update (fn (w) (+ p w))))"
          "   (do (set q (update q)) q))))";
        const auto more=project(scoped,"(calc 1 4)");
        check(only_targets(select(more,"lib.lxs",scoped.find("(first")+1,"first",root)).size()==2,
              "typed parameter reference lost");
        check(only_targets(select(more,"lib.lxs",scoped.find("p q")+2,"q",root)).size()==4,
              "assignment, callback argument and final value must resolve the same let-values binding");
        check(only_targets(select(more,"lib.lxs",scoped.find("+ p w")+4,"w",root)).size()==2,
              "nested closure parameter reference lost");
        check(only_targets(select(project("(defn x (a) (y a))","(defn y (b) (+ b 1)) (x 2)"),
                                  "lib.lxs",13,"y",root)).size()==2,
              "forward closed project declaration must resolve");

        auto tests=project("(defn common (n) (+ n 2))","(defn entry (n) (common n))");
        const auto append_test=[&](List rows,std::string body) {
            auto main=list(rows[1]); main.emplace_back(std::string("entry")); rows[1]=Value(main);
            rows.emplace_back(List{std::string("test.lxs"),std::move(body),std::string("test")});
            return rows;
        };
        const std::string visible="(assert-equal 3 (common 1))";
        check(only_targets(select(append_test(tests,visible),"test.lxs",visible.find("common"),"common",root))
                  .size()==3,"each configured test must identify the library binding shared with Run Project");
        rejected(append_test(tests,"(assert-equal 3 (entry 1))"),"main.lxs",6,"entry",root,
                 "configured tests must not resolve symbols from the Run Project entry");
        rejected(append_test(tests,"(defn other (n) n)"),"main.lxs",6,"entry",root,
                 "test-local top-level declarations must not share the main definition scope");

        const std::string safe="(defn size (value) value)";
        for(const auto* opaque:{"(eval '(size 1))","(defmacro alias () '(size 1))","(missing 1)",
             "(defn size (x) x)", "(def + 0)", "(set + 2)", "(size #@user 1)",
             "(size `(size 2))","(let ((x 1) (x 2)) x)","(defn other (a a) a)",
             "(defn other (x) (do (def n x) n))","(size . 2)","(defn if (x) x)"})
            rejected(project(safe,opaque),"lib.lxs",safe.find("size"),"size",root,"opaque or ambiguous code accepted");
        std::cout<<"PASS: "<<cases<<" editor binding index checks\n";
    } catch(const std::exception& e){std::cerr<<e.what()<<'\n';return 1;}
}

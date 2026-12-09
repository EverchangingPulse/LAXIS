#include "editor_safe_delete.hpp"
#include "native-pair-trace.hpp"
#include <iostream>
#include <sstream>

using namespace lisp;
using editor_safe_delete_detail::text;

static constexpr auto lib="projects/demo/src/library.lxs";
static constexpr auto entry="projects/demo/src/project-entry.lxs";
static constexpr auto test_file="projects/demo/tests/math.lxs";
static int tests;

static void check(bool result,const char* why) {
    if(!result)throw std::runtime_error(why);
    ++tests;
}

static List files(std::string library,std::string main) {
    return {List{std::string(lib),std::move(library)},
            List{std::string(entry),std::move(main),std::string("entry")}};
}

static List with_test(List project,std::string source) {
    project.emplace_back(List{std::string(test_file),std::move(source),std::string("test")});
    return project;
}

static List plan(const List& project,std::string_view path,std::size_t offset,
                 std::string_view token,const Environment& stock) {
    return editor_safe_delete(project,path,offset,offset+token.size(),stock);
}

static void rejected(const List& project,std::string_view path,std::size_t offset,std::string_view token,
                     const Environment& stock,std::string_view required) {
    try { (void)plan(project,path,offset,token,stock); }
    catch(const Error& e) {
        check(std::string_view(e.what()).find(required)!=std::string_view::npos,"unexpected Safe Delete refusal");
        return;
    }
    throw std::runtime_error("Expected Safe Delete refusal");
}

static std::string output(std::string_view library,std::string_view main) {
    std::istringstream input;
    std::ostringstream stream;
    Runtime runtime(input,stream);
    Value value;
    for(const auto source:{library,main}) {
        Reader reader(source);
        while(auto form=reader.next())value=runtime.eval(*form);
    }
    return stream.str()+repr(value);
}

int main() {
    try {
        std::istringstream input;
        std::ostringstream stream;
        Runtime runtime(input,stream);
        const auto& stock=NativePairTraceAccess::top_level(runtime);
        const std::string safe="; café 😀\r\n\r\n" R"lx(  [defn unused (x) "semicolon; \"quote\""])lx" "\r\n"
          "(defn use (unused) (list unused 'unused))\r\n";
        const std::string main="(use 42)\r\n";
        const auto project=with_test(files(safe,main),"(assert-equal '(42 unused) (use 42))");
        const auto clean=plan(project,lib,safe.find("defn unused")+5,"unused",stock);
        check(text(clean.at(0))=="ok","unused edited function should be eligible");
        const auto dictionary=list(clean[1]);
        check(dictionary.size()==1,"Safe Delete must offer one edit");
        const auto edit=list(dictionary.at(0));
        check(text(edit.at(0))==lib&&text(edit.at(4)).empty(),"delete edit must target only the checked document");
        const auto start=static_cast<std::size_t>(integer(edit.at(1)));
        const auto end=static_cast<std::size_t>(integer(edit.at(2)));
        check(safe.substr(start,end-start)==text(edit.at(3)),"before-text authority differs from UTF-8 bytes");
        auto revised=safe;
        revised.erase(start,end-start);
        check(revised=="; café 😀\r\n\r\n(defn use (unused) (list unused 'unused))\r\n",
              "leading comments, shadows, quotes and CRLF must remain byte-exact");
        check(output(safe,main)==output(revised,main),"Run Project value changed after deletion");
        const auto whole=std::string_view(safe).substr(start+2,end-start-4);
        check(plan(project,lib,start+2,whole,stock)==clean,"selecting a whole definition must use its symbol ID");

        const std::string used="(defn calc (x) (if (= x 0) 0 (calc (- x 1))))\n"
                               "(def val calc)\n";
        const std::string called="(do \"😀\" (calc 2))\n";
        const std::string checked="(assert-equal 0 (val 9))\n(assert-equal 0 (calc 3))";
        const auto blocked=plan(with_test(files(used,called),checked),lib,6,"calc",stock);
        check(text(blocked.at(0))=="blocked"&&text(blocked.at(1)).find("4 references remain")!=std::string::npos,
              "recursion, aliases, entry and configured test must block Safe Delete");
        const auto blockers=list(blocked.at(2));
        check(blockers.size()==4,"blocker locations must match actual referenced binding count");
        for(const auto& item:blockers) {
            const auto locus=list(item);
            const auto& path=text(locus.at(0));
            const auto& source=path==entry?called:path==test_file?checked:used;
            check(source.substr(integer(locus.at(1)),integer(locus.at(2))-integer(locus.at(1)))=="calc",
                  "blocker spans must cover the exact identifier");
            if(path==entry) {
                check(integer(locus.at(3))==1&&integer(locus.at(4))==10,
                      "UTF-8 columns must count Unicode scalars, not bytes");
            }
        }
        check(plan(with_test(files(used,called),checked),entry,called.find("calc"),"calc",stock)==blocked,
              "selecting a use must reveal the same blockers as selecting its declaration");

        const std::string bare="(defn unused (x) x)";
        const auto last=plan(files(bare,"42"),lib,6,"unused",stock);
        check(text(last.at(0))=="ok","last library function may be removed when entry has a later result");
        rejected(with_test(files(bare,"42"),"; empty test"),lib,6,"unused",stock,"final executed form");
        rejected(files(bare,"; no entry form"),lib,6,"unused",stock,"final executed form");
        rejected(files("(defn common () 1)",bare),entry,6,"unused",stock,"final executed form");

        for(const auto* hook:{"dispatch","view","ide-live-restore"}) {
            const auto body="(defn "+std::string(hook)+" () 123)\n4";
            rejected(files("",body),entry,6,hook,stock,"application hook");
            rejected(files(body,"4"),lib,6,hook,stock,"application hook");
        }

        const std::string with_doc="; attached doc\n"+bare;
        rejected(files(with_doc,"1"),lib,with_doc.find("unused"),"unused",stock,"comment immediately");
        const std::string with_inside="(defn unused (x)\n; important\n x)";
        rejected(files(with_inside,"1"),lib,6,"unused",stock,"contains comments");
        rejected(files(bare+" ; trailing comment","1"),lib,6,"unused",stock,"trailing comment");
        rejected(files("42 "+bare,"1"),lib,9,"unused",stock,"own lines");
        rejected(files(bare+" 42","1"),lib,6,"unused",stock,"own lines");
        rejected(files("(defn unused (x) x)","(eval '(unused 1))"),lib,6,"unused",stock,"unsupported reference");
        rejected(files("(def global 42)","1"),lib,5,"global",stock,"top-level project functions");
        const std::string local="(defn fn-name () (let ((member 42)) member))";
        rejected(files(local,"(fn-name)"),lib,local.find("member"),"member",stock,"top-level project functions");
        rejected(files(bare,"1"),lib,7,"nused",stock,"Select exactly");
        rejected(files(bare,"1"),"absent.lxs",6,"unused",stock,"not in the project graph");
        const std::string reassigned="(defn unused (x) x)\n(set unused (fn (x) (+ x 1)))";
        check(text(plan(files(reassigned,"1"),lib,6,"unused",stock).at(0))=="blocked",
              "assignment counts as a reference and must block Safe Delete");
        std::cout<<"PASS: "<<tests<<" editor Safe Delete checks\n";
    } catch(const std::exception& e){std::cerr<<e.what()<<'\n';return 1;}
}

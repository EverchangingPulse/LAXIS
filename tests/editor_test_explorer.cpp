#include "editor_test_explorer.hpp"
#include <iostream>
#include <fstream>
#ifdef LAXIS_PORT_AOT
#include "port-files.hpp"
#endif

using namespace lisp;
using editor_test_detail::text;

static int checks;
static void check(bool result,const char* why) {
    if(!result)throw std::runtime_error(why);
    ++checks;
}
static Value source(std::string path,std::string bytes) {
    return List{std::move(path),std::move(bytes)};
}
static bool passed(const List& result) {return std::get<bool>(result[0].data);}
static bool contains(const List& result,std::string_view expected) {
    return text(result[1]).find(expected)!=std::string::npos;
}
static List location(const List& result,std::size_t n=0) {return list(list(result[2]).at(n));}
static void check_location(const List& row,const Value& snapshot,std::string_view expected) {
    const auto file=list(snapshot);
    const auto first=static_cast<std::size_t>(integer(row[1]));
    const auto last=static_cast<std::size_t>(integer(row[2]));
    check(text(row[0])==text(file[0])&&text(file[1]).substr(first,last-first)==expected,
          "Failure location does not match the source UTF-8 bytes");
}
static List find(const List& discovery,std::string_view name) {
    for(const auto& item:list(discovery[0])) {
        const auto row=list(item);
        if(text(row[1])==name)return row;
    }
    throw std::runtime_error("Missing test row "+std::string(name));
}
template<class F>static void reject(F&& body,std::string_view expected) {
    try {body();}
    catch(const Error& error) {
        if(std::string_view(error.what()).find(expected)==std::string_view::npos)
            throw std::runtime_error("Unexpected error: "+std::string(error.what()));
        ++checks;
        return;
    }
    throw std::runtime_error("Unsafe test snapshot or stale selection accepted");
}

#ifdef LAXIS_PORT_AOT
static std::string read(const std::string& path) {
    std::ifstream input(path,std::ios::binary);
    if(!input)throw std::runtime_error("Missing native policy fixture: "+path);
    return {std::istreambuf_iterator<char>(input),std::istreambuf_iterator<char>()};
}
static void check_policy(const std::string& source_path,const std::string& artifact_path) {
    const auto source_bytes=read(source_path),image=read(artifact_path);
    std::istringstream input;
    std::ostringstream output;
    Runtime runtime(input,output);
    auto& env=NativePairTraceAccess::top_level(runtime);
    const auto no_deps=[](const std::string&) -> HostLoadSource {
        throw Error("Unexpected native test policy dependency");
    };
    (void)laxis::aot::load_file(runtime,"<entry>",
        {source_bytes,"editor-test-explorer-native.lxs"},no_deps,image);
    const auto target=env.get("rf-native-test-failed-ids");
    const auto* function=std::get_if<std::shared_ptr<Function>>(&target.data);
    check(function&&*function&&is_verified_pair_callable(**function,env),"Rerun policy is not authenticated");
    const List rows{List{std::string("b"),std::string("name")},
                    List{std::string("a"),std::string("name")},
                    List{std::string("c"),std::string("name")},
                    List{std::string("d"),std::string("name")}};
    const List reports{List{std::string("a"),false},List{std::string("b"),true},
                       List{std::string("b"),false},List{std::string("stale"),false},
                       List{std::string("d"),false},List{std::string("a"),true}};
    const auto invoke=[&](List inputs) {
        List call{Symbol{"rf-native-test-failed-ids"}};
        for(const auto& arg:inputs)call.emplace_back(List{Symbol{"quote"},arg});
        const Value site(call);
        return NativePairTraceAccess::invoke_native_multicall(runtime,env,{&site,1},
                                                              **function,std::move(inputs));
    };
    check(invoke(List{rows,reports})==Value(List{std::string("a"),std::string("d")}),
          "Rerun did not honor newest report, configured order, or stable test IDs");
    check(invoke(List{rows,Nil{}})==Value(Nil{}),"Rerun without failures should do nothing");
}
#endif

int main(int argc,char** argv) {
    try {
        const auto library=source("projects/math/src/helpers.lxs",
                          "(def total 30)\n(defn project-value (amount) (+ total amount))\n");
        const auto library2=source("projects/math/src/bootstrap.lxs","(set total (+ total 1))");
        const List prelude{library,library2};
        const std::string fixture_bytes=
            "; initial 😀 café comment\r\n"
            "(def count 0)\r\n"
            "(def letters '(a b))\r\n"
            "(defn test-setup () (set count (+ count 1)) (print \"setup\"))\r\n"
            "(defn helper ((amount :i64)) (project-value amount))\r\n"
            "(defn fail-helper () (print \"échec résumé\") (assert-equal 250 (helper count)))\r\n"
            "(defn test-pass () ; skip sibling\r\n (assert-equal 32 (helper count)))\r\n"
            "(defn test-fail () (print \"failing sibling\") (fail-helper))\r\n"
            "(defn test-teardown () (print \"teardown\"))\r\n";
        const auto fixture=source("projects/math/tests/check-math.lxs",fixture_bytes);
        const auto assertion=source("projects/math/tests/check-project.lxs",
                                    "; title 😀\r\n(assert-equal 4 (project-value -27))\r\n");
        const auto legacy=source("projects/math/tests/legacy.lxs",
                          "(print \"legacy setup\") (assert-equal 31 total) (assert-equal 999 (project-value 2))");
        const List tests{fixture,assertion,legacy};

        const auto view=editor_test_explorer_discover(tests);
        check(list(view[0]).size()==4&&list(view[1]).size()==1,
              "Named, single assertion, and suite discovery counts");
        const auto passing=find(view,"test-pass"), failing=find(view,"test-fail");
        const auto generated=find(view,"check-project.lxs assertion"), old=find(view,"legacy.lxs (whole file)");
        check(text(passing[5])=="case"&&text(failing[5])=="case"&&text(generated[5])=="case"&&text(old[5])=="suite",
              "Single cases and suites must be labeled distinctly");
        check_location({passing[2],passing[3],passing[4]},fixture,"test-pass");
        check_location({generated[2],generated[3],generated[4]},assertion,"(assert-equal 4 (project-value -27))");

        const auto shifted=source("projects/math/tests/check-math.lxs","; new line\n"+fixture_bytes);
        const auto new_view=editor_test_explorer_discover(List{shifted});
        const auto new_passing=find(new_view,"test-pass");
        check(new_passing[0]==passing[0]&&integer(new_passing[3])>integer(passing[3]),
              "Case identity must survive byte and line offset changes");
        const auto duplicate_name_elsewhere=source("projects/math/tests/other.lxs","(defn test-pass () 9)");
        const auto duplicate_name_rows=list(editor_test_explorer_discover(List{fixture,duplicate_name_elsewhere})[0]);
        std::set<std::string> seen;
        for(const auto& row:duplicate_name_rows)seen.insert(text(list(row)[0]));
        check(seen.size()==3,"Case IDs must not conflate equivalent names in two files");

        int installs=0;
        auto install=[&](Runtime&){++installs;};
        auto run=[&](const List& row){return editor_test_explorer_run(prelude,tests,text(row[0]),install);};
        check(installs==0,"Discovery performed an installation or evaluation");
        const auto green=run(passing);
        check(passed(green)&&contains(green,"setup")&&contains(green,"teardown")&&
              !contains(green,"failing sibling")&&list(green[2]).empty(),
              "Running one case did not preserve its fixture and exclude sibling");
        check(installs==1,"Exactly one fresh test runtime expected");
        check(run(passing)==green&&installs==2,"Fresh rerun must reproduce independent fixture state");
        const auto red=run(failing);
        check(!passed(red)&&contains(red,"failing sibling")&&contains(red,"expected 250, got 32")&&
              contains(red,"échec résumé")&&contains(red,"teardown"),"Failed selected case or cleanup lost");
        check(list(red[2]).size()==1,"Expected a single structured assertion location");
        check_location(location(red),fixture,"(assert-equal 250 (helper count))");
        check(text(location(red)[3]).find("failing assertion")!=std::string::npos,
              "A precise assertion must be labeled as such");
        check(passed(run(generated)),"Default generated legacy assertion should run as one case");
        const auto suite=run(old);
        check(!passed(suite)&&contains(suite,"legacy setup")&&contains(suite,"expected 999, got 33"),
              "Explicit legacy suite did not run exactly the original configured file");
        check_location(location(suite),legacy,"(assert-equal 999 (project-value 2))");

        const auto cleanup=source("projects/math/tests/cleanup.lxs",
          "(defn test-case () (assert-equal 1 2))\n(defn test-teardown () (assert-equal 3 4))");
        const auto cleanup_result=editor_test_explorer_run(prelude,List{cleanup},
                  "projects/math/tests/cleanup.lxs:test-case",install);
        check(!passed(cleanup_result)&&list(cleanup_result[2]).size()==2&&
              contains(cleanup_result,"expected 1, got 2")&&contains(cleanup_result,"expected 3, got 4"),
              "Test and teardown errors must both be retained");
        check_location(location(cleanup_result,0),cleanup,"(assert-equal 1 2)");
        check_location(location(cleanup_result,1),cleanup,"(assert-equal 3 4)");
        const auto bad_setup=source("projects/math/tests/broken.lxs",
           "(defn test-setup () (assert-equal 1 2))\n(defn test-main () (print \"in body\"))");
        const auto failed_setup=editor_test_explorer_run(prelude,List{bad_setup},
                  "projects/math/tests/broken.lxs:test-main",install);
        check(!passed(failed_setup)&&!contains(failed_setup,"in body"),"Failed setup must not run the test");
        check_location(location(failed_setup),bad_setup,"(assert-equal 1 2)");
        const auto bad_prelude=source("projects/math/src/asserting.lxs","(assert-equal 11 22)");
        const auto failed_prelude=editor_test_explorer_run(List{bad_prelude},tests,text(passing[0]),install);
        check(!passed(failed_prelude)&&contains(failed_prelude,"Project prelude")&&
              !contains(failed_prelude,"setup"),"Failed prelude must not run the test");
        check_location(location(failed_prelude),bad_prelude,"(assert-equal 11 22)");

        const auto legacy_unfinished=source("projects/math/tests/invalid.lxs","(assert-equal 1");
        const auto invalid_view=editor_test_explorer_discover(List{legacy_unfinished});
        const auto invalid=find(invalid_view,"invalid.lxs (whole file)");
        check(integer(invalid[3])==0&&integer(invalid[4])==0,"Invalid source must not invent a location");
        const auto invalid_result=editor_test_explorer_run(prelude,List{legacy_unfinished},text(invalid[0]),install);
        check(!passed(invalid_result)&&list(invalid_result[2]).empty(),"Legacy syntax failure claimed a false span");
        const auto opaque=source("projects/math/tests/opaque.lxs",
                           "(defn test-main () 7)\n(test-main)\n(assert-equal 3 3)");
        const auto opaque_view=editor_test_explorer_discover(List{opaque});
        check(text(find(opaque_view,"opaque.lxs (whole file)")[5])=="suite",
              "Cannot assert safe isolation with top-level executable forms");
        const auto duplicate=source("projects/math/tests/duplicate.lxs",
                  "(defn test-main () 7)\n(defn test-main () 8)");
        check(list(editor_test_explorer_discover(List{duplicate})[1]).size()==1,
              "Duplicate names need an explicit fallback note");
        const auto invalid_setup=source("projects/math/tests/args.lxs","(defn test-main (x) x)");
        check(list(editor_test_explorer_discover(List{invalid_setup})[1]).size()==1,
              "Cannot run positional tests as nullary fixtures");
        const auto effect_setup=source("projects/math/tests/effect.lxs",
                                "(def state (print \"effect\"))\n(defn test-main () state)");
        check(list(editor_test_explorer_discover(List{effect_setup})[1]).size()==1,
              "Do not disguise global side-effectful test declarations as isolated fixtures");
        reject([&]{(void)editor_test_explorer_run(prelude,tests,"projects/math/tests/check-project.lxs:#suite",install);},
               "refresh Test Explorer");
        reject([&]{(void)editor_test_explorer_run(prelude,tests,"other.lxs:test-pass",install);},
               "removed or moved");
        reject([&]{(void)editor_test_explorer_run(prelude,tests,"projects/math/tests/check-math.lxs:test-setup",install);},
               "refresh Test Explorer");
        reject([&]{(void)editor_test_explorer_discover(List{fixture,fixture});},"distinct configured");
        reject([&]{(void)editor_test_explorer_discover(List{source("../unsafe.lxs","(defn test-case () 1)")});},
               "distinct configured");
        reject([&]{(void)editor_test_explorer_discover(List{source("large.lxs",std::string(256*1024+1,' '))});},
               "size limit");
        check(list(editor_test_explorer_discover({})[0]).empty(),"Empty projects should have no discovered tests");
#ifdef LAXIS_PORT_AOT
        if(argc==3)check_policy(argv[1],argv[2]);
#else
        (void)argc;(void)argv;
#endif
        std::cout<<"PASS: "<<checks<<" checked editor Test Explorer assertions\n";
    } catch(const std::exception& error) {
        std::cerr<<"after "<<checks<<" checks: "<<error.what()<<'\n';return 1;
    }
}

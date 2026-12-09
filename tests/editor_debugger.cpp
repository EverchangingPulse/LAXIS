#include "editor_debugger.hpp"
#include <chrono>
#include <iostream>

using namespace lisp;
using namespace std::chrono_literals;

static int count;
static constexpr auto lib="projects/debug/src/library.lxs";
static constexpr auto entry="projects/debug/src/project-entry.lxs";
static void check(bool result,const char* name) {
    if(!result)throw std::runtime_error(name);
    ++count;
}
static std::string string_of(const Value& value) {
    return std::string(editor_debug_detail::text(value));
}
static List files(std::string a,std::string b) {
    return {List{std::string(lib),std::move(a)},
            List{std::string(entry),std::move(b),std::string("entry")}};
}
static List file(std::string source) {
    return {Value(List{std::string(entry),std::move(source),std::string("entry")})};
}
static List point(std::string name,std::int64_t line) {
    return {Value(List{name,line})};
}
static List at_rest(EditorDebugger& debugger) {
    const auto deadline=std::chrono::steady_clock::now()+15s;
    while(std::chrono::steady_clock::now()<deadline) {
        auto state=debugger.snapshot();
        if(string_of(state[0])!="running")return state;
        std::this_thread::sleep_for(1ms);
    }
    throw std::runtime_error("debugger did not stop");
}
static List frame(const List& state,std::size_t index) {
    return list(list(state.at(5)).at(index));
}
static std::string local(const List& frame,const std::string& name) {
    for(const auto& item:list(frame.at(4))) {
        const auto row=list(item);
        if(string_of(row.at(0))==name)return string_of(row.at(1));
    }
    return {};
}
static std::string console_run(const List& snapshots) {
    std::istringstream input;
    std::ostringstream stream;
    Runtime runtime(input,stream);
    Value value;
    for(const auto& item:snapshots) {
        const auto row=list(item);
        Reader reader(editor_debug_detail::text(row[1]),string_of(row[0]));
        while(auto form=reader.next())value=runtime.eval(*form);
    }
    return stream.str()+repr(value);
}
int main() {
    try {
        const std::string a=
          "(def hits 0)\n"
          "(defn child (amount)\n"
          "  (set hits (+ hits 1))\n"
          "  (print amount)\n"
          "  (+ amount hits))\n"
          "(defn parent (seed)\n"
          "  (let ((local (+ seed 5)))\n"
          "    (+ 1\n"
          "       (child local))))\n";
        const std::string b="(+ (parent 7) hits)\n";
        {
            EditorDebugger debugger(files(a,b),point(lib,9),false);
            auto state=at_rest(debugger);
            check(string_of(state[0])=="paused"&&string_of(state[1])=="breakpoint"&&
                  string_of(state[2])==lib&&integer(state[3])==9&&integer(state[4])==8,
                  "cross-file source breakpoint missing");
            const auto parent=frame(state,0);
            check(string_of(parent[0])=="parent"&&local(parent,"seed")=="7"&&local(parent,"local")=="12"&&
                  local(parent,"amount").empty(),"parent frame must have lexical parameter and let value");
            check(string_of(state[6]).empty(),"printing happened before the stopped call");

            debugger.resume("step-into");
            state=at_rest(debugger);
            const auto child=frame(state,0);
            check(string_of(state[0])=="paused"&&string_of(state[1])=="step"&&integer(state[3])==3&&
                  string_of(child[0])=="child"&&local(child,"amount")=="12",
                  "Step Into must stop before first child statement after actual parameter binding");
            check(string_of(frame(state,1)[0])=="parent"&&local(frame(state,1),"local")=="12",
                  "Step Into must preserve paused caller's live lexical frame");

            debugger.resume("step-out");
            state=at_rest(debugger);
            check(string_of(state[0])=="paused"&&string_of(state[1])=="return"&&
                  string_of(frame(state,0)[0])=="parent"&&string_of(state[6])=="12\n",
                  "Step Out must return to the actual caller after exactly one print");
            debugger.resume("continue");
            state=at_rest(debugger);
            check(string_of(state[0])=="completed"&&string_of(state[6])+string_of(state[7])==console_run(files(a,b)),
                  "resumed execution must have normal evaluator output and one effect per call");
        }
        {
            EditorDebugger debugger(files(a,b),point(lib,9),false);
            (void)at_rest(debugger);
            debugger.resume("step-over");
            auto state=at_rest(debugger);
            check(string_of(state[0])=="paused"&&string_of(frame(state,0)[0])=="parent"&&
                  string_of(state[6])=="12\n","Step Over must execute, but not enter, the child");
            debugger.resume("continue");
            state=at_rest(debugger);
            check(string_of(state[0])=="completed"&&string_of(state[7])=="15",
                  "Step Over must keep normal result");
        }
        {
            const std::string tail=
              "(defn recur-it (n)\n"
              " (if (= n 0)\n"
              "   0\n"
              "   (recur-it (- n 1))))\n"
              "(+ 1 (recur-it 1200))\n";
            EditorDebugger debugger(file(tail),point(entry,4),false);
            auto state=at_rest(debugger);
            check(list(state[5]).size()==2&&local(frame(state,0),"n")=="1200","tail call test initial frame missing");
            for(int step=0;step<3&&local(frame(state,0),"n")=="1200";++step) {
                debugger.resume("step-into");
                state=at_rest(debugger);
            }
            check(list(state[5]).size()==2&&local(frame(state,0),"n")=="1199",
                  "real tail-call replacement must not add a bogus caller frame");
            debugger.resume("step-out");
            // User breakpoints still win during any form of stepping.
            state=at_rest(debugger);
            check(string_of(state[1])=="breakpoint"&&local(frame(state,0),"n")=="1199",
                  "Step Out must still honor breakpoints in later tail-call activations");
            debugger.resume("stop");
            check(string_of(at_rest(debugger)[0])=="stopped","stop must interrupt a paused program");
        }
        {
            const std::string tail="(defn transit (n)\n (if (= n 0) 0 (transit (- n 1))))\n"
                                   "(+ 1 (transit 10000))";
            EditorDebugger debugger(file(tail),{},false);
            const auto state=at_rest(debugger);
            check(string_of(state[0])=="completed"&&string_of(state[7])=="1",
                  "debug hook must not turn a deep tail recursion into native stack recursion");
        }
        {
            const auto source=file("(defn identity (x) x)\n(identity 23)");
            EditorDebugger debugger(source,point(entry,2),false);
            const auto start=at_rest(debugger);
            check(string_of(start[1])=="breakpoint","identity test breakpoint missing");
            debugger.resume("step-into");
            auto state=at_rest(debugger);
            check(string_of(state[0])=="paused"&&string_of(frame(state,0)[0])=="identity"&&
                  local(frame(state,0),"x")=="23","optimized identity must still offer a real debugger frame");
            debugger.resume("continue");
            state=at_rest(debugger);
            check(string_of(state[0])=="completed"&&string_of(state[7])=="23"&&console_run(source)=="23",
                  "debugger-only trivial-function probe changed outcome");
        }
        {
            EditorDebugger debugger(file("(do \"😀\"\n  (+ 2 3))"),{},true);
            auto state=at_rest(debugger);
            check(string_of(state[1])=="entry"&&integer(state[3])==1,"pause on entry missing");
            debugger.resume("step-into");
            state=at_rest(debugger);
            check(integer(state[3])==2&&integer(state[4])==3,"source coordinates missing for nested executable form");
            debugger.resume("continue");
            check(string_of(at_rest(debugger)[7])=="5","pure top-level fixture did not finish");
        }
        {
            const std::string source="(defn transit (n) (if (= n 0) 0 (transit (- n 1))))\n"
                                     "(defn launch (n)\n"
                                     "  (transit n))\n"
                                     "(+ 1 (launch 50))";
            EditorDebugger debugger(file(source),point(entry,3),false);
            auto state=at_rest(debugger);
            check(string_of(frame(state,0)[0])=="launch","tail caller must be visible before replacement");
            debugger.resume("step-out");
            state=at_rest(debugger);
            check(string_of(state[1])=="return"&&integer(state[3])==4&&string_of(frame(state,0)[0])=="<top-level>",
                  "Step Out must reach the real top-level caller after a full tail chain");
            debugger.resume("continue");
            check(string_of(at_rest(debugger)[7])=="1","tail Step Out changed the final result");
        }
        {
            const std::string source="(defn make-closure (base)\n"
                                     "  (fn (item)\n"
                                     "    (+ item base)))\n"
                                     "(def closure (make-closure 8))\n"
                                     "(+ 1 (closure 2))";
            EditorDebugger debugger(file(source),point(entry,3),false);
            const auto state=at_rest(debugger);
            check(local(frame(state,0),"item")=="2"&&local(frame(state,0),"base")=="8",
                  "locals must include captured bindings from a live closure");
            debugger.resume("continue");
            check(string_of(at_rest(debugger)[7])=="11","closure execution changed after resume");
        }
        {
            EditorDebugger debugger(file("(do \"😀\" (+ 2 3))"),{},true);
            (void)at_rest(debugger);
            debugger.resume("step-into");
            const auto state=at_rest(debugger);
            check(integer(state[3])==1&&integer(state[4])==9,
                  "source column must count Unicode scalars, not UTF-8 bytes");
            debugger.resume("continue");
            check(string_of(at_rest(debugger)[7])=="5","same-line UTF-8 source parity failed");
        }
        {
            EditorDebugger debugger(file("(loop true unit)"),{},true);
            (void)at_rest(debugger);
            debugger.resume("continue");
            debugger.resume("stop");
            check(string_of(at_rest(debugger)[0])=="stopped","stop must interrupt running evaluation");
        }
        {
            EditorDebugger debugger(file("(loop true unit)"),{},false);
            const auto state=at_rest(debugger);
            check(string_of(state[0])=="failed"&&string_of(state[7]).find("limit")!=std::string::npos,
                  "runaway execution must be bounded");
        }
        for(const auto* opaque:{"(eval '(print 1))","(parallel (print 1))","(missing 1)","(load \"local.lxs\")"}) {
            EditorDebugger debugger(file(opaque),{},false);
            auto state=at_rest(debugger);
            check(string_of(state[0])=="failed"&&string_of(state[6]).empty(),"opaque code must fail before execution");
        }
        {
            EditorDebugger debugger(file("(/ 1 0)"),{},false);
            const auto state=at_rest(debugger);
            check(string_of(state[0])=="failed"&&string_of(state[2])==entry&&string_of(state[7]).find("division")!=std::string::npos,
                  "ordinary runtime error must be attributed to original source");
        }
        {
            const std::string program="; nothing to break on\n"
                                      "(defn x\n"
                                      "  (arg)\n"
                                      "  (+ arg 1))\n"
                                      "'(a\n"
                                      "  b)\n"
                                      "(x 2)";
            const auto docs=file(program);
            const auto valid=EditorDebugger::verify_breakpoint(docs,entry,4);
            check(string_of(valid.at(0))=="verified"&&integer(valid.at(3))==4&&integer(valid.at(4))==3,
                  "idle verify must identify exact executable body column");
            for(const auto line:{1,3,6,9}){
                const auto unverified=EditorDebugger::verify_breakpoint(docs,entry,line);
                check(string_of(unverified[0])=="unverified"&&integer(unverified[3])==0,
                      "comment, parameter, quoted-data and outside line must not bind or slide");
            }
            check(string_of(EditorDebugger::verify_breakpoint(docs,"old-name.lxs",4)[0])=="stale",
                  "idle verify must identify stale persisted file path");
            check(string_of(EditorDebugger::verify_breakpoint(file("(eval '1)"),entry,1)[0])=="unverified",
                  "idle verification must refuse an unverified project");
            List pending{Value(List{std::string("old-name.lxs"),std::int64_t{4}}),
                         Value(List{std::string(entry),std::int64_t{4},std::string("older file contents")}),
                         Value(List{std::string(entry),std::int64_t{9}})};
            EditorDebugger debugger(docs,std::move(pending),false);
            const auto state=at_rest(debugger);
            check(string_of(state[0])=="completed"&&string_of(state[7])=="3",
                  "stale or unmapped startup breakpoints must not prevent execution");
            const auto statuses=debugger.breakpoint_statuses();
            check(statuses.size()==3,"all stale or unmapped startup breakpoint results must be available");
            int stale=0,unverified=0;
            for(const auto& item:statuses){
                const auto row=list(item);
                if(string_of(row[0])=="stale")++stale;
                if(string_of(row[0])=="unverified")++unverified;
                check(!std::get<bool>(row[5].data),"unmapped breakpoint must not be enabled");
            }
            check(stale==2&&unverified==1,"persisted changed snapshots and paths must be marked stale");
        }
        {
            EditorDebugger debugger(files(a,b),{},true);
            const auto begin=at_rest(debugger);
            check(string_of(begin[1])=="entry","initial pause for live additions missing");
            const auto late=debugger.set_breakpoint(lib,9,true,a);
            check(string_of(late[0])=="verified"&&std::get<bool>(late[5].data),
                  "verified breakpoint must be addable while paused");
            check(!std::get<bool>(debugger.toggle_breakpoint(lib,9,a)[5].data)&&
                  std::get<bool>(debugger.toggle_breakpoint(lib,9,a)[5].data),
                  "toggle must invert live breakpoint state atomically");
            const auto stale=debugger.set_breakpoint(lib,9,false,"changed bytes");
            check(string_of(stale[0])=="stale","stale live removal must not edit a pinned breakpoint");
            debugger.resume("continue");
            const auto at_call=at_rest(debugger);
            check(string_of(at_call[1])=="breakpoint"&&integer(at_call[3])==9,
                  "live-added source breakpoint was not used");
            const auto removed=debugger.set_breakpoint(lib,9,false,a);
            check(string_of(removed[0])=="verified"&&!std::get<bool>(removed[5].data),
                  "pinned breakpoint not removable while paused");
            debugger.resume("continue");
            check(string_of(at_rest(debugger)[0])=="completed","removed paused breakpoint re-fired");
        }
        {
            const std::string source="(defn answer (x)\n  (+ x 1))\n(answer 2)";
            EditorDebugger debugger(file(source),point(entry,3),false);
            (void)at_rest(debugger);
            debugger.resume("step-into");
            const auto first_body=at_rest(debugger);
            check(string_of(first_body[1])=="step"&&integer(first_body[3])==2,
                  "expected real pause at function entry");
            const auto live=debugger.set_breakpoint(entry,2,true,source);
            check(std::get<bool>(live[5].data),"same-site breakpoint should remain installed for next visit");
            debugger.resume("continue");
            check(string_of(at_rest(debugger)[0])=="completed",
                  "adding a breakpoint at the already-suspended site must not retroactively pause again");
        }
        for(const bool remove:{false,true}){
            const std::string source="(def i 0)\n"
              "(do\n"
              "  (loop (< i 18000)\n"
              "    (set i (+ i 1)))\n"
              "  (+ i 1))";
            EditorDebugger debugger(file(source),remove?point(entry,5):List{},true);
            (void)at_rest(debugger);
            debugger.resume("continue");
            const auto live=debugger.set_breakpoint(entry,5,!remove,source);
            check(string_of(live[0])=="verified"&&std::get<bool>(live[5].data)==!remove,
                  "run-time breakpoint change not acknowledged");
            const auto state=at_rest(debugger);
            if(remove) {
                check(string_of(state[0])=="completed"&&string_of(state[7])=="18001",
                      "removing a not-yet-reached breakpoint while running must avoid the pause");
            } else {
                check(string_of(state[1])=="breakpoint"&&integer(state[3])==5,
                      "adding a not-yet-reached breakpoint while running must suspend");
                debugger.resume("continue");
                check(string_of(at_rest(debugger)[7])=="18001","moving live debugger changed output");
            }
        }
        {
            const std::string source="(do (print 1) (print 2)\n"
                                     " ;; skip this comment\n\n"
                                     " (+ 3 4))";
            EditorDebugger debugger(file(source),{},true);
            check(integer(at_rest(debugger)[3])==1,"Step Line fixture should start on its first line");
            debugger.resume("step-line");
            auto state=at_rest(debugger);
            check(string_of(state[1])=="step"&&integer(state[3])==4&&string_of(state[6])=="1\n2\n",
                  "Step Line must execute all same-line forms and skip comments and blank lines");
            debugger.resume("step-line");
            state=at_rest(debugger);
            check(string_of(state[0])=="completed"&&string_of(state[7])=="7",
                  "Step Line must finish rather than invent a same-line return stop");
        }
        for(const bool interrupt_in_leaf:{false,true}) {
            const std::string source="(defn leaf (x)\n"
                                     "  (print x)\n"
                                     "  (+ x 1))\n"
                                     "(defn hop (x)\n"
                                     "  (leaf x))\n"
                                     "(defn run-it ()\n"
                                     "  (let ((a (hop 7)))\n"
                                     "    (+ a 10)))\n"
                                     "(+ (run-it) 1)";
            auto points=point(entry,5);
            if(interrupt_in_leaf)points.push_back(point(entry,2).front());
            EditorDebugger debugger(file(source),std::move(points),false);
            auto state=at_rest(debugger);
            check(string_of(state[1])=="breakpoint"&&integer(state[3])==5&&
                  string_of(frame(state,0)[0])=="hop","Step Line tail fixture did not reach hop");
            debugger.resume("step-line");
            state=at_rest(debugger);
            if(interrupt_in_leaf) {
                check(string_of(state[1])=="breakpoint"&&integer(state[3])==2&&
                      string_of(frame(state,0)[0])=="leaf",
                      "a break on another line must still interrupt Step Line in the callee");
            } else {
                check(string_of(state[1])=="step"&&integer(state[3])==8&&
                      string_of(frame(state,0)[0])=="run-it"&&local(frame(state,0),"a")=="8",
                      "Step Line must skip tail replacement and stop on the caller's next real line");
            }
            debugger.resume("continue");
            state=at_rest(debugger);
            check(string_of(state[0])=="completed"&&string_of(state[6])=="7\n"&&string_of(state[7])=="19",
                  "Continue after Step Line must preserve the true continuation and sole effect");
        }
        {
            EditorDebugger debugger(file("(loop true unit)"),{},true);
            (void)at_rest(debugger);
            debugger.resume("step-line");
            debugger.resume("stop");
            check(string_of(at_rest(debugger)[0])=="stopped","Stop must interrupt a same-line loop during Step Line");
        }
        {
            EditorDebugger debugger(file("(loop true unit)"),{},true);
            (void)at_rest(debugger);
            debugger.resume("step-line");
            const auto state=at_rest(debugger);
            check(string_of(state[0])=="failed"&&string_of(state[7]).find("limit")!=std::string::npos,
                  "Step Line must retain the evaluation limit when no separate line can be reached");
        }
        std::cout<<"PASS: "<<count<<" editor debugger checks\n";
    } catch(const std::exception& e){std::cerr<<e.what()<<'\n';return 1;}
}

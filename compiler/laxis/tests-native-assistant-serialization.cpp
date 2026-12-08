#include "ide_host.hpp"
#include "native-pair-bindings.hpp"
#include "native-pair-trace.hpp"
#include "port-files.hpp"

#include <algorithm>
#include <fstream>
#include <iostream>
#include <sstream>
#include <string_view>

int main(int argc,char** argv) try {
    using namespace lisp;
    if (argc<2 || argc>3) throw Error("pass original lib/assistant.lxs and optional --tool-fold, --round, --run, --field, --schema, --schema-list, --develop, --git-first-line, --git-fields, --git-valid, --git-command, --git-policy, --default-graph, --agent-member, --budget-unlimited or --budget-state");
    const auto option=argc==3 ? std::string_view(argv[2]) : std::string_view{};
    const bool budget_state=option=="--budget-state";
    const bool budget_unlimited=budget_state || option=="--budget-unlimited";
    const bool agent_member=budget_unlimited || option=="--agent-member";
    const bool default_graph=agent_member || option=="--default-graph";
    const bool git_policy=default_graph || option=="--git-policy";
    const bool git_command=git_policy || option=="--git-command";
    const bool git_valid=git_command || option=="--git-valid";
    const bool git_fields=git_valid || option=="--git-fields";
    const bool git_first_line=git_fields || option=="--git-first-line";
    const bool develop=git_first_line || option=="--develop";
    const bool schema_list=develop || option=="--schema-list";
    const bool schema=schema_list || option=="--schema";
    const bool field=schema || option=="--field";
    const bool run=field || option=="--run";
    const bool round=run || option=="--round";
    const bool tool_fold=round || option=="--tool-fold";
    if (!option.empty() && !tool_fold) throw Error("unknown Assistant fixture mode");
    std::ifstream input(argv[1],std::ios::binary);
    if (!input) throw Error("cannot read original Assistant source");
    const std::string source{std::istreambuf_iterator<char>{input},{}};
    const auto end=source.find(budget_state ? "(defn agent-budget-allows? " : budget_unlimited ? "(defn agent-budget-exhausted? " : agent_member ? "(defn agent-min " : default_graph ? "(def agent-root " : git_policy ? "(def agent-history " : git_command ? "(defn agent-git-track-policy " : git_valid ? "(defn agent-git-track-command " : git_fields ? "(defn agent-git-track-valid? " : git_first_line ? "(defn agent-git-track-fields " : develop ? "(def agent-git-tracking " : schema_list ? "(defn assistant-policy " : schema ? "(defn assistant-specs " : field ? "(defn assistant-schema " : run ? "(defn assistant-field " : round ? "(defn assistant-run " : tool_fold ? "(defn assistant-round " : "(defn assistant-tools-run ");
    if (end==std::string::npos) throw Error("unexpected original Assistant definition order");
    const auto prefix=source.substr(0,end);
    const auto no_deps=[](const std::string&) -> HostLoadSource {
        throw Error("unexpected Assistant library dependency");
    };
    const auto image=laxis::aot::compile_file("<entry>",{prefix,"assistant.lxs"},no_deps);

    std::istringstream original_input,native_input;
    std::ostringstream original_output,native_output;
    Runtime original(original_input,original_output),candidate(native_input,native_output);
    const auto attach_gateway=[](Runtime& runtime,List& transcript) {
        runtime.bind_host("platform-call",native_pair::CheckedHostPrimitive{"platform-call",
            [&transcript](Runtime&,Environment&,const List& arguments)->Value {
                if (arguments.size()!=2) throw Error("unexpected Assistant fixture gateway arity");
                transcript.push_back(Value(arguments));
                if (arguments[0]==Value(std::string("json-string")))
                    return IdeHost::json(arguments[1]);
                if (arguments[0]==Value(std::string("event"))) return arguments[1];
                if (arguments[0]==Value(std::string("check"))) return Unit{};
                if (arguments[0]==Value(std::string("tool")) &&
                    arguments[1]==read_one(R"LAXIS(("probe" "test data"))LAXIS"))
                    return Value(std::string("in-memory result"));
                if (arguments[0]==Value(std::string("response"))) {
                    const auto* payload=std::get_if<Text>(&arguments[1].data);
                    if (!payload) throw Error("invalid in-memory response payload");
                    const auto responses=std::count_if(transcript.begin(),transcript.end(),[](const auto& event) {
                        return car(event)==Value(std::string("response"));
                    });
                    if (payload->storage->find("mock-tools")!=std::string::npos && responses==1)
                        return read_one(R"LAXIS((("{}" "function_call" "" "probe" "test data" "in-memory-call")))LAXIS");
                    return read_one(R"LAXIS((("{}" "message" "callback output")))LAXIS");
                }
                throw Error("unexpected production operation in Assistant serialization test");
            }});
    };
    List original_calls,native_calls;
    attach_gateway(original,original_calls);
    attach_gateway(candidate,native_calls);
    std::istringstream original_forms(prefix);
    (void)original.execute(original_forms,"assistant.lxs");
    (void)laxis::aot::load_file(candidate,"<entry>",{prefix,"assistant.lxs"},no_deps,image);

    const auto query=read_one(R"LAXIS((list (assistant-json-string platform-call "hello")
      (assistant-object platform-call nil)
      (assistant-object platform-call '(("first" "3") ("second" "true")))
      (assistant-message platform-call "user" "hello")
      (assistant-tool-output platform-call "abc" "done")
      (assistant-request platform-call "probe-model" '("{\"content\":\"hi\"}") "[]")
      (assistant-emit platform-call "progress" "working")
      (assistant-prefix "éé" 3 "…")
      (assistant-prefix "abc" 3 "…")
      (assistant-executor? "git_task")
      (assistant-executor? "read_project_file")
      (assistant-edit? "replace_project_text")
      (assistant-edit? "read_project_file")
      (assistant-report-tool platform-call "replace_project_text" "Changed\nEDIT DIFF details")
      (assistant-report-tool platform-call "replace_project_text" "Changed only")
      (assistant-report-tool platform-call "read_project_file" "File")
      (assistant-report-tool platform-call "reload_ide" "Ready")
      (assistant-result-status "write_ide_file" "Tool error: denied")
      (assistant-result-status "write_ide_file" "No status")
      (assistant-result-status "run_terminal" "process\n[exit 0]")
      (assistant-result-status "run_terminal" "[exit 1]")))LAXIS");
    const auto expected=original.eval(query);
    const auto actual=candidate.eval(query);
    if (actual!=expected || list(actual).size()!=21 || original_calls!=native_calls)
        throw Error("native Assistant output or gateway trace differs from the original");

    auto& env=NativePairTraceAccess::top_level(candidate);
    for (const auto* name:{"assistant-json-string","assistant-object","assistant-message","assistant-tool-output",
                           "assistant-request","assistant-emit","assistant-prefix","assistant-executor?",
                           "assistant-edit?","assistant-report-tool","assistant-result-status"}) {
        const auto definition=env.get(name);
        const auto* function=std::get_if<std::shared_ptr<Function>>(&definition.data);
        if (!function || !*function || !is_verified_pair_callable(**function,env))
            throw Error(std::string("Assistant did not activate natively: ")+name);
    }

    if (tool_fold) {
        for (const auto* name:{"assistant-tools-run","assistant-trim-history"}) {
            const auto binding=env.get(name);
            const auto* function=std::get_if<std::shared_ptr<Function>>(&binding.data);
            if (!function || !*function || !is_verified_pair_callable(**function,env))
                throw Error(std::string("tool fold did not activate natively: ")+name);
        }
        const auto parity=[&](std::string_view text) {
            original_calls.clear();
            native_calls.clear();
            const auto form=read_one(std::string(text));
            const auto expected=original.eval(form);
            const auto actual=candidate.eval(form);
            if (actual!=expected || original_calls!=native_calls)
                throw Error("native tool fold result or checked call order differs: "+repr(actual));
            return actual;
        };
        if (parity(R"LAXIS((assistant-tools-run platform-call nil '("retained") 3))LAXIS")!=
                read_one(R"LAXIS((("retained") 3))LAXIS") || !native_calls.empty())
            throw Error("empty tool fold made a gateway call");
        const auto called=parity(R"LAXIS((assistant-tools-run platform-call
                '((nil nil nil "probe" "test data" "id-1") (nil nil nil "probe" "test data" "id-2"))
                '("retained") 3))LAXIS");
        if (integer(list(called).at(1))!=5 || list(car(called)).size()!=3)
            throw Error("tool fold did not append two replies in source order");
        const auto capped=parity(R"LAXIS(
            (try (assistant-tools-run platform-call '((nil nil nil "probe" "test data" "id-1")) nil 60)
                 (catch error c (ex-message c))))LAXIS");
        if (capped!=Value(std::string("Tool call limit reached")) ||
            Value(native_calls)!=read_one(R"LAXIS((("check" "")))LAXIS"))
            throw Error("tool fold limit was not checked before the fixture tool callback");
        const auto trimmed=parity(R"LAXIS((assistant-trim-history
            '("a" "b" "c" "d" "e" "f" "g" "h" "i" "j" "k" "l" "m" "n" "o" "p" "q" "r" "s" "t" "u" "v")))LAXIS");
        if (list(trimmed).size()!=20 || car(trimmed)!=Value(std::string("c")))
            throw Error("native trim did not discard exactly the oldest pair");
        std::cout << "PASS: original Assistant tool fold and trim history, callback order, and limit-before-effects\n";
        if (round) {
            const auto binding=env.get("assistant-round");
            const auto* function=std::get_if<std::shared_ptr<Function>>(&binding.data);
            if (!function || !*function || !is_verified_pair_callable(**function,env))
                throw Error("assistant-round did not activate natively");
            const auto answer=parity(R"LAXIS((assistant-round platform-call "mock-model" "[]" nil nil "{}" 0 0))LAXIS");
            if (list(answer).size()!=2 || lisp::repr(answer).find("callback output")==std::string::npos)
                throw Error("Assistant did not return the mock answer");
            const auto with_tool=parity(R"LAXIS((assistant-round platform-call "mock-tools" "[]" nil nil "{}" 0 0))LAXIS");
            if (with_tool!=answer || std::count_if(native_calls.begin(),native_calls.end(),[](const auto& call) {
                    return car(call)==Value(std::string("tool"));})!=1)
                throw Error("Assistant round did not return through exactly one in-memory tool callback");
            const auto capped_round=parity(R"LAXIS((try
                  (assistant-round platform-call "mock-model" "[]" nil nil "{}" 61 0)
                  (catch error c (ex-message c))))LAXIS");
            if (capped_round!=Value(std::string("Tool round limit reached; narrow your request")) ||
                Value(native_calls)!=read_one(R"LAXIS((("check" "")))LAXIS"))
                throw Error("Assistant round limit did not prevent the response callback");
            std::cout << "PASS: exact Assistant round with a mock reply, one inert tool round, and limit before response\n";
            if (run) {
                const auto binding=env.get("assistant-run");
                const auto* function=std::get_if<std::shared_ptr<Function>>(&binding.data);
                if (!function || !*function || !is_verified_pair_callable(**function,env))
                    throw Error("assistant-run did not activate natively");
                const auto history=parity(R"LAXIS((assistant-run platform-call "mock-model" "in-memory policy" nil "hello" "[]"))LAXIS");
                if (list(history).size()!=2 || repr(Value(native_calls)).find("in-memory policy")==std::string::npos ||
                    repr(Value(native_calls)).find("hello")==std::string::npos)
                    throw Error("native Assistant did not forward the original developer and user inputs");
                std::cout << "PASS: original Assistant run forwards inputs and returns the same in-memory answer\n";
                if (field) {
                    const auto canonical=env.get("assistant-field");
                    const auto* compiled=std::get_if<std::shared_ptr<Function>>(&canonical.data);
                    if (!compiled || !*compiled || !is_verified_pair_callable(**compiled,env))
                        throw Error("assistant-field did not activate natively");
                    const auto plain=parity(R"LAXIS((assistant-field platform-call '("path" "string")))LAXIS");
                    if (car(plain)!=Value(std::string("path")) || repr(plain).find("string")==std::string::npos)
                        throw Error("Assistant did not preserve the plain schema field");
                    const auto choice=parity(R"LAXIS((assistant-field platform-call '("mode" "string" ("debug" "release"))))LAXIS");
                    if (car(choice)!=Value(std::string("mode")) || repr(choice).find("debug")==std::string::npos ||
                        repr(choice).find("release")==std::string::npos)
                        throw Error("Assistant did not preserve enum schema values");
                    parity(R"LAXIS((try (assistant-field platform-call '("path"))
                        (catch error c (list (condition-type c) (ex-message c)))))LAXIS");
                    if (!native_calls.empty()) throw Error("malformed Assistant field called the gateway");
                    std::cout << "PASS: original Assistant schema field, enum values and malformed-input parity\n";
                    if (schema) {
                        const auto canonical=env.get("assistant-schema");
                        const auto* compiled=std::get_if<std::shared_ptr<Function>>(&canonical.data);
                        if (!compiled || !*compiled || !is_verified_pair_callable(**compiled,env))
                            throw Error("assistant-schema did not activate natively");
                        const auto doc=parity(R"LAXIS((assistant-schema platform-call "probe" "fixture"
                            '(("path" "string") ("mode" "string" ("debug" "release")))))LAXIS");
                        const auto json=std::get<Text>(doc.data).storage;
                        if (json->find("additionalProperties") == std::string::npos ||
                            json->find("required") == std::string::npos || json->find("release") == std::string::npos)
                            throw Error("Assistant schema output omitted required properties");
                        parity(R"LAXIS((assistant-schema platform-call "probe" "fixture" nil))LAXIS");
                        std::cout << "PASS: original Assistant schema output and canonical gateway order\n";
                        if (schema_list) {
                            for (const auto* name:{"assistant-specs","assistant-schema-list"}) {
                                const auto function=env.get(name);
                                const auto* compiled=std::get_if<std::shared_ptr<Function>>(&function.data);
                                if (!compiled || !*compiled || !is_verified_pair_callable(**compiled,env))
                                    throw Error(std::string(name)+" did not activate natively");
                            }
                            for (const auto& test:{std::pair{"false false",6}, std::pair{"false true",6},
                                                  std::pair{"true false",14}, std::pair{"true true",15}}) {
                                const std::string arguments=test.first;
                                const auto specs=parity("(assistant-specs "+arguments+")");
                                if (list(specs).size()!=static_cast<std::size_t>(test.second) || !native_calls.empty())
                                    throw Error("Assistant specification gating changed");
                                const auto schema_json=parity("(assistant-schema-list platform-call "+arguments+")");
                                const auto& text=*std::get<Text>(schema_json.data).storage;
                                if ((text.find("\"name\":\"run_terminal\"")!=std::string::npos)!=(test.second>=14) ||
                                    (text.find("\"name\":\"list_shared_directory\"")!=std::string::npos)!=(test.second==15))
                                    throw Error("Assistant schema included an unauthorized option");
                                for (const auto& event:native_calls)
                                    if (car(event)!=Value(std::string("json-string")))
                                        throw Error("Assistant schema attempted a non-serialization callback");
                            }
                            std::cout << "PASS: all four original Assistant tool schema access combinations match, without external actions\n";
                            if (develop) {
                                for (const auto* name:{"assistant-policy","assistant-develop"}) {
                                    const auto function=env.get(name);
                                    const auto* compiled=std::get_if<std::shared_ptr<Function>>(&function.data);
                                    if (!compiled || !*compiled || !is_verified_pair_callable(**compiled,env))
                                        throw Error(std::string(name)+" did not activate natively");
                                }
                                const auto policy=parity(R"LAXIS((assistant-policy "sample isolated context" false false))LAXIS");
                                if (std::get<Text>(policy.data).storage->find("sample isolated context")==std::string::npos ||
                                    !native_calls.empty()) throw Error("Assistant policy changed its context or attempted effects");
                                const auto result=parity(R"LAXIS((assistant-develop platform-call "mock-model"
                                    "sample isolated context" nil "hello" false false))LAXIS");
                                if (list(result).size()!=2 || repr(Value(native_calls)).find("sample isolated context")==std::string::npos)
                                    throw Error("Assistant development entry lost its retained context");
                                if (std::any_of(native_calls.begin(),native_calls.end(),[](const auto& event) {
                                    return car(event)==Value(std::string("tool"));}))
                                    throw Error("Assistant entry unexpectedly attempted a tool action");
                                std::cout << "PASS: original Assistant development entry and policy through the in-memory gateway\n";
                                if (git_first_line) {
                                    const auto function=env.get("agent-git-track-first-line");
                                    const auto* compiled=std::get_if<std::shared_ptr<Function>>(&function.data);
                                    if (!compiled || !*compiled || !is_verified_pair_callable(**compiled,env))
                                        throw Error("agent-git-track-first-line did not activate natively");
                                    for (const auto* expression:{
                                        R"LAXIS((agent-git-track-first-line ""))LAXIS",
                                        R"LAXIS((agent-git-track-first-line "no newline"))LAXIS",
                                        R"LAXIS((agent-git-track-first-line "first\nsecond\nthird"))LAXIS",
                                        R"LAXIS((agent-git-track-first-line "è ☂\nrest"))LAXIS",
                                        R"LAXIS((agent-git-track-first-line "\nrest"))LAXIS",
                                        R"LAXIS((try (agent-git-track-first-line 12) (catch error c (list (condition-type c) (ex-message c)))))LAXIS"}) {
                                        parity(expression);
                                        if (!native_calls.empty()) throw Error("first-line extraction attempted an external callback");
                                    }
                                    std::cout << "PASS: six original Assistant first-line cases, including UTF-8 and type conditions\n";
                                    if (git_fields) {
                                        const auto function=env.get("agent-git-track-fields");
                                        const auto* compiled=std::get_if<std::shared_ptr<Function>>(&function.data);
                                        if (!compiled || !*compiled || !is_verified_pair_callable(**compiled,env))
                                            throw Error("agent-git-track-fields did not activate natively");
                                        for (const auto* expression:{
                                            R"LAXIS((agent-git-track-fields ""))LAXIS",
                                            R"LAXIS((agent-git-track-fields "two|columns"))LAXIS",
                                            R"LAXIS((agent-git-track-fields "alpha|beta|gamma"))LAXIS",
                                            R"LAXIS((agent-git-track-fields "è|☂|unicode"))LAXIS",
                                            R"LAXIS((agent-git-track-fields "||"))LAXIS",
                                            R"LAXIS((agent-git-track-fields "alpha|beta|gamma|rest"))LAXIS",
                                            R"LAXIS((try (agent-git-track-fields 12) (catch error c (list (condition-type c) (ex-message c)))))LAXIS"}) {
                                            parity(expression);
                                            if (!native_calls.empty()) throw Error("field parsing attempted an external callback");
                                        }
                                        std::cout << "PASS: seven original Assistant field parsing cases and exact callback isolation\n";
                                        if (git_valid) {
                                            const auto function=env.get("agent-git-track-valid?");
                                            const auto* compiled=std::get_if<std::shared_ptr<Function>>(&function.data);
                                            if (!compiled || !*compiled || !is_verified_pair_callable(**compiled,env))
                                                throw Error("agent-git-track-valid? did not activate natively");
                                            for (const auto& test:{
                                                std::pair{"nil",false},
                                                std::pair{"'(1 2 3)",false},
                                                std::pair{R"LAXIS('("repo" "https://github.com/example/sample" "chatgpt/demo"))LAXIS",true},
                                                std::pair{R"LAXIS('("" "https://github.com/example/sample" "chatgpt/demo"))LAXIS",false},
                                                std::pair{R"LAXIS('("repo|bad" "https://github.com/example/sample" "chatgpt/demo"))LAXIS",false},
                                                std::pair{R"LAXIS('("repo" "https://example.invalid/repo" "chatgpt/demo"))LAXIS",false},
                                                std::pair{R"LAXIS('("repo" "https://github.com/example/sample?test=yes" "chatgpt/demo"))LAXIS",false},
                                                std::pair{R"LAXIS('("repo" "https://github.com/example/sample" "chatgpt/"))LAXIS",false},
                                                std::pair{R"LAXIS('("repo" "https://github.com/example/sample" "chatgpt/a..b"))LAXIS",false},
                                                std::pair{R"LAXIS('("repo" "https://github.com/example/sample" "main"))LAXIS",false}}) {
                                                const auto valid=parity("(agent-git-track-valid? "+std::string(test.first)+")");
                                                if (valid!=Value(test.second) || !native_calls.empty())
                                                    throw Error("Assistant Git configuration validation changed or attempted an action");
                                            }
                                            std::cout << "PASS: ten original Assistant Git configuration checks without external actions\n";
                                            if (git_command) {
                                                const auto function=env.get("agent-git-track-command");
                                                const auto* compiled=std::get_if<std::shared_ptr<Function>>(&function.data);
                                                if (!compiled || !*compiled || !is_verified_pair_callable(**compiled,env))
                                                    throw Error("agent-git-track-command did not activate natively");
                                                for (const auto* expression:{
                                                    R"LAXIS((agent-git-track-command "ordinary message" true))LAXIS",
                                                    R"LAXIS((agent-git-track-command "/git-track status" false))LAXIS",
                                                    R"LAXIS((agent-git-track-command "/git-track" true))LAXIS",
                                                    R"LAXIS((agent-git-track-command "/git-track repo|https://github.com/example/sample|chatgpt/demo" false))LAXIS",
                                                    R"LAXIS((agent-git-track-command "/git-track repo|https://github.com/example/sample|chatgpt/demo\nignored body" true))LAXIS",
                                                    R"LAXIS((agent-git-track-command "/git-track status" true))LAXIS",
                                                    R"LAXIS((agent-git-track-command "/git-track off" true))LAXIS",
                                                    R"LAXIS((agent-git-track-command "/git-track status" true))LAXIS"}) {
                                                    parity(expression);
                                                    if (!native_calls.empty()) throw Error("tracking text fixture attempted an external callback");
                                                }
                                                if (env.get("agent-git-tracking")!=Value(Nil{}))
                                                    throw Error("tracking fixture state remained enabled");
                                                std::cout << "PASS: eight original Assistant tracking text and in-memory state cases\n";
                                                if (git_policy) {
                                                    const auto function=env.get("agent-git-track-policy");
                                                    const auto* compiled=std::get_if<std::shared_ptr<Function>>(&function.data);
                                                    if (!compiled || !*compiled || !is_verified_pair_callable(**compiled,env))
                                                        throw Error("agent-git-track-policy did not activate natively");
                                                    if (parity("(agent-git-track-policy true)")!=Value(std::string{}))
                                                        throw Error("disabled tracking rendered policy text");
                                                    parity(R"LAXIS((agent-git-track-command "/git-track repo|https://github.com/example/sample|chatgpt/demo" true))LAXIS");
                                                    if (parity("(agent-git-track-policy false)")!=Value(std::string{}))
                                                        throw Error("tracking text appeared without access");
                                                    const auto policy=parity("(agent-git-track-policy true)");
                                                    if (std::get<Text>(policy.data).storage->find("chatgpt/demo")==std::string::npos ||
                                                        !native_calls.empty())
                                                        throw Error("tracking text dropped the configured branch or attempted a callback");
                                                    parity(R"LAXIS((agent-git-track-command "/git-track off" true))LAXIS");
                                                    if (parity("(agent-git-track-policy true)")!=Value(std::string{}))
                                                        throw Error("disabled tracking retained rendered text");
                                                    std::cout << "PASS: original Assistant tracking policy gates and text, with zero callbacks\n";
                                                    if (default_graph) {
                                                        const auto binding=env.get("ag-default");
                                                        const auto* compiled=std::get_if<std::shared_ptr<Function>>(&binding.data);
                                                        if (!compiled || !*compiled || !is_verified_pair_callable(**compiled,env))
                                                            throw Error("ag-default did not activate natively");
                                                        const auto graph=parity("agent-graph");
                                                        if (graph!=parity("(ag-default)") || !native_calls.empty())
                                                            throw Error("Assistant default graph changed or called the gateway");
                                                        std::cout << "PASS: original Assistant default graph uses its native initializer\n";
                                                        if (agent_member) {
                                                            const auto binding=env.get("agent-member?");
                                                            const auto* compiled=std::get_if<std::shared_ptr<Function>>(&binding.data);
                                                            if (!compiled || !*compiled || !is_verified_pair_callable(**compiled,env))
                                                                throw Error("agent-member? did not activate natively");
                                                            for (const auto* expression:{
                                                                "(agent-member? 3 '(1 2 3))",
                                                                "(agent-member? 3 '(1 2 4))",
                                                                "(agent-member? 1 nil)",
                                                                R"LAXIS((agent-member? "é" '("x" "é")))LAXIS",
                                                                "(agent-member? 1 '(1 . 2))",
                                                                "(try (agent-member? 3 '(1 . 2)) (catch error c (list (condition-type c) (ex-message c))))",
                                                                "(agent-member? 4095 (range 4096))"}) {
                                                                parity(expression);
                                                                if (!native_calls.empty()) throw Error("membership case attempted an external callback");
                                                            }
                                                            std::cout << "PASS: seven original Assistant membership cases, including long tail recursion\n";
                                                            if (budget_unlimited) {
                                                                const auto binding=env.get("agent-budget-unlimited?");
                                                                const auto* compiled=std::get_if<std::shared_ptr<Function>>(&binding.data);
                                                                if (!compiled || !*compiled || !is_verified_pair_callable(**compiled,env))
                                                                    throw Error("agent-budget-unlimited? did not activate natively");
                                                                if (parity("(agent-budget-unlimited?)")!=Value(true) ||
                                                                    parity("(do (set agent-budget 500) (agent-budget-unlimited?))")!=Value(false) ||
                                                                    parity("(do (set agent-budget 0) (agent-budget-unlimited?))")!=Value(true) ||
                                                                    !native_calls.empty())
                                                                    throw Error("original unlimited-budget predicate changed or attempted a callback");
                                                                std::cout << "PASS: original Assistant unlimited-budget predicate uses the current native state\n";
                                                                if (budget_state) {
                                                                    for (const auto* name:{"agent-budget-exhausted?","agent-budget-unmetered?"}) {
                                                                        const auto binding=env.get(name);
                                                                        const auto* compiled=std::get_if<std::shared_ptr<Function>>(&binding.data);
                                                                        if (!compiled || !*compiled || !is_verified_pair_callable(**compiled,env))
                                                                            throw Error(std::string(name)+" did not activate natively");
                                                                    }
                                                                    for (const auto& test:{
                                                                        std::pair{"(do (set agent-spent 900) (set agent-task-unmetered true) (list (agent-budget-exhausted?) (agent-budget-unmetered?)))","(false false)"},
                                                                        std::pair{"(do (set agent-budget 500) (list (agent-budget-exhausted?) (agent-budget-unmetered?)))","(true true)"},
                                                                        std::pair{"(do (set agent-spent 499) (set agent-task-unmetered false) (list (agent-budget-exhausted?) (agent-budget-unmetered?)))","(false false)"},
                                                                        std::pair{"(do (set agent-spent 500) (list (agent-budget-exhausted?) (agent-budget-unmetered?)))","(true false)"}}) {
                                                                        if (parity(test.first)!=read_one(test.second) || !native_calls.empty())
                                                                            throw Error("Assistant budget-state predicate changed or attempted a callback");
                                                                    }
                                                                    parity("(do (set agent-budget 0) (set agent-spent 0) (set agent-task-unmetered false))");
                                                                    std::cout << "PASS: original Assistant exhausted and unmetered budget states\n";
                                                                }

                                                            }

                                                        }

                                                    }

                                                }

                                            }

                                        }

                                    }

                                }

                            }

                        }

                    }

                }

            }

        }

    }

    const auto before=native_calls.size();
    const auto rejected=candidate.eval(read_one(R"LAXIS((do
      (def unexpected-effects 0)
      (def unauthenticated (fn (operation value) (set unexpected-effects (+ unexpected-effects 1)) nil))
      (list (try (assistant-json-string unauthenticated "hello") (catch error c (ex-message c)))
            unexpected-effects)))LAXIS"));
    if (lisp::integer(list(rejected).at(1))!=0 || native_calls.size()!=before ||
        lisp::repr(car(rejected)).find("ordinary verified native callable")==std::string::npos)
        throw Error("unauthenticated Assistant callback ran");
    const auto text_rejected=candidate.eval(read_one(R"LAXIS((do
      (def text+ (fn (a b c) (set unexpected-effects (+ unexpected-effects 1)) nil))
      (list (try (assistant-object platform-call '(("side" "1")))
                   (catch error c (ex-message c)))
            unexpected-effects)))LAXIS"));
    if (lisp::integer(list(text_rejected).at(1))!=0 || native_calls.size()!=before ||
        lisp::repr(car(text_rejected)).find("original text+ binding")==std::string::npos)
        throw Error("rebound text+ or an Assistant argument performed effects");
    std::cout << "PASS: 11 unchanged native Assistant declarations, 21 matching outputs, exact gateway order and fail-closed bindings\n";
} catch (const std::exception& e) {
    std::cerr << e.what() << '\n';
    return 1;
}

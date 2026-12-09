#pragma once
#include <cstdint>
#include <atomic>
#include <functional>
#include <iostream>
#include <memory>
#include <map>
#include <optional>
#include <stdexcept>
#include <string>
#include <string_view>
#include <unordered_map>
#include <variant>
#include <vector>

namespace laxis::native { struct PairProgram; }

namespace lisp {
namespace native_pair { struct EventOnEntry; struct EventOffEntry; struct EventEmitEntry; struct NativeEventEntry; }
namespace native_pair { struct ParallelLimitEntry; struct ParallelStatsEntry; struct PoolStatsEntry; }
namespace native_pair { template<bool Periodic> struct TimerScheduleEntry; struct TimerCancelEntry; struct NativeTimerEntry; }
namespace native_pair { struct ObjectNewEntry; struct ObjectSlotPolicy; struct ObjectSlotReadEntry; struct ScopedRandomEntry; }
namespace native_pair { struct SignalEntry; }
struct Unit { bool operator==(const Unit&) const = default; };
struct Function;
struct Symbol {
    std::shared_ptr<const std::string> storage;
    std::shared_ptr<Function> lexical_context;
    explicit Symbol(std::string name);
    const std::string& name() const { return *storage; }
    bool operator==(const Symbol& other) const { return storage == other.storage && lexical_context == other.lexical_context; }
};
struct Text {
    std::shared_ptr<const std::string> storage;
    explicit Text(std::string value) : storage(std::make_shared<const std::string>(std::move(value))) {}
    explicit Text(const Symbol& value) : storage(value.storage) {}
    bool operator==(const Text& other) const { return *storage == *other.storage; }
};
struct BigNumber;
struct BigInt {
    std::shared_ptr<const BigNumber> storage;
    bool operator==(const BigInt& other) const;
};
struct Canvas;
class NetworkSocket;
class GraphicsWindow;
struct Function;
struct Value;
struct ConsCell;
struct AdvancedCollection {
    const std::string kind;
    explicit AdvancedCollection(std::string name) : kind(std::move(name)) {}
    virtual ~AdvancedCollection() = default;
    virtual std::size_t size() const = 0;
    virtual bool parallel_immutable() const { return true; }
    virtual bool parallel_shareable() const { return false; }
    virtual std::shared_ptr<const AdvancedCollection> parallel_clone() const { return {}; }
};
using AdvancedCollectionRef = std::shared_ptr<const AdvancedCollection>;
struct HashMap;
struct TextLineIndex;
using HashMapRef = std::shared_ptr<const HashMap>;
using TextLineIndexRef = std::shared_ptr<const TextLineIndex>;
struct Object;
struct Class;
using Pair = std::shared_ptr<ConsCell>;
using ClassRef = std::shared_ptr<const Class>;
using ObjectRef = std::shared_ptr<Object>;
using List = std::vector<Value>;
struct Nil { bool operator==(const Nil&) const = default; };
struct SourceOrigin {
    std::string source;
    unsigned line, column, end_line, end_column;
    std::string transformer;
    std::shared_ptr<const SourceOrigin> previous, definition;
};
struct Value {
    using Data = std::variant<Unit, std::int64_t, double, bool, Symbol, Text, Nil, Pair, BigInt, std::shared_ptr<Canvas>, std::shared_ptr<GraphicsWindow>, std::shared_ptr<Function>, ClassRef, ObjectRef, std::shared_ptr<NetworkSocket>, HashMapRef, TextLineIndexRef, AdvancedCollectionRef>;
    Data data = Unit{};
    std::shared_ptr<const SourceOrigin> origin;
    Value() = default;
    Value(std::string value) : data(Text(std::move(value))) {}
    Value(List value);
    template<class T> Value(T value) : data(std::move(value)) {}
    bool operator==(const Value& other) const;
};
struct HashMap {
    std::unordered_map<std::string, std::pair<Value, Value>> entries;
};
struct TextLineIndex {
    Text source;
    std::vector<std::size_t> starts;
};
struct ConsCell {
    Value head, tail;
    bool managed;
    ConsCell(Value h, Value t);
    ~ConsCell();
};
struct Class {
    std::string name;
    ClassRef parent;
    std::vector<std::string> slots;
};
struct Object {
    ClassRef type;
    std::unordered_map<std::string, Value> slots;
};
bool truth(const Value& value);
bool is_list(const Value& value);
using Error = std::runtime_error;
class TypedError : public Error {
    std::string type_;
    Value data_;
public:
    TypedError(std::string type, std::string message, Value data = Nil{})
        : Error(std::move(message)), type_(std::move(type)), data_(std::move(data)) {}
    const std::string& type() const { return type_; }
    const Value& data() const { return data_; }
};
class Runtime;
class ConditionError : public Error {
    Value condition_;
    const Runtime* owner_;
public:
    ConditionError(Value condition, const Runtime* owner);
    const Value& condition() const { return condition_; }
    const Runtime* owner() const { return owner_; }
};
std::string repr(const Value& value);
BigInt parse_big(const std::string& text);
BigInt to_bigint(const Value& value);
std::string repr_big(const BigInt& value);
Value numeric_binary(char op, const Value& a, const Value& b);
Value random_below(const Value& limit);
bool numeric_equal(const Value& a, const Value& b);
bool numeric_greater_equal(const Value& a, const Value& b);
bool numeric_less_equal(const Value& a, const Value& b);
bool numeric(const Value& value);
Value cons(const Value& head, const Value& tail);
Value car(const Value& value);
Value cdr(const Value& value);
std::int64_t integer(const Value& value);
List list(const Value& value);
const std::string& symbol(const Value& value);
std::int64_t add(std::int64_t a, std::int64_t b);
std::int64_t sub(std::int64_t a, std::int64_t b);
std::int64_t mul(std::int64_t a, std::int64_t b);
class Reader {
    std::istream* input_ = nullptr;
    std::string text_;
    std::size_t offset_ = 0;
    unsigned line_ = 1, start_line_ = 1, column_ = 1;
    std::string source_;
    std::function<Value(const std::string&, const Value&)> dispatch_;
    int peek();
    int take();
    void skip();
    Value form(unsigned depth);
    Value parse_form(unsigned depth);
public:
    explicit Reader(std::istream& input, std::string source = "<input>") : input_(&input), source_(std::move(source)) {}
    explicit Reader(std::string_view text, std::string source = "<input>") : text_(text), source_(std::move(source)) {}
    void set_dispatch(std::function<Value(const std::string&, const Value&)> dispatch) { dispatch_ = std::move(dispatch); }
    std::optional<Value> next();
    unsigned line() const { return start_line_; }
};
Value read_one(const std::string& source);
struct Environment {
    Environment* parent = nullptr;
    bool captured = false;
    bool active = true;
    std::unordered_map<std::string, Value> bindings;
    Value get(const std::string& name) const;
    Value define(const std::string& name, Value value);
    Value assign(const std::string& name, Value value);
};
class Runtime;
struct Function {
    using Native = std::function<Value(Runtime&, Environment&, const List&)>;
    struct Method { std::vector<ClassRef> types; std::shared_ptr<Function> implementation; };
    Native native;
    std::string debug_name;
    std::shared_ptr<Function> replacement;
    bool generic = false;
    bool macro = false;
    bool symbol_macro = false;
    bool operative = false;
    bool evaluates_in_closure = false;
    std::shared_ptr<const SourceOrigin> definition_origin;
    std::string caller_parameter;
    std::string rest_parameter;
    std::size_t generic_arity = 0;
    std::vector<Method> methods;
    bool evaluates_code = false;
    bool applies_function = false;
    bool calls_function = false;
    std::vector<std::string> params;
    std::optional<std::size_t> returned_parameter;
    std::vector<std::string> types;
    std::string result_type;
    List body;
    Environment* closure = nullptr;
};
std::shared_ptr<Function> resolve_replacement(std::shared_ptr<Function> fn);
std::shared_ptr<Function> resolve_generic(const std::shared_ptr<Function>& fn, const List& args);
namespace native_pair { struct ClockEntry; struct AdvanceTimeEntry; struct RunForTimeEntry; }
class WorkerPool;
struct ParallelState {
    std::unique_ptr<WorkerPool> pool;
    ParallelState();
    ~ParallelState();
    void configure(unsigned n);
    WorkerPool& scheduler();
    unsigned limit = 1;
    std::atomic<unsigned> active{1}, peak{1};
    std::atomic<std::int64_t> spawned{0};
    std::atomic<std::int64_t> steals{0};
    bool acquire();
    void release() { --active; }
};
class Runtime {
    std::istream* input_;
    std::ostream* output_;
    std::unordered_map<Environment*, std::unique_ptr<Environment>> scopes_;
    std::vector<std::weak_ptr<Function>> functions_;
    std::vector<std::weak_ptr<Object>> objects_;
    std::size_t object_limit_ = 256;
    std::size_t scope_limit_ = 256;
    std::size_t function_limit_ = 256;
    Environment* global_;
    ClassRef promise_class_;
    Value promise_force_;
    Environment* module_base_ = nullptr;
    bool module_syntax_phase_=false;
    unsigned depth_ = 0;
    struct DepthGuard {
        unsigned& depth;
        explicit DepthGuard(unsigned& d):depth(d) {
            if (depth>=256) throw Error("evaluation depth limit exceeded");
            ++depth;
        }
        ~DepthGuard() { --depth; }
    };
    struct TraceFrame {
        std::string name;
        std::shared_ptr<const SourceOrigin> origin;
        std::shared_ptr<const SourceOrigin> definition;
        std::string kind;
    };
    class TraceScope {
        Runtime& runtime_;
        TraceScope* previous_;
        TraceFrame expression_;
        TraceFrame function_;
        std::vector<TraceFrame> tail_;
        std::size_t omitted_ = 0;
        friend class Runtime;
    public:
        explicit TraceScope(Runtime& runtime);
        ~TraceScope();
        TraceScope(const TraceScope&) = delete;
        TraceScope& operator=(const TraceScope&) = delete;
        void expression(const Value& form);
        void enter(const Function& function, const Value& call);
        void repeat_identical_tail(const Function& function, const Value& call, std::size_t count);
        void replay_binary_tail(const Function&,const Value&,const Value&,std::uint64_t,std::size_t);
    };
    TraceScope* trace_ = nullptr;
    // Linked only during an internal debug VM invocation.
    struct DebugTraceContext {
        DebugTraceContext* previous;
        const void* ranges;
        const std::size_t* next_instruction;
        std::shared_ptr<const SourceOrigin> (*lookup)(const void*, std::size_t);
    };
    DebugTraceContext* debug_trace_ = nullptr;
    friend struct BytecodeDebugAccess;
    friend struct native_pair::ClockEntry;
    friend struct native_pair::AdvanceTimeEntry;
    friend struct native_pair::RunForTimeEntry;
    friend struct native_pair::ObjectSlotPolicy;
    friend struct native_pair::ObjectSlotReadEntry;
    friend struct native_pair::ScopedRandomEntry;
    friend struct native_pair::ParallelLimitEntry;
    friend struct native_pair::ParallelStatsEntry;
    friend struct native_pair::PoolStatsEntry;
    friend struct native_pair::EventOnEntry;
    friend struct native_pair::EventOffEntry;
    friend struct native_pair::EventEmitEntry;
    friend struct native_pair::NativeEventEntry;
    template<bool Periodic> friend struct native_pair::TimerScheduleEntry;
    friend struct native_pair::TimerCancelEntry;
    friend struct native_pair::NativeTimerEntry;
    friend struct native_pair::ObjectNewEntry;
    friend struct native_pair::SignalEntry;
    friend struct NativePairTraceAccess;
#ifdef LAXIS_PORT_AOT
    std::function<std::shared_ptr<const laxis::native::PairProgram>(const Value&)> prepared_promise_lookup_;
    std::shared_ptr<const void> prepared_sequence_leaves_;
    std::function<std::optional<Value>(std::string_view,const Value&)> prepared_stage_lookup_;
    std::function<std::shared_ptr<const laxis::native::PairProgram>(const Value&)> prepared_sequence_callback_lookup_;
#endif
    struct HandlerGroup {
        HandlerGroup* previous;
        std::vector<std::pair<std::string, Value>> bindings;
    };
    struct RestartGroup {
        RestartGroup* previous;
        List clauses;
    };
    struct RestartTransfer {
        RestartGroup* target;
        std::size_t index;
        List args;
    };
    HandlerGroup* handlers_ = nullptr;
    RestartGroup* restarts_ = nullptr;
    Value capture_trace() const;
    Value trace_condition(const Value& condition, bool append = false) const;
    void notify_condition(const Value& condition, Environment& env);
    [[noreturn]] void raise_condition(const Value& condition, Environment& env);
    [[noreturn]] void raise_runtime_error(const std::exception& failure, Environment& env);
    Value eval_try(const List& forms, Environment& env, bool handler_case);
    Value eval_handler_bind(const List& forms, Environment& env);
    Value eval_restart_case(const List& forms, Environment& env);
    void install_conditions(const std::function<std::shared_ptr<Function>(const std::string&, Function::Native)>& bind);
    bool has_transformers_ = false;
    std::optional<std::size_t> expansion_fuel_;
    std::optional<std::size_t> validation_fuel_;
    bool validation_previous_isolation_=false;
    std::vector<Value> expansion_contexts_;
    std::vector<std::shared_ptr<Function>> transformer_contexts_;
    std::shared_ptr<ParallelState> parallel_;
    bool isolated_ = false;
    std::function<std::string(const std::string&)> text_reader_;
    Function::Native device_provider_;
    void install_device(const std::function<std::shared_ptr<Function>(const std::string&, Function::Native)>& bind);
    struct NativeTimerCallback { std::string target; std::int64_t increment; };
    struct Timer { std::int64_t due, period; Value callback; std::shared_ptr<const NativeTimerCallback> native; };
    std::map<std::int64_t, Timer> timers_;
    struct NativeEventCallback { std::optional<std::int64_t> increment; };
    struct Subscription { std::string event; Value callback; std::optional<NativeEventCallback> native; };
    std::map<std::int64_t, Subscription> subscriptions_;
    std::int64_t next_subscription_ = 1;
    std::int64_t clock_ = 0, next_timer_ = 1;
    bool ticking_ = false;
    Value advance(std::int64_t duration, bool wall_clock, bool native_callbacks = false);
    void install_timers(const std::function<std::shared_ptr<Function>(const std::string&, Function::Native)>& bind);
    Value parallel_eval(const List& forms, Environment& env);
    Value guest_parallel(const Value& callback, const List& forms, Environment& env);
    Value isolated_eval(const Value& form, Environment& env);
    template<class Run> Value isolated_run(const Value& form, Environment& env, Run&& run);
    template<class Run> Value parallel_run(std::size_t branches, Run&& run);
    Environment& scope(Environment* parent);
    void release(Environment* env);
    class ScopeChain {
        Runtime& runtime_;
        std::vector<Environment*> frames_;
    public:
        explicit ScopeChain(Runtime& runtime) : runtime_(runtime) {}
        ScopeChain(const ScopeChain&) = delete;
        ScopeChain& operator=(const ScopeChain&) = delete;
        ~ScopeChain() { clear(); }
        Environment& push(Environment* parent);
        void clear();
    };
    using ConsoleCallSelector = std::function<std::shared_ptr<Function>(const std::shared_ptr<Function>&, const List&)>;
    struct EvaluatedCall { Value target; List arguments; };
    Value eval_loop(const Value& form, Environment& env, const ConsoleCallSelector* selector,
                    TraceScope& trace, EvaluatedCall* initial_call=nullptr);
    Value eval_impl(const Value& form, Environment& env, const ConsoleCallSelector* selector);
    Value sequence(const List& forms, std::size_t start, Environment& env);
    Value define_symbol_transformer(const Value& name,const Value& expansion,Environment& env);
    Value define_auxiliary_transformer(const List& forms,Environment& env,bool setter);
    Value define_operative(const Value& source,const List& forms,Environment& env);
    Value make_function(const Value& params, const List& forms, std::size_t start, Environment& env, bool transformer = false);
    Value define_transformer(const Value& source, const List& forms, Environment& env, bool reader);
    template<class Body> Value read_dispatch_with(const std::string&,const Value&,Environment&,Body);
    Value quasiquote(const Value& form, Environment& env, unsigned level, unsigned depth, std::unordered_map<std::string,Value>* fresh = nullptr);
    Value hygienic_template(const Value& form,Environment& env,const std::shared_ptr<Function>& context,const std::unordered_map<std::string,Value>& bindings,unsigned depth);
    template<class Unquote>
    Value hygienic_template_with(const Value& form,const std::shared_ptr<Function>& context,
        const std::unordered_map<std::string,Value>& bindings,unsigned depth,const Unquote& unquote);
    std::shared_ptr<Function> macro_binding(const Value& form, Environment& env);
    Value expand_once(const Value& form, Environment& env);
    Value apply_transformer(const std::shared_ptr<Function>& fn, const List& args, Environment& env);
    template<class Body>
    Value apply_transformer_body(const std::shared_ptr<Function>& fn,const List& args,Environment& env,Body body);
    std::shared_ptr<Function> lookup_transformer(const std::string& key, Environment& env);
    Value expand_tree(const Value& form, Environment& env, unsigned depth);
    Value define_phase_module(const List& forms,Environment& env);
    template<class Run> Value define_phase_module_with(const List& forms,Run&& initialize_runtime);
    Value import_phase(const List& forms,Environment& env);
    void install();
    std::shared_ptr<Function> dispatch_generic(const std::shared_ptr<Function>& fn, const List& args, Environment& env);
    void install_objects(const std::function<std::shared_ptr<Function>(const std::string&, Function::Native)>& bind);
    void install_graphics(const std::function<std::shared_ptr<Function>(const std::string&, Function::Native)>& bind);
    void install_network(const std::function<std::shared_ptr<Function>(const std::string&, Function::Native)>& bind);
    void install_collections(const std::function<std::shared_ptr<Function>(const std::string&, Function::Native)>& bind);
    void install_console_bytecode(Environment& destination);
    friend class IdeHost;
    friend struct CompactVmTestAccess;
    Runtime(std::istream* input, std::ostream* output);
    Runtime(std::istream& input, std::ostream& output, std::shared_ptr<ParallelState> parent_scheduler);
public:
    Runtime();
    Runtime(std::istream& input, std::ostream& output);
    ~Runtime();
    std::size_t collect();
    std::size_t object_count() const;
    std::size_t scope_count() const { return scopes_.size(); }
    Value eval(const Value& form, Environment& env);
    Value invoke(const Value& function, const List& args, Environment& env,
                 const std::shared_ptr<const SourceOrigin>& call_origin = {});
    Value eval(const Value& form) { return eval(form, *global_); }
    void restrict_expansion();
    void consume_evaluation_step();
    void begin_validation(std::size_t budget);
    void end_validation();
    void configure_reader(Reader& reader);
    Value read_dispatch(const std::string& tag, const Value& form, Environment& env);
    Value expand(const Value& form, Environment& env, bool recursive = false);
    Value expand(const Value& form, bool recursive = false) { return expand(form, *global_, recursive); }
    Value execute(std::istream& source,const std::string& name="<input>");
    void repl();
    void bind_host(const std::string& name, Function::Native native);
    void set_device_provider(Function::Native provider) { device_provider_ = std::move(provider); }
    void set_text_reader(std::function<std::string(const std::string&)> reader) { text_reader_ = std::move(reader); }
};
List expand_macro_source(const std::string& source, bool preserve_definitions = false);
List expand_macro_sources(const std::vector<std::pair<std::string,std::string>>& sources, bool preserve_definitions = false, bool last_only = false);
List expand_native_preview_sources(const std::vector<std::pair<std::string,std::string>>& sources);
bool native_literal_compile_time(const Value&);
void emit_arm64(const Value& expression, std::ostream& output);
Value native_ir(const Value& expression);
void emit_arm64_ir(const Value& ir, std::ostream& output);
bool has_lexical_context(const Value& value);
Value syntax_datum(const Value& value,unsigned depth=0);
Value syntax_source_map(const Value& value);
Value source_origin(const std::shared_ptr<const SourceOrigin>& origin, unsigned depth=0);
}

#ifdef LAXIS_PORT_AOT
#include "port-files.hpp"
#endif
#include "bytecode_vm.hpp"
#include "lisp.hpp"
#include "editor_debug_hook.hpp"
#include "native-activation.hpp"
#include "native-pair-trace.hpp"
#include "native-pair-bindings.hpp"
#include "unicode.hpp"
#include "stdlib_bootstrap.hpp"
#include "wiki_bootstrap.hpp"
#include <algorithm>
#include <bit>
#include <charconv>
#include <chrono>
#include <cctype>
#include <limits>
#include <sstream>
#include <unordered_set>
#include <thread>
#include <cmath>
#include <cstdlib>
#include <iomanip>
#include <locale>
#include <cerrno>

namespace lisp {
#ifdef LAXIS_COMPILED_DEVICE
extern "C" int64_t laxis_reader_device_dispatch(int64_t,int64_t,int64_t,int64_t,const char*,int64_t);
void Runtime::install_device(const std::function<std::shared_ptr<Function>(const std::string&,Function::Native)>& bind) {
    // Marshal the legacy runtime's values and platform effects only. The
    // dispatcher's arity, phase and operation policy is compiled LAXIS.
    const auto adapter=[](int64_t kind,Runtime& rt,Environment& env,const List& args)->Value {
        const auto* name=args.empty()?nullptr:std::get_if<Text>(&args.front().data);
        const auto restricted=rt.isolated_||rt.module_syntax_phase_||!rt.transformer_contexts_.empty();
        const auto route=laxis_reader_device_dispatch(kind,args.size(),restricted,static_cast<bool>(rt.device_provider_),
            name?name->storage->data():nullptr,name?static_cast<int64_t>(name->storage->size()):-1);
        switch (route) {
            case 0: {
                List rows{Value(List{std::string("time"),std::string("available"),std::string("Unix epoch milliseconds")})};
                if (rt.device_provider_) {
                    auto platform=list(rt.device_provider_(rt,env,List{std::string("capabilities")}));
                    rows.insert(rows.end(),platform.begin(),platform.end());
                }
                return rows;
            }
            case 1:
                return static_cast<int64_t>(std::chrono::duration_cast<std::chrono::milliseconds>(
                    std::chrono::system_clock::now().time_since_epoch()).count());
            case 2: return rt.device_provider_(rt,env,args);
            case -1: throw Error("device-capabilities requires no arguments");
            case -2: throw Error("device access unavailable during isolated or compile-time execution");
            case -3: throw Error("device-call requires an operation name (text)");
            case -4: throw Error("time requires no arguments");
            case -5: throw Error("use device-capabilities for discovery");
            case -6: throw Error("device operation unavailable on this host: "+*name->storage);
            default: throw Error("invalid compiled device route");
        }
    };
    bind("device-capabilities",native_pair::CheckedHostPrimitive{"device-capabilities",
        [adapter](Runtime& rt,Environment& env,const List& args){return adapter(0,rt,env,args);}});
    bind("device-call",native_pair::CheckedHostPrimitive{"device-call",
        [adapter](Runtime& rt,Environment& env,const List& args){return adapter(1,rt,env,args);}});
}
#endif
bool truth(const Value& value) {
    if (std::holds_alternative<Nil>(value.data)) return false;
    if (const auto* boolean = std::get_if<bool>(&value.data)) return *boolean;
    return true;
}
namespace {
template<class T> const T& expect(const Value& v, const char* message) {
    if (const auto* p = std::get_if<T>(&v.data)) return *p;
    throw TypedError(":type-error", message);
}
void arity(const List& xs, std::size_t n) {
    if (xs.size() != n) throw TypedError(":arity-error", "incorrect argument count", List{Symbol{"expected"}, std::int64_t(n), Symbol{"actual"}, std::int64_t(xs.size())});
}
struct GuestSyntaxScopeMarker {
    Value operator()(Runtime&,Environment&,const List&) const {
        throw Error("guest syntax scope is not callable");
    }
};
template<class T> Value type_predicate(Runtime&, Environment&, const List& args) {
    arity(args, 1);
    return std::holds_alternative<T>(args[0].data);
}
}
void NativePairTraceAccess::print_primary_value(Runtime& rt,const Value& value) {
    if (rt.isolated_) throw Error("print is not allowed inside parallel branches");
    *rt.output_ << repr(value) << '\n';
}
Value NativePairTraceAccess::read_text_file(Runtime& rt,const Value& path) {
    if (rt.isolated_ || rt.module_syntax_phase_) throw Error("file reading unavailable in isolated or module syntax execution");
    if (!rt.text_reader_) throw Error("file reading unavailable on this host");
    return rt.text_reader_(*expect<Text>(path, "expected file path").storage);
}
template<native_pair::RuntimeObservation Operation>
Value native_pair::RuntimeObservationEntry<Operation>::operator()(Runtime& rt,Environment&,const List& a) const {
    if constexpr (Operation==RuntimeObservation::ValueSize) {
        arity(a,0);
        return static_cast<std::int64_t>(sizeof(Value));
    } else if constexpr (Operation==RuntimeObservation::Print) {
        arity(a,1);
        NativePairTraceAccess::print_primary_value(rt,a[0]);
        return a[0];
    } else if constexpr (Operation==RuntimeObservation::ReadTextFile) {
        arity(a,1);
        return NativePairTraceAccess::read_text_file(rt,a[0]);
    } else if constexpr (Operation==RuntimeObservation::AssertEqual) {
        arity(a,2);
        if (!(a[0]==a[1]))
            throw TypedError(":assertion-error","assertion failed: expected "+repr(a[0])+", got "+repr(a[1]),
                             List{Symbol{"expected"},a[0],Symbol{"actual"},a[1]});
        return true;
    }
}
Value native_pair::call_runtime_observation(Runtime& rt,Environment& env,RuntimeObservation operation,const List& a) {
    switch (operation) {
    case RuntimeObservation::GraphicsCapabilities: return RuntimeObservationEntry<RuntimeObservation::GraphicsCapabilities>{}(rt,env,a);
    case RuntimeObservation::ValueSize: return RuntimeObservationEntry<RuntimeObservation::ValueSize>{}(rt,env,a);
    case RuntimeObservation::AssertEqual: return RuntimeObservationEntry<RuntimeObservation::AssertEqual>{}(rt,env,a);
    case RuntimeObservation::Print: return RuntimeObservationEntry<RuntimeObservation::Print>{}(rt,env,a);
    case RuntimeObservation::StackTrace: return RuntimeObservationEntry<RuntimeObservation::StackTrace>{}(rt,env,a);
    case RuntimeObservation::ReadTextFile: return RuntimeObservationEntry<RuntimeObservation::ReadTextFile>{}(rt,env,a);
    default: throw Error("invalid native runtime observation");
    }
}
Value native_pair::WikiReadDataEntry::operator()(Runtime&,Environment&,const List& a) const {
    arity(a,1);
    const auto& source=*expect<Text>(a[0],"expected Wiki data text").storage;
    if (source.size()>1024*1024) throw Error("Wiki data exceeds 1 MiB");
    // Parse exactly one datum. Do not install reader callbacks or evaluate it.
    return read_one(source);
}
bool native_pair::canonical_wiki_input(const Environment& root,std::string_view name) {
    if (name=="read-text-file")
        return canonical_runtime_observation(root,RuntimeObservation::ReadTextFile);
    if (name!="%wiki-read-data") return false;
    const auto binding=root.get(std::string(name));
    const auto* pointer=std::get_if<std::shared_ptr<Function>>(&binding.data);
    if (!pointer || !*pointer) return false;
    const auto& f=**pointer;
    return f.debug_name==name && f.native.target<WikiReadDataEntry>() &&
        !f.replacement && !f.macro && !f.operative && !f.symbol_macro && !f.generic;
}
Value native_pair::EvalEntry::operator()(Runtime& rt,Environment& env,const List& a) const {
    arity(a,1);
    return rt.eval(a[0],env);
}
Value native_pair::AtEntry::operator()(Runtime&, Environment&, const List& args) const {
    arity(args, 2);
    return list_at(args[0], args[1]);
}
Value native_pair::GensymEntry::operator()(Runtime&,Environment&,const List& args) const {
    arity(args,0);
    static std::atomic<std::uint64_t> next{0};
    return Symbol{"%generated-" + std::to_string(++next)};
}
Value native_pair::WorkerIdEntry::operator()(Runtime&,Environment&,const List& args) const {
    arity(args,0);
    static std::atomic<std::int64_t> next{0};
    thread_local const auto id=++next;
    return id;
}
Value native_pair::HeapScopesEntry::operator()(Runtime& rt,Environment&,const List& args) const {
    arity(args,0);
    return static_cast<std::int64_t>(rt.scope_count());
}
Value native_pair::RandomEntry::operator()(Runtime&,Environment&,const List& args) const {
    arity(args,1);
    return random_below(args[0]);
}
Value native_pair::ScopedRandomEntry::operator()(Runtime& rt,Environment& env,const std::string& name,
                                                 std::int64_t bound,std::int64_t expected) const {
    if (rt.has_transformers_) {
        const auto fn=rt.lookup_transformer("let",env);
        if (fn && !fn->symbol_macro) throw Error("compiled random expression requires unshadowed let syntax");
    }
    Runtime::ScopeChain scopes(rt);
    auto& local=scopes.push(&env);
    if (!canonical_context_call(env,ContextCall::Random))
        throw Error("compiled random expression requires canonical random binding");
    // Match let: allocate the lexical frame first, evaluate the initializer in
    // its parent, then bind and evaluate the final operation in the child.
    local.define(name,RandomEntry{}(rt,env,List{bound}));
    if (!bindings_match(local,mask(Primitive::NumericEqual)))
        throw Error("compiled random expression requires canonical = binding");
    return NumericEqualEntry{}(rt,local,List{expected,local.get(name)});
}
Value native_pair::native_context_observation(Runtime& rt,Environment& env,ContextCall call) {
    switch (call) {
        case ContextCall::Gensym: return is_symbol(GensymEntry{}(rt,env,{}));
        case ContextCall::Worker: return is_integer(WorkerIdEntry{}(rt,env,{}));
        case ContextCall::HeapScopes: return is_integer(HeapScopesEntry{}(rt,env,{}));
        case ContextCall::HeapObjects: return is_integer(HeapObjectsEntry{}(rt,env,{}));
        case ContextCall::Random: break;
    }
    throw Error("invalid zero-argument native observation");
}
Value native_pair::CollectEntry::operator()(Runtime& rt,Environment&,const List& args) const {
    arity(args,0);
    return static_cast<std::int64_t>(rt.collect());
}
Value native_pair::ParallelLimitEntry::operator()(Runtime& rt,Environment&,const List& args) const {
    if (args.empty()) return static_cast<std::int64_t>(rt.parallel_->limit);
    arity(args,1);
    if (rt.isolated_) throw Error("cannot change parallel limit inside a branch");
    const auto value=integer(args[0]);
    if (value<1 || value>32) throw Error("parallel limit must be between 1 and 32");
    rt.parallel_->configure(static_cast<unsigned>(value));
    return value;
}
bool native_pair::ParallelLimitEntry::idle(const Runtime& rt) {
    return rt.parallel_->active.load()==1;
}
Value native_pair::ParallelStatsEntry::operator()(Runtime& rt,Environment&,const List& args) const {
    arity(args,0);
    return List{static_cast<std::int64_t>(rt.parallel_->limit),static_cast<std::int64_t>(rt.parallel_->peak.load()),
                rt.parallel_->spawned.load()};
}
Value native_pair::PoolStatsEntry::operator()(Runtime& rt,Environment&,const List& args) const {
    arity(args,0);
    return List{static_cast<std::int64_t>(rt.parallel_->pool ? rt.parallel_->limit-1 : 0),rt.parallel_->steals.load()};
}
Value native_pair::run_runtime_metadata(Runtime& rt,Environment& env,RuntimeMetadata op,std::int64_t value) {
    switch (op) {
        case RuntimeMetadata::CollectThen:
            CollectEntry{}(rt,env,{});
            return value;
        case RuntimeMetadata::ParallelLimit: {
            if (!ParallelLimitEntry::idle(rt)) throw Error("native parallel-limit requires an idle worker pool");
            ParallelLimitEntry setter;
            setter(rt,env,List{value});
            return setter(rt,env,{});
        }
        case RuntimeMetadata::ParallelStatsLength:
            return list_length(ParallelStatsEntry{}(rt,env,{}));
        case RuntimeMetadata::PoolStatsLength:
            return list_length(PoolStatsEntry{}(rt,env,{}));
    }
    throw Error("invalid native runtime metadata operation");
}
Value native_pair::ClassPredicateEntry::operator()(Runtime& rt,Environment& env,const List& args) const {
    return type_predicate<ClassRef>(rt,env,args);
}
Value native_pair::ObjectPredicateEntry::operator()(Runtime& rt,Environment& env,const List& args) const {
    return type_predicate<ObjectRef>(rt,env,args);
}
Value native_pair::ObjectInfoEntry::operator()(Runtime&,Environment&,const List& a) const {
    arity(a,1);
    const auto cls=expect<ClassRef>(a[0],"expected class");
    List slots;
    for (const auto& name:cls->slots) slots.emplace_back(Symbol{name});
    return List{Symbol{cls->name},cls->parent?Value(Symbol{cls->parent->name}):Value(Nil{}),slots};
}
Value native_pair::UnitEntry::operator()(Runtime&, Environment&, const List& args) const {
    arity(args, 1);
    return native_pair::is_unit(args[0]);
}
Value native_pair::StringEntry::operator()(Runtime&, Environment&, const List& args) const {
    arity(args, 1);
    return native_pair::is_string(args[0]);
}
Value native_pair::NumberEntry::operator()(Runtime&, Environment&, const List& args) const {
    arity(args, 1);
    return numeric(args[0]);
}
Value native_pair::IntegerEntry::operator()(Runtime&, Environment&, const List& args) const {
    arity(args, 1);
    return native_pair::is_integer(args[0]);
}
Value native_pair::NumericEqualEntry::operator()(Runtime&, Environment&, const List& args) const {
    arity(args, 2);
    return numeric_equal(args[0], args[1]);
}
Value native_pair::LogicalNotEntry::operator()(Runtime&, Environment&, const List& args) const {
    arity(args, 1);
    return native_pair::logical_not(args[0]);
}
Value native_pair::BooleanEntry::operator()(Runtime&, Environment&, const List& args) const {
    arity(args, 1);
    return native_pair::is_boolean(args[0]);
}
Value native_pair::LessEntry::operator()(Runtime&, Environment&, const List& args) const {
    arity(args, 2);
    return numeric_binary('<', args[0], args[1]);
}
Value native_pair::GreaterEntry::operator()(Runtime&, Environment&, const List& args) const {
    arity(args, 2);
    return numeric_binary('>', args[0], args[1]);
}
Value native_pair::DivideEntry::operator()(Runtime&, Environment&, const List& args) const {
    arity(args, 2);
    return numeric_binary('/', args[0], args[1]);
}
Value native_pair::RemainderEntry::operator()(Runtime&, Environment&, const List& args) const {
    arity(args, 2);
    return numeric_binary('%', args[0], args[1]);
}
Value native_pair::AddEntry::operator()(Runtime&, Environment&, const List& args) const {
    arity(args, 2);
    return numeric_binary('+', args[0], args[1]);
}
Value native_pair::SubtractEntry::operator()(Runtime&, Environment&, const List& args) const {
    arity(args, 2);
    return numeric_binary('-', args[0], args[1]);
}
Value native_pair::MultiplyEntry::operator()(Runtime&, Environment&, const List& args) const {
    arity(args, 2);
    return numeric_binary('*', args[0], args[1]);
}
double native_pair::numeric_sqrt(const Value& value) {
    const auto* floating = std::get_if<double>(&value.data);
    const auto number = floating ? *floating : static_cast<double>(integer(value));
    if (number < 0) throw Error("sqrt domain error");
    return std::sqrt(number);
}
Value native_pair::SqrtEntry::operator()(Runtime&, Environment&, const List& args) const {
    arity(args, 1);
    return numeric_sqrt(args[0]);
}
double native_pair::real_power(const Value& base, const Value& exponent) {
    const auto real = [](const Value& value) {
        if (const auto* number = std::get_if<double>(&value.data)) return *number;
        return static_cast<double>(integer(value));
    };
    const auto result = std::pow(real(base), real(exponent));
    if (!std::isfinite(result)) throw Error("power domain or range error");
    return result;
}
Value native_pair::RealPowEntry::operator()(Runtime&, Environment&, const List& args) const {
    arity(args, 2);
    return real_power(args[0], args[1]);
}
Value native_pair::FloatEntry::operator()(Runtime&, Environment&, const List& args) const {
    arity(args, 1);
    return native_pair::is_float(args[0]);
}
Value native_pair::SymbolEntry::operator()(Runtime&, Environment&, const List& args) const {
    arity(args, 1);
    return native_pair::is_symbol(args[0]);
}
Value native_pair::BigIntEntry::operator()(Runtime&, Environment&, const List& args) const {
    arity(args, 1);
    return native_pair::is_bigint(args[0]);
}
std::string native_pair::value_type_name(const Value& value) {
    if (std::holds_alternative<Unit>(value.data)) return ":unit";
    if (std::holds_alternative<std::int64_t>(value.data)) return ":i64";
    if (std::holds_alternative<double>(value.data)) return ":f64";
    if (std::holds_alternative<bool>(value.data)) return ":bool";
    if (std::holds_alternative<Symbol>(value.data)) return ":symbol";
    if (std::holds_alternative<Text>(value.data)) return ":string";
    if (std::holds_alternative<Nil>(value.data)) return ":nil";
    if (std::holds_alternative<Pair>(value.data)) return ":cons";
    if (std::holds_alternative<BigInt>(value.data)) return ":bigint";
    if (std::holds_alternative<std::shared_ptr<Canvas>>(value.data)) return ":canvas";
    if (std::holds_alternative<std::shared_ptr<GraphicsWindow>>(value.data)) return ":window";
    if (std::holds_alternative<std::shared_ptr<Function>>(value.data)) return ":function";
    if (std::holds_alternative<ClassRef>(value.data)) return ":class";
    if (std::holds_alternative<ObjectRef>(value.data)) return ":object";
    if (std::holds_alternative<std::shared_ptr<NetworkSocket>>(value.data)) return ":socket";
    if (std::holds_alternative<HashMapRef>(value.data)) return ":dictionary";
    if (std::holds_alternative<TextLineIndexRef>(value.data)) return ":text-line-index";
    if (const auto* collection = std::get_if<AdvancedCollectionRef>(&value.data)) return ":" + (*collection)->kind;
    throw Error("unknown runtime value type");
}
Value native_pair::TypeOfEntry::operator()(Runtime&, Environment&, const List& args) const {
    arity(args, 1);
    return Symbol{value_type_name(args[0])};
}
namespace {
void minimum(const List& xs, std::size_t n) {
    if (xs.size() < n) throw Error("too few arguments");
}
bool list_opener(int ch) { return ch == '(' || ch == '['; }
bool list_closer(int ch) { return ch == ')' || ch == ']'; }
std::string mismatched_list_closer(int actual, int expected) {
    return std::string("mismatched list delimiter: expected ") + static_cast<char>(expected)
        + ", got " + static_cast<char>(actual);
}
bool delimiter(int ch) {
    return ch == EOF || std::isspace(static_cast<unsigned char>(ch))
        || list_opener(ch) || list_closer(ch) || ch == '\'' || ch == '`'
        || ch == ',' || ch == '"' || ch == ';';
}
std::string quoted(const std::string& value) {
    std::string result = "\"";
    for (char ch : value) {
        switch (ch) {
            case '\n': result += "\\n"; break;
            case '\t': result += "\\t"; break;
            case '\r': result += "\\r"; break;
            case '\\': result += "\\\\"; break;
            case '"': result += "\\\""; break;
            default: result += ch;
        }
    }
    return result + '"';
}
}
std::int64_t integer(const Value& value) { return expect<std::int64_t>(value, "expected integer"); }
const std::string& symbol(const Value& value) { return expect<Symbol>(value, "expected symbol").name(); }
std::int64_t add(std::int64_t a, std::int64_t b) { return std::bit_cast<std::int64_t>(std::uint64_t(a) + std::uint64_t(b)); }
std::int64_t sub(std::int64_t a, std::int64_t b) { return std::bit_cast<std::int64_t>(std::uint64_t(a) - std::uint64_t(b)); }
std::int64_t mul(std::int64_t a, std::int64_t b) { return std::bit_cast<std::int64_t>(std::uint64_t(a) * std::uint64_t(b)); }
std::string repr(const Value& v) {
    if (std::holds_alternative<Unit>(v.data)) return "unit";
    if (auto p = std::get_if<std::int64_t>(&v.data)) return std::to_string(*p);
    if (auto p = std::get_if<double>(&v.data)) {
        std::ostringstream out; out.imbue(std::locale::classic()); out << std::setprecision(std::numeric_limits<double>::max_digits10) << *p;
        auto text = out.str(); if (text.find_first_of(".eE") == std::string::npos) text += ".0"; return text;
    }
    if (auto p = std::get_if<bool>(&v.data)) return *p ? "true" : "false";
    if (auto p = std::get_if<Symbol>(&v.data)) return p->name();
    if (auto p = std::get_if<Text>(&v.data)) return quoted(*p->storage);
    if (auto p = std::get_if<BigInt>(&v.data)) return repr_big(*p);
    if (std::holds_alternative<Nil>(v.data)) return "()";
    if (std::holds_alternative<Pair>(v.data)) {
        std::string result = "(";
        auto* next = &v;
        bool first = true;
        while (auto p = std::get_if<Pair>(&next->data)) {
            if (!first) result += ' ';
            first = false;
            result += repr((*p)->head);
            next = &(*p)->tail;
        }
        if (!std::holds_alternative<Nil>(next->data)) result += " . " + repr(*next);
        return result + ')';
    }
    if (auto cls = std::get_if<ClassRef>(&v.data)) return "<class " + (*cls)->name + ">";
    if (auto obj = std::get_if<ObjectRef>(&v.data)) return "<object " + (*obj)->type->name + ">";
    if (std::holds_alternative<std::shared_ptr<Canvas>>(v.data)) return "<canvas>";
    if (std::holds_alternative<std::shared_ptr<GraphicsWindow>>(v.data)) return "<window>";
    if (std::holds_alternative<std::shared_ptr<NetworkSocket>>(v.data)) return "<socket>";
    if (auto p = std::get_if<HashMapRef>(&v.data)) return "<dictionary " + std::to_string((*p)->entries.size()) + ">";
    if (auto p = std::get_if<TextLineIndexRef>(&v.data)) return "<text-line-index " + std::to_string((*p)->starts.size()) + ">";
    if (auto p = std::get_if<AdvancedCollectionRef>(&v.data)) return "<" + (*p)->kind + " " + std::to_string((*p)->size()) + ">";
    return "<function>";
}
int Reader::peek() {
    if (input_) return input_->peek();
    return offset_ < text_.size() ? static_cast<unsigned char>(text_[offset_]) : EOF;
}
int Reader::take() {
    auto ch = input_ ? input_->get() : peek();
    if (!input_ && ch != EOF) ++offset_;
    if(ch=='\n'){++line_;column_=1;}else if(ch!=EOF)++column_;return ch;
}
void Reader::skip() {
    while (true) {
        int ch = peek();
        if (ch == EOF) return;
        if (std::isspace(static_cast<unsigned char>(ch))) { take(); continue; }
        if (ch != ';') return;
        while ((ch = take()) != EOF && ch != '\n') {}
    }
}
std::optional<Value> Reader::next() {
    skip();
    if (peek() == EOF) return std::nullopt;
    start_line_=line_;
    try { return form(0); }
    catch (const ConditionError&) { throw; }
    catch (const Error& failure) {
        throw Error(source_ + ":" + std::to_string(line_) + ":" + std::to_string(column_) + ": " + failure.what());
    }
}
Value Reader::form(unsigned depth) {
    skip();auto line=line_, column=column_;
    auto result=parse_form(depth);
    if(!result.origin) result.origin=std::make_shared<SourceOrigin>(SourceOrigin{source_,line,column,line_,column_,{},nullptr,nullptr});
    return result;
}
Value Reader::parse_form(unsigned depth) {
    if (depth >= 128) throw Error("reader nesting limit exceeded");
    skip();
    int ch = take();
    if (ch == EOF) throw Error("unexpected end of input");
    if (list_closer(ch)) throw Error(std::string("unexpected ") + static_cast<char>(ch));
    if (ch == '\'') return List{Symbol{"quote"}, form(depth + 1)};
    if (ch == '`') return List{Symbol{"quasiquote"}, form(depth + 1)};
    if (ch == ',') {
        const bool splice = peek() == '@';
        if (splice) take();
        return List{Symbol{splice ? "unquote-splicing" : "unquote"}, form(depth + 1)};
    }
    if (list_opener(ch)) {
        const int expected = ch == '(' ? ')' : ']';
        List items;
        while (true) {
            skip();
            const auto next = peek();
            if (list_closer(next)) {
                take();
                if (next != expected) throw Error(mismatched_list_closer(next, expected));
                return items;
            }
            if (next == EOF) throw Error("unclosed list");
            auto item = form(depth + 1);
            if (auto dot = std::get_if<Symbol>(&item.data); dot && dot->name() == ".") {
                if (items.empty()) throw Error("dot requires a preceding item");
                auto tail = form(depth + 1);
                if (auto s = std::get_if<Symbol>(&tail.data); s && s->name() == ".") throw Error("invalid dotted tail");
                skip();
                const auto close = take();
                if (close != expected) {
                    if (list_closer(close)) throw Error(mismatched_list_closer(close, expected));
                    throw Error(expected == ')' ? "expected closing parenthesis after dotted tail"
                                                : "expected closing bracket after dotted tail");
                }
                for (auto it = items.rbegin(); it != items.rend(); ++it) tail = cons(*it, tail);
                return tail;
            }
            items.push_back(std::move(item));
        }
    }
    if (ch == '"') {
        std::string text;
        while ((ch = take()) != EOF) {
            if (ch == '"') { if(!unicode::valid(text))throw Error("invalid UTF-8 string literal");return text; }
            if (ch == '\\') {
                ch = take();
                switch (ch) {
                    case 'n': ch = '\n'; break;
                    case 'r': ch = '\r'; break;
                    case 't': ch = '\t'; break;
                    case 'b': ch = '\b'; break;
                    case 'f': ch = '\f'; break;
                    case 'u': case 'U': {
                        auto read_hex=[&](unsigned count){uint32_t value=0;for(unsigned i=0;i<count;++i){int digit=take();int n=digit>='0'&&digit<='9'?digit-'0':digit>='a'&&digit<='f'?digit-'a'+10:digit>='A'&&digit<='F'?digit-'A'+10:-1;if(n<0)throw Error("invalid Unicode escape");value=(value<<4)|static_cast<unsigned>(n);}return value;};
                        auto cp=read_hex(ch=='u'?4:8);
                        if(ch=='u'&&cp>=0xd800&&cp<=0xdbff){if(take()!='\\'||take()!='u')throw Error("missing low surrogate");auto low=read_hex(4);if(low<0xdc00||low>0xdfff)throw Error("invalid low surrogate");cp=0x10000+((cp-0xd800)<<10)+(low-0xdc00);}
                        if(!unicode::scalar(cp))throw Error("invalid Unicode scalar escape");unicode::append(text,cp);continue;
                    }
                    case '\\': case '"': break;
                    default: throw Error("invalid string escape");
                }
            }
            text += static_cast<char>(ch);
        }
        throw Error("unclosed string");
    }
    std::string token(1, static_cast<char>(ch));
    while (!delimiter(peek())) token += static_cast<char>(take());
    if(!unicode::valid(token))throw Error("invalid UTF-8 token");
    if(token.starts_with("#@")) {
        if(token.size()<3 || !dispatch_)throw Error("reader extension unavailable: "+token);
        auto operand=form(depth+1);
        return dispatch_(token.substr(2),operand);
    }
    if(token.starts_with("%hygiene-"))throw Error("reserved hygienic identifier");
    if (token == "true") return true;
    if (token == "false") return false;
    if (token == "unit") return Unit{};
    if (token == "nil") return List{};
    if (token.size() > 1 && token.back() == 'n') {
        auto first = token[0] == '-' || token[0] == '+' ? 1u : 0u;
        if (first < token.size() - 1 && std::all_of(token.begin() + first, token.end() - 1, [](char c) { return c >= '0' && c <= '9'; }))
            return parse_big(token.substr(0, token.size() - 1));
    }
    auto start = token[0] == '-' || token[0] == '+' ? 1u : 0u;
    if (token.size() >= start + 2 && (token[start] == '0' || token[start] == '#')) {
        const char prefix = static_cast<char>(std::tolower(static_cast<unsigned char>(token[start+1])));
        const int base = prefix == 'x' ? 16 : prefix == 'o' ? 8 : prefix == 'b' ? 2 : 0;
        if (base) {
            auto digits = start + 2; bool negative = token[0] == '-';
            if (start == 0 && token[0] == '#' && digits < token.size() && (token[digits] == '-' || token[digits] == '+')) { negative = token[digits] == '-'; ++digits; }
            std::uint64_t magnitude = 0;
            auto [last, error] = std::from_chars(token.data()+digits, token.data()+token.size(), magnitude, base);
            auto limit = std::uint64_t(std::numeric_limits<std::int64_t>::max()) + (negative ? 1 : 0);
            if (error != std::errc{} || last != token.data()+token.size() || magnitude > limit) throw Error("invalid or overflowing radix integer");
            return std::bit_cast<std::int64_t>(negative ? std::uint64_t(0)-magnitude : magnitude);
        }
    }
    std::int64_t number;
    auto [end, ec] = std::from_chars(token.data() + (token[0] == '+' ? 1 : 0), token.data() + token.size(), number);
    if (end == token.data() + token.size()) {
        if (ec == std::errc{}) return number;
        if (ec == std::errc::result_out_of_range) throw Error("integer out of range");
    }
    if (start < token.size() && (std::isdigit(static_cast<unsigned char>(token[start])) || (token[start] == '.' && start+1 < token.size() && std::isdigit(static_cast<unsigned char>(token[start+1])))) && token.find_first_of(".eE") != std::string::npos) {
        char* last = nullptr; errno = 0; auto value = std::strtod(token.c_str(), &last);
        if (last == token.c_str()+token.size()) { if (!std::isfinite(value) || errno == ERANGE) throw Error("floating literal out of range"); return value; }
    }
    return Symbol{token};
}
Value read_one(const std::string& source) {
    Reader reader(source);
    auto value = reader.next();
    if (!value) throw Error("expected expression");
    if (reader.next()) throw Error("expected exactly one expression");
    return *value;
}
Value Environment::get(const std::string& name) const {
    if (auto it = bindings.find(name); it != bindings.end()) return it->second;
    if (parent) return parent->get(name);
    throw TypedError(":unbound-symbol", "unbound symbol: " + name, Symbol{name});
}
Value Environment::define(const std::string& name, Value value) {
    bindings.insert_or_assign(name, value);
    return value;
}
Value Environment::assign(const std::string& name, Value value) {
    if (auto it = bindings.find(name); it != bindings.end()) return it->second = value;
    if (parent) return parent->assign(name, value);
    throw TypedError(":unbound-symbol", "unbound symbol: " + name, Symbol{name});
}
Environment& Runtime::scope(Environment* parent) {
    if (scopes_.size() >= scope_limit_) collect();
    auto frame = std::make_unique<Environment>();
    frame->parent = parent;
    auto* address = frame.get();
    scopes_.emplace(address, std::move(frame));
    return *address;
}
void Runtime::release(Environment* env) {
    env->active = false;
    if (!env->captured) scopes_.erase(env);
}
Runtime::Runtime() : Runtime(nullptr, nullptr) {}
Runtime::Runtime(std::istream& input, std::ostream& output) : Runtime(&input, &output) {}
Runtime::Runtime(std::istream* input, std::ostream* output) : input_(input), output_(output), global_(&scope(nullptr)), parallel_(std::make_shared<ParallelState>()), isolated_(!input || !output) {
    parallel_->limit = std::clamp(std::thread::hardware_concurrency(), 1u, 4u);
    install();
    auto& library = scope(nullptr);
    library.bindings = global_->bindings;
    Reader reader(stdlib_bootstrap, "lib/collections.lisp");
    while (auto form = reader.next()) eval(*form, library);
    global_->bindings = library.bindings;
    promise_class_ = std::get<ClassRef>(library.get("%promise-class").data);
    promise_force_ = library.get("force");
    module_base_=&scope(nullptr);module_base_->bindings=global_->bindings;
}
void Runtime::consume_evaluation_step() {
    if (validation_fuel_) {
        if (*validation_fuel_ == 0) throw Error("candidate evaluation budget exhausted");
        --*validation_fuel_;
    }
    if (expansion_fuel_) {
        if (*expansion_fuel_ == 0) throw Error("compile-time evaluation budget exhausted");
        --*expansion_fuel_;
    }
}
void Runtime::begin_validation(std::size_t budget) {
    if(validation_fuel_)throw Error("validation already active");
    validation_previous_isolation_=isolated_;isolated_=true;validation_fuel_=budget;
}
void Runtime::end_validation() {
    if(!validation_fuel_)throw Error("validation not active");
    validation_fuel_.reset();isolated_=validation_previous_isolation_;
}
Value Runtime::sequence(const List& forms, std::size_t start, Environment& env) {
    Value result;
    for (std::size_t i = start; i < forms.size(); ++i) result = eval(forms[i], env);
    return result;
}
Value Runtime::make_function(const Value& params, const List& forms, std::size_t start, Environment& env, bool transformer) {
    if (functions_.size() >= function_limit_) collect();
    auto function = std::make_shared<Function>();
    std::unordered_set<std::string> names;
    auto parameters = list(params);
    function->macro = transformer;
    function->definition_origin = params.origin;
    for (std::size_t i = 0; i < parameters.size(); ++i) {
        const auto& p = parameters[i];
        if (auto marker = std::get_if<Symbol>(&p.data); marker && (marker->name() == "&rest" || marker->name() == "&body")) {
            if (!transformer || i + 2 != parameters.size()) throw Error("invalid macro rest parameter");
            function->rest_parameter = symbol(parameters[i+1]);
            if (!names.insert(function->rest_parameter).second) throw Error("duplicate macro parameter");
            break;
        }
        std::string name;
        std::string type;
        if (std::holds_alternative<Pair>(p.data)) {
            if (transformer) throw Error("macro parameters must be symbols");
            auto pair = list(p);
            arity(pair, 2);
            name = symbol(pair[0]);
            type = symbol(pair[1]);
            if (type != ":i64" && type != ":bool" && type != ":f64") throw Error("unsupported parameter type");
        } else name = symbol(p);
        function->types.push_back(type);
        if (!names.insert(name).second) throw Error("duplicate parameter: " + name);
        function->params.push_back(name);
    }
    if (!transformer && start < forms.size()) {
        if (auto annotation = std::get_if<Symbol>(&forms[start].data); annotation && annotation->name().starts_with(":")) {
            function->result_type = annotation->name();
            if (function->result_type != ":i64" && function->result_type != ":bool" && function->result_type != ":f64") throw Error("unsupported return type");
            ++start;
        }
    }
    if (start == forms.size()) throw Error("function requires a body");
    function->body.assign(forms.begin() + start, forms.end());
    if (!transformer && function->body.size() == 1) {
        const auto* result = std::get_if<Symbol>(&function->body.front().data);
        if (result && !result->lexical_context) {
            auto it = std::find(function->params.begin(), function->params.end(), result->name());
            if (it != function->params.end()) function->returned_parameter = it - function->params.begin();
        }
    }
    for (auto* frame = &env; frame; frame = frame->parent) frame->captured = true;
    function->closure = &env;
    functions_.push_back(function);
    return function;
}
Value Runtime::define_transformer(const Value& source,const List& forms,Environment& env,bool reader) {
    minimum(forms,4);
    auto key=symbol(forms[1]);
    if (reader) key="%reader:"+key;
    has_transformers_=true;
    auto value=make_function(forms[2],forms,3,env,true);
    auto fn=expect<std::shared_ptr<Function>>(value,"expected transformer");
    fn->definition_origin=source.origin;
    fn->debug_name=key;
    return env.define(key,value);
}
Environment& Runtime::ScopeChain::push(Environment* parent) {
    auto& frame = runtime_.scope(parent);
    try { frames_.push_back(&frame); }
    catch (...) { runtime_.release(&frame); throw; }
    return frame;
}
void Runtime::ScopeChain::clear() {
    while (!frames_.empty()) {
        runtime_.release(frames_.back());
        frames_.pop_back();
    }
}
Value Runtime::define_symbol_transformer(const Value& name,const Value& expansion,Environment& env) {
    has_transformers_=true;
    const List body{Value(List{Symbol{"quote"},expansion})};
    auto value=make_function(Nil{},body,0,env,true);
    expect<std::shared_ptr<Function>>(value,"expected transformer")->symbol_macro=true;
    return env.define(symbol(name),value);
}
Value NativePairTraceAccess::run_literal_defsymbol(Runtime& rt,Environment& env,const Value& form) {
    require_native_context(rt);
    const auto sequence=list(form);
    const auto definition=list(sequence[1]);
    const auto transformer=list(sequence[2]);
    if (has_call_transformer(rt,env,form) || has_call_transformer(rt,env,sequence[1]))
        throw Error("compiled defsymbol refuses active do or def transformers");

    env.define(symbol(definition[1]),definition[2]);
    // The real symbol transformer remains bound after the native entry.
    // Its exact quoted expansion is a single non-contextual symbol, freshly
    // bound above to a non-transformer. Resolve through the live environment
    // instead of running the generic macro evaluator or folding the result.
    rt.define_symbol_transformer(transformer[1],transformer[2],env);
    return env.get(symbol(transformer[2]));
}
Value Runtime::define_auxiliary_transformer(const List& forms,Environment& env,bool setter) {
    minimum(forms,4);
    has_transformers_=true;
    auto key=std::string(setter?"%setter:":"%compiler-macro:")+symbol(forms[1]);
    return env.define(key,make_function(forms[2],forms,3,env,true));
}
Value NativePairTraceAccess::run_literal_compiler_macro(Runtime& rt,Environment& env,const Value& form) {
    require_native_context(rt);
    const auto sequence=list(form);
    if (has_call_transformer(rt,env,form))
        throw Error("compiled defcompiler-macro refuses active do transformer");
    rt.define_auxiliary_transformer(list(sequence[1]),env,false);
    return sequence[2];
}
Value Runtime::define_operative(const Value& source,const List& forms,Environment& env) {
    minimum(forms, 5);
    auto value=make_function(forms[2], forms, 4, env, true);
    auto fn=expect<std::shared_ptr<Function>>(value,"expected transformer");
    fn->macro=false; fn->operative=true; fn->caller_parameter=symbol(forms[3]);
    fn->debug_name=symbol(forms[1]); fn->definition_origin=source.origin;
    if (std::find(fn->params.begin(),fn->params.end(),fn->caller_parameter)!=fn->params.end() || fn->rest_parameter==fn->caller_parameter) throw Error("duplicate operative evaluator parameter");
    has_transformers_=true;
    return env.define(symbol(forms[1]),value);
}
Value Runtime::eval(const Value& form, Environment& env) {
    return eval_impl(form, env, nullptr);
}
Value Runtime::eval_impl(const Value& form, Environment& env, const ConsoleCallSelector* selector) {
    TraceScope trace(*this);
    trace.expression(form);
    DepthGuard guard(depth_);
    editor_debug_hook::EvalScope debug(*this,&trace);
    auto result=eval_loop(form,env,selector,trace);
    debug.returned();
    return result;
}
Value Runtime::eval_loop(const Value& form, Environment& env,const ConsoleCallSelector* selector,
                         TraceScope& trace,EvaluatedCall* initial_call) {
    ScopeChain scopes(*this);
    Environment* current_env = &env;
    Value current = form;
    std::shared_ptr<Function> code_owner;
    auto* const debugger=editor_debug_hook::for_runtime(*this);
    bool check_integer = false;
    bool check_boolean = false;
    bool check_float = false;
    bool last_boolean = false;
    auto finish = [&](Value result) {
        if (last_boolean && check_boolean) expect<bool>(result, "expected Boolean return value");
        if (check_integer) integer(result);
        if (check_float) expect<double>(result, "expected f64 return value");
        if (!last_boolean && check_boolean) expect<bool>(result, "expected Boolean return value");
        return result;
    };
    auto last = [&](const List& forms, std::size_t start, Environment& local) {
        for (auto i = start; i + 1 < forms.size(); ++i) eval(forms[i], local);
        return forms.back();
    };
    unsigned macro_steps = 0;
    try {
    for (;;) {
        trace.expression(current);
        auto& local = *current_env;
        if(debugger)debugger->before(&trace,current,local);
        Value function;
        List args;
        if (initial_call) {
            function=std::move(initial_call->target);
            args=std::move(initial_call->arguments);
            initial_call=nullptr;
        } else {
        consume_evaluation_step();
        if (auto s = std::get_if<Symbol>(&current.data)) {
            auto value = (s->lexical_context ? *s->lexical_context->closure : local).get(s->name());
            if (has_transformers_) {
                auto fn = std::get_if<std::shared_ptr<Function>>(&value.data);
                if (fn && (*fn)->symbol_macro && ((*fn)->macro || (*fn)->operative)) {
                    if (++macro_steps > 128) throw Error("macro expansion limit exceeded");
                    current = expand_once(current, local);
                    continue;
                }
            }
            return finish(std::move(value));
        }
        if (!std::holds_alternative<Pair>(current.data)) return finish(current);
        const auto& head = *std::get<Pair>(current.data);
        if (const auto* special = std::get_if<Symbol>(&head.head.data)) {
            if (const auto* first = std::get_if<Pair>(&head.tail.data)) {
                if (special->name() == "quote" && std::holds_alternative<Nil>((*first)->tail.data))
                    return finish((*first)->head);
                if (special->name() == "if") {
                    if (const auto* second = std::get_if<Pair>(&(*first)->tail.data)) {
                        if (const auto* third = std::get_if<Pair>(&(*second)->tail.data)) {
                            if (std::holds_alternative<Nil>((*third)->tail.data)) {
                                const bool selected = truth(eval((*first)->head, local));
                                Value next = selected ? (*second)->head : (*third)->head;
                                current = std::move(next);
                                continue;
                            }
                        }
                    }
                }
            }
        }
        auto forms = list(current);
        auto* xs = &forms;
        auto op = std::get_if<Symbol>(&(*xs)[0].data);
        if (op) {
            const auto& name = op->name();
            if (name == "quote") { arity(*xs, 2); return finish((*xs)[1]); }
            if (name == "hygienic-quote") {
                arity(*xs,2);
                if(transformer_contexts_.empty())throw Error("hygienic-quote requires a macro transformer");
                return finish(hygienic_template((*xs)[1],local,transformer_contexts_.back(),{},0));
            }
            if (name == "syntax-quote") {
                arity(*xs,2);std::unordered_map<std::string,Value> fresh;
                return finish(quasiquote((*xs)[1],local,1,0,&fresh));
            }
            if (name == "quasiquote") { arity(*xs, 2); return finish(quasiquote((*xs)[1], local, 1, 0)); }
            if (name == "unquote" || name == "unquote-splicing") throw Error("unquote outside quasiquote");
            if (name == "defmacro" || name == "defreader")
                return finish(define_transformer(current,*xs,local,name=="defreader"));
            if (name == "macro") {
                minimum(*xs,3);has_transformers_=true;
                return finish(make_function((*xs)[1],*xs,2,local,true));
            }
            if (name == "defsymbol") {
                arity(*xs,3);
                return finish(define_symbol_transformer((*xs)[1],(*xs)[2],local));
            }
            if (name == "defsetter" || name == "defcompiler-macro")
                return finish(define_auxiliary_transformer(*xs,local,name=="defsetter"));
            if (name == "defphase-module") return finish(define_phase_module(*xs,local));
            if (name == "import-phase") return finish(import_phase(*xs,local));
            if (name == "compile-time") return finish(sequence(*xs,1,local));
            if (name == "with-syntax-context") {
                minimum(*xs, 3);
                auto context=eval((*xs)[1],local);
                auto& nested=NativePairTraceAccess::push_syntax_context(scopes,local,context);
                current=last(*xs,2,nested);current_env=&nested;continue;
            }
            if (name == "defoperative") return finish(define_operative(current,*xs,local));
            if (has_transformers_) if (auto transformer = macro_binding(current, local)) {
                if (++macro_steps > 128) throw Error("macro expansion limit exceeded");
                auto expanded=expand_once(current, local);
                if(transformer->operative) return finish(expanded);
                current = std::move(expanded);
                continue;
            }
            macro_steps = 0;
            if (name == "cond") {
                for (std::size_t i = 1; i < xs->size(); ++i) {
                    auto clause = list((*xs)[i]);
                    if (clause.size() < 2) throw Error("cond requires clauses with a test and body");
                    if (auto key = std::get_if<Symbol>(&clause[0].data); key && key->name() == "else" && i + 1 != xs->size())
                        throw Error("cond else must be the final clause");
                }
                bool selected = false;
                for (std::size_t i = 1; i < xs->size(); ++i) {
                    auto clause = list((*xs)[i]);
                    auto key = std::get_if<Symbol>(&clause[0].data);
                    if ((key && key->name() == "else") || truth(eval(clause[0], local))) {
                        current = last(clause, 1, local);
                        selected = true;
                        break;
                    }
                }
                if (!selected) return finish(Nil{});
                continue;
            }
            if (name == "if") {
                arity(*xs, 4);
                current = (*xs)[truth(eval((*xs)[1], local)) ? 2 : 3];
                continue;
            }
            if (name == "try" || name == "handler-case") return finish(eval_try(*xs, local, name == "handler-case"));
            if (name == "handler-bind") return finish(eval_handler_bind(*xs, local));
            if (name == "restart-case") return finish(eval_restart_case(*xs, local));
            if (name == "unwind-protect") {
                minimum(*xs, 3);Value result;
                try {result=eval((*xs)[1],local);} catch (...) {auto failure=std::current_exception();sequence(*xs,2,local);std::rethrow_exception(failure);}
                sequence(*xs,2,local);return finish(std::move(result));
            }
            if (name == "do") {
                if (xs->size() == 1) return finish(Unit{});
                current = last(*xs, 1, local);
                continue;
            }
            if (name == "def" || name == "set") {
                arity(*xs, 3);
                auto key = symbol((*xs)[1]);
                auto value = eval((*xs)[2], local);
                if (name == "def") {
                    if (auto fn = std::get_if<std::shared_ptr<Function>>(&value.data); fn && (*fn)->debug_name.empty()) {
                        (*fn)->debug_name = key;
                        if (!(*fn)->definition_origin) (*fn)->definition_origin = current.origin;
                    }
                }
                auto& target=expect<Symbol>((*xs)[1],"expected binding name");
                if(name=="def" && target.lexical_context)throw Error("contextual definition requires an explicit name");
                auto& destination=target.lexical_context?*target.lexical_context->closure:local;
                return finish(name == "def" ? destination.define(key, value) : destination.assign(key, value));
            }
            if (name == "fn") { minimum(*xs, 3); return finish(make_function((*xs)[1], *xs, 2, local)); }
            if (name == "defn") {
                minimum(*xs, 4);
                auto key = symbol((*xs)[1]);
                auto value = make_function((*xs)[2], *xs, 3, local);
                auto fn = expect<std::shared_ptr<Function>>(value, "expected function");
                fn->debug_name = key;
                fn->definition_origin = current.origin;
                return finish(local.define(key, value));
            }
            if (name == "defclass") {
                arity(*xs, 4);
                auto key = symbol((*xs)[1]);
                auto parents = list((*xs)[2]);
                if (parents.size() > 1) throw Error("only single class inheritance is supported");
                auto parent = parents.empty() ? Value(Nil{}) : eval(parents[0], local);
                return finish(local.define(key, invoke(local.get("class"), List{Symbol{key}, parent, (*xs)[3]}, local)));
            }
            if (name == "defgeneric") {
                arity(*xs, 3);
                auto key = symbol((*xs)[1]);
                auto params = list((*xs)[2]);
                std::unordered_set<std::string> names;
                for (const auto& param : params) if (!names.insert(symbol(param)).second) throw Error("duplicate generic parameter");
                return finish(local.define(key, invoke(local.get("generic"), List{static_cast<std::int64_t>(params.size())}, local)));
            }
            if (name == "defmethod") {
                minimum(*xs, 4);
                auto generic = local.get(symbol((*xs)[1]));
                List params, specializers;
                for (const auto& item : list((*xs)[2])) {
                    if (std::holds_alternative<Symbol>(item.data)) { params.push_back(item); specializers.emplace_back(Nil{}); }
                    else { auto spec = list(item); arity(spec, 2); symbol(spec[0]); params.push_back(spec[0]); specializers.push_back(eval(spec[1], local)); }
                }
                auto method = make_function(Value(std::move(params)), *xs, 3, local);
                auto fn = expect<std::shared_ptr<Function>>(method, "expected method");
                fn->debug_name = symbol((*xs)[1]); fn->definition_origin = current.origin;
                return finish(invoke(local.get("add-method"), List{generic, Value(std::move(specializers)), method}, local));
            }
            if (name == "parallel") {if(validation_fuel_)throw Error("parallel execution unavailable during candidate validation");if(expansion_fuel_)throw Error("parallel execution unavailable during compile-time expansion");return finish(parallel_eval(*xs, local));}
            if (name == "for/list") {
                minimum(*xs, 3);
                const auto& clauses = list((*xs)[1]);
                if (clauses.size() > 64) throw Error("too many comprehension clauses");
                List result;
                std::function<void(std::size_t, Environment&)> visit = [&](std::size_t i, Environment& context) {
                    if (i == clauses.size()) {
                        if (result.size() >= 1000000) throw Error("comprehension size limit exceeded");
                        result.push_back(sequence(*xs, 2, context));
                        return;
                    }
                    const auto& clause = list(clauses[i]);
                    arity(clause, 2);
                    auto key = symbol(clause[0]);
                    if (key == "where") {
                        if (truth(eval(clause[1], context))) visit(i + 1, context);
                        return;
                    }
                    auto source = eval(clause[1], context);
                    for (const auto& item : list(source)) {
                        ScopeChain iteration(*this);
                        auto& frame = iteration.push(&context);
                        frame.define(key, item);
                        visit(i + 1, frame);
                    }
                };
                visit(0, local);
                return finish(std::move(result));
            }
            if (name == "let-values") {
                minimum(*xs, 3);
                auto& nested = scopes.push(&local);
                std::unordered_set<std::string> names;
                for (const auto& binding : list((*xs)[1])) {
                    const auto& pair = list(binding);
                    arity(pair, 2);
                    auto result = eval(pair[1], local);
                    const auto& keys = list(pair[0]);
                    const auto& values = list(result);
                    if (keys.size() != values.size()) throw Error("multiple value count mismatch");
                    for (std::size_t i = 0; i < keys.size(); ++i) {
                        auto key = symbol(keys[i]);
                        if (!names.insert(key).second) throw Error("duplicate multiple-value binding");
                        nested.define(key, values[i]);
                    }
                }
                current_env = &nested;
                current = last(*xs, 2, nested);
                continue;
            }
            if (name == "let") {
                minimum(*xs, 3);
                auto& nested = scopes.push(&local);
                for (const auto& binding : list((*xs)[1])) {
                    const auto& pair = list(binding);
                    arity(pair, 2);
                    auto key = symbol(pair[0]);
                    nested.define(key, eval(pair[1], local));
                }
                current_env = &nested;
                current = last(*xs, 2, nested);
                continue;
            }
            if (name == "loop") {
                minimum(*xs, 3);
                Value result;
                while (truth(eval((*xs)[1], local))) result = sequence(*xs, 2, local);
                return finish(std::move(result));
            }
        }
        macro_steps = 0;
        function = eval((*xs)[0], local);
        args.reserve(xs->size() - 1);
        for (std::size_t i = 1; i < xs->size(); ++i) args.push_back(eval((*xs)[i], local));
        }
        auto fn = resolve_replacement(expect<std::shared_ptr<Function>>(function, "expected function"));
        if (selector) {
            fn = (*selector)(fn, args);
            selector = nullptr;
        }
        while (fn->applies_function || fn->calls_function) {
            minimum(args, fn->applies_function ? 2 : 1);
            auto target = args[0];
            List forwarded;
            if (fn->applies_function) {
                forwarded.assign(args.begin() + 1, args.end() - 1);
                const auto& tail = list(args.back());
                forwarded.insert(forwarded.end(), tail.begin(), tail.end());
            } else forwarded.assign(args.begin() + 1, args.end());
            fn = resolve_replacement(expect<std::shared_ptr<Function>>(target, "expected function"));
            args = std::move(forwarded);
        }
        if (fn->macro || fn->operative) throw Error("transformer cannot be invoked as an ordinary function");
        if (fn->evaluates_in_closure) { arity(args,1); return finish(eval(args[0],*fn->closure)); }
        if (fn->generic) fn = resolve_replacement(dispatch_generic(fn, args, local));
        trace.enter(*fn, current);
        if (fn->evaluates_code) {
            arity(args, 1);
            current = std::move(args[0]);
            code_owner.reset();
            continue;
        }
        if (fn->native && fn->body.empty()) return finish(fn->native(*this, local, args));
        arity(args, fn->params.size());
        for (std::size_t i = 0; i < args.size(); ++i)
            NativePairTraceAccess::validate_declared_argument(args[i],fn->types[i]);
        if (fn->result_type == ":i64") { check_integer = true; last_boolean = false; }
        if (fn->result_type == ":bool") { check_boolean = true; last_boolean = true; }
        if (fn->result_type == ":f64") check_float = true;
        if (fn->native) {
            auto result = fn->native(*this, local, args);
            try {
                return finish(std::move(result));
            } catch (const TypedError&) {
                // A managed body ends in a primitive tail call. Rebuild that
                // frame only if the shared return checks reject the result.
                const auto& body = fn->body.front();
                if (std::holds_alternative<Symbol>(body.data)) {
                    trace.expression(body);
                    throw;
                }
                const auto primitive = fn->closure->get(symbol(car(body)));
                trace.expression(body);
                trace.enter(*std::get<std::shared_ptr<Function>>(primitive.data), body);
                throw;
            }
        }
        if (fn->returned_parameter && !debugger && !validation_fuel_ && !expansion_fuel_) {
            auto& result = args[*fn->returned_parameter];
            const auto* bound_function = std::get_if<std::shared_ptr<Function>>(&result.data);
            if (!has_transformers_ || !bound_function || !(*bound_function)->symbol_macro) {
                trace.expression(fn->body.front());
                return finish(std::move(result));
            }
        }
        scopes.clear();
        auto& next = scopes.push(fn->closure);
        for (std::size_t i = 0; i < args.size(); ++i) next.define(fn->params[i], std::move(args[i]));
        code_owner = std::move(fn);
        current_env = &next;
        if(debugger)debugger->enter(&trace,*code_owner,current,next);
        current = last(code_owner->body, 0, next);
    }
    } catch (const ConditionError& failure) {
        if (failure.owner() == this) throw;
        raise_condition(trace_condition(failure.condition(), true), env);
    } catch (const std::bad_alloc&) {
        throw;
    } catch (const std::exception& failure) {
        raise_runtime_error(failure, env);
    }
}
Value Runtime::invoke(const Value& function, const List& args, Environment& env,
                      const std::shared_ptr<const SourceOrigin>& call_origin) {
    List call;
    call.reserve(args.size() + 1);
    call.push_back(function);
    const bool ordinary_call = std::holds_alternative<std::shared_ptr<Function>>(function.data)
                               && !validation_fuel_ && !expansion_fuel_;
    for (const auto& arg : args) {
        if (ordinary_call && (std::holds_alternative<std::int64_t>(arg.data) || std::holds_alternative<bool>(arg.data)))
            call.push_back(arg);
        else
            call.emplace_back(List{Symbol{"quote"}, arg});
    }
    Value expression(std::move(call));
    if (call_origin) expression.origin = call_origin;
    else if (trace_) expression.origin = trace_->expression_.origin;
    return eval(expression, env);
}
void Runtime::bind_host(const std::string& name, Function::Native native) {
    auto fn = std::make_shared<Function>();
    fn->native = std::move(native);
    fn->debug_name = name;
    functions_.push_back(fn);
    global_->define(name, fn);
}
void Runtime::install_console_bytecode(Environment& destination) {
    install_bytecode_vm(*this,destination,[this, &destination](const std::string& name, Function::Native native) {
        auto fn = std::make_shared<Function>();
        fn->native = std::move(native);
        fn->debug_name = name;
        functions_.push_back(fn);
        destination.define(name, fn);
        return fn;
    });
}
namespace {
void append_text_value(std::string& result,const Value& value) {
    if (const auto* text=std::get_if<Text>(&value.data)) result += *text->storage;
    else result += repr(value);
}
}
Value native_pair::text_plus_values(std::span<const Value> args) {
    // The existing printed form of a symbol is its immutable interned name.
    // Text and Symbol remain separate Value types; only the bytes are shared.
    if (args.size()==1) {
        if (const auto* text=std::get_if<Text>(&args[0].data)) return *text;
        if (const auto* name=std::get_if<Symbol>(&args[0].data)) return Text{*name};
    }
    std::string result;
    for (const auto& value:args) append_text_value(result,value);
    return result;
}
Value native_pair::TextPlusEntry::operator()(Runtime&, Environment&, const List& args) const {
    return text_plus_values(args);
}
Value native_pair::text_plus_pair(const Value& left,const Value& right) {
    std::string result;
    append_text_value(result,left);
    append_text_value(result,right);
    return result;
}
Value native_pair::CollectionEntry::operator()(Runtime& runtime, Environment& env, const List& args) const {
    return type_predicate<AdvancedCollectionRef>(runtime,env,args);
}
bool native_pair::resource_type(LayoutScalar operation,const Value& value) {
    switch (operation) {
    case LayoutScalar::CanvasPredicate: return std::holds_alternative<std::shared_ptr<Canvas>>(value.data);
    case LayoutScalar::WindowPredicate: return std::holds_alternative<std::shared_ptr<GraphicsWindow>>(value.data);
    case LayoutScalar::SocketPredicate: return std::holds_alternative<std::shared_ptr<NetworkSocket>>(value.data);
    default: throw Error("invalid resource type predicate");
    }
}
template<native_pair::LayoutScalar Operation>
Value native_pair::ResourceTypeEntry<Operation>::operator()(Runtime&,Environment&,const List& args) const {
    arity(args,1);
    return resource_type(Operation,args[0]);
}
List native_pair::with_at_values(const List& args) {
    arity(args,3);
    auto values=list(args[0]);
    const auto index=integer(args[1]);
    if (index<0 || static_cast<std::uint64_t>(index)>=values.size()) throw Error("index out of range");
    values[static_cast<std::size_t>(index)]=args[2];
    return values;
}
Value native_pair::WithAtEntry::operator()(Runtime&,Environment&,const List& args) const {
    return with_at_values(args);
}
namespace {
template<class Configure>
Value read_single_text(std::string_view source,Configure configure) {
    Reader reader(source,"<read>");
    configure(reader);
    auto value=reader.next();
    if (!value || reader.next()) throw Error("expected exactly one expression");
    return std::move(*value);
}
}
bool native_pair::safe_literal_read_source(std::string_view source) {
    return std::all_of(source.begin(),source.end(),[](char c) {
        // Numeric atoms and literal list punctuation only. In particular #@ reader
        // dispatch, comments, quote sugar and arbitrary strings cannot appear.
        return (c>='0' && c<='9') || c=='+' || c=='-' || list_opener(c) || list_closer(c)
            || c==' ' || c=='\t' || c=='\r' || c=='\n';
    });
}
Value native_pair::read_literal_syntax(std::string_view source) {
    if (!safe_literal_read_source(source)) throw Error("unsupported native literal read source");
    return read_single_text(source,[](Reader&){});
}
Value NativePairTraceAccess::interpreter_read(Runtime& rt,Environment& env,const List& args) {
    const auto dispatch=[&](const std::string& tag,const Value& value){return rt.read_dispatch(tag,value,env);};
    if (args.empty()) {
        if (rt.isolated_) throw Error("interactive read is not allowed inside parallel branches");
        Reader reader(*rt.input_);
        reader.set_dispatch(dispatch);
        auto value=reader.next();
        if (!value) throw Error("end of input");
        return std::move(*value);
    }
    arity(args,1);
    return read_single_text(*expect<Text>(args[0],"expected string").storage,
                            [&](Reader& reader){reader.set_dispatch(dispatch);});
}
Value native_pair::ReadEntry::operator()(Runtime& rt,Environment& env,const List& args) const {
    return NativePairTraceAccess::interpreter_read(rt,env,args);
}
bool native_pair::function_value(const Value& value) {
    return std::holds_alternative<std::shared_ptr<Function>>(value.data);
}
Value native_pair::syntax_metadata(LiteralMeta operation,const Value& syntax) {
    switch (operation) {
    case LiteralMeta::Location:
    case LiteralMeta::ListLocation: return source_origin(syntax.origin);
    case LiteralMeta::SourceMap:
    case LiteralMeta::ListSourceMap: return syntax_source_map(syntax);
    default: throw Error("invalid syntax metadata accessor");
    }
}
Value native_pair::SyntaxContextEntry::operator()(Runtime& rt,Environment&,const List& args) const {
    arity(args,0);
    return NativePairTraceAccess::current_syntax_context(rt);
}
template<native_pair::LiteralMeta Operation>
Value native_pair::SyntaxEntry<Operation>::operator()(Runtime&,Environment&,const List& args) const {
    using Op=LiteralMeta;
    arity(args,1);
    if constexpr (Operation==Op::SyntaxPredicate) return bool(args[0].origin);
    else if constexpr (Operation==Op::Datum) return syntax_datum(args[0]);
    else if constexpr (Operation==Op::Contextual) return has_lexical_context(args[0]);
    else if constexpr (Operation==Op::Location || Operation==Op::SourceMap)
        return syntax_metadata(Operation,args[0]);
    else {
        static_assert(Operation==Op::FunctionPredicate);
        return function_value(args[0]);
    }
}
template Value native_pair::ResourceTypeEntry<native_pair::LayoutScalar::CanvasPredicate>::operator()(
    Runtime&,Environment&,const List&) const;
Value native_pair::KeepOriginalEntry::operator()(Runtime&,Environment&,const List& args) const {
    arity(args,0);
    return keep_original();
}
Value native_pair::NativeIrEntry::operator()(Runtime&,Environment&,const List& args) const {
    arity(args,1);
    return native_ir(args.front());
}
std::string native_pair::native_ir_assembly(const Value& ir) {
    std::ostringstream output;
    emit_arm64_ir(ir,output);
    return output.str();
}
Value native_pair::NativeEmitIrEntry::operator()(Runtime&,Environment&,const List& args) const {
    arity(args,1);
    return native_ir_assembly(args.front());
}
Value native_pair::FunctionInfoEntry::operator()(Runtime&,Environment&,const List& a) const {
        arity(a,1); auto fn=resolve_replacement(expect<std::shared_ptr<Function>>(a[0],"expected function"));
        List params; for(std::size_t i=0;i<fn->params.size();++i) params.push_back(fn->types[i].empty()?Value(Symbol{fn->params[i]}):Value(List{Symbol{fn->params[i]},Symbol{fn->types[i]}}));
        return List{Symbol{fn->macro?"macro":fn->operative?"operative":fn->generic?"generic":fn->native?"native":"function"},params,fn->result_type,fn->body};
}
Value native_pair::MacroexpandAllEntry::operator()(Runtime& runtime,Environment& env,const List& args) const {
    arity(args,1);
    return runtime.expand(args[0],env,true);
}
Value native_pair::MacroPredicateEntry::operator()(Runtime& runtime,Environment& env,const List& args) const {
    arity(args,1);
    return NativePairTraceAccess::is_macro(runtime,env,symbol(args[0]));
}
Value native_pair::MacroexpandOnceEntry::operator()(Runtime& rt,Environment& env,const List& args) const {
    arity(args,1);
    return NativePairTraceAccess::macroexpand_once(rt,env,args[0]);
}
Value native_pair::MacroexpandEntry::operator()(Runtime& rt,Environment& env,const List& args) const {
    arity(args,1);
    return rt.expand(args[0],env);
}
Value native_pair::MacroFunctionEntry::operator()(Runtime& rt,Environment& env,const List& args) const {
    arity(args,1);
    return NativePairTraceAccess::macro_function(rt,env,args[0]);
}
Value native_pair::MacroTransformEntry::operator()(Runtime& rt,Environment& env,const List& args) const {
    arity(args,2);
    return NativePairTraceAccess::macro_transform(rt,env,args[0],args[1]);
}
Value NativePairTraceAccess::macro_function(Runtime& rt,Environment& env,const Value& name) {
    auto fn=rt.lookup_transformer(symbol(name),env);
    if (!fn || !fn->macro) throw Error("expected macro name");
    return fn;
}
Value NativePairTraceAccess::macro_transform(Runtime& rt,Environment& env,const Value& function,const Value& args) {
    auto fn=expect<std::shared_ptr<Function>>(function,"expected macro");
    if (!fn->macro) throw Error("expected macro");
    return rt.apply_transformer(fn,list(args),env);
}
Value native_pair::WikiTextEntry::operator()(Runtime&,Environment&,const List& args) const {
    arity(args, 1);
    const auto& query = args.front();
    if (!std::holds_alternative<Text>(query.data) && !std::holds_alternative<Symbol>(query.data))
        throw Error("Wiki expects a symbol or a search string");
    // Each calling thread owns a lazy, read-only snapshot of the shipped index.
    thread_local std::unique_ptr<Runtime> wiki;
    if (!wiki) {
        auto engine = std::make_unique<Runtime>();
        std::istringstream library{std::string(wiki_source)};
        engine->execute(library, "lib/wiki.lxs");
        engine->eval(List{Symbol{"%wiki-load!"}, std::string(wiki_entries), std::string(wiki_terms)});
        wiki = std::move(engine);
    }
    auto result = wiki->eval(List{Symbol{"wiki"}, List{Symbol{"quote"}, query}});
    return *std::get<Text>(result.data).storage;
}
Value native_pair::WikiWindowEntry::operator()(Runtime& rt,Environment& env,const List& args) const {
    if (open) return open(rt,env,args);
    arity(args,1);
    throw Error("Graphical Wiki needs a Studio window; use wiki for text");
}
void Runtime::install() {
    auto bind = [this](const std::string& name, Function::Native native) {
        auto fn = std::make_shared<Function>();
        fn->native = std::move(native);
        fn->debug_name = name;
        functions_.push_back(fn);
        global_->define(name, fn);
        return fn;
    };
    bind("<", native_pair::LessEntry{});
    bind("<=", [](Runtime&,Environment&,const List& args)->Value {
        arity(args,2);
        return numeric_less_equal(args[0],args[1]);
    });
    bind(">", native_pair::GreaterEntry{});
    bind(">=", [](Runtime&,Environment&,const List& args)->Value {
        arity(args,2);
        return numeric_greater_equal(args[0],args[1]);
    });
    bind("/", native_pair::DivideEntry{});
    bind("%", native_pair::RemainderEntry{});
    bind("+", native_pair::AddEntry{});
    bind("-", native_pair::SubtractEntry{});
    bind("*", native_pair::MultiplyEntry{});
    bind("wiki", native_pair::WikiTextEntry{});
    bind("g-wiki", native_pair::WikiWindowEntry{});
    bind("random",native_pair::RandomEntry{});
    bind("=", native_pair::NumericEqualEntry{});
    bind("bigint", native_pair::to_bigint_entry);
    bind("bit-and", [](Runtime&, Environment&, const List& a) -> Value { arity(a,2); return integer(a[0]) & integer(a[1]); });
    bind("bit-or", [](Runtime&, Environment&, const List& a) -> Value { arity(a,2); return integer(a[0]) | integer(a[1]); });
    bind("bit-xor", [](Runtime&, Environment&, const List& a) -> Value { arity(a,2); return integer(a[0]) ^ integer(a[1]); });
    bind("bit-not", [](Runtime&, Environment&, const List& a) -> Value { arity(a,1); return ~integer(a[0]); });
    bind("sqrt", native_pair::SqrtEntry{});
    bind("real-pow", native_pair::RealPowEntry{});
    bind("float?", native_pair::FloatEntry{});
    bind("number?", native_pair::NumberEntry{});
    install_conditions(bind);
    bind("integer?", native_pair::IntegerEntry{});
    bind("string?", native_pair::StringEntry{});
    bind("symbol?", native_pair::SymbolEntry{});
    bind("text+", native_pair::TextPlusEntry{});
    bind("bigint?", native_pair::BigIntEntry{});
    bind("boolean?", native_pair::BooleanEntry{});
    bind("unit?", native_pair::UnitEntry{});
    bind("function?",native_pair::SyntaxEntry<native_pair::LiteralMeta::FunctionPredicate>{});
    bind("class?",native_pair::ClassPredicateEntry{});
    bind("object?",native_pair::ObjectPredicateEntry{});
    bind("canvas?", native_pair::ResourceTypeEntry<native_pair::LayoutScalar::CanvasPredicate>{});
    bind("window?", native_pair::ResourceTypeEntry<native_pair::LayoutScalar::WindowPredicate>{});
    bind("socket?", native_pair::ResourceTypeEntry<native_pair::LayoutScalar::SocketPredicate>{});
    bind("collection?", native_pair::CollectionEntry{});
    bind("type-of", native_pair::TypeOfEntry{});
    bind("apply", native_pair::ForwardingEntry<native_pair::ForwardingCall::Apply>{})->applies_function = true;
    bind("funcall", native_pair::ForwardingEntry<native_pair::ForwardingCall::Funcall>{})->calls_function = true;
    install_collections(bind);
    install_pair_compiler(*this);
    bind("read-text-file", native_pair::RuntimeObservationEntry<native_pair::RuntimeObservation::ReadTextFile>{});
    install_device(bind);
    install_network(bind);
    install_objects(bind);
    install_timers(bind);
    for (const auto& alias : std::vector<std::pair<std::string,std::string>>{{"mapcar","map"},{"first","car"},{"rest","cdr"},{"consp","cons?"},{"null","null?"},{"listp","list?"},{"remove-if-not","filter"},{"bool?","boolean?"},{"nil?","null?"},{"pair?","cons?"},{"i64?","integer?"},{"f64?","float?"},{"text?","string?"}})
        global_->define(alias.first, global_->get(alias.second));
    install_graphics(bind);
    bind("not", native_pair::LogicalNotEntry{});
    bind("list", native_pair::list_entry);
    bind("values", native_pair::ValuesEntry{});
    bind("parallel-limit",native_pair::ParallelLimitEntry{});
    bind("value-size", native_pair::RuntimeObservationEntry<native_pair::RuntimeObservation::ValueSize>{});
    bind("worker-id",native_pair::WorkerIdEntry{});
    bind("parallel-stats",native_pair::ParallelStatsEntry{});
    bind("pool-stats",native_pair::PoolStatsEntry{});
    bind("at", native_pair::AtEntry{});
    bind("with-at", native_pair::WithAtEntry{});
    bind("collect",native_pair::CollectEntry{});
    bind("heap-scopes",native_pair::HeapScopesEntry{});
    bind("read",native_pair::ReadEntry{});
    // Give the LAXIS evaluator its own dispatch while reusing the physical
    // reader and source spans. Never consult this Runtime's reader registry.
    bind("%guest-read",[](Runtime& rt,Environment& env,const List& args)->Value {
        if (args.empty() || args.size()>2) throw Error("incorrect argument count");
        (void)expect<std::shared_ptr<Function>>(args[0],"expected reader callback");
        const auto dispatch=[&](const std::string& tag,const Value& operand) {
            auto result=rt.invoke(args[0],List{Text{tag},operand},env);
            if (operand.origin) {
                auto origin=*operand.origin;
                origin.transformer="#@"+tag;
                origin.previous=operand.origin;
                result.origin=std::make_shared<SourceOrigin>(std::move(origin));
            }
            return result;
        };
        if (args.size()==2)
            return read_single_text(*expect<Text>(args[1],"expected string").storage,
                [&](Reader& reader){reader.set_dispatch(dispatch);});
        if (rt.isolated_) throw Error("interactive read is not allowed inside parallel branches");
        Reader reader(*rt.input_);
        reader.set_dispatch(dispatch);
        auto result=reader.next();
        if (!result) throw Error("end of input");
        return std::move(*result);
    });
    // Branch source is passed as inert data to the LAXIS evaluator. The host
    // provides the existing bounded scheduler and lexically isolated values.
    bind("%guest-parallel",[](Runtime& rt,Environment& env,const List& args)->Value {
        arity(args,2);
        (void)expect<std::shared_ptr<Function>>(args[0],"expected guest branch callback");
        if (rt.validation_fuel_ || rt.expansion_fuel_)
            throw Error("parallel execution unavailable during compile-time or candidate validation");
        return rt.guest_parallel(args[0],list(args[1]),env);
    });
    // Host values carry stable annotation and participate in the existing
    // tracing heap. Only the LAXIS evaluator owns lexical resolution.
    bind("%guest-syntax-scope",[](Runtime& rt,Environment&,const List& args)->Value {
        arity(args,1);
        (void)expect<ObjectRef>(args[0],"expected guest syntax owner");
        auto scope=std::make_shared<Function>();
        scope->native=GuestSyntaxScopeMarker{};
        scope->closure=&rt.scope(nullptr); // Never grants a host binding.
        scope->closure->active=false;
        scope->body={args[0]}; // Traced owner, not an opaque native capture.
        rt.functions_.push_back(scope);
        return scope;
    });
    bind("%guest-syntax-tag",[](Runtime&,Environment&,const List& args)->Value {
        arity(args,2);
        auto result=args[0];
        (void)expect<Symbol>(result,"expected syntax identifier");
        const auto& tag=expect<std::shared_ptr<Function>>(args[1],"expected guest syntax scope");
        if (!tag || !tag->native.target<GuestSyntaxScopeMarker>())
            throw Error("expected guest syntax scope");
        std::get<Symbol>(result.data).lexical_context=tag;
        return result;
    });
    bind("%guest-syntax-owner",[](Runtime&,Environment&,const List& args)->Value {
        arity(args,1);
        const auto& id=expect<Symbol>(args[0],"expected syntax identifier");
        const auto& tag=id.lexical_context;
        if (!tag || !tag->native.target<GuestSyntaxScopeMarker>() || tag->body.size()!=1) return Nil{};
        return tag->body[0];
    });
    bind("%guest-syntax-origin",[](Runtime&,Environment&,const List& args)->Value {
        arity(args,2);
        auto result=args[0];
        result.origin=args[1].origin;
        return result;
    });
    bind("%guest-native-ir",[](Runtime& rt,Environment&,const List& args)->Value {
        arity(args,2);
        const auto emit=expect<bool>(args[0],"expected native IR operation flag");
        if (rt.isolated_ || rt.validation_fuel_ || rt.expansion_fuel_)
            throw Error("independent native IR unavailable in isolated or compile-time execution");
#ifdef LAXIS_PORT_AOT
        return laxis::aot::compiler_ir_value(emit,args[1]);
#else
        (void)emit;
        throw Error("independent native IR unavailable on this host");
#endif
    });
    bind("%wiki-read-data",native_pair::WikiReadDataEntry{});
    bind("syntax->datum",native_pair::SyntaxEntry<native_pair::LiteralMeta::Datum>{});
    bind("syntax-contextual?",native_pair::SyntaxEntry<native_pair::LiteralMeta::Contextual>{});
    bind("syntax-map",native_pair::SyntaxEntry<native_pair::LiteralMeta::SourceMap>{});
    bind("syntax-location",native_pair::SyntaxEntry<native_pair::LiteralMeta::Location>{});
    bind("syntax?",native_pair::SyntaxEntry<native_pair::LiteralMeta::SyntaxPredicate>{});
    bind("native-ir", native_pair::NativeIrEntry{});
    bind("native-emit-ir", native_pair::NativeEmitIrEntry{});
    bind("macroexpand-1", native_pair::MacroexpandOnceEntry{});
    bind("macroexpand", native_pair::MacroexpandEntry{});
    bind("macroexpand-all",native_pair::MacroexpandAllEntry{});
    bind("macro?", native_pair::MacroPredicateEntry{});
    bind("macro-function", native_pair::MacroFunctionEntry{});
    bind("macro-transform", native_pair::MacroTransformEntry{});
    bind("keep-original",native_pair::KeepOriginalEntry{});
    bind("syntax-context",native_pair::SyntaxContextEntry{});
    bind("function-info",native_pair::FunctionInfoEntry{});
    bind("reload-functions",native_pair::CheckedHostPrimitive{"reload-functions", [](Runtime& rt, Environment&, const List& a) -> Value {
        arity(a,1);if(rt.isolated_)throw Error("reload unavailable in isolated execution");
        auto entries=list(a[0]);
        std::unordered_set<Function*> targets;
        List receipt;
        auto ordinary=[&](const std::shared_ptr<Function>& fn){return (!fn->native ||
            is_verified_pair_callable(*resolve_replacement(fn),*rt.global_)) && !fn->generic && !fn->macro && !fn->operative && !fn->evaluates_in_closure;};
        for(const auto& entry:entries) {
            auto pair=list(entry);arity(pair,2);
            auto target=expect<std::shared_ptr<Function>>(pair[0],"expected reload target");
            auto candidate=expect<std::shared_ptr<Function>>(pair[1],"expected reload candidate");
            if(!ordinary(target)||!ordinary(candidate)||candidate->replacement||target==candidate||!targets.insert(target.get()).second)throw Error("invalid reload target or candidate");
            if(target->params.size()!=candidate->params.size()||target->types!=candidate->types||target->result_type!=candidate->result_type)throw Error("reload signature mismatch");
            receipt.push_back(List{target,target->replacement?Value(target->replacement):Value(Nil{}),candidate});
        }
        for(const auto& entry:receipt)if(targets.contains(std::get<std::shared_ptr<Function>>(list(entry)[2].data).get()))throw Error("reload candidates cannot also be targets");
        for(const auto& entry:receipt){auto values=list(entry);std::get<std::shared_ptr<Function>>(values[0].data)->replacement=std::get<std::shared_ptr<Function>>(values[2].data);}
        return receipt;
    }});
    bind("rollback-functions",native_pair::CheckedHostPrimitive{"rollback-functions", [](Runtime& rt, Environment&, const List& a) -> Value {
        arity(a,1);if(rt.isolated_)throw Error("rollback unavailable in isolated execution");
        auto receipt=list(a[0]);std::unordered_set<Function*> targets;
        for(const auto& entry:receipt) {
            auto xs=list(entry);arity(xs,3);
            auto target=expect<std::shared_ptr<Function>>(xs[0],"expected rollback target");
            auto candidate=expect<std::shared_ptr<Function>>(xs[2],"expected rollback candidate");
            if(target->replacement!=candidate||!targets.insert(target.get()).second)throw Error("stale rollback receipt");
            if(!std::holds_alternative<Nil>(xs[1].data)) {
                auto previous=expect<std::shared_ptr<Function>>(xs[1],"expected previous function");
                if(previous==target||previous->replacement||(previous->native && !is_verified_pair_callable(*previous,*rt.global_))||previous->generic||previous->macro||previous->operative||previous->evaluates_in_closure||previous->params.size()!=target->params.size()||previous->types!=target->types||previous->result_type!=target->result_type)throw Error("invalid previous function");
            }
        }
        for(const auto& entry:receipt) {
            auto xs=list(entry);if(auto previous=std::get_if<std::shared_ptr<Function>>(&xs[1].data);previous&&targets.contains(previous->get()))throw Error("invalid rollback dependency");
        }
        for(const auto& entry:receipt){auto xs=list(entry);auto target=std::get<std::shared_ptr<Function>>(xs[0].data);target->replacement=std::holds_alternative<Nil>(xs[1].data)?nullptr:std::get<std::shared_ptr<Function>>(xs[1].data);}
        return true;
    }});
    bind("class-info",native_pair::ObjectInfoEntry{});
    bind("gensym",native_pair::GensymEntry{});
    bind("eval",native_pair::EvalEntry{})->evaluates_code = true;
    bind("print", native_pair::RuntimeObservationEntry<native_pair::RuntimeObservation::Print>{});
    bind("assert-equal", native_pair::RuntimeObservationEntry<native_pair::RuntimeObservation::AssertEqual>{});
}
Value Runtime::execute(std::istream& source,const std::string& name) {
    Reader reader(source,name);configure_reader(reader);
    Value result;
    while (auto form = reader.next()) result = eval(*form);
    return result;
}
void Runtime::repl() {
    if (!input_ || !output_) throw Error("interactive I/O unavailable on this runtime");
    Reader reader(*input_);configure_reader(reader);
    while (true) {
        *output_ << "lisp> " << std::flush;
        std::optional<Value> form;
        try { form = reader.next(); }
        catch (const Error& e) { *output_ << "error: " << e.what() << '\n'; if (!*input_) return; input_->ignore(std::numeric_limits<std::streamsize>::max(), '\n'); continue; }
        if (!form) return;
        try { auto result = eval(*form); *output_ << repr(result) << '\n'; }
        catch (const Error& e) { *output_ << "error: " << e.what() << '\n'; }
    }
}
}

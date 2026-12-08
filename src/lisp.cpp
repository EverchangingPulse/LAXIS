#include "bytecode_vm.hpp"
#include "lisp.hpp"
#include "native-activation.hpp"
#include "native-pair-trace.hpp"
#include "native-pair-bindings.hpp"
#include "unicode.hpp"
#include "stdlib_bootstrap.hpp"
#include "wiki_bootstrap.hpp"
#include <algorithm>
#include <bit>
#include <charconv>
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
bool delimiter(int ch) {
    return ch == EOF || std::isspace(static_cast<unsigned char>(ch)) || ch == '(' || ch == ')' || ch == '\'' || ch == '`' || ch == ',' || ch == '"' || ch == ';';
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
std::int64_t integer(const Value& value) { re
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
    if (auto p = std::get_if<Text>(&v.data)) return quoted(*p->sto) {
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
            auto it = std::find(function->
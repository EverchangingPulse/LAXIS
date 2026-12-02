#include "bytecode_vm.hpp"
#include "lisp.hpp"
#include "unicode.hpp"
#include "stdlib_bootstrap.hpp"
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
std::string value_type_name(const Value& value) {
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
void minimum(const List& xs, std::size_t n) {
    if (xs.size() < n) throw Error("too few arguments");
}
bool delimiter(int ch) {
    return ch == EOF || std::isspace(static_cast<unsigned char>(ch)) || ch == '(' || ch == ')' || ch == '\'' || ch == '`' || ch == ',' || ch == '"' || ch == ';';
}
struct DepthGuard {
    unsigned& depth;
    explicit DepthGuard(unsigned& d) : depth(d) {
        if (depth >= 256) throw Error("evaluation depth limit exceeded");
        ++depth;
    }
    ~DepthGuard() { --depth; }
};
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
    if (ch == ')') throw Error("unexpected )");
    if (ch == '\'') return List{Symbol{"quote"}, form(depth + 1)};
    if (ch == '`') return List{Symbol{"quasiquote"}, form(depth + 1)};
    if (ch == ',') {
        const bool splice = peek() == '@';
        if (splice) take();
        return List{Symbol{splice ? "unquote-splicing" : "unquote"}, form(depth + 1)};
    }
    if (ch == '(') {
        List items;
        while (true) {
            skip();
            if (peek() == ')') { take(); return items; }
            if (peek() == EOF) throw Error("unclosed list");
            auto item = form(depth + 1);
            if (auto dot = std::get_if<Symbol>(&item.data); dot && dot->name() == ".") {
                if (items.empty()) throw Error("dot requires a preceding item");
                auto tail = form(depth + 1);
                if (auto s = std::get_if<Symbol>(&tail.data); s && s->name() == ".") throw Error("invalid dotted tail");
                skip();
                if (take() != ')') throw Error("expected closing parenthesis after dotted tail");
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
    module_base_=&scope(nullptr);module_base_->bindings=global_->bindings;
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
    for (auto* frame = &env; frame; frame = frame->parent) frame->captured = true;
    function->closure = &env;
    functions_.push_back(function);
    return function;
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
Value Runtime::eval(const Value& form, Environment& env) {
    TraceScope trace(*this);
    trace.expression(form);
    DepthGuard guard(depth_);
    ScopeChain scopes(*this);
    Environment* current_env = &env;
    Value current = form;
    std::shared_ptr<Function> code_owner;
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
        if (validation_fuel_) {if(*validation_fuel_==0) throw Error("candidate evaluation budget exhausted");--*validation_fuel_;}
        if (expansion_fuel_) {if(*expansion_fuel_==0) throw Error("compile-time evaluation budget exhausted");--*expansion_fuel_;}
        auto& local = *current_env;
        if (auto s = std::get_if<Symbol>(&current.data)) {
            if(has_transformers_ && macro_binding(current,local)) {
                if(++macro_steps>128)throw Error("macro expansion limit exceeded");
                current=expand_once(current,local);continue;
            }
            return finish((s->lexical_context?*s->lexical_context->closure:local).get(s->name()));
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
            if (name == "defmacro" || name == "defreader") {
                minimum(*xs, 4);
                auto key = symbol((*xs)[1]);
                if(name=="defreader") key="%reader:"+key;
                has_transformers_ = true;
                auto value=make_function((*xs)[2], *xs, 3, local, true);
                auto fn = expect<std::shared_ptr<Function>>(value,"expected transformer");
                fn->definition_origin = current.origin;
                fn->debug_name = key;
                return finish(local.define(key,value));
            }
            if (name == "macro") {
                minimum(*xs,3);has_transformers_=true;
                return finish(make_function((*xs)[1],*xs,2,local,true));
            }
            if (name == "defsymbol") {
                arity(*xs,3);has_transformers_=true;
                List body{Value(List{Symbol{"quote"},(*xs)[2]})};
                auto value=make_function(Nil{},body,0,local,true);
                expect<std::shared_ptr<Function>>(value,"expected transformer")->symbol_macro=true;
                return finish(local.define(symbol((*xs)[1]),value));
            }
            if (name == "defsetter" || name == "defcompiler-macro") {
                minimum(*xs,4);has_transformers_=true;
                auto key=std::string(name=="defsetter"?"%setter:":"%compiler-macro:")+symbol((*xs)[1]);
                return finish(local.define(key,make_function((*xs)[2],*xs,3,local,true)));
            }
            if (name == "defphase-module") return finish(define_phase_module(*xs,local));
            if (name == "import-phase") return finish(import_phase(*xs,local));
            if (name == "compile-time") return finish(sequence(*xs,1,local));
            if (name == "with-syntax-context") {
                minimum(*xs, 3);
                auto context=eval((*xs)[1],local);
                auto& nested=scopes.push(&local);
                nested.define("%syntax-context",context);
                current=last(*xs,2,nested);current_env=&nested;continue;
            }
            if (name == "defoperative") {
                minimum(*xs, 5);
                auto value=make_function((*xs)[2], *xs, 4, local, true);
                auto fn=expect<std::shared_ptr<Function>>(value,"expected transformer");
                fn->macro=false; fn->operative=true; fn->caller_parameter=symbol((*xs)[3]);
                fn->debug_name=symbol((*xs)[1]); fn->definition_origin=current.origin;
                if (std::find(fn->params.begin(),fn->params.end(),fn->caller_parameter)!=fn->params.end() || fn->rest_parameter==fn->caller_parameter) throw Error("duplicate operative evaluator parameter");
                has_transformers_=true;
                return finish(local.define(symbol((*xs)[1]), value));
            }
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
        auto function = eval((*xs)[0], local);
        List args;
        args.reserve(xs->size() - 1);
        for (std::size_t i = 1; i < xs->size(); ++i) args.push_back(eval((*xs)[i], local));
        auto fn = resolve_replacement(expect<std::shared_ptr<Function>>(function, "expected function"));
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
        if (fn->native) return finish(fn->native(*this, local, args));
        arity(args, fn->params.size());
        for (std::size_t i = 0; i < args.size(); ++i) {
            if (fn->types[i] == ":i64") integer(args[i]);
            if (fn->types[i] == ":bool") expect<bool>(args[i], "expected Boolean argument");
            if (fn->types[i] == ":f64") expect<double>(args[i], "expected f64 argument");
        }
        if (fn->result_type == ":i64") { check_integer = true; last_boolean = false; }
        if (fn->result_type == ":bool") { check_boolean = true; last_boolean = true; }
        if (fn->result_type == ":f64") check_float = true;
        scopes.clear();
        auto& next = scopes.push(fn->closure);
        for (std::size_t i = 0; i < args.size(); ++i) next.define(fn->params[i], std::move(args[i]));
        code_owner = std::move(fn);
        current_env = &next;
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
Value Runtime::invoke(const Value& function, const List& args, Environment& env) {
    List call;
    call.reserve(args.size() + 1);
    call.push_back(function);
    for (const auto& arg : args) call.emplace_back(List{Symbol{"quote"}, arg});
    Value expression(call);
    if (trace_) expression.origin = trace_->expression_.origin;
    return eval(expression, env);
}
void Runtime::bind_host(const std::string& name, Function::Native native) {
    auto fn = std::make_shared<Function>();
    fn->native = std::move(native);
    fn->debug_name = name;
    functions_.push_back(fn);
    global_->define(name, fn);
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
    for (char op : std::string("+-*/%<>")) {
        bind(std::string(1, op), [op](Runtime&, Environment&, const List& args) -> Value {
            arity(args, 2); return numeric_binary(op, args[0], args[1]);
        });
    }
    bind("=", [](Runtime&, Environment&, const List& a) -> Value { arity(a, 2); return numeric_equal(a[0], a[1]); });
    bind("bigint", [](Runtime&, Environment&, const List& a) -> Value {
        arity(a, 1);
        if (auto p = std::get_if<Text>(&a[0].data)) return parse_big(*p->storage);
        if (auto p = std::get_if<BigInt>(&a[0].data)) return *p;
        return parse_big(std::to_string(integer(a[0])));
    });
    bind("bit-and", [](Runtime&, Environment&, const List& a) -> Value { arity(a,2); return integer(a[0]) & integer(a[1]); });
    bind("bit-or", [](Runtime&, Environment&, const List& a) -> Value { arity(a,2); return integer(a[0]) | integer(a[1]); });
    bind("bit-xor", [](Runtime&, Environment&, const List& a) -> Value { arity(a,2); return integer(a[0]) ^ integer(a[1]); });
    bind("bit-not", [](Runtime&, Environment&, const List& a) -> Value { arity(a,1); return ~integer(a[0]); });
    bind("sqrt", [](Runtime&, Environment&, const List& a) -> Value { arity(a,1);auto x=std::holds_alternative<double>(a[0].data)?std::get<double>(a[0].data):static_cast<double>(integer(a[0]));if(x<0)throw Error("sqrt domain error");return std::sqrt(x); });
    bind("real-pow", [](Runtime&, Environment&, const List& a) -> Value { arity(a,2);auto real=[](const Value& v){return std::holds_alternative<double>(v.data)?std::get<double>(v.data):static_cast<double>(integer(v));};auto r=std::pow(real(a[0]),real(a[1]));if(!std::isfinite(r))throw Error("power domain or range error");return r; });
    bind("float?", type_predicate<double>);
    bind("number?", [](Runtime&, Environment&, const List& a) -> Value { arity(a,1); return numeric(a[0]); });
    install_conditions(bind);
    bind("integer?", type_predicate<std::int64_t>);
    bind("string?", type_predicate<Text>);
    bind("symbol?", type_predicate<Symbol>);
    bind("text+", [](Runtime&, Environment&, const List& a) -> Value { std::string s; for(const auto& v:a)if(auto p=std::get_if<Text>(&v.data))s+=*p->storage;else s+=repr(v);return s; });
    bind("bigint?", type_predicate<BigInt>);
    bind("boolean?", type_predicate<bool>);
    bind("unit?", type_predicate<Unit>);
    bind("function?", type_predicate<std::shared_ptr<Function>>);
    bind("class?", type_predicate<ClassRef>);
    bind("object?", type_predicate<ObjectRef>);
    bind("canvas?", type_predicate<std::shared_ptr<Canvas>>);
    bind("window?", type_predicate<std::shared_ptr<GraphicsWindow>>);
    bind("socket?", type_predicate<std::shared_ptr<NetworkSocket>>);
    bind("collection?", type_predicate<AdvancedCollectionRef>);
    bind("type-of", [](Runtime&, Environment&, const List& args) -> Value {
        arity(args, 1); return Symbol{value_type_name(args[0])};
    });
    bind("apply", [](Runtime&, Environment&, const List&) -> Value { throw Error("invalid apply dispatch"); })->applies_function = true;
    bind("funcall", [](Runtime&, Environment&, const List&) -> Value { throw Error("invalid funcall dispatch"); })->calls_function = true;
    install_collections(bind);
    install_bytecode_vm(bind);
    bind("read-text-file", [](Runtime& rt, Environment&, const List& a) -> Value {
        arity(a, 1);
        if (rt.isolated_ || rt.module_syntax_phase_) throw Error("file reading unavailable in isolated or module syntax execution");
        if (!rt.text_reader_) throw Error("file reading unavailable on this host");
        return rt.text_reader_(*expect<Text>(a[0], "expected file path").storage);
    });
    install_device(bind);
    install_network(bind);
    install_objects(bind);
    install_timers(bind);
    for (const auto& alias : std::vector<std::pair<std::string,std::string>>{{"mapcar","map"},{"first","car"},{"rest","cdr"},{"consp","cons?"},{"null","null?"},{"listp","list?"},{"remove-if-not","filter"},{"bool?","boolean?"},{"nil?","null?"},{"pair?","cons?"},{"i64?","integer?"},{"f64?","float?"},{"text?","string?"}})
        global_->define(alias.first, global_->get(alias.second));
    install_graphics(bind);
    bind("not", [](Runtime&, Environment&, const List& a) -> Value { arity(a, 1); return !truth(a[0]); });
    bind("list", [](Runtime&, Environment&, const List& a) -> Value { return a; });
    bind("values", [](Runtime&, Environment&, const List& a) -> Value { return a; });
    bind("parallel-limit", [](Runtime& rt, Environment&, const List& a) -> Value {
        if (a.empty()) return static_cast<std::int64_t>(rt.parallel_->limit);
        arity(a, 1);
        if (rt.isolated_) throw Error("cannot change parallel limit inside a branch");
        auto n = integer(a[0]);
        if (n < 1 || n > 32) throw Error("parallel limit must be between 1 and 32");
        rt.parallel_->configure(static_cast<unsigned>(n));
        return n;
    });
    bind("value-size", [](Runtime&, Environment&, const List& a) -> Value { arity(a, 0); return static_cast<std::int64_t>(sizeof(Value)); });
    bind("worker-id", [](Runtime&, Environment&, const List& a) -> Value {
        arity(a, 0);
        static std::atomic<std::int64_t> next{0};
        thread_local const auto id = ++next;
        return id;
    });
    bind("parallel-stats", [](Runtime& rt, Environment&, const List& a) -> Value {
        arity(a, 0);
        return List{static_cast<std::int64_t>(rt.parallel_->limit), static_cast<std::int64_t>(rt.parallel_->peak.load()), rt.parallel_->spawned.load()};
    });
    bind("pool-stats", [](Runtime& rt, Environment&, const List& a) -> Value {
        arity(a, 0);
        return List{static_cast<std::int64_t>(rt.parallel_->pool ? rt.parallel_->limit - 1 : 0), rt.parallel_->steals.load()};
    });
    bind("at", [](Runtime&, Environment&, const List& a) -> Value {
        arity(a, 2);
        auto index = std::get_if<std::int64_t>(&a[1].data);
        const Value* found = nullptr;
        const Value* next = &a[0];
        std::uint64_t position = 0;
        while (auto pair = std::get_if<Pair>(&next->data)) {
            if (index && *index >= 0 && position == static_cast<std::uint64_t>(*index)) found = &(*pair)->head;
            ++position;
            next = &(*pair)->tail;
        }
        if (!std::holds_alternative<Nil>(next->data)) throw Error("expected proper list");
        auto i = integer(a[1]);
        if (i < 0 || !found) throw Error("index out of range");
        return *found;
    });
    bind("with-at", [](Runtime&, Environment&, const List& a) -> Value {
        arity(a, 3); auto xs = list(a[0]); auto i = integer(a[1]);
        if (i < 0 || std::uint64_t(i) >= xs.size()) throw Error("index out of range");
        xs[static_cast<std::size_t>(i)] = a[2]; return xs;
    });
    bind("collect", [](Runtime& rt, Environment&, const List& a) -> Value {
        arity(a, 0); return static_cast<std::int64_t>(rt.collect());
    });
    bind("heap-scopes", [](Runtime& rt, Environment&, const List& a) -> Value {
        arity(a, 0); return static_cast<std::int64_t>(rt.scope_count());
    });
    bind("read", [](Runtime& rt, Environment& env, const List& a) -> Value {
        if (a.empty()) {
            if (rt.isolated_) throw Error("interactive read is not allowed inside parallel branches");
            Reader reader(*rt.input_);reader.set_dispatch([&](const std::string& tag,const Value& v){return rt.read_dispatch(tag,v,env);});auto v=reader.next();
            if (!v) throw Error("end of input");
            return *v;
        }
        arity(a, 1);
        Reader reader(*expect<Text>(a[0], "expected string").storage,"<read>");reader.set_dispatch([&](const std::string& tag,const Value& v){return rt.read_dispatch(tag,v,env);});
        auto value=reader.next();if(!value || reader.next())throw Error("expected exactly one expression");return *value;
    });
    bind("syntax->datum", [](Runtime&,Environment&,const List& a)->Value{arity(a,1);return syntax_datum(a[0]);});
    bind("syntax-contextual?", [](Runtime&,Environment&,const List& a)->Value{arity(a,1);return has_lexical_context(a[0]);});
    bind("syntax-map", [](Runtime&,Environment&,const List& a)->Value{arity(a,1);return syntax_source_map(a[0]);});
    bind("syntax-location", [](Runtime&,Environment&,const List& a)->Value{arity(a,1);return source_origin(a[0].origin);});
    bind("syntax?", [](Runtime&,Environment&,const List& a)->Value{arity(a,1);return bool(a[0].origin);});
    bind("native-ir", [](Runtime&,Environment&,const List& a)->Value{arity(a,1);return native_ir(a[0]);});
    bind("native-emit-ir", [](Runtime&,Environment&,const List& a)->Value{arity(a,1);std::ostringstream out;emit_arm64_ir(a[0],out);return out.str();});
    bind("macroexpand-1", [](Runtime& rt, Environment& env, const List& a) -> Value { arity(a,1); auto fn=rt.macro_binding(a[0],env); return fn && fn->macro ? rt.expand_once(a[0],env) : a[0]; });
    bind("macroexpand", [](Runtime& rt, Environment& env, const List& a) -> Value { arity(a,1); return rt.expand(a[0],env); });
    bind("macroexpand-all", [](Runtime& rt, Environment& env, const List& a) -> Value { arity(a,1); return rt.expand(a[0],env,true); });
    bind("macro?", [](Runtime& rt, Environment& env, const List& a) -> Value { arity(a,1); auto fn=rt.lookup_transformer(symbol(a[0]),env); return fn && fn->macro; });
    bind("macro-function", [](Runtime& rt, Environment& env, const List& a) -> Value {
        arity(a,1);auto fn=rt.lookup_transformer(symbol(a[0]),env);
        if(!fn || !fn->macro)throw Error("expected macro name");return fn;
    });
    bind("macro-transform", [](Runtime& rt, Environment& env, const List& a) -> Value {
        arity(a,2);auto fn=expect<std::shared_ptr<Function>>(a[0],"expected macro");
        if(!fn->macro)throw Error("expected macro");return rt.apply_transformer(fn,list(a[1]),env);
    });
    bind("keep-original", [](Runtime&, Environment&, const List& a) -> Value {arity(a,0);return Symbol{":keep-original"};});
    bind("syntax-context", [](Runtime& rt, Environment&, const List& a) -> Value {
        arity(a,0); return rt.expansion_contexts_.empty()?Value(Nil{}):rt.expansion_contexts_.back();
    });
    bind("function-info", [](Runtime&, Environment&, const List& a) -> Value {
        arity(a,1); auto fn=resolve_replacement(expect<std::shared_ptr<Function>>(a[0],"expected function"));
        List params; for(std::size_t i=0;i<fn->params.size();++i) params.push_back(fn->types[i].empty()?Value(Symbol{fn->params[i]}):Value(List{Symbol{fn->params[i]},Symbol{fn->types[i]}}));
        return List{Symbol{fn->macro?"macro":fn->operative?"operative":fn->generic?"generic":fn->native?"native":"function"},params,fn->result_type,fn->body};
    });
    bind("reload-functions", [](Runtime& rt, Environment&, const List& a) -> Value {
        arity(a,1);if(rt.isolated_)throw Error("reload unavailable in isolated execution");
        auto entries=list(a[0]);
        std::unordered_set<Function*> targets;
        List receipt;
        auto ordinary=[](const std::shared_ptr<Function>& fn){return !fn->native && !fn->generic && !fn->macro && !fn->operative && !fn->evaluates_in_closure;};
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
    });
    bind("rollback-functions", [](Runtime& rt, Environment&, const List& a) -> Value {
        arity(a,1);if(rt.isolated_)throw Error("rollback unavailable in isolated execution");
        auto receipt=list(a[0]);std::unordered_set<Function*> targets;
        for(const auto& entry:receipt) {
            auto xs=list(entry);arity(xs,3);
            auto target=expect<std::shared_ptr<Function>>(xs[0],"expected rollback target");
            auto candidate=expect<std::shared_ptr<Function>>(xs[2],"expected rollback candidate");
            if(target->replacement!=candidate||!targets.insert(target.get()).second)throw Error("stale rollback receipt");
            if(!std::holds_alternative<Nil>(xs[1].data)) {
                auto previous=expect<std::shared_ptr<Function>>(xs[1],"expected previous function");
                if(previous==target||previous->replacement||previous->native||previous->generic||previous->macro||previous->operative||previous->evaluates_in_closure||previous->params.size()!=target->params.size()||previous->types!=target->types||previous->result_type!=target->result_type)throw Error("invalid previous function");
            }
        }
        for(const auto& entry:receipt) {
            auto xs=list(entry);if(auto previous=std::get_if<std::shared_ptr<Function>>(&xs[1].data);previous&&targets.contains(previous->get()))throw Error("invalid rollback dependency");
        }
        for(const auto& entry:receipt){auto xs=list(entry);auto target=std::get<std::shared_ptr<Function>>(xs[0].data);target->replacement=std::holds_alternative<Nil>(xs[1].data)?nullptr:std::get<std::shared_ptr<Function>>(xs[1].data);}
        return true;
    });
    bind("class-info", [](Runtime&, Environment&, const List& a) -> Value {
        arity(a,1); auto cls=expect<ClassRef>(a[0],"expected class"); List slots;
        for(const auto& name:cls->slots)slots.emplace_back(Symbol{name});
        return List{Symbol{cls->name},cls->parent?Value(Symbol{cls->parent->name}):Value(Nil{}),slots};
    });
    bind("gensym", [](Runtime&, Environment&, const List& a) -> Value { arity(a,0); static std::atomic<std::uint64_t> next{0}; return Symbol{"%generated-" + std::to_string(++next)}; });
    bind("eval", [](Runtime& rt, Environment& env, const List& a) -> Value { arity(a, 1); return rt.eval(a[0], env); })->evaluates_code = true;
    bind("print", [](Runtime& rt, Environment&, const List& a) -> Value { arity(a, 1); if (rt.isolated_) throw Error("print is not allowed inside parallel branches"); *rt.output_ << repr(a[0]) << '\n'; return a[0]; });
    bind("assert-equal", [](Runtime&, Environment&, const List& a) -> Value {
        arity(a, 2); if (!(a[0] == a[1])) throw TypedError(":assertion-error", "assertion failed: expected " + repr(a[0]) + ", got " + repr(a[1]), List{Symbol{"expected"}, a[0], Symbol{"actual"}, a[1]}); return true;
    });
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

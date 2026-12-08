#include "native-studio-layout-renderer.hpp"
#include "lisp.hpp"
#include "native-activation.hpp"
#include "native-pair-bindings.hpp"
#include "managed-sink.hpp"
#include "managed-frame.hpp"
#include "native-local-assignment.hpp"
#include "native-iterator-plan.hpp"
#include "native-iterator.hpp"
#include "native-pending-plan.hpp"
#include "native-forward-guard.hpp"
#include "native-private-forward-import.hpp"
#include "native-text-join.hpp"
#include "native-lexical-loop.hpp"
#include "native-lexical-control.hpp"
#include "artifact.hpp"
#ifdef LAXIS_PORT_AOT
#include "native-studio-alien-dispatch.hpp"
#include "native-studio-memory-report.hpp"
#endif
#include "stdlib_bootstrap.hpp"
#include <sstream>
#include <bit>
#include <bitset>
#include <algorithm>

namespace lisp {
namespace {
enum class Type { I64, Bool };
enum class Op { Constant, Argument, Add, Sub, Mul, Div, Mod, BitAnd, BitOr, BitXor, BitNot, Less, Greater, Equal, If, TailCall, Local, Let };
constexpr std::size_t max_lexical_slots = 64;
struct Node {
    Op op;
    Type type;
    std::int64_t value = 0;
    std::vector<Node> children;
    std::shared_ptr<const SourceOrigin> operator_origin{};
};
Type parse_type(const Value& value) {
    const auto& name = symbol(value);
    if (name == ":i64") return Type::I64;
    if (name == ":bool") return Type::Bool;
    throw Error("unsupported native type: " + name);
}
template<bool Debug = false>
class Lowerer {
    std::unordered_map<std::string, Node> arguments_;
    std::unordered_map<std::string, Node> locals_;
    std::size_t local_depth_ = 0;
    std::string function_name_;
    std::vector<Type> parameter_types_;
    Type return_type_ = Type::I64;
    Node body(const List& forms, std::size_t first, bool tail) const {
        if (forms.size() == first + 1) return expression(forms[first], tail);
        std::vector<Node> children;
        children.reserve(forms.size() - first);
        for (std::size_t i = first; i < forms.size(); ++i)
            children.push_back(expression(forms[i], tail && i + 1 == forms.size()));
        const auto type = children.back().type;
        return {Op::Let, type, 0, std::move(children)};
    }
public:
    Node expression(const Value& value, bool tail = false) const {
        if (auto n = std::get_if<std::int64_t>(&value.data)) return {Op::Constant, Type::I64, *n, {}};
        if (auto b = std::get_if<bool>(&value.data)) return {Op::Constant, Type::Bool, *b, {}};
        if (auto s = std::get_if<Symbol>(&value.data)) {
            if (auto it = locals_.find(s->name()); it != locals_.end()) return it->second;
            if (auto it = arguments_.find(s->name()); it != arguments_.end()) return it->second;
            throw Error("unbound native symbol: " + s->name());
        }
        const auto& xs = list(value);
        if (xs.empty()) throw Error("empty native expression");
        if (std::holds_alternative<Pair>(xs[0].data)) {
            const auto fn = list(xs[0]);
            if (fn.size() < 3 || fn.front() != Value(Symbol{"fn"})
                || !function_name_.empty() || local_depth_ != 0)
                throw Error("native application requires a closed literal fn");
            const auto parameters = list(fn[1]);
            if (parameters.size() != xs.size() - 1)
                throw Error("native literal fn arity mismatch");
            const auto* annotation = std::get_if<Symbol>(&fn[2].data);
            if (annotation && annotation->name().starts_with(":"))
                throw Error("native literal fn does not accept a return annotation");
            std::vector<std::string> names;
            List bindings;
            for (std::size_t i = 0; i < parameters.size(); ++i) {
                const auto& name = symbol(parameters[i]);
                if (name.starts_with("&") || std::find(names.begin(), names.end(), name) != names.end())
                    throw Error("native literal fn requires distinct fixed parameters");
                names.push_back(name);
                bindings.push_back(List{parameters[i], xs[i + 1]});
            }
            List lowered{Symbol{"let"}, bindings};
            lowered.insert(lowered.end(), fn.begin() + 2, fn.end());
            return expression(lowered, tail);
        }
        const auto& op = symbol(xs[0]);
        if (op == "let" || op == "do") {
            const bool lexical = op == "let";
            const std::size_t body_start = lexical ? 2 : 1;
            if (xs.size() <= body_start) throw Error("native lexical body requires an expression");
            List bindings = lexical ? list(xs[1]) : List{};
            if (bindings.size() > max_lexical_slots - local_depth_)
                throw Error("native lexical slot limit exceeded");
            Lowerer nested = *this;
            nested.local_depth_ += bindings.size();
            std::vector<std::pair<std::string, Type>> names;
            std::vector<Node> children;
            // Reserve all slots before lowering initializers, but only expose the outer scope.
            for (const auto& binding : bindings) {
                const auto pair = list(binding);
                if (pair.size() != 2) throw Error("native let binding requires name and initializer");
                auto init = nested.expression(pair[1]);
                names.emplace_back(symbol(pair[0]), init.type);
                children.push_back(std::move(init));
            }
            for (std::size_t i = 0; i < names.size(); ++i)
                nested.locals_.insert_or_assign(names[i].first, Node{
                    Op::Local, names[i].second, static_cast<std::int64_t>(local_depth_ + i), {}});
            for (std::size_t i = body_start; i < xs.size(); ++i)
                children.push_back(nested.expression(xs[i], tail && i + 1 == xs.size()));
            const auto type = children.back().type;
            return {Op::Let, type, static_cast<std::int64_t>(bindings.size()), std::move(children)};
        }
        if (op == "cond") {
            if (xs.size() < 2) throw Error("native cond requires a final else clause");
            auto final = list(xs.back());
            if (final.size() < 2 || !std::holds_alternative<Symbol>(final[0].data) || symbol(final[0]) != "else")
                throw Error("native cond requires a final else clause with a body");
            auto result = body(final, 1, tail);
            for (std::size_t i = xs.size() - 1; i > 1; --i) {
                auto clause = list(xs[i - 1]);
                if (clause.size() < 2) throw Error("native cond requires clauses with a test and body");
                if (std::holds_alternative<Symbol>(clause[0].data) && symbol(clause[0]) == "else")
                    throw Error("cond else must be the final clause");
                auto test = std::holds_alternative<Nil>(clause[0].data) ? Node{Op::Constant, Type::Bool, 0, {}} : expression(clause[0]);
                auto branch = body(clause, 1, tail);
                if (branch.type != result.type) throw Error("native conditional type mismatch");
                auto type = result.type;
                result = Node{Op::If, type, 0, {std::move(test), std::move(branch), std::move(result)}};
                if constexpr (Debug) result.operator_origin = xs[i - 1].origin;
            }
            return result;
        }
        if (op == "if") {
            if (xs.size() != 4) throw Error("invalid native conditional");
            auto c = std::holds_alternative<Nil>(xs[1].data) ? Node{Op::Constant, Type::Bool, 0, {}} : expression(xs[1]);
            auto a = expression(xs[2], tail); auto b = expression(xs[3], tail);
            if (a.type != b.type) throw Error("native conditional type mismatch");
            Node result{Op::If, a.type, 0, {std::move(c), std::move(a), std::move(b)}};
            if constexpr (Debug) result.operator_origin = xs[0].origin;
            return result;
        }
        if (!function_name_.empty() && op == function_name_) {
            if (arguments_.contains(op) || locals_.contains(op)) throw Error("native binding shadows function name");
            if (!tail) throw Error("native recursive call is not in tail position");
            if (xs.size() != parameter_types_.size() + 1) throw Error("native recursive call argument count mismatch");
            std::vector<Node> args;
            for (std::size_t i = 0; i < parameter_types_.size(); ++i) {
                auto arg = expression(xs[i + 1]);
                if (arg.type != parameter_types_[i]) throw Error("native recursive argument type mismatch");
                args.push_back(std::move(arg));
            }
            return {Op::TailCall, return_type_, 0, std::move(args)};
        }
        if (locals_.contains(op)) throw Error("native operator is shadowed by a local: " + op);
        if (arguments_.contains(op)) throw Error("native operator is shadowed by a parameter: " + op);
        const bool detects_nil = op == "null?" || op == "nil?" || op == "null";
        const bool detects_pair = op == "cons?" || op == "pair?" || op == "consp";
        const bool detects_integer = op == "integer?" || op == "i64?";
        const bool detects_number = op == "number?";
        const bool detects_float = op == "float?" || op == "f64?";
        const bool detects_bigint = op == "bigint?";
        const bool detects_list = op == "list?" || op == "listp";
        const bool detects_symbol = op == "symbol?";
        const bool detects_text = op == "string?" || op == "text?";
        if (detects_number || detects_float || detects_bigint || detects_integer || op == "boolean?" || op == "bool?" || detects_nil || detects_pair || detects_list || detects_symbol || detects_text) {
            if (xs.size() != 2) throw Error("native " + op + " requires one operand");
            if (std::holds_alternative<Nil>(xs[1].data))
                return {Op::Constant, Type::Bool, detects_nil || detects_list, {}};
            if (detects_text && std::holds_alternative<Text>(xs[1].data))
                return {Op::Constant, Type::Bool, 1, {}};
            if (detects_number || detects_float || detects_bigint) {
                if (numeric(xs[1]))
                    return {Op::Constant, Type::Bool, detects_number || (detects_float ? std::holds_alternative<double>(xs[1].data)
                                                                         : std::holds_alternative<BigInt>(xs[1].data)), {}};
                if (std::holds_alternative<Text>(xs[1].data)) return {Op::Constant, Type::Bool, 0, {}};
            }
            if (detects_pair || detects_list || detects_symbol || detects_text || detects_number || detects_float || detects_bigint) {
                if (auto pair = std::get_if<Pair>(&xs[1].data)) {
                    const auto* head = std::get_if<Symbol>(&(*pair)->head.data);
                    const auto* arg = std::get_if<Pair>(&(*pair)->tail.data);
                    if (head && head->name() == "quote" && arg && std::holds_alternative<Nil>((*arg)->tail.data)) {
                        const auto& datum = (*arg)->head;
                        const bool matches = detects_number ? numeric(datum)
                            : detects_float ? std::holds_alternative<double>(datum.data)
                            : detects_bigint ? std::holds_alternative<BigInt>(datum.data)
                            : detects_list ? is_list(datum)
                            : detects_symbol ? std::holds_alternative<Symbol>(datum.data)
                            : detects_text ? std::holds_alternative<Text>(datum.data)
                                           : std::holds_alternative<Pair>(datum.data);
                        return {Op::Constant, Type::Bool, matches, {}};
                    }
                }
            }
            auto operand = expression(xs[1]);
            const auto target = (detects_integer || detects_number) ? Type::I64 : Type::Bool;
            const bool scalar_match = !detects_nil && !detects_pair && !detects_list && !detects_symbol && !detects_text && !detects_float && !detects_bigint
                && operand.type == target;
            auto result = Node{Op::Constant, Type::Bool, scalar_match, {}};
            if (operand.op == Op::Constant || operand.op == Op::Argument || operand.op == Op::Local)
                return result;
            return {Op::Let, Type::Bool, 0, {std::move(operand), std::move(result)}};
        }
        if (op == "not") {
            if (xs.size() != 2) throw Error("native not requires one operand");
            auto test = std::holds_alternative<Nil>(xs[1].data)
                ? Node{Op::Constant, Type::Bool, 0, {}}
                : expression(xs[1]);
            auto fail = Node{Op::Constant, Type::Bool, 0, {}};
            auto pass = Node{Op::Constant, Type::Bool, 1, {}};
            return {Op::If, Type::Bool, 0, {std::move(test), std::move(fail), std::move(pass)}, xs[0].origin};
        }
        if (op == "bit-not") {
            if (xs.size() != 2) throw Error("native bit-not requires one operand");
            auto operand = expression(xs[1]);
            if (operand.type != Type::I64) throw Error("native operand type mismatch");
            return {Op::BitNot, Type::I64, 0, {std::move(operand)}, xs[0].origin};
        }
        if (xs.size() != 3) throw Error("native backend requires binary expressions");
        auto a = expression(xs[1]); auto b = expression(xs[2]);
        if (a.type != b.type || (op != "=" && a.type != Type::I64)) throw Error("native operand type mismatch");
        Op code; Type type = Type::I64;
        if (op == "+") code = Op::Add;
        else if (op == "-") code = Op::Sub;
        else if (op == "*") code = Op::Mul;
        else if ((op == "/" || op == "%") && function_name_.empty()) {
            const bool division = op == "/";
            if (locals_.contains(op))
                throw Error(division ? "shadowed native division operator" : "shadowed native remainder operator");
            if (b.op != Op::Constant || b.value == 0)
                throw Error(division ? "scalar native division requires a statically nonzero integer divisor"
                                     : "scalar native remainder requires a statically nonzero integer divisor");
            code = division ? Op::Div : Op::Mod;
        }
        else if (op == "bit-and") code = Op::BitAnd;
        else if (op == "bit-or") code = Op::BitOr;
        else if (op == "bit-xor") code = Op::BitXor;
        else if (op == "<") { code = Op::Less; type = Type::Bool; }
        else if (op == ">") { code = Op::Greater; type = Type::Bool; }
        else if (op == "=") { code = Op::Equal; type = Type::Bool; }
        else throw Error("unsupported native operation: " + op);
        return {code, type, 0, {std::move(a), std::move(b)}, xs[0].origin};
    }
    Node function(const List& xs) {
        if (xs.size() < 5) throw Error("native defn requires typed parameters, return type and a body");
        function_name_ = symbol(xs[1]);
        for (const auto* reserved : {"+", "-", "*", "bit-and", "bit-or", "bit-xor", "bit-not", "not", "integer?", "i64?", "number?", "float?", "f64?", "bigint?", "boolean?", "bool?", "null?", "nil?", "null", "cons?", "pair?", "consp", "list?", "listp", "symbol?", "string?", "text?", "/", "<", ">", "=", "if", "cond", "do", "quote", "def", "set", "fn", "defn", "let", "loop", "let-values", "parallel"}) {
            if (function_name_ == reserved) throw Error("reserved native function name");
        }
        return_type_ = parse_type(xs[3]);
        const auto& params = list(xs[2]);
        if (params.size() > 8) throw Error("native backend supports at most eight parameters");
        for (std::size_t i = 0; i < params.size(); ++i) {
            const auto& p = list(params[i]);
            if (p.size() != 2) throw Error("native parameter requires name and type");
            auto type = parse_type(p[1]);
            if (!arguments_.emplace(symbol(p[0]), Node{Op::Argument, type, static_cast<std::int64_t>(i), {}}).second) throw Error("duplicate native parameter");
            parameter_types_.push_back(type);
        }
        auto result = body(xs, 4, true);
        if (result.type != return_type_) throw Error("native return type mismatch");
        return result;
    }
    std::size_t arity() const { return arguments_.size(); }
};
Node optimize(Node n) {
    for (auto& child : n.children) child = optimize(std::move(child));
    if (n.op == Op::If && n.children[0].type == Type::I64) return std::move(n.children[1]);
    if (n.op == Op::If && n.children[0].op == Op::Constant) return std::move(n.children[n.children[0].value ? 1 : 2]);
    if (n.op == Op::BitNot && n.children[0].op == Op::Constant)
        return {Op::Constant, Type::I64, ~n.children[0].value, {}};
    if (n.op == Op::TailCall || n.op == Op::Let || n.children.size() != 2) return n;
    auto& a = n.children[0]; auto& b = n.children[1];
    if (a.op == Op::Constant && b.op == Op::Constant) {
        std::int64_t result;
        switch (n.op) {
            case Op::Add: result = add(a.value,b.value); break;
            case Op::Sub: result = sub(a.value,b.value); break;
            case Op::Mul: result = mul(a.value,b.value); break;
            case Op::Div: result = integer(numeric_binary('/', a.value, b.value)); break;
            case Op::Mod: result = integer(numeric_binary('%', a.value, b.value)); break;
            case Op::BitOr: result = a.value | b.value; break;
            case Op::BitXor: result = a.value ^ b.value; break;
            case Op::BitAnd: result = a.value & b.value; break;
            case Op::Less: result = a.value < b.value; break;
            case Op::Greater: result = a.value > b.value; break;
            case Op::Equal: result = a.value == b.value; break;
            default: return n;
        }
        return {Op::Constant,n.type,result,{}};
    }
    if (n.op == Op::Add && b.op == Op::Constant && b.value == 0) return std::move(a);
    if (n.op == Op::Sub && b.op == Op::Cons.children) child = optimize(std::move(child));
    if (n.op == Op::If && n.children[0].type == Type::I64) return std::move(n.children[1]);
    if (n.op == Op::If && n.children[0].op == Op::Constant) return std::move(n.children[n.children[0].value ? 1 : 2]);
    if (n.op == Op::BitNot && n.children[0].op == Op::Constant)
        return {Op::Constant, Type::I64, ~n.children[0].value, {}};
    if (n.op == Op::TailCall || n.op == Op::Let || n.children.size() != 2) return n;
    auto& a = n.children[0]; auto& b = n.children[1];
    if (a.op == Op::Constant && b.op == Op::Constant) {
        std::int64_t result;
        switch (n.op) {
            case Op::Add: result = add(a.value,b.value); break;
            case Op::Sub: result = sub(a.value,b.value); break;
            case Op::Mul: result = mul(a.value,b.value); break;
            case Op::Div: result = integer(numeric_binary('/', a.value, b.value)); break;
            case Op::Mod: result = integer(numeric_binary('%', a.value, b.value)); break;
            case Op::BitOr: result = a.value | b.value; break;
            case Op::BitXor: result = a.value ^ b.value; break;
            case Op::BitAnd: result = a.value & b.value; break;
            case Op::Less: result = a.value < b.value; break;
            case Op::Greater: result = a.value > b.value; break;
            case Op::Equal: result = a.value == b.value; break;
            default: return n;
        }
        return {Op::Constant,n.type,result,{}};
    }
    if (n.op == Op::Add && b.op == Op::Constant && b.value == 0) return std::move(a);
    if (n.op == Op::Sub && b.op == Op::Constant && b.value == 0) return std::move(a);
    if ((n.op == Op::Mul || n.op == Op::Div) && b.op == Op::Constant && b.value == 1) return std::move(a);
    return n;
}
std::size_t lexical_frame_slots(const Node& node, std::size_t depth=0) {
    if (node.op == Op::Let) depth += static_cast<std::size_t>(node.value);
    auto peak = depth;
    for (const auto& child : node.children) peak = std::max(peak, lexical_frame_slots(child, depth));
    return peak;
}
class Arm64Emitter {
    std::ostream& out_;
    unsigned label_ = 0;
    std::size_t local_depth_ = 0;
    void constant(std::int64_t n, const char* target = "x0") {
        auto bits = static_cast<std::uint64_t>(n);
        out_ << "    movz " << target << ", #" << (bits & 65535) << '\n';
        for (unsigned shift = 16; shift < 64; shift += 16) {
            auto part = (bits >> shift) & 65535;
            if (part) out_ << "    movk " << target << ", #" << part << ", lsl #" << shift << '\n';
        }
    }
    void binary(Op op, const std::string& a, const std::string& b) {
        if (op == Op::BitXor) {
            out_ << "    eor x0, " << a << ", " << b << '\n';
        } else if (op == Op::BitOr) {
            out_ << "    orr x0, " << a << ", " << b << '\n';
        } else if (op == Op::BitAnd) {
            out_ << "    and x0, " << a << ", " << b << '\n';
        } else if (op == Op::Add || op == Op::Sub || op == Op::Mul) {
            out_ << "    " << (op == Op::Add ? "add" : op == Op::Sub ? "sub" : "mul") << " x0, " << a << ", " << b << '\n';
        } else {
            out_ << "    cmp " << a << ", " << b << "\n    cset x0, " << (op == Op::Less ? "lt" : op == Op::Greater ? "gt" : "eq") << '\n';
        }
    }
    static bool has_tail_call(const Node& n) {
        if (n.op == Op::TailCall) return true;
        for (const auto& child : n.children) if (has_tail_call(child)) return true;
        return false;
    }
    void tail_call(const Node& n) {
        // x9-x16 hold the old parameters until every new argument has been evaluated.
        // Stage the first seven results in x2-x8. The final result is already in x0.
        const auto count = n.children.size();
        for (std::size_t i = 0; i < count; ++i) {
            expression(n.children[i]);
            if (i + 1 < count) out_ << "    mov x" << i + 2 << ", x0\n";
        }
        for (std::size_t i = 0; i < count; ++i) {
            const auto source = i + 1 == count ? 0 : i + 2;
            out_ << "    mov x" << i + 9 << ", x" << source << '\n';
        }
        out_ << "    b .Ltail_entry\n";
    }
    void expression(const Node& n) {
        if (n.op == Op::TailCall) { tail_call(n); return; }
        if (n.op == Op::Constant) { constant(n.value); return; }
        if (n.op == Op::Argument) { out_ << "    mov x0, x" << n.value + 9 << '\n'; return; }
        if (n.op == Op::Local) {
            out_ << "    ldr x0, [x17, #" << 8 * n.value << "]\n";
            return;
        }
        if (n.op == Op::Let) {
            const auto first = local_depth_;
            local_depth_ += static_cast<std::size_t>(n.value);
            for (std::size_t i = 0; i < n.children.size(); ++i) {
                expression(n.children[i]);
                if (i < static_cast<std::size_t>(n.value))
                    out_ << "    str x0, [x17, #" << 8 * (first + i) << "]\n";
            }
            local_depth_ = first;
            return;
        }
        if (n.op == Op::If) {
            auto id = label_++;
            expression(n.children[0]);
            out_ << "    cbz x0, .Lelse" << id << '\n';
            expression(n.children[1]);
            out_ << "    b .Lend" << id << "\n.Lelse" << id << ":\n";
            expression(n.children[2]);
            out_ << ".Lend" << id << ":\n";
            return;
        }
        if (n.op == Op::BitNot) {
            expression(n.children[0]);
            out_ << "    mvn x0, x0\n";
            return;
        }
        const auto& rhs = n.children[1];
        if (n.op == Op::Div || n.op == Op::Mod) {
            expression(n.children[0]);
            if (n.op == Op::Mod && (rhs.value == 1 || rhs.value == -1))
                constant(0);
            else if (rhs.value == -1)
                out_ << "    neg x0, x0\n";
            else {
                // A proven constant divisor needs no exceptional branch or stack temporary.
                constant(rhs.value, "x1");
                if (n.op == Op::Div)
                    out_ << "    sdiv x0, x0, x1\n";
                else
                    out_ << "    sdiv x2, x0, x1\n    msub x0, x2, x1, x0\n";
            }
            return;
        }
        if (rhs.op == Op::Constant && rhs.value >= 0 && rhs.value <= 4095 && n.op != Op::Mul && n.op != Op::BitAnd && n.op != Op::BitOr && n.op != Op::BitXor) {
            expression(n.children[0]);
            if (n.op == Op::Add || n.op == Op::Sub) out_ << "    " << (n.op == Op::Add ? "add" : "sub") << " x0, x0, #" << rhs.value << '\n';
            else out_ << "    cmp x0, #" << rhs.value << "\n    cset x0, " << (n.op == Op::Less ? "lt" : n.op == Op::Greater ? "gt" : "eq") << '\n';
            return;
        }
        if (rhs.op == Op::Argument) {
            expression(n.children[0]);
            binary(n.op, "x0", "x" + std::to_string(rhs.value + 9));
            return;
        }
        const auto& lhs = n.children[0];
        if (lhs.op == Op::Argument) {
            expression(rhs);
            binary(n.op, "x" + std::to_string(lhs.value + 9), "x0");
            return;
        }
        expression(n.children[0]);
        out_ << "    str x0, [sp, #-16]!\n";
        expression(n.children[1]);
        out_ << "    ldr x1, [sp], #16\n";
        binary(n.op, "x1", "x0");
    }
public:
    explicit Arm64Emitter(std::ostream& out) : out_(out) {}
    void emit(const Node& n, std::size_t arity) {
        if (n.op == Op::BitNot && n.children[0].op == Op::Argument) {
            out_ << "    mvn x0, x" << n.children[0].value << '\n';
            return;
        }
        if (n.op != Op::If && n.op != Op::TailCall && n.op != Op::Let && n.children.size() == 2 && n.children[0].op == Op::Argument && n.children[1].op == Op::Argument) {
            binary(n.op, "x" + std::to_string(n.children[0].value), "x" + std::to_string(n.children[1].value));
            return;
        }
        const auto frame_bytes = ((lexical_frame_slots(n) + 1) / 2) * 16;
        if (frame_bytes) out_ << "    sub sp, sp, #" << frame_bytes << "\n    mov x17, sp\n";
        for (std::size_t i = 0; i < arity; ++i) out_ << "    mov x" << i + 9 << ", x" << i << '\n';
        if (has_tail_call(n)) out_ << ".Ltail_entry:\n";
        expression(n);
        if (frame_bytes) out_ << "    add sp, sp, #" << frame_bytes << '\n';
    }
};
const char* op_name(Op op) {
    switch(op) {
        case Op::Constant:return "constant";case Op::Argument:return "argument";
        case Op::Add:return "+";case Op::Sub:return "-";case Op::Mul:return "*";case Op::Div:return "/";case Op::Mod:return "%";case Op::BitAnd:return "bit-and";case Op::BitOr:return "bit-or";case Op::BitXor:return "bit-xor";case Op::BitNot:return "bit-not";
        case Op::Less:return "<";case Op::Greater:return ">";case Op::Equal:return "=";
        case Op::If:return "if";case Op::TailCall:return "tail-call";
        case Op::Local:return "local";case Op::Let:return   return Symbol{locals[payload]};
    }
    if (op == "let") {
        if (payload < 0 || static_cast<std::size_t>(payload) >= children.size()
                || static_cast<std::size_t>(payload) > max_lexical_slots - locals.size())
            throw Error("invalid native IR let");
        const auto count = static_cast<std::size_t>(payload);
        auto reserved = locals;
        reserved.resize(locals.size() + count);
        auto visible = reserved;
        List bindings;
        for (std::size_t i = 0; i < count; ++i) {
            auto local = "__native_lexical_" + std::to_string(locals.size() + i);
            auto clashes = [&] {
                if (name == Value(Symbol{local})) return true;
                for (const auto& param : params) {
                    const auto fields = list(param);
                    if (!fields.empty() && fields[0] == Value(Symbol{local})) return true;
                }
                return std::find(visible.begin(), visible.end(), local) != visible.end();
            };
            while (clashes()) local += '_';
            visible[locals.size() + i] = local;
            bindings.push_back(List{Symbol{local}, ir_expression(children[i], params, name, depth+1, reserved)});
        }
        List expression{Symbol{"let"}, bindings};
        for (std::size_t i = count; i < children.size(); ++i)
            expression.push_back(ir_expression(children[i], params, name, depth+1, visible));
        return expression;
    }
    if(payload!=0)throw Error("invalid native IR payload");
    if(op=="bit-not" && (type!=Type::I64 || children.size()!=1))
        throw Error("invalid native IR bit-not");
    if(op!="tail-call" && op!="if" && op!="+" && op!="-" && op!="*" && op!="/" && op!="%" && op!="bit-and" && op!="bit-or" && op!="bit-xor" && op!="bit-not" && op!="<" && op!=">" && op!="=")throw Error("invalid native IR operation");
    if(op=="tail-call" && std::holds_alternative<Nil>(name.data))throw Error("tail call requires function");
    List expression{op=="tail-call"?name:fields[0]};
    for(auto& child:children)expression.push_back(ir_expression(child,params,name,depth+1,locals));
    return expression;
}

// Hosted entries take a managed invocation frame instead of scalar x0-x7.
// Both source entry points use the same validated Lisp IR and emitter.
constexpr unsigned managed_slot_limit = 64;
using laxis::native::PairThunk;
using native_pair::Primitive;
struct ManagedPairOp {
    std::string_view name;
    Primitive binding;
    PairThunk thunk;
    constexpr unsigned arity() const { return (thunk==PairThunk::Cons || thunk==PairThunk::IdentityEqual || thunk==PairThunk::NumericEqual || thunk==PairThunk::Less || thunk==PairThunk::Greater || thunk==PairThunk::Divide || thunk==PairThunk::Remainder || thunk==PairThunk::Add || thunk==PairThunk::Subtract || thunk==PairThunk::Multiply || thunk==PairThunk::RealPow) ? 2 : 1; }
    constexpr bool indexed_operands() const { return thunk==PairThunk::List || thunk==PairThunk::Append; }
    constexpr bool accepts(unsigned n) const {
        return indexed_operands() ? n<=managed_slot_limit : n==arity();
    }
    constexpr bool reserved_parameter() const {
        return binding==Primitive::Cons || binding==Primitive::Car || binding==Primitive::Cdr;
    }
};
// The name controls the binding guard, the thunk controls native execution.
constexpr ManagedPairOp pair_ops[]{
    {"cons", Primitive::Cons, PairThunk::Cons},
    {"car", Primitive::Car, PairThunk::Car},
    {"cdr", Primitive::Cdr, PairThunk::Cdr},
    {"first", Primitive::First, PairThunk::Car},
    {"rest", Primitive::Rest, PairThunk::Cdr},
    {"list", Primitive::List, PairThunk::List},
    {"list?", Primitive::IsList, PairThunk::IsList},
    {"cons?", Primitive::IsCons, PairThunk::IsCons},
    {"length", Primitive::Length, PairThunk::Length},
    {"reverse", Primitive::Reverse, PairThunk::Reverse},
    {"append", Primitive::Append, PairThunk::Append},
    {"eq?", Primitive::IdentityEqual, PairThunk::IdentityEqual},
    {"bigint", Primitive::ToBigInt, PairThunk::ToBigInt},
    {"string?", Primitive::IsString, PairThunk::IsString},
    {"bigint?", Primitive::IsBigInt, PairThunk::IsBigInt},
    {"symbol?", Primitive::IsSymbol, PairThunk::IsSymbol},
    {"number?", Primitive::IsNumber, PairThunk::IsNumber},
    {"float?", Primitive::IsFloat, PairThunk::IsFloat},
    {"integer?", Primitive::IsInteger, PairThunk::IsInteger},
    {"boolean?", Primitive::IsBoolean, PairThunk::IsBoolean},
    {"not", Primitive::LogicalNot, PairThunk::LogicalNot},
    {"null?", Primitive::IsNull, PairThunk::IsNull},
    {"=", Primitive::NumericEqual, PairThunk::NumericEqual},
    {"<", Primitive::Less, PairThunk::Less},
    {">", Primitive::Greater, PairThunk::Greater},
    {"/", Primitive::Divide, PairThunk::Divide},
    {"%", Primitive::Remainder, PairThunk::Remainder},
    {"+", Primitive::Add, PairThunk::Add},
    {"-", Primitive::Subtract, PairThunk::Subtract},
    {"*", Primitive::Multiply, PairThunk::Multiply},
    {"sqrt", Primitive::Sqrt, PairThunk::Sqrt},
    {"real-pow", Primitive::RealPow, PairThunk::RealPow}
};
const ManagedPairOp* pair_operation(const Value& op) {
    if (const auto* key=std::get_if<Symbol>(&op.data))
        for (const auto& candidate:pair_ops)
            if (candidate.name==key->name()) return &candidate;
    return nullptr;
}
bool managed_if(const List& form) {
    return form.size()==4 && form.front()==Value(Symbol{"if"});
}
bool managed_cond(const List& form) {
    if (form.size()<2 || form.front()!=Value(Symbol{"cond"})) return false;
    return std::all_of(form.begin()+1,form.end(),[](const auto& value) {
        if (!is_list(value)) return false;
        const auto clause=list(value);
        return clause.size()==2 && clause.front()!=Value(Symbol{"else"});
    }) && list(form.back()).front()==Value(true);
}
constexpr unsigned managed_lexical_limit=8;
struct ManagedLexicalLet {
    List names;
    List initializers;
    Value body;
};
std::optional<ManagedLexicalLet> managed_lexical_let(const List& form, bool ordinary_scope=false) {
    if (form.size()!=3 || form.front()!=Value(Symbol{"let"})) return std::nullopt;
    const auto bindings=list(form[1]);
    if (ordinary_scope ? bindings.size()>managed_slot_limit :
        (bindings.empty() || bindings.size()>managed_lexical_limit)) return std::nullopt;
    ManagedLexicalLet result{{},{},form[2]};
    for (const auto& pair:bindings) {
        const auto binding=list(pair);
        if (binding.size()!=2 || !std::holds_alternative<Symbol>(binding.front().data)) return std::nullopt;
        result.names.push_back(binding[0]);
        result.initializers.push_back(binding[1]);
    }
    return result;
}
template<bool Lowered>
bool conditional_lexical_scope(const List& form) {
    if constexpr (Lowered) {
        if (form.size()==4 && (form.front()==Value(Symbol{"let"}) || form.front()==Value(Symbol{"let-parallel"})))
            return true;
    } else if (managed_lexical_let(form)) return true;
    if (!managed_if(form)) return false;
    const auto contains=[](const Value& branch) {
        return std::holds_alternative<Pair>(branch.data) && conditional_lexical_scope<Lowered>(list(branch));
    };
    return contains(form[2]) || contains(form[3]);
}
bool managed_pair_root(const List& form) {
    return !form.empty() && pair_operation(form.front());
}
bool managed_literal(const Value& value, bool quoted) {
    if (const auto* text=std::get_if<Text>(&value.data)) {
        if (text->storage->size()>laxis::native::managed_payload_limit) throw Error("managed native payload size limit");
        return true;
    }
    return std::holds_alternative<Nil>(value.data) || std::holds_alternative<bool>(value.data)
        || std::holds_alternative<std::int64_t>(value.data)
        || (quoted && std::holds_alternative<Symbol>(value.data));
}
bool managed_scalar_type(const Value& value) {
    return value == Value(Symbol{":i64"}) || value == Value(Symbol{":bool"})
        || value == Value(Symbol{":f64"});
}
std::vector<std::string> managed_params(const Value& value) {
    std::vector<std::string> params;
    for(const auto& item:list(value)) {
        auto parameter=item;
        if(std::holds_alternative<Pair>(item.data)) {
            const auto typed=list(item);
            if(typed.size()!=2 || !managed_scalar_type(typed[1]))
                throw Error("invalid managed native parameter type");
            parameter=typed.front();
        }
        const auto* param=std::get_if<Symbol>(&parameter.data);
        const auto* reserved=pair_operation(parameter);
        if(!param || (reserved && reserved->reserved_parameter()) || param->name().starts_with("&") ||
           std::find(params.begin(),params.end(),param->name())!=params.end())
            throw Error("invalid or shadowing managed native parameter");
        if(params.size()==managed_slot_limit) throw Error("managed native slot limit exceeded");
        params.push_back(param->name());
    }
    return params;
}
bool literal_at_call(const List& form) {
    return form.size()==3 && form[0]==Value(Symbol{"at"}) && std::holds_alternative<Symbol>(form[1].data)
        && std::holds_alternative<std::int64_t>(form[2].data);
}
bool managed_arithmetic_call(const List& form) {
    if (form.size()!=3) return false;
    const auto* op=pair_operation(form[0]);
    if (!op) return false;
    return op->thunk==PairThunk::Add || op->thunk==PairThunk::Subtract || op->thunk==PairThunk::Multiply
        || op->thunk==PairThunk::Divide || op->thunk==PairThunk::Remainder;
}
bool contains_managed_arithmetic_at(const Value& body) {
    if (!std::holds_alternative<Pair>(body.data) || !is_list(body)) return false;
    const auto call=list(body);
    if (!managed_arithmetic_call(call)) return false;
    for (auto i:{1u,2u}) {
        const auto& operand=call[i];
        if (!std::holds_alternative<Pair>(operand.data) || !is_list(operand)) continue;
        if (literal_at_call(list(operand)) || contains_managed_arithmetic_at(operand)) return true;
    }
    return false;
}
const List named_text_map(const List& outer) {
    if (outer.size()!=2 || outer.front()!=Value(Symbol{"codepoints->text"}) || !is_list(outer[1])) return {};
    const auto mapped=list(outer[1]);
    if (mapped.size()!=3 || mapped.front()!=Value(Symbol{"map"}) ||
        !std::holds_alternative<Symbol>(mapped[1].data) || !is_list(mapped[2])) return {};
    const auto decoded=list(mapped[2]);
    if (decoded.size()!=2 || decoded.front()!=Value(Symbol{"text->codepoints"}) ||
        !std::holds_alternative<Symbol>(decoded[1].data)) return {};
    return {mapped[1],decoded[1]};
}
bool text_map_bindings(std::string_view self,const Value& callback,const std::vector<std::string>& params) {
    const auto* name=std::get_if<Symbol>(&callback.data);
    if (!name || name->lexical_context || name->name()==self) return false;
    for (const auto& operation:{"codepoints->text","map","text->codepoints"}) {
        if (self==operation || name->name()==operation ||
            std::find(params.begin(),params.end(),operation)!=params.end()) return false;
    }
    return std::find(params.begin(),params.end(),name->name())==params.end();
}
std::optional<native_pair::SortedSetOperation> named_sorted_set_operator(const Value& name) {
    using Op=native_pair::SortedSetOperation;
    if (name==Value(Symbol{"sorted-set-contains?"})) return Op::Contains;
    if (name==Value(Symbol{"sorted-set-add"})) return Op::Add;
    return {};
}
std::optional<unsigned> dictionary_key_accessor(const Value& op) {
    if (op==Value(Symbol{"car"})) return 0u;
    if (op==Value(Symbol{"cdr"})) return 1u;
    return {};
}
bool managed_dictionary_key_accessor(const Value& key) {
    if (!std::holds_alternative<Pair>(key.data) || !is_list(key)) return false;
    const auto parts=list(key);
    return parts.size()==2 && dictionary_key_accessor(parts[0]) &&
        std::holds_alternative<Symbol>(parts[1].data);
}
bool named_dictionary_get_call(const List& form) {
    return (form.size()==3 || form.size()==4) && form.front()==Value(Symbol{"dictionary-get"}) &&
        std::holds_alternative<Symbol>(form[1].data) &&
        (std::holds_alternative<Symbol>(form[2].data) || managed_dictionary_key_accessor(form[2])) &&
        (form.size()==3 || std::holds_alternative<Symbol>(form[3].data) || std::holds_alternative<Nil>(form[3].data));
}
bool named_dictionary_contains_call(const List& form) {
    return form.size()==3 && form.front()==Value(Symbol{"dictionary-contains?"}) &&
        std::holds_alternative<Symbol>(form[1].data) && std::holds_alternative<Symbol>(form[2].data);
}
bool named_dictionary_lookup_call(const List& form) {
    return named_dictionary_get_call(form) || named_dictionary_contains_call(form);
}
bool standalone_callable_name(const Value& value);
bool dictionary_map_pairs(const Value& body,std::string_view parameter) {
    if (!std::holds_alternative<Pair>(body.data) || !is_list(body)) return false;
    const auto outer=list(body);
    if (outer.size()!=2 || outer[0]!=Value(Symbol{"dictionary-from-pairs"}) || !is_list(outer[1])) return false;
    const auto map=list(outer[1]);
    if (map.size()!=3 || map[0]!=Value(Symbol{"map"}) || map[2]!=Value(Symbol{std::string(parameter)}) ||
        !is_list(map[1])) return false;
    const auto lambda=list(map[1]);
    if (lambda.size()!=3 || lambda[0]!=Value(Symbol{"fn"}) || !is_list(lambda[1]) || !is_list(lambda[2])) return false;
    const auto params=list(lambda[1]);
    const auto callback=list(lambda[2]);
    return params.size()==1 && standalone_callable_name(params[0]) && params[0]!=Value(Symbol{"cons"}) &&
        callback.size()==3 && callback[0]==Value(Symbol{"cons"}) && callback[1]==params[0] &&
        std::holds_alternative<bool>(callback[2].data);
}
bool dictionary_filter_binding(std::string_view name) {
    return name=="filter" || name=="fn" || name=="dictionary-contains?";
}
std::optional<native_pair::DictionaryFilterSource> dictionary_filter(const Value& body,const List& params) {
    if (params.size()!=2 || !standalone_callable_name(params[0]) || !standalone_callable_name(params[1]) ||
        params[0]==params[1] || dictionary_filter_binding(symbol(params[0])) ||
        dictionary_filter_binding(symbol(params[1])) || !std::holds_alternative<Pair>(body.data) || !is_list(body))
        return {};
    const auto filter=list(body);
    if (filter.size()!=3 || filter[0]!=Value(Symbol{"filter"}) || !is_list(filter[1]) ||
        (filter[2]!=params[0] && filter[2]!=params[1]))
        return {};
    const auto source=filter[2]==params[0] ? 0u : 1u;
    const auto lambda=list(filter[1]);
    if (lambda.size()!=3 || lambda[0]!=Value(Symbol{"fn"}) || !is_list(lambda[1]) || !is_list(lambda[2]))
        return {};
    const auto signature=list(lambda[1]);
    const auto predicate=list(lambda[2]);
    if (signature.size()!=1 || !standalone_callable_name(signature[0]) ||
        dictionary_filter_binding(symbol(signature[0])) || signature[0]==params[1-source] ||
        predicate.size()!=3 || predicate[0]!=Value(Symbol{"dictionary-contains?"}) ||
        predicate[1]!=params[1-source] || predicate[2]!=signature[0])
        return {};
    return native_pair::DictionaryFilterSource{filter[1],symbol(params[1-source]),source};
}
bool dictionary_map_pairs_binding(std::string_view name) {
    return name=="dictionary-from-pairs" || name=="map" || name=="fn" || name=="cons";
}
bool named_text_length_call(const List& form) {
    return form.size()==2 && form[0]==Value(Symbol{"text-length"}) &&
        std::holds_alternative<Symbol>(form[1].data);
}
bool named_text_apply_call(const List& form) {
    return form.size()==3 && form[0]==Value(Symbol{"apply"}) && form[1]==Value(Symbol{"text+"}) &&
        std::holds_alternative<Symbol>(form[2].data);
}
bool named_text_plus_call(const List& form) {
    return form.size()==3 && form[0]==Value(Symbol{"text+"}) &&
        std::holds_alternative<Symbol>(form[1].data) && std::holds_alternative<Symbol>(form[2].data);
}
bool named_dictionary_from_pairs_call(const List& form) {
    return form.size()==2 && form.front()==Value(Symbol{"dictionary-from-pairs"}) &&
        std::holds_alternative<Symbol>(form[1].data);
}
bool named_dictionary_at_call(const List& form) {
    if (form.size()!=3 || form[0]!=Value(Symbol{"at"}) ||
        !std::holds_alternative<std::int64_t>(form[2].data) || !is_list(form[1])) return false;
    const auto lookup=list(form[1]);
    return named_dictionary_get_call(lookup) && std::holds_alternative<Symbol>(lookup[2].data);
}
bool named_sorted_set_call(const List& form) {
    return form.size()==3 && named_sorted_set_operator(form.front()) &&
        std::holds_alternative<Symbol>(form[1].data) && std::holds_alternative<Symbol>(form[2].data);
}
const Value* managed_codepoints_operand(const List& form) {
    if (form.size()!=2 || form.front()!=Value(Symbol{"codepoints->text"})) return nullptr;
    const auto& operand=form[1];
    if (std::holds_alternative<Symbol>(operand.data)) return &operand;
    if (!std::holds_alternative<Pair>(operand.data) || !is_list(operand)) return nullptr;
    const auto producer=list(operand);
    return producer.size()==2 && (producer.front()==Value(Symbol{"reverse"}) ||
        producer.front()==Value(Symbol{"list"})) && std::holds_alternative<Symbol>(producer[1].data)
        ? &operand : nullptr;
}
bool named_codepoint_contains(const List& form) {
    return form.size()==3 && form.front()==Value(Symbol{"text-contains?"}) &&
        std::holds_alternative<Text>(form[1].data) && is_list(form[2]) &&
        managed_codepoints_operand(list(form[2]));
}
Value lower_named_dictionary_lookup(const List&,unsigned&,const std::vector<std::string>&);

Value lower_managed_expression(const Value& source, unsigned& slots,
                               const std::vector<std::string>& params,bool allow_literal_at=false,
                               bool retain_bigints=false,bool lexical_at=false,bool named_codepoints=false,
                               bool checked_conditional=false) {
    if(const auto* name=std::get_if<Symbol>(&source.data)) {
        auto it=std::find(params.begin(),params.end(),name->name());
        if(it==params.end())throw Error("unbound managed native value: "+name->name());
        return List{Symbol{"argument"},static_cast<std::int64_t>(it-params.begin())};
    }
    if (++slots > managed_slot_limit) throw Error("managed native slot limit exceeded");
    if (managed_literal(source,false) || (retain_bigints && std::holds_alternative<BigInt>(source.data)))
        return List{Symbol{"literal"},source};
    const auto form=list(source);
    if (form.empty()) throw Error("invalid managed native expression");
    if (symbol(form[0])=="quote" && form.size()==2 && managed_literal(form[1], true))
        return List{Symbol{"literal"}, form[1]};
    if ((allow_literal_at || lexical_at) && literal_at_call(form)) {
        if (std::find(params.begin(),params.end(),"at")!=params.end())
            throw Error("invalid or shadowing managed native parameter");
        auto collection=lower_managed_expression(form[1],slots,params);
        if (++slots>managed_slot_limit) throw Error("managed native slot limit exceeded");
        return List{Symbol{lexical_at?"managed-lexical-at":"at-constant"},std::move(collection),form[2]};
    }
    if (named_codepoints && named_codepoint_contains(form)) {
        if (std::find(params.begin(),params.end(),"text-contains?")!=params.end())
            throw Error("shadowing managed native text-contains?");
        auto haystack=lower_managed_expression(form[1],slots,params);
        auto needle=lower_managed_expression(form[2],slots,params,false,retain_bigints,false,true);
        return List{Symbol{"managed-named-text-contains"},std::move(haystack),std::move(needle)};
    }
    if (named_codepoints) if (const auto* operand=managed_codepoints_operand(form)) {
        if (std::find(params.begin(),params.end(),"codepoints->text")!=params.end())
            throw Error("shadowing managed native codepoints->text");
        return List{Symbol{"managed-named-codepoints-to-text"},lower_managed_expression(*operand,slots,params)};
    }
    if (checked_conditional && named_text_length_call(form)) {
        if (std::find(params.begin(),params.end(),"text-length")!=params.end())
            throw Error("shadowing managed text-length");
        return List{Symbol{"managed-named-text-length"},lower_managed_expression(form[1],slots,params)};
    }
    if (managed_if(form)) {
        List node{form[0]};
        if (checked_conditional && std::holds_alternative<Pair>(form[1].data) &&
            is_list(form[1]) && named_dictionary_contains_call(list(form[1]))) {
            node.push_back(lower_named_dictionary_lookup(list(form[1]),slots,params));
        } else {
            node.push_back(lower_managed_expression(form[1],slots,params,false,retain_bigints,lexical_at,named_codepoints,
                                                    checked_conditional));
        }
        for (std::size_t i=2;i<form.size();++i)
            node.push_back(lower_managed_expression(form[i],slots,params,false,retain_bigints,
                                                     lexical_at,named_codepoints,checked_conditional));
        return node;
    }
    const auto* entry=pair_operation(form[0]);
    if (!entry || !entry->accepts(form.size()-1)) throw Error("unsupported managed native expression");
    if (std::find(params.begin(),params.end(),entry->name)!=params.end())
        throw Error("invalid or shadowing managed native parameter");
    const auto arity=form.size()-1;
    List node{form[0]};
    for (unsigned i=1;i<=arity;++i)
        node.push_back(lower_managed_expression(form[i],slots,params,
            allow_literal_at && managed_arithmetic_call(form),retain_bigints,lexical_at,named_codepoints,
            checked_conditional));
    return node;
}
Value lower_named_dictionary_lookup(const List& form,unsigned& slots,const std::vector<std::string>& params) {
    if (std::find(params.begin(),params.end(),symbol(form.front()))!=params.end())
        throw Error("shadowing managed native dictionary lookup");
    if (++slots>managed_slot_limit) throw Error("managed native slot limit exceeded");
    List expression{Symbol{named_dictionary_contains_call(form) ?
        "managed-named-dictionary-contains" : "managed-named-dictionary-get"}};
    for (std::size_t i=1;i<form.size();++i)
        expression.push_back(lower_managed_expression(form[i],slots,params));
    return expression;
}
Value lower_named_dictionary_at(const List& form,unsigned& slots,const std::vector<std::string>& params) {
    if (std::find(params.begin(),params.end(),"at")!=params.end() || slots+2>managed_slot_limit)
        throw Error("invalid or shadowing managed native dictionary index");
    auto lookup=lower_named_dictionary_lookup(list(form[1]),slots,params);
    if ((slots+=2)>managed_slot_limit) throw Error("managed native slot limit exceeded");
    return List{Symbol{"managed-named-dictionary-at"},std::move(lookup),form[2]};
}
Value lower_named_sorted_set(const List& form,unsigned& slots,const std::vector<std::string>& params) {
    if (std::find(params.begin(),params.end(),symbol(form[0]))!=params.end())
        throw Error("shadowing managed native sorted set operator");
    if (++slots>managed_slot_limit) throw Error("managed native slot limit exceeded");
    auto set=lower_managed_expression(form[1],slots,params);
    auto key=lower_managed_expression(form[2],slots,params);
    return List{Symbol{"managed-named-sorted-set"},form[0],std::move(set),std::move(key)};
}
bool named_hosted_primitive(const ManagedPairOp* entry) {
    return entry && (entry->binding == Primitive::Length || entry->binding == Primitive::Reverse
                     || entry->binding == Primitive::Append || entry->binding == Primitive::IdentityEqual
                     || entry->binding == Primitive::ToBigInt || entry->binding == Primitive::Divide || entry->binding == Primitive::Remainder || entry->binding == Primitive::Add || entry->binding == Primitive::Subtract || entry->binding == Primitive::Multiply || entry->binding == Primitive::Sqrt || entry->binding == Primitive::RealPow);
}
bool managed_self_guard(const ManagedPairOp* entry) {
    return entry && (entry->binding == Primitive::IsString || entry->binding == Primitive::IsBigInt
                     || entry->binding == Primitive::IsSymbol || entry->binding == Primitive::IsNumber
                     || entry->binding == Primitive::IsFloat || entry->binding == Primitive::IsInteger
                     || entry->binding == Primitive::IsBoolean || entry->binding == Primitive::LogicalNot
                     || entry->binding == Primitive::IsNull || entry->binding == Primitive::NumericEqual
                     || entry->binding == Primitive::Less || entry->binding == Primitive::Greater
                     || named_hosted_primitive(entry));
}
void validate_managed_expression(const Value& ir, unsigned& slots,const std::vector<std::string>& params,
                                 const ManagedPairOp* shadowed,bool allow_literal_at=false,
                                 bool retain_bigints=false,bool lexical_at=false,bool named_codepoints=false,
                                 bool checked_conditional=false) {
    const auto form=list(ir);
    if (form.empty()) throw Error("invalid managed native IR");
    if (symbol(form[0])=="argument" && form.size()==2) {
        const auto index=integer(form[1]);
        if(index<0 || static_cast<std::uint64_t>(index)>=params.size())
            throw Error("invalid managed native argument slot");
        return;
    }
    if (++slots > managed_slot_limit) throw Error("managed native slot limit exceeded");
    if (symbol(form[0])=="literal" && form.size()==2
        && (managed_literal(form[1],true) || (retain_bigints && std::holds_alternative<BigInt>(form[1].data))))
        return;
    const auto at_operation=symbol(form[0]);
    if (at_operation=="at-constant" || at_operation=="managed-lexical-at") {
        const auto permitted=at_operation=="managed-lexical-at" ? lexical_at : allow_literal_at;
        if (!permitted || form.size()!=3 || !std::holds_alternative<std::int64_t>(form[2].data)
            || std::find(params.begin(),params.end(),"at")!=params.end())
            throw Error("invalid managed native literal at");
        const auto argument=list(form[1]);
        if (argument.size()!=2 || argument.front()!=Value(Symbol{"argument"}))
            throw Error("invalid managed native literal at source");
        validate_managed_expression(form[1],slots,params,shadowed);
        if (++slots>managed_slot_limit) throw Error("managed native slot limit exceeded");
        return;
    }
    if (form[0]==Value(Symbol{"managed-named-text-contains"})) {
        if (!named_codepoints || form.size()!=3 ||
            std::find(params.begin(),params.end(),"text-contains?")!=params.end())
            throw Error("invalid managed native text-contains?");
        const auto haystack=list(form[1]);
        const auto needle=list(form[2]);
        if (haystack.size()!=2 || haystack.front()!=Value(Symbol{"literal"}) ||
            !std::holds_alternative<Text>(haystack[1].data) || needle.size()!=2 ||
            needle.front()!=Value(Symbol{"managed-named-codepoints-to-text"}))
            throw Error("invalid native text membership operands");
        validate_managed_expression(form[1],slots,params,shadowed);
        validate_managed_expression(form[2],slots,params,shadowed,false,retain_bigints,false,true);
        return;
    }
    if (form[0]==Value(Symbol{"managed-named-codepoints-to-text"})) {
        if (!named_codepoints || form.size()!=2 ||
            std::find(params.begin(),params.end(),"codepoints->text")!=params.end())
            throw Error("invalid managed native codepoints->text");
        const auto operand=list(form[1]);
        const auto argument=[](const List& code) {
            return code.size()==2 && code.front()==Value(Symbol{"argument"});
        };
        if (!argument(operand) && !(operand.size()==2 &&
            (operand.front()==Value(Symbol{"reverse"}) || operand.front()==Value(Symbol{"list"})) &&
            argument(list(operand[1]))))
            throw Error("invalid managed codepoint list operand");
        validate_managed_expression(form[1],slots,params,shadowed);
        return;
    }
    if (checked_conditional && form[0]==Value(Symbol{"managed-named-text-length"})) {
        if (form.size()!=2 || std::find(params.begin(),params.end(),"text-length")!=params.end())
            throw Error("invalid named text-length in conditional IR");
        const auto text=list(form[1]);
        if (text.size()!=2 || text[0]!=Value(Symbol{"argument"}))
            throw Error("text-length IR requires lexical text");
        validate_managed_expression(form[1],slots,params,shadowed);
        return;
    }
    if (managed_if(form)) {
        const auto test=list(form[1]);
        if (checked_conditional && test.size()==3 &&
            test.front()==Value(Symbol{"managed-named-dictionary-contains"})) {
            if (++slots>managed_slot_limit ||
                std::find(params.begin(),params.end(),"dictionary-contains?")!=params.end())
                throw Error("invalid named dictionary membership test");
            for (std::size_t i=1;i<test.size();++i) {
                const auto argument=list(test[i]);
                if (argument.size()!=2 || argument.front()!=Value(Symbol{"argument"}))
                    throw Error("dictionary membership tests require lexical operands");
                validate_managed_expression(test[i],slots,params,shadowed);
            }
        } else {
            validate_managed_expression(form[1],slots,params,shadowed,false,retain_bigints,lexical_at,
                                        named_codepoints,checked_conditional);
        }
        for (std::size_t i=2;i<form.size();++i)
            validate_managed_expression(form[i],slots,params,shadowed,false,retain_bigints,
                                         lexical_at,named_codepoints,checked_conditional);
        return;
    }
    const auto* entry=pair_operation(form[0]);
    if (!entry || !entry->accepts(form.size()-1)) throw Error("invalid managed native IR operation");
    if (std::find(params.begin(),params.end(),entry->name)!=params.end())
        throw Error("invalid or shadowing managed native parameter");
    if (entry==shadowed)
        throw Error("compiled definition shadows required "+std::string(entry->name)+" primitive");
    for (unsigned i=1;i<form.size();++i)
        validate_managed_expression(form[i],slots,params,shadowed,
            allow_literal_at && managed_arithmetic_call(form),retain_bigints,lexical_at,named_codepoints,
            checked_conditional);
}
bool managed_identity_signature(const Value& signature,const Value& result) {
    if (result != Value(Symbol{":bool"}) && result != Value(Symbol{":f64"})) return false;
    const auto params=list(signature);
    if (params.size()!=1 || !std::holds_alternative<Pair>(params.front().data)) return false;
    const auto typed=list(params.front());
    return typed.size()==2 && std::holds_alternative<Symbol>(typed[0].data) && typed[1]==result;
}
bool managed_identity_definition(const List& forms) {
    if (forms.size()!=5 || forms[0]!=Value(Symbol{"defn"})
        || !std::holds_alternative<Symbol>(forms[1].data)
        || !std::holds_alternative<Symbol>(forms[4].data)
        || !managed_identity_signature(forms[2],forms[3])) return false;
    return forms[4]==list(list(forms[2]).front()).front();
}
bool managed_zero_arg_literal_definition(const List& forms) {
    return (forms.size()==4 || (forms.size()==5 && forms[3]==Value(Symbol{":i64"}))) &&
        forms.front()==Value(Symbol{"defn"}) && std::holds_alternative<Symbol>(forms[1].data) &&
        std::holds_alternative<Nil>(forms[2].data) && std::holds_alternative<std::int64_t>(forms.back().data);
}
const Value* managed_pair_defn_body(const List& forms) {
    if (managed_identity_definition(forms) || managed_zero_arg_literal_definition(forms)) return &forms.back();
    if ((forms.size()!=4 && forms.size()!=5) || !std::holds_alternative<Symbol>(forms[0].data)
        || symbol(forms[0])!="defn" || !std::holds_alternative<Symbol>(forms[1].data)
        || (forms.size()==5 && !managed_scalar_type(forms[3]))
        || !std::holds_alternative<Pair>(forms.back().data)) return nullptr;
    const auto call = list(forms.back());
    if (!managed_pair_root(call) && !(forms.size()==4 && (managed_if(call) || managed_lexical_let(call) || managed_cond(call) || managed_codepoints_operand(call) ||
        named_codepoint_contains(call) || named_sorted_set_call(call) || named_dictionary_lookup_call(call) ||
        named_text_length_call(call) || named_text_apply_call(call) || named_text_plus_call(call) || named_dictionary_from_pairs_call(call) || named_dictionary_at_call(call) || !named_text_map(call).empty())))
        return nullptr;
    if (managed_self_guard(pair_operation(forms[1])) && call.front()==forms[1])
        return nullptr; // This is a self-call, not the collection primitive.
    return &forms.back();
}
// Preserve the scalar ABI for scalar predicates. The bigint constructor
// returns a runtime value, so this composition needs the managed frame.
std::optional<bool> standalone_literal_unit_predicate(const List& form) {
    if (form.size()!=2 || form[0]!=Value(Symbol{"unit?"})) return std::nullopt;
    const auto& literal=form[1];
    if (native_pair::is_unit(literal)) return true;
    if (std::holds_alternative<Nil>(literal.data) || std::holds_alternative<bool>(literal.data)
        || std::holds_alternative<std::int64_t>(literal.data)) return false;
    return std::nullopt;
}
bool standalone_managed_atom(const Value& value) {
    return std::holds_alternative<Nil>(value.data) || std::holds_alternative<Unit>(value.data);
}
bool literal_bigint_constructor(const Value& value) {
    if (!std::holds_alternative<Pair>(value.data)) return false;
    const auto form = list(value);
    return form.size() == 2 && form[0] == Value(Symbol{"bigint"})
        && std::holds_alternative<Text>(form[1].data);
}
bool may_use_bigint_comparison(const Value& value) {
    if (literal_bigint_constructor(value)) return true;
    if (!std::holds_alternative<Pair>(value.data)) return false;
    const auto form = list(value);
    if (form.size() != 3 || form[0] != Value(Symbol{"+"})) return false;
    const auto is_int = [](const Value& arg) { return std::holds_alternative<std::int64_t>(arg.data); };
    const bool left = literal_bigint_constructor(form[1]);
    const bool right = literal_bigint_constructor(form[2]);
    return (left && (right || is_int(form[2]))) || (right && is_int(form[1]));
}
bool standalone_hosted(const List& form) {
    if (form.size()==2 && form.front()==Value(Symbol{"quote"}))
        return managed_literal(form[1], true);
    const auto* entry = form.empty() ? nullptr : pair_operation(form.front());
    if (!entry) return false;
    if (entry->binding == Primitive::IdentityEqual && form.size() == 3) {
        const auto quoted_symbol = [](const Value& value) {
            if (!std::holds_alternative<Pair>(value.data)) return false;
            const auto quoted = list(value);
            return quoted.size() == 2 && quoted[0] == Value(Symbol{"quote"})
                && std::holds_alternative<Symbol>(quoted[1].data);
        };
        return quoted_symbol(form[1]) && quoted_symbol(form[2]);
    }
    if (entry->binding == Primitive::NumericEqual && form.size() == 3) {
        const auto returns_hosted_math = [](const Value& value) {
            if (!std::holds_alternative<Pair>(value.data)) return false;
            const auto operation = list(value);
            const auto* producer = operation.empty() ? nullptr : pair_operation(operation.front());
            return producer && producer->accepts(operation.size() - 1) &&
                (producer->binding == Primitive::Sqrt || producer->binding == Primitive::RealPow);
        };
        return returns_hosted_math(form[1]) || returns_hosted_math(form[2])
            || may_use_bigint_comparison(form[1]) || may_use_bigint_comparison(form[2]);
    }
    if (entry->binding == Primitive::IsBigInt) {
        if (form.size() != 2 || !std::holds_alternative<Pair>(form[1].data)) return false;
        const auto operand = list(form[1]);
        const auto* producer = operand.empty() ? nullptr : pair_operation(operand.front());
        return producer && producer->binding == Primitive::ToBigInt;
    }
    return entry->binding != Primitive::IsList && entry->binding != Primitive::IsCons
        && entry->binding != Primitive::IsString && entry->binding != Primitive::IsSymbol
        && entry->binding != Primitive::IsNumber && entry->binding != Primitive::IsFloat
        && entry->binding != Primitive::IsInteger
        && entry->binding != Primitive::IsBoolean && entry->binding != Primitive::LogicalNot && entry->binding != Primitive::IsNull && entry->binding != Primitive::NumericEqual
        && entry->binding != Primitive::Less && entry->binding != Primitive::Greater && !named_hosted_primitive(entry);
}
const Value* hosted_assembly_body(const List& forms) {
    if (managed_zero_arg_literal_definition(forms)) return forms.size()==4 ? &forms.back() : nullptr;
    const auto* body = managed_pair_defn_body(forms);
    if (!body) return nullptr;
    if (managed_identity_definition(forms))
        return forms[3]==Value(Symbol{":f64"}) ? body : nullptr;
    const auto call = list(*body);
    if (forms.size()==4 && (managed_if(call) || managed_lexical_let(call))) return body;
    const auto operand=call.size()==2 && std::holds_alternative<Pair>(call[1].data)
        ? list(call[1]) : List{};
    const auto preserves_scalar=[](const Value& op) {
        const auto* entry=pair_operation(op);
        return entry && (entry->binding==Primitive::LogicalNot || entry->binding==Primitive::IsNull || entry->binding==Primitive::NumericEqual || entry->binding==Primitive::Less || entry->binding==Primitive::Greater || entry->binding==Primitive::Add || entry->binding==Primitive::Subtract || entry->binding==Primitive::Multiply);
    };
    if (managed_if(operand) || (forms.size()==5 && (preserves_scalar(call.front())
        || (!operand.empty() && preserves_scalar(operand.front()))))) {
        try {
            // Keep the existing, smaller scalar ABI whenever it already accepts this definition.
            Lowerer<>().function(forms);
            return nullptr;
        } catch (const Error&) {
            return body;
        }
    }
    if (standalone_hosted(call) || forms.size()==4 || named_hosted_primitive(pair_operation(call.front())))
        return body;
    if (call.size()!=2) return nullptr;
    const auto& argument = call[1];
    if (managed_pair_root(operand))
        return body;
    const auto* identifier = std::get_if<Symbol>(&argument.data);
    if (!identifier) return nullptr;
    for (const auto& item:list(forms[2])) {
        if (item == argument) return body;
        if (!std::holds_alternative<Pair>(item.data)) continue;
        const auto typed = list(item);
        if (typed.size()==2 && typed[0]==argument && typed[1]==Value(Symbol{":f64"}))
            return body;
    }
    return nullptr;
}
constexpr unsigned managed_lexical_depth=4;
const Value* raw_slot_key(const Value&);
const Symbol* verified_named_argument_target(std::string_view self,const List& form);
const Symbol* verified_import_tree_target(std::string_view self,const List& form);
const Symbol* verified_lexical_initializer_target(std::string_view self,const List& call) {
    if (call.size()==2 && raw_slot_key(call[1]) && car(call[1])==Value(Symbol{"raw-slot"})) {
        const auto* target=verified_import_tree_target(self,call);
        return target && target->name()!="raw-slot" ? target : nullptr;
    }
    const auto* target=verified_named_argument_target(self,call);
    if (!target || !std::all_of(call.begin()+1,call.end(),[](const auto& argument) {
            return std::holds_alternative<Symbol>(argument.data);
        })) return nullptr;
    return target;
}
struct VerifiedLexicalSites {
    unsigned count=0;
    std::string name;
    unsigned arity=0;
    void append(VerifiedLexicalSites other) {
        if (!count) { name=std::move(other.name); arity=other.arity; }
        count+=other.count;
    }
};
VerifiedLexicalSites verified_lexical_initializer_sites(std::string_view self,const Value& source) {
    if (!std::holds_alternative<Pair>(source.data)) return {};
    const auto form=list(source);
    if (managed_if(form)) {
        auto selected=verified_lexical_initializer_sites(self,form[2]);
        selected.append(verified_lexical_initializer_sites(self,form[3]));
        return selected;
    }
    const auto lexical=managed_lexical_let(form);
    if (!lexical) return {};
    VerifiedLexicalSites result;
    for (const auto& initializer:lexical->initializers) {
        if (!std::holds_alternative<Pair>(initializer.data)) continue;
        const auto call=list(initializer);
        if (const auto* target=verified_lexical_initializer_target(self,call))
            result.append({1,target->name(),static_cast<unsigned>(call.size()-1)});
    }
    result.append(verified_lexical_initializer_sites(self,lexical->body));
    return result;
}
// Raw slot inspection reuses the ordinary runtime entry. Restrict its inputs
// to an already-bound object and a literal key, both free of operand effects.
std::optional<Value> lower_lexical_raw_slot(const Value& source,unsigned& slots,
        const std::vector<std::string>& params,std::string_view self) {
    if (!raw_slot_key(source)) return std::nullopt;
    const auto call=list(source);
    if (call.front()!=Value(Symbol{"raw-slot"})) return std::nullopt;
    if (self=="raw-slot" || std::find(params.begin(),params.end(),"raw-slot")!=params.end())
        throw Error("shadowing managed native raw-slot");
    auto object=lower_managed_expression(call[1],slots,params);
    auto key=lower_managed_expression(call[2],slots,params);
    if (++slots>managed_slot_limit) throw Error("managed native slot limit exceeded");
    return List{Symbol{"managed-lexical-raw-slot"},std::move(object),std::move(key)};
}
Value lower_verified_lexical_initializer(const Value& source,unsigned& slots,
                                        const std::vector<std::string>& params,
                                        std::string_view self,bool retain_bigints) {
    if (std::holds_alternative<Pair>(source.data)) {
        const auto call=list(source);
        if (const auto* target=verified_lexical_initializer_target(self,call)) {
            if (std::find(params.begin(),params.end(),target->name())!=params.end())
                throw Error("shadowing managed native initializer callee");
            if (++slots>managed_slot_limit) throw Error("managed native slot limit exceeded");
            if (call.size()==2) {
                auto operand=lower_lexical_raw_slot(call[1],slots,params,self);
                if (!operand) throw Error("invalid guarded raw-slot initializer expression");
                return List{Symbol{"managed-verified-arguments"},std::move(*operand)};
            }
            List lowered{Symbol{"managed-verified-arguments"}};
            for (std::size_t i=1;i<call.size();++i)
                lowered.push_back(lower_managed_expression(call[i],slots,params,false,retain_bigints));
            return lowered;
        }
    }
    if (auto read=lower_lexical_raw_slot(source,slots,params,self)) return std::move(*read);
    return lower_managed_expression(source,slots,params,false,retain_bigints,self!="at");
}
constexpr unsigned max_lexical_raw_writes=4;
std::optional<List> lexical_sequence(const Value& source) {
    if (!std::holds_alternative<Pair>(source.data) || !is_list(source)) return std::nullopt;
    auto body=list(source);
    if (body.size()<3 || body.size()>max_lexical_raw_writes+2 || body.front()!=Value(Symbol{"do"}))
        return std::nullopt;
    return body;
}
bool lexical_raw_write_value(const Value& value) {
    if (!std::holds_alternative<Pair>(value.data)) return !std::holds_alternative<Unit>(value.data);
    if (!is_list(value)) return false;
    const auto quote=list(value);
    return quote.size()==2 && quote.front()==Value(Symbol{"quote"}) && std::holds_alternative<Symbol>(quote[1].data);
}
Value lower_lexical_raw_writes(const List& body,unsigned& slots,const std::vector<std::string>& params,
                               std::string_view self,bool retain_bigints) {
    for (const auto* name:{"do","raw-set-slot"})
        if (self==name || std::find(params.begin(),params.end(),name)!=params.end())
            throw Error("shadowing managed native lexical write syntax");
    List        try {
            // Keep the existing, smaller scalar ABI whenever it already accepts this definition.
            Lowerer<>().function(forms);
            return nullptr;
        } catch (const Error&) {
            return body;
        }
    }
    if (standalone_hosted(call) || forms.size()==4 || named_hosted_primitive(pair_operation(call.front())))
        return body;
    if (call.size()!=2) return nullptr;
    const auto& argument = call[1];
    if (managed_pair_root(operand))
        return body;
    const auto* identifier = std::get_if<Symbol>(&argument.data);
    if (!identifier) return nullptr;
    for (const auto& item:list(forms[2])) {
        if (item == argument) return body;
        if (!std::holds_alternative<Pair>(item.data)) continue;
        const auto typed = list(item);
        if (typed.size()==2 && typed[0]==argument && typed[1]==Value(Symbol{":f64"}))
            return body;
    }
    return nullptr;
}
constexpr unsigned managed_lexical_depth=4;
const Value* raw_slot_key(const Value&);
const Symbol* verified_named_argument_target(std::string_view self,const List& form);
const Symbol* verified_import_tree_target(std::string_view self,const List& form);
const Symbol* verified_lexical_initializer_target(std::string_view self,const List& call) {
    if (call.size()==2 && raw_slot_key(call[1]) && car(call[1])==Value(Symbol{"raw-slot"})) {
        const auto* target=verified_import_tree_target(self,call);
        return target && target->name()!="raw-slot" ? target : nullptr;
    }
    const auto* target=verified_named_argument_target(self,call);
    if (!target || !std::all_of(call.begin()+1,call.end(),[](const auto& argument) {
            return std::holds_alternative<Symbol>(argument.data);
        })) return nullptr;
    return target;
}
struct VerifiedLexicalSites {
    unsigned count=0;
    std::string name;
    unsigned arity=0;
    void append(VerifiedLexicalSites other) {
        if (!count) { name=std::move(other.name); arity=other.arity; }
        count+=other.count;
    }
};
VerifiedLexicalSites verified_lexical_initializer_sites(std::string_view self,const Value& source) {
    if (!std::holds_alternative<Pair>(source.data)) return {};
    const auto form=list(source);
    if (managed_if(form)) {
        auto selected=verified_lexical_initializer_sites(self,form[2]);
        selected.append(verified_lexical_initializer_sites(self,form[3]));
        return selected;
    }
    const auto lexical=managed_lexical_let(form);
    if (!lexical) return {};
    VerifiedLexicalSites result;
    for (const auto& initializer:lexical->initializers) {
        if (!std::holds_alternative<Pair>(initializer.data)) continue;
        const auto call=list(initializer);
        if (const auto* target=verified_lexical_initializer_target(self,call))
            result.append({1,target->name(),static_cast<unsigned>(call.size()-1)});
    }
    result.append(verified_lexical_initializer_sites(self,lexical->body));
    return result;
}
// Raw slot inspection reuses the ordinary runtime entry. Restrict its inputs
// to an already-bound object and a literal key, both free of operand effects.
std::optional<Value> lower_lexical_raw_slot(const Value& source,unsigned& slots,
        const std::vector<std::string>& params,std::string_view self) {
    if (!raw_slot_key(source)) return std::nullopt;
    const auto call=list(source);
    if (call.front()!=Value(Symbol{"raw-slot"})) return std::nullopt;
    if (self=="raw-slot" || std::find(params.begin(),params.end(),"raw-slot")!=params.end())
        throw Error("shadowing managed native raw-slot");
    auto object=lower_managed_expression(call[1],slots,params);
    auto key=lower_managed_expression(call[2],slots,params);
    if (++slots>managed_slot_limit) throw Error("managed native slot limit exceeded");
    return List{Symbol{"managed-lexical-raw-slot"},std::move(object),std::move(key)};
}
Value lower_verified_lexical_initializer(const Value& source,unsigned& slots,
                                        const std::vector<std::string>& params,
                                        std::string_view self,bool retain_bigints) {
    if (std::holds_alternative<Pair>(source.data)) {
        const auto call=list(source);
        if (const auto* target=verified_lexical_initializer_target(self,call)) {
            if (std::find(params.begin(),params.end(),target->name())!=params.end())
                throw Error("shadowing managed native initializer callee");
            if (++slots>managed_slot_limit) throw Error("managed native slot limit exceeded");
            if (call.size()==2) {
                auto operand=lower_lexical_raw_slot(call[1],slots,params,self);
                if (!operand) throw Error("invalid guarded raw-slot initializer expression");
                return List{Symbol{"managed-verified-arguments"},std::move(*operand)};
            }
            List lowered{Symbol{"managed-verified-arguments"}};
            for (std::size_t i=1;i<call.size();++i)
                lowered.push_back(lower_managed_expression(call[i],slots,params,false,retain_bigints));
            return lowered;
        }
    }
    if (auto read=lower_lexical_raw_slot(source,slots,params,self)) return std::move(*read);
    return lower_managed_expression(source,slots,params,false,retain_bigints,self!="at");
}
constexpr unsigned max_lexical_raw_writes=4;
std::optional<List> lexical_sequence(const Value& source) {
    if (!std::holds_alternative<Pair>(source.data) || !is_list(source)) return std::nullopt;
    auto body=list(source);
    if (body.size()<3 || body.size()>max_lexical_raw_writes+2 || body.front()!=Value(Symbol{"do"}))
        return std::nullopt;
    return body;
}
bool lexical_raw_write_value(const Value& value) {
    if (!std::holds_alternative<Pair>(value.data)) return !std::holds_alternative<Unit>(value.data);
    if (!is_list(value)) return false;
    const auto quote=list(value);
    return quote.size()==2 && quote.front()==Value(Symbol{"quote"}) && std::holds_alternative<Symbol>(quote[1].data);
}
Value lower_lexical_raw_writes(const List& body,unsigned& slots,const std::vector<std::string>& params,
                               std::string_view self,bool retain_bigints) {
    for (const auto* name:{"do","raw-set-slot"})
        if (self==name || std::find(params.begin(),params.end(),name)!=params.end())
            throw Error("shadowing managed native lexical write syntax");
    List sequence{Symbol{"managed-lexical-raw-writes"}};
    for (std::size_t i=1;i+1<body.size();++i) {
        if (!raw_slot_key(body[i])) throw Error("managed lexical sequence requires guarded raw writes");
        const auto call=list(body[i]);
        if (call.front()!=Value(Symbol{"raw-set-slot"}) || !lexical_raw_write_value(call[3]))
            throw Error("unsupported managed lexical raw write");
        auto object=lower_managed_expression(call[1],slots,params);
        auto key=lower_managed_expression(call[2],slots,params);
        auto replacement=lower_managed_expression(call[3],slots,params);
        if (++slots>managed_slot_limit) throw Error("managed native slot limit exceeded");
        sequence.push_back(List{Symbol{"managed-lexical-raw-set-slot"},std::move(object),std::move(key),std::move(replacement)});
    }
    sequence.push_back(lower_managed_expression(body.back(),slots,params,false,retain_bigints));
    return sequence;
}
Value lower_managed_lexical_tree(const Value& source,unsigned& slots,std::vector<std::string> params,
                                std::string_view self,bool retain_bigints,unsigned depth=0,bool root=true) {
    const bool lexical_at=depth!=0 && self!="at";
    if (!std::holds_alternative<Pair>(source.data))
        return lower_managed_expression(source,slots,params,false,retain_bigints);
    const auto form=list(source);
    if (const auto lexical=managed_lexical_let(form)) {
        if (depth>=managed_lexical_depth || std::find(params.begin(),params.end(),"let")!=params.end())
            throw Error("invalid or shadowing managed native lexical binding");
        // Evaluate each initializer in the original outer scope, before introducing any names.
        List initializers;
        for (const auto& initializer:lexical->initializers)
            initializers.push_back(lower_verified_lexical_initializer(initializer,slots,params,self,retain_bigints));
        const auto names=managed_params(Value(lexical->names));
        for (const auto& parameter:names) {
            if (std::find(params.begin(),params.end(),parameter)!=params.end())
                throw Error("invalid or shadowing managed native lexical binding");
            params.push_back(parameter);
        }
        auto sequence=root ? lexical_sequence(lexical->body) : std::nullopt;
        if (sequence && (initializers.size()!=1 ||
                list(initializers.front()).front()!=Value(Symbol{"argument"})))
            throw Error("managed lexical raw writes require a single plain lexical initializer");
        auto inner=sequence ? lower_lexical_raw_writes(*sequence,slots,params,self,retain_bigints)
            : lower_managed_lexical_tree(lexical->body,slots,std::move(params),self,retain_bigints,depth+1,false);
        return initializers.size()==1
            ? Value(List{Symbol{"let"},lexical->names.front(),std::move(initializers.front()),std::move(inner)})
            : Value(List{Symbol{"let-parallel"},lexical->names,std::move(initializers),std::move(inner)});
    }
    if (managed_if(form)) {
        if (++slots>managed_slot_limit) throw Error("managed native slot limit exceeded");
        auto test=lower_managed_expression(form[1],slots,params,false,retain_bigints,lexical_at);
        auto yes=lower_managed_lexical_tree(form[2],slots,params,self,retain_bigints,depth,false);
        auto no=lower_managed_lexical_tree(form[3],slots,std::move(params),self,retain_bigints,depth,false);
        return List{form.front(),std::move(test),std::move(yes),std::move(no)};
    }
    if (form.size()==2 && form.front()==Value(Symbol{"error"}) && std::holds_alternative<Text>(form[1].data)) {
        if (self=="error" || std::find(params.begin(),params.end(),"error")!=params.end())
            throw Error("shadowing managed native lexical error");
        if (++slots>managed_slot_limit) throw Error("managed native slot limit exceeded");
        return List{Symbol{"managed-literal-error"},lower_managed_expression(form[1],slots,params,false,retain_bigints)};
    }
    return lower_managed_expression(source,slots,params,false,retain_bigints,lexical_at);
}
Value managed_pair_ir(const Value& body,const Value& name=Nil{},const Value& signature=Nil{},
                      const Value& result=Symbol{":value"},bool retain_bigints=false) {
    const auto params=managed_params(signature);
    unsigned slots=static_cast<unsigned>(params.size());
    if (std::holds_alternative<Symbol>(name.data) && result==Value(Symbol{":value"})
        && std::holds_alternative<Pair>(body.data) && conditional_lexical_scope<false>(list(body))) {
        const auto self=symbol(name);
        if (verified_lexical_initializer_sites(self,body).count>1)
            throw Error("managed native lexical scope allows only one verified initializer");
        auto code=lower_managed_lexical_tree(body,slots,params,self,retain_bigints);
        return List{Symbol{"native-managed-ir-v1"},name,signature,result,std::move(code)};
    }
    if (std::holds_alternative<Symbol>(name.data) && result==Value(Symbol{":value"}) && is_list(body)) {
        const auto source=list(body);
        if (managed_cond(source)) {
            if (name==Value(Symbol{"cond"}) || std::find(params.begin(),params.end(),"cond")!=params.end())
                throw Error("invalid or shadowing managed native cond");
            List code{Symbol{"managed-cond"}};
            ++slots;
            const auto codepoints=name!=Value(Symbol{"codepoints->text"}) && name!=Value(Symbol{"text-contains?"});
            for (std::size_t i=1;i<source.size();++i)
                for (const auto& value:list(source[i]))
                    code.push_back(lower_managed_expression(value,slots,params,false,retain_bigints,false,codepoints));
            return List{Symbol{"native-managed-ir-v1"},name,signature,result,std::move(code)};
        }
        if (named_dictionary_lookup_call(source)) {
            if (name==source[0] || (managed_dictionary_key_accessor(source[2]) && name==car(source[2])))
                throw Error("shadowing managed native dictionary lookup");
            return List{Symbol{"native-managed-ir-v1"},name,signature,result,lower_named_dictionary_lookup(source,slots,params)};
        }
        if (named_text_length_call(source)) {
            if (name==source[0] || std::find(params.begin(),params.end(),"text-length")!=params.end() ||
                ++slots>managed_slot_limit)
                throw Error("invalid or shadowing managed text-length");
            return List{Symbol{"native-managed-ir-v1"},name,signature,result,
                List{Symbol{"managed-named-text-length"},lower_managed_expression(source[1],slots,params)}};
        }
        if (named_text_apply_call(source)) {
            const auto shadows=[&](const char* op) {
                return name==Value(Symbol{op}) || std::find(params.begin(),params.end(),op)!=params.end();
            };
            if (shadows("apply") || shadows("text+") || ++slots>managed_slot_limit)
                throw Error("invalid or shadowing managed text apply");
            return List{Symbol{"native-managed-ir-v1"},name,signature,result,
                List{Symbol{"managed-named-text-apply"},lower_managed_expression(source[2],slots,params)}};
        }
        if (named_text_plus_call(source)) {
            if (name==source[0] || std::find(params.begin(),params.end(),"text+")!=params.end() ||
                ++slots>managed_slot_limit)
                throw Error("invalid or shadowing managed text+");
            auto left=lower_managed_expression(source[1],slots,params);
            auto right=lower_managed_expression(source[2],slots,params);
            return List{Symbol{"native-managed-ir-v1"},name,signature,result,
                List{Symbol{"managed-named-text-plus"},std::move(left),std::move(right)}};
        }
        if (named_dictionary_from_pairs_call(source)) {
            if (name==source[0] || std::find(params.begin(),params.end(),"dictionary-from-pairs")!=params.end() ||
                ++slots>managed_slot_limit)
                throw Error("invalid or shadowing managed dictionary-from-pairs");
            return List{Symbol{"native-managed-ir-v1"},name,signature,result,
                List{Symbol{"managed-named-dictionary-from-pairs"},lower_managed_expression(source[1],slots,params)}};
        }
        if (named_dictionary_at_call(source)) {
            if (name==source[0] || name==Value(Symbol{"dictionary-get"}))
                throw Error("shadowing managed native dictionary index");
            return List{Symbol{"native-managed-ir-v1"},name,signature,result,lower_named_dictionary_at(source,slots,params)};
        }
        if (named_sorted_set_call(source)) {
            if (name==source[0]) throw Error("shadowing managed native sorted set operator");
            return List{Symbol{"native-managed-ir-v1"},name,signature,result,
                lower_named_sorted_set(source,slots,params)};
        }
        const auto shape=named_text_map(source);
        if (!shape.empty()) {
            if (!text_map_bindings(symbol(name),shape.front(),params) || slots+3>managed_slot_limit)
                throw Error("invalid or shadowing managed text map");
            return List{Symbol{"native-managed-ir-v1"},name,signature,result,
                List{Symbol{"managed-text-map"},shape.front(),lower_managed_expression(shape[1],slots,params)}};
        }
    }
    const bool standalone_atom = std::holds_alternative<Nil>(name.data) && standalone_managed_atom(body);
    const bool arithmetic_at=std::holds_alternative<Symbol>(name.data) && contains_managed_arithmetic_at(body);
    if (arithmetic_at && name==Value(Symbol{"at"}))
        throw Error("compiled definition shadows required at binding");
    const bool named_codepoints=std::holds_alternative<Symbol>(name.data) &&
        name!=Value(Symbol{"codepoints->text"}) && name!=Value(Symbol{"te
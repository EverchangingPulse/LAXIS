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
    if (n.op == Op::Sub && b.op == Op::Constant && b.value == 0) return std::move(a);
    if ((n.op == Op::Mul || n.op == Op::Div) && b.op == Op::Constant && b::move(n.children[1]);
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
        case Op::Local:return "local";case Op::Let:return "let";
    }
    throw Error("unknown native IR operation");
}
Value type_value(Type type){return Symbol{type==Type::I64?":i64":":bool"};}
Value encode_node(const Node& node) {
    List children;for(auto& child:node.children)children.push_back(encode_node(child));
    Value operation = Symbol{op_name(node.op)};
    operation.origin = node.operator_origin;
    return List{operation,type_value(node.type),node.value,children};
}
Value ir_expression(const Value& value,const List& params,const Value& name,unsigned depth,
                    const std::vector<std::string>& locals = {}) {
    if(depth>128)throw Error("native IR nesting limit");
    auto fields=list(value);if(fields.size()!=4)throw Error("invalid native IR node");
    auto op=symbol(fields[0]);auto type=parse_type(fields[1]);auto payload=integer(fields[2]);auto children=list(fields[3]);
    if(op=="constant") {
        if(!children.empty() || (type==Type::Bool && payload!=0 && payload!=1))throw Error("invalid native IR constant");
        return type==Type::Bool?Value(bool(payload)):Value(payload);
    }
    if(op=="argument") {
        if(!children.empty() || payload<0 || static_cast<std::size_t>(payload)>=params.size())throw Error("invalid native IR argument");
        auto param=list(params[payload]);if(param.size()!=2 || parse_type(param[1])!=type)throw Error("invalid native IR argument type");return param[0];
    }
    if (op == "local") {
        if (!children.empty() || payload < 0 || static_cast<std::size_t>(payload) >= locals.size()
                || locals[payload].empty()) throw Error("invalid native IR local");
        return Symbol{locals[payload]};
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
constexpr unsigned ma
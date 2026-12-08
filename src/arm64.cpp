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
        name!=Value(Symbol{"codepoints->text"}) && name!=Value(Symbol{"text-contains?"}) &&
        result==Value(Symbol{":value"});
    return List{Symbol{"native-managed-ir-v1"},name,signature,result,
        standalone_atom ? Value(List{Symbol{"literal"},body}) :
        lower_managed_expression(body,slots,params,arithmetic_at,retain_bigints,false,named_codepoints,
                                 std::holds_alternative<Symbol>(name.data) &&
                                 name!=Value(Symbol{"dictionary-contains?"}) && name!=Value(Symbol{"text-length"}) &&
                                 result==Value(Symbol{":value"}) && std::holds_alternative<Pair>(body.data) &&
                                 managed_if(list(body)))};
}
struct TopLevelDefinition {
    Symbol name;
    Value literal;
    bool read_after_definition;
};
std::optional<TopLevelDefinition> standalone_definition(const List& forms) {
    const auto inspect = [](const List& definition, const Value* read)
        -> std::optional<TopLevelDefinition> {
        if (definition.size() != 3 || definition[0] != Value(Symbol{"def"}))
            return std::nullopt;
        const auto* name = std::get_if<Symbol>(&definition[1].data);
        if (!name || name->name().empty() || name->name().size() > laxis::native::managed_payload_limit
            || !managed_literal(definition[2], false)
            || (read && *read != definition[1])) return std::nullopt;
        return TopLevelDefinition{*name, definition[2], read != nullptr};
    };
    if (forms.size() != 3) return std::nullopt;
    const auto op = std::get_if<Symbol>(&forms[0].data);
    if (!op) return std::nullopt;
    if (op->name() == "def") return inspect(forms, nullptr);
    if (op->name() == "do" && std::holds_alternative<Pair>(forms[1].data))
        return inspect(list(forms[1]), &forms[2]);
    return std::nullopt;
}

struct TopLevelAssignment {
    TopLevelDefinition definition;
    Value literal;
};
std::optional<TopLevelAssignment> standalone_assignment(const List& forms) {
    if (forms.size()!=4 || forms[0]!=Value(Symbol{"do"})
        || !std::holds_alternative<Pair>(forms[1].data)
        || !std::holds_alternative<Pair>(forms[2].data)) return std::nullopt;
    const auto definition=standalone_definition(list(forms[1]));
    if (!definition || definition->read_after_definition) return std::nullopt;
    const auto assignment=list(forms[2]);
    const Value name=definition->name;
    if (assignment.size()!=3 || assignment[0]!=Value(Symbol{"set"})
        || assignment[1]!=name || forms[3]!=name || !managed_literal(assignment[2],false))
        return std::nullopt;
    return TopLevelAssignment{*definition,assignment[2]};
}

std::optional<List> standalone_literal_quasiquote(const List& forms) {
    if (forms.size()!=2 || forms.front()!=Value(Symbol{"quasiquote"})
        || (!std::holds_alternative<Nil>(forms[1].data)
            && !std::holds_alternative<Pair>(forms[1].data))) return std::nullopt;
    auto values=list(forms[1]);
    if (values.size()>=managed_slot_limit) return std::nullopt;
    for (const auto& value:values) {
        if (!managed_literal(value,true)) return std::nullopt;
        if (const auto* name=std::get_if<Symbol>(&value.data)) {
            const auto& text=name->name();
            if (text=="quasiquote" || text=="syntax-quote" || text=="unquote" || text=="unquote-splicing")
                return std::nullopt;
        }
    }
    return values;
}

struct UnquoteTemplate {
    List elements;
    std::vector<bool> spliced;
};
std::optional<UnquoteTemplate> standalone_unquote(const List& forms,bool allow_splice=false) {
    if (forms.size()!=2 || forms.front()!=Value(Symbol{"quasiquote"})
        || !std::holds_alternative<Pair>(forms[1].data)) return std::nullopt;
    const auto values=list(forms[1]);
    if (values.size()>=managed_slot_limit) return std::nullopt;
    // At depth one, an unquote is a list element, never the outer template itself.
    if (const auto* first=std::get_if<Symbol>(&values.front().data)) {
        const auto& text=first->name();
        if (text=="quasiquote" || text=="syntax-quote" || text=="unquote" || text=="unquote-splicing")
            return std::nullopt;
    }
    UnquoteTemplate result;
    bool has_unquote=false, has_splice=false;
    unsigned slots=1; // Reserve the result slot.
    for (const auto& value:values) {
        if (std::holds_alternative<Pair>(value.data)) {
            const auto part=list(value);
            if (part.size()!=2) return std::nullopt;
            const bool splice=part.front()==Value(Symbol{"unquote-splicing"});
            if (splice) {
                if (!allow_splice || !std::holds_alternative<Pair>(part[1].data)) return std::nullopt;
                const auto producer=list(part[1]);
                if (producer.empty() || producer.front()!=Value(Symbol{"list"})) return std::nullopt;
                // The guarded, ordinary list producer always yields a proper list.
                has_splice=true;
            } else if (part.front()!=Value(Symbol{"unquote"})) return std::nullopt;
            has_unquote=true;
            result.elements.push_back(lower_managed_expression(part[1],slots,{}));
            result.spliced.push_back(splice);
        } else {
            if (!managed_literal(value,true)) return std::nullopt;
            if (++slots>managed_slot_limit) throw Error("managed native slot limit exceeded");
            if (const auto* name=std::get_if<Symbol>(&value.data)) {
                const auto& text=name->name();
                if (text=="quasiquote" || text=="syntax-quote" || text=="unquote" || text=="unquote-splicing")
                    return std::nullopt;
            }
            result.elements.push_back(List{Symbol{"literal"},value});
            result.spliced.push_back(false);
        }
    }
    return has_unquote && has_splice==allow_splice
        ? std::optional<UnquoteTemplate>(std::move(result)) : std::nullopt;
}

bool standalone_callable_name(const Value& value) {
    const auto* name=std::get_if<Symbol>(&value.data);
    if (!name || name->name().empty() || name->name().starts_with(":")
        || name->name().starts_with("%") || pair_operation(value)) return false;
    // At a source call these names dispatch syntax, not the environment binding.
    static constexpr std::string_view syntax[]={
        "quote","hygienic-quote","syntax-quote","quasiquote","unquote","unquote-splicing",
        "defmacro","defreader","macro","defsymbol","defsetter","defcompiler-macro",
        "defphase-module","import-phase","compile-time","with-syntax-context","defoperative",
        "cond","if","try","handler-case","handler-bind","restart-case","unwind-protect",
        "do","def","set","fn","defn","defclass","defgeneric","defmethod",
        "parallel","for/list","let-values","let","loop"
    };
    return std::find(std::begin(syntax),std::end(syntax),name->name())==std::end(syntax);
}
struct TopLevelFunctionCall {
    std::string artifact;
    Value argument;
};
std::optional<TopLevelFunctionCall> standalone_function_call(const List& forms) {
    if (forms.size()!=3 || forms[0]!=Value(Symbol{"do"})
        || !std::holds_alternative<Pair>(forms[1].data)
        || !std::holds_alternative<Pair>(forms[2].data)) return std::nullopt;
    const auto definition=list(forms[1]);
    const auto call=list(forms[2]);
    if ((definition.size()!=4 && definition.size()!=5)
        || definition[0]!=Value(Symbol{"defn"})
        || !standalone_callable_name(definition[1])
        || call.size()!=2 || call[0]!=definition[1]
        || (!managed_literal(call[1],false) && !(managed_identity_definition(definition)
            && definition[3]==Value(Symbol{":f64"}) && std::holds_alternative<double>(call[1].data))))
        return std::nullopt;
    // Open only the existing named native subset, with an exact one-argument entry.
    if (list(definition[2]).size()!=1) return std::nullopt;
    const auto source=repr(forms[1]);
    if (read_one(source)!=forms[1]) return std::nullopt;
    const auto bytes=laxis::native::make_pair_artifact(source);
    return TopLevelFunctionCall{{reinterpret_cast<const char*>(bytes.data()),bytes.size()},call[1]};
}

std::optional<std::string> standalone_type_of(const List& form) {
    if (form.size()!=2 || form[0]!=Value(Symbol{"type-of"})) return std::nullopt;
    const auto& operand=form[1];
    // These operands are evaluated without consulting any additional live binding.
    if (std::holds_alternative<Nil>(operand.data) || std::holds_alternative<bool>(operand.data)
            || std::holds_alternative<std::int64_t>(operand.data) || std::holds_alternative<double>(operand.data)
            || std::holds_alternative<Text>(operand.data))
        return native_pair::value_type_name(operand);
    if (!std::holds_alternative<Pair>(operand.data)) return std::nullopt;
    const auto quoted=list(operand);
    if (quoted.size()==2 && quoted[0]==Value(Symbol{"quote"}) && std::holds_alternative<Symbol>(quoted[1].data))
        return native_pair::value_type_name(quoted[1]);
    return std::nullopt;
}
struct NamedLiteralTypeOf {
    unsigned arity;
    std::string type_name;
};
std::optional<NamedLiteralTypeOf> named_literal_type_of(const List& forms) {
    if (forms.size()!=4 || forms[0]!=Value(Symbol{"defn"})
        || !std::holds_alternative<Symbol>(forms[1].data)
        || !std::holds_alternative<Pair>(forms[3].data)) return std::nullopt;
    auto type_name=standalone_type_of(list(forms[3]));
    if (!type_name) return std::nullopt;
    const auto params=managed_params(forms[2]);
    if (forms[1]==Value(Symbol{"type-of"})
        || std::find(params.begin(),params.end(),"type-of")!=params.end())
        throw Error("compiled definition shadows required type-of primitive");
    // Literal/quote operand and the enclosing call each retain their source site.
    if (params.size()+2>managed_slot_limit) throw Error("managed native slot limit exceeded");
    return NamedLiteralTypeOf{static_cast<unsigned>(params.size()),std::move(*type_name)};
}
unsigned self_tail_sites(std::string_view name,const Value& body) {
    if (!std::holds_alternative<Pair>(body.data)) return 0;
    const auto form=list(body);
    if (form.empty()) return 0;
    const auto* op=std::get_if<Symbol>(&form.front().data);
    if (op && !op->lexical_context && op->name()==name) return 1;
    return managed_if(form)
        ? self_tail_sites(name,form[2])+self_tail_sites(name,form[3]) : 0;
}
const Symbol* verified_terminal_target(const List& form,std::string_view self) {
    if (form.size()!=2 || !standalone_callable_name(form.front()) ||
        !std::holds_alternative<Symbol>(form[1].data)) return nullptr;
    const auto& target=std::get<Symbol>(form.front().data);
    return !target.lexical_context && target.name()!=self ? &target : nullptr;
}
struct VerifiedTerminalSites {
    unsigned count=0;
    std::string name;
};
VerifiedTerminalSites verified_terminal_sites(std::string_view self,const Value& source) {
    if (!std::holds_alternative<Pair>(source.data)) return {};
    const auto form=list(source);
    if (managed_if(form)) {
        auto yes=verified_terminal_sites(self,form[2]);
        auto no=verified_terminal_sites(self,form[3]);
        if (!yes.count) return no;
        yes.count+=no.count;
        return yes;
    }
    const auto* target=verified_terminal_target(form,self);
    return target ? VerifiedTerminalSites{1,target->name()} : VerifiedTerminalSites{};
}
bool two_tail_let(std::string_view name,const Value& body) {
    if (!std::holds_alternative<Pair>(body.data) || !is_list(body)) return false;
    const auto form=list(body);
    if (!managed_if(form)) return false;
    for (const auto i:{2u,3u}) {
        if (!std::holds_alternative<Pair>(form[i].data) || !is_list(form[i])) continue;
        const auto lexical=managed_lexical_let(list(form[i]));
        const auto& other=form[5-i];
        if (std::holds_alternative<Pair>(other.data) &&
            conditional_lexical_scope<false>(list(other))) continue;
        if (lexical && lexical->names.size()==1 && self_tail_sites(name,lexical->body)==2 &&
            !self_tail_sites(name,other) && !verified_terminal_sites(name,lexical->body).count) return true;
    }
    return false;
}
bool single_tail_let(std::string_view self,const Value& source) {
    unsigned lexicals=0, edges=0;
    const auto visit=[&](auto&& walk,const Value& value,bool lexical,unsigned depth) -> bool {
        if (depth>24) return false;
        if (!std::holds_alternative<Pair>(value.data) || !is_list(value)) return !std::holds_alternative<Pair>(value.data);
        const auto form=list(value);
        if (managed_if(form)) return walk(walk,form[2],lexical,depth+1) && walk(walk,form[3],lexical,depth+1);
        if (!lexical && depth) if (const auto block=managed_lexical_let(form))
            return block->names.size()==1 && ++lexicals==1 && walk(walk,block->body,true,depth+1);
        if (!form.empty() && form[0]==Value(Symbol{std::string(self)})) return lexical && ++edges==1;
        return verified_terminal_target(form,self)==nullptr;
    };
    return std::holds_alternative<Pair>(source.data) && is_list(source) && managed_if(list(source)) &&
        visit(visit,source,false,0) && lexicals==1 && edges==1;
}
std::optional<Value> local_predicate_tail(std::string_view self,const List& signature,const Value& body) {
    if (signature.size()!=2 || !std::holds_alternative<Symbol>(signature[0].data) ||
        !std::holds_alternative<Symbol>(signature[1].data) || signature[0]==signature[1] ||
        signature[0]==Value(Symbol{std::string(self)}) || signature[1]==Value(Symbol{std::string(self)}) ||
        !standalone_callable_name(signature[0]) || !standalone_callable_name(signature[1]) ||
        !std::holds_alternative<Pair>(body.data))
        return std::nullopt;
    const auto outer=list(body);
    if (!managed_if(outer) || outer[1]!=Value(List{Symbol{"null?"},signature[1]}) ||
        !std::holds_alternative<bool>(outer[2].data) || !std::holds_alternative<Pair>(outer[3].data))
        return std::nullopt;
    const auto inner=list(outer[3]);
    if (!managed_if(inner) ||
        inner[1]!=Value(List{signature[0],List{Symbol{"car"},signature[1]}}))
        return std::nullopt;
    const auto stop=std::get<bool>(outer[2].data);
    const auto& recursive=inner[stop ? 2 : 3];
    const auto& immediate=inner[stop ? 3 : 2];
    if (immediate!=Value(!stop) ||
        recursive!=Value(List{Symbol{std::string(self)},signature[0],List{Symbol{"cdr"},signature[1]}}))
        return std::nullopt;
    return inner[1];
}
Value lower_named_tail(const Value& source,unsigned& slots,
                       const std::vector<std::string>& params,std::string_view self,
                       const Value* predicate_call=nullptr,bool lexical_tail=false,unsigned outer_arity=0) {
    if (!std::holds_alternative<Pair>(source.data))
        return lower_managed_expression(source,slots,params);
    const auto form=list(source);
    if (lexical_tail) if (const auto lexical=managed_lexical_let(form)) {
        const auto names=managed_params(Value(lexical->names));
        if (names.size()!=1 || names.front()==self || names.front()=="let" ||
            std::find(params.begin(),params.end(),"let")!=params.end() ||
            std::find(params.begin(),params.end(),names.front())!=params.end())
            throw Error("invalid or shadowing managed native tail let");
        auto initializer=lower_managed_expression(lexical->initializers.front(),slots,params);
        auto nested=params;
        nested.push_back(names.front());
        auto body=lower_named_tail(lexical->body,slots,nested,self,nullptr,false,
            static_cast<unsigned>(params.size()));
        return List{Symbol{"managed-tail-let"},lexical->names.front(),std::move(initializer),std::move(body)};
    }
    const auto operand=[&](const Value& value) -> Value {
        if (outer_arity && std::holds_alternative<Pair>(value.data) && is_list(value)) {
            const auto operation=list(value);
            if (named_sorted_set_call(operation)) return lower_named_sorted_set(operation,slots,params);
            if (operation.size()==3 && operation[0]==Value(Symbol{"append"}) &&
                std::holds_alternative<Pair>(operation[2].data) && is_list(operation[2])) {
                const auto indexed=list(operation[2]);
                if (named_dictionary_at_call(indexed)) {
                    if (std::find(params.begin(),params.end(),"append")!=params.end() ||
                        ++slots>managed_slot_limit)
                        throw Error("invalid or shadowing managed native indexed append");
                    auto pending=lower_managed_expression(operation[1],slots,params);
                    auto links=lower_named_dictionary_at(indexed,slots,params);
                    return List{operation[0],std::move(pending),std::move(links)};
                }
            }
        }
        return lower_managed_expression(value,slots,params);
    };
    if (managed_if(form)) {
        if (++slots>managed_slot_limit) throw Error("managed native slot limit exceeded");
        auto test=[&] {
            if (predicate_call && std::get_if<Pair>(&form[1].data) &&
                std::get<Pair>(form[1].data)==std::get<Pair>(predicate_call->data)) {
                if (++slots>managed_slot_limit) throw Error("managed native slot limit exceeded");
                auto operand=lower_managed_expression(list(form[1])[1],slots,params);
                return Value(List{Symbol{"managed-local-predicate"},std::move(operand)});
            }
            return operand(form[1]);
        }();
        auto yes=lower_named_tail(form[2],slots,params,self,predicate_call,lexical_tail,outer_arity);
        auto no=lower_named_tail(form[3],slots,params,self,predicate_call,lexical_tail,outer_arity);
        return List{form.front(),std::move(test),std::move(yes),std::move(no)};
    }
    if (const auto* target=verified_terminal_target(form,self)) {
        // This terminal edge accepts only a local parameter. Invoking a dynamic callee or
        // evaluating another call as an argument is outside this verified composition ABI.
        const auto operand=std::find(params.begin(),params.end(),symbol(form[1]));
        if (operand==params.end() || std::find(params.begin(),params.end(),target->name())!=params.end())
            throw Error("managed native terminal requires an unshadowed name and local argument");
        if (++slots>managed_slot_limit) throw Error("managed native slot limit exceeded");
        return List{Symbol{"managed-verified-terminal"},List{Symbol{"argument"},
                static_cast<std::int64_t>(operand-params.begin())}};
    }
    const auto* op=form.empty() ? nullptr : std::get_if<Symbol>(&form.front().data);
    if (!op || op->name()!=self) return lower_managed_expression(source,slots,params);
    if (form.size()!=(outer_arity ? outer_arity : params.size())+1)
        throw Error("native managed tail call argument count mismatch");
    if (++slots>managed_slot_limit) throw Error("managed native slot limit exceeded");
    List tail{Symbol{"managed-self-tail"}};
    for (std::size_t i=1;i<form.size();++i)
        tail.push_back(operand(form[i]));
    return tail;
}
struct ManagedTailPlan {
    Value body;
    unsigned arity;
};
std::optional<ManagedTailPlan> named_managed_self_tail(const List& forms) {
    if (forms.size()!=4 || forms[0]!=Value(Symbol{"defn"})
        || !std::holds_alternative<Pair>(forms.back().data)) return std::nullopt;
    const auto* name=std::get_if<Symbol>(&forms[1].data);
    if (!name || name->lexical_context) return std::nullopt;
    const auto& self=name->name();
    // A verified self edge authenticates this exact artifact owner at runtime.
    // Private names here do not become legal import targets or external terminal callees.
    const bool private_self=self.starts_with('%') && standalone_callable_name(Symbol{self.substr(1)});
    if (!private_self && !standalone_callable_name(forms[1])) return std::nullopt;
    const auto terminals=verified_terminal_sites(self,forms.back()).count;
    const auto double_lexical_tail=two_tail_let(self,forms.back());
    const auto single_lexical_tail=!double_lexical_tail && single_tail_let(self,forms.back());
    const auto lexical_tail=double_lexical_tail || single_lexical_tail;
    const auto tails=double_lexical_tail ? 2u : single_lexical_tail ? 1u : self_tail_sites(self,forms.back());
    if (!tails || tails>2 || terminals>(private_self || tails==2 ? 0u : 1u))
        return std::nullopt;
    const auto signature=list(forms[2]);
    // The trampoline only handles untyped fixed arguments. No silently removed type checks.
    if (signature.empty() || signature.size()>8 ||
        !std::all_of(signature.begin(),signature.end(),[](const auto& parameter) {
            return std::holds_alternative<Symbol>(parameter.data);
        })) return std::nullopt;
    const auto params=managed_params(forms[2]);
    if (std::find(params.begin(),params.end(),self)!=params.end()) return std::nullopt;
    auto arity=static_cast<unsigned>(params.size());
    auto slots=arity;
    const auto predicate_call=local_predicate_tail(self,signature,forms.back());
    return ManagedTailPlan{lower_named_tail(forms.back(),slots,params,self,
                                            predicate_call ? &*predicate_call : nullptr,lexical_tail),arity};
}
bool literal_error_branch(const List& form) {
    return form.size()==2 && form.front()==Value(Symbol{"error"})
        && std::holds_alternative<Text>(form[1].data);
}
bool has_literal_error_branch(const Value& source) {
    if (!std::holds_alternative<Pair>(source.data)) return false;
    const auto form=list(source);
    if (managed_if(form)) return has_literal_error_branch(form[2]) || has_literal_error_branch(form[3]);
    return literal_error_branch(form);
}
Value lower_named_error_branches(const Value& source,unsigned& slots,const std::vector<std::string>& params) {
    if (!std::holds_alternative<Pair>(source.data)) return lower_managed_expression(source,slots,params);
    const auto form=list(source);
    if (managed_if(form)) {
        if (++slots>managed_slot_limit) throw Error("managed native slot limit exceeded");
        auto test=lower_managed_expression(form[1],slots,params);
        auto yes=lower_named_error_branches(form[2],slots,params);
        auto no=lower_named_error_branches(form[3],slots,params);
        return List{form.front(),std::move(test),std::move(yes),std::move(no)};
    }
    if (literal_error_branch(form)) {
        if (++slots>managed_slot_limit) throw Error("managed native slot limit exceeded");
        return List{Symbol{"managed-literal-error"},lower_managed_expression(form[1],slots,params)};
    }
    return lower_managed_expression(source,slots,params);
}
struct NamedLiteralErrorPlan {
    Value body;
    unsigned arity;
};
std::optional<NamedLiteralErrorPlan> named_literal_error_branches(const List& forms) {
    if (forms.size()!=4 || forms.front()!=Value(Symbol{"defn"}) || !standalone_callable_name(forms[1])
        || forms[1]==Value(Symbol{"error"}) || !std::holds_alternative<Pair>(forms.back().data)
        || !managed_if(list(forms.back())) || !has_literal_error_branch(forms.back()))
        return std::nullopt;
    const auto params=managed_params(forms[2]);
    if (std::find(params.begin(),params.end(),"error")!=params.end()) return std::nullopt;
    const auto arity=static_cast<unsigned>(params.size());
    auto slots=arity;
    return NamedLiteralErrorPlan{lower_named_error_branches(forms.back(),slots,params),arity};
}
std::optional<NamedLiteralErrorPlan> named_lexical_error_guard(const List& forms) {
    if (forms.size()!=4 || forms[0]!=Value(Symbol{"defn"}) || !is_list(forms[2]) || !is_list(forms[3]))
        return {};
    if (forms[1]!=Value(Symbol{"%wiki-require"}) &&
        (!standalone_callable_name(forms[1]) || forms[1]==Value(Symbol{"error"})))
        return {};
    const auto signature=list(forms[2]);
    const auto body=list(forms[3]);
    if (signature.size()!=2 || signature[0]==signature[1] ||
        !std::all_of(signature.begin(),signature.end(),standalone_callable_name) ||
        signature[0]==Value(Symbol{"error"}) || signature[1]==Value(Symbol{"error"}) ||
        !managed_if(body) || body[1]!=signature[0] || !std::holds_alternative<Unit>(body[2].data) ||
        body[3]!=Value(List{Symbol{"error"},signature[1]}))
        return {};
    return NamedLiteralErrorPlan{List{body[0],List{Symbol{"argument"},std::int64_t{0}},
        List{Symbol{"literal"},body[2]},
        List{Symbol{"managed-literal-error"},List{Symbol{"argument"},std::int64_t{1}}}},2};
}
const Symbol* verified_named_argument_target(std::string_view self,const List& form) {
    if (form.size()<3 || form.size()>9 || !standalone_callable_name(form.front())) return nullptr;
    const auto& target=std::get<Symbol>(form.front().data);
    if (target.lexical_context || target.name()==self || target.name()=="at" || target.name()=="error")
        return nullptr;
    if ((target.name()=="raw-slot" || target.name()=="raw-set-slot") && raw_slot_key(Value(form))) return nullptr;
    return &target;
}
struct VerifiedNamedArgumentSites {
    unsigned count=0;
    std::string name;
    unsigned arity=0;
};
VerifiedNamedArgumentSites verified_named_argument_sites(std::string_view self,const Value& source) {
    if (!std::holds_alternative<Pair>(source.data)) return {};
    const auto form=list(source);
    if (managed_if(form)) {
        auto yes=verified_named_argument_sites(self,form[2]);
        auto no=verified_named_argument_sites(self,form[3]);
        if (!yes.count) return no;
        yes.count+=no.count;
        return yes;
    }
    const auto* target=verified_named_argument_target(self,form);
    return target ? VerifiedNamedArgumentSites{1,target->name(),static_cast<unsigned>(form.size()-1)}
                  : VerifiedNamedArgumentSites{};
}
bool owned_native_predicate(const Value& source) {
    if (auto nested=native_pair::literal_named_captured_call_factory(Nil{},source))
        return nested->shape==native_pair::CapturedCallShape::CurryLiveAdd;
    if (!std::holds_alternative<Pair>(source.data) || !is_list(source)) return false;
    const auto lambda=list(source);
    if (lambda.size()!=3 || lambda.front()!=Value(Symbol{"fn"}) ||
        !std::holds_alternative<Pair>(lambda[1].data) || !is_list(lambda[1]) ||
        !std::holds_alternative<Pair>(lambda[2].data) || !is_list(lambda[2])) return false;
    const auto parameter=list(lambda[1]);
    const auto body=list(lambda[2]);
    return parameter.size()==1 && standalone_callable_name(parameter[0]) &&
        !symbol(parameter.front()).starts_with("&") && body.size()==3 &&
        (body.front()==Value(Symbol{">"}) || body.front()==Value(Symbol{"+"}) ||
         body.front()==Value(Symbol{"*"})) &&
        body[1]==parameter.front() && std::holds_alternative<std::int64_t>(body[2].data);
}
struct VerifiedImportTree {
    std::string_view self;
    std::vector<native_pair::VerifiedImportSite> sites;
    unsigned pending=0;
    bool may_own_predicate=false;
    unsigned owned_predicates=0;
    bool owns_force_operand=false;
    void begin(unsigned slots) {
        if (++pending+slots>managed_slot_limit) throw Error("managed native slot limit exceeded");
    }
    void finish(unsigned& slots) {
        --pending;
        if (++slots>managed_slot_limit) throw Error("managed native slot limit exceeded");
    }
};
const Symbol* verified_import_tree_target(std::string_view self,const List& form) {
    if (form.size()<2 || form.size()>9 || !standalone_callable_name(form.front())) return nullptr;
    const auto& target=std::get<Symbol>(form.front().data);
    if (target.lexical_context || target.name()==self || target.name()=="at" || target.name()=="error") return nullptr;
    if ((target.name()=="raw-slot" || target.name()=="raw-set-slot") && raw_slot_key(Value(form))) return nullptr;
    return &target;
}
Value lower_verified_argument(const Value&,unsigned&,const std::vector<std::string>&,
                              VerifiedImportTree* tree=nullptr,unsigned depth=0,bool owns_operand=false);
Value lower_verified_import(const Value& source,const List& form,const Symbol& target,unsigned& slots,
                            const std::vector<std::string>& params,VerifiedImportTree& tree,unsigned depth,
                            bool live_minus=false) {
    if (depth>=2 || tree.sites.size()>=8 ||
        std::find(params.begin(),params.end(),target.name())!=params.end())
        throw Error("invalid or shadowed managed import tree call");
    tree.begin(slots);
    List lowered{Symbol{"managed-verified-arguments"}};
    if (!depth && tree.may_own_predicate && params.empty() && target.name()=="with-semaphore") {
        if (const auto capacity=native_pair::literal_scoped_semaphore_capacity(source)) {
            if (slots+4>=managed_slot_limit) throw Error("managed native slot limit exceeded");
            slots+=4;
            tree.owned_predicates=1;
            lowered.emplace_back(List{Symbol{"managed-semaphore-operand"},List{Symbol{"literal"},*capacity}});
            lowered.emplace_back(List{Symbol{"literal"},form[2]});
            lowered.emplace_back(List{Symbol{"managed-owned-predicate"},form[3]});
            tree.finish(slots);
            tree.sites.push_back({slots-1,target.name(),3,source});
            return lowered;
        }
    }
    for (std::size_t i=1;i<form.size();++i) {
        if (depth==0 && params.empty() && tree.self.empty() &&
            (native_pair::closed_literal_quote_call(source) ||
             ((target.name()=="wiki" || target.name()=="g-wiki") && native_pair::bundled_wiki_call(source)))) {
            if (++slots>managed_slot_limit) throw Error("managed native slot limit exceeded");
            lowered.emplace_back(List{Symbol{"managed-closed-source-quote"}});
        } else if (live_minus) {
            if (form.size()!=2 || depth || form[i]!=Value(Symbol{"-"}) ||
                ++slots>managed_slot_limit)
                throw Error("invalid live subtraction callback source");
            lowered.emplace_back(List{Symbol{"managed-live-minus-callback"}});
        } else if ((depth==0 || (depth==1 && tree.owns_force_operand)) &&
            i==1 && form.size()==2 && params.empty() && target.name()=="make-promise" &&
            native_pair::literal_owned_nullary_action(form[i])) {
            if (++slots>managed_slot_limit) throw Error("managed native slot limit exceeded");
            ++tree.owned_predicates;
            lowered.emplace_back(List{Symbol{"managed-owned-predicate"},form[i]});
        } else if (depth==0 && i==2 && tree.owned_predicates==1 &&
            native_pair::literal_owned_predicate_quote(form[i])) {
            if (++slots>managed_slot_limit) throw Error("managed native slot limit exceeded");
            lowered.emplace_back(List{Symbol{"managed-owned-quote"}});
        } else {
            lowered.push_back(lower_verified_argument(form[i],slots,params,&tree,depth+1,depth==0 && (i==1 || (i==2 && tree.owned_predicates==1))));
        }
    }
    tree.finish(slots);
    if (tree.sites.size()>=8) throw Error("managed import tree site limit exceeded");
    tree.sites.push_back({slots-1,target.name(),static_cast<unsigned>(form.size()-1),source});
    return lowered;
}
Value lower_verified_argument(const Value& source,unsigned& slots,const std::vector<std::string>& params,
                              VerifiedImportTree* tree,unsigned depth,bool owns_operand) {
    if (tree && (std::holds_alternative<double>(source.data) || std::holds_alternative<bool>(source.data))) {
        if (++slots>managed_slot_limit) throw Error("managed native slot limit exceeded");
        return List{Symbol{"literal"},source};
    }
    if (tree && std::holds_alternative<BigInt>(source.data))
        throw Error("retained BigInt is outside managed import trees");
    if (std::holds_alternative<Symbol>(source.data) || std::holds_alternative<std::int64_t>(source.data)
        || std::holds_alternative<Nil>(source.data) || std::holds_alternative<BigInt>(source.data))
        return lower_managed_expression(source,slots,params,false,true);
    if (!std::holds_alternative<Pair>(source.data)) throw Error("unsupported native verified argument");
    if (tree && tree->may_own_predicate && tree->owned_predicates<2 && params.empty() &&
        owns_operand && owned_native_predicate(source)) {
        if (++slots>managed_slot_limit) throw Error("managed native slot limit exceeded");
        ++tree->owned_predicates;
        return List{Symbol{"managed-owned-predicate"},source};
    }
    const auto form=list(source);
    if (form.size()==3 && form[0]==Value(Symbol{"at"}) && std::holds_alternative<Symbol>(form[1].data)
        && std::holds_alternative<std::int64_t>(form[2].data)) {
        if (std::find(params.begin(),params.end(),"at")!=params.end())
            throw Error("shadowing native verified argument at");
        if (++slots>managed_slot_limit) throw Error("managed native slot limit exceeded");
        auto input=lower_managed_expression(form[1],slots,params);
        auto index=lower_managed_expression(form[2],slots,params);
        return List{Symbol{"managed-verified-at"},std::move(input),std::move(index)};
    }
    if (tree)
        if (const auto* target=verified_import_tree_target(tree->self,form))
            return lower_verified_import(source,form,*target,slots,params,*tree,depth);
    const auto* entry=form.empty() ? nullptr : pair_operation(form.front());
    if (!entry || !entry->accepts(form.size()-1) ||
        (entry->thunk!=PairThunk::Add && entry->thunk!=PairThunk::Subtract &&
         entry->thunk!=PairThunk::Multiply && entry->thunk!=PairThunk::Car && entry->thunk!=PairThunk::List &&
         !(tree && (entry->thunk==PairThunk::Divide || entry->thunk==PairThunk::NumericEqual))))
        throw Error("unsupported native verified argument");
    if (std::find(params.begin(),params.end(),entry->name)!=params.end())
        throw Error("shadowing native verified argument");
    if (tree) tree->begin(slots);
    else if (++slots>managed_slot_limit) throw Error("managed native slot limit exceeded");
    List lowered{form.front()};
    for (std::size_t i=1;i<form.size();++i)
        lowered.push_back(lower_verified_argument(form[i],slots,params,tree,depth));
    if (tree) tree->finish(slots);
    return lowered;
}
Value lower_verified_terminal_branch(const Value& source,unsigned& slots,
                                    const std::vector<std::string>& params,std::string_view self) {
    if (std::holds_alternative<Pair>(source.data)) {
        const auto form=list(source);
        if (managed_if(form)) {
            if (++slots>managed_slot_limit) throw Error("managed native slot limit exceeded");
            auto test=lower_managed_expression(form[1],slots,params);
            auto yes=lower_verified_terminal_branch(form[2],slots,params,self);
            auto no=lower_verified_terminal_branch(form[3],slots,params,self);
            return List{form.front(),std::move(test),std::move(yes),std::move(no)};
        }
        if (verified_named_argument_target(self,form)) {
            if (++slots>managed_slot_limit) throw Error("managed native slot limit exceeded");
            List lowered{Symbol{"managed-verified-arguments"}};
            for (std::size_t i=1;i<form.size();++i)
                lowered.push_back(lower_verified_argument(form[i],slots,params));
            return lowered;
        }
    }
    return lower_named_error_branches(source,slots,params);
}
struct PrivateLexicalTailPlan {
    ManagedTailPlan program;
    std::vector<native_pair::VerifiedImportSite> sites;
};
const Symbol* private_tail_callee(const List& call,std::string_view self) {
    if (call.size()<2 || call.size()>3) return nullptr;
    const auto* name=std::get_if<Symbol>(&call.front().data);
    if (!name || name->lexical_context || name->name()==self || !name->name().starts_with('%') ||
        !standalone_callable_name(Value(Symbol{name->name().substr(1)}))) return nullptr;
    return name;
}
Value lower_private_lexical_tail(const Value& source,unsigned& slots,std::vector<std::string> params,
                                VerifiedImportTree& tree,unsigned arity,bool tail,bool allow_let) {
    if (!std::holds_alternative<Pair>(source.data))
        return lower_managed_expression(source,slots,params);
    const auto form=list(source);
    if (tree.self=="%wiki-intersect") {
        if (named_dictionary_get_call(form) && managed_dictionary_key_accessor(form[2]))
            return lower_named_dictionary_lookup(form,slots,params);
        if (form.size()==2 && form[0]==Value(Symbol{"cdr"}) &&
            std::holds_alternative<Symbol>(form[1].data)) {
            if (++slots>managed_slot_limit || std::find(params.begin(),params.end(),"cdr")!=params.end())
                throw Error("invalid or shadowed private dictionary cdr");
            return List{Symbol{"managed-checked-cdr"},lower_managed_expression(form[1],slots,params)};
        }
        if (form.size()==3 && form[0]==Value(Symbol{"filter"}) && is_list(form[1])) {
            const auto lambda=list(form[1]);
            if (lambda.size()!=3 || !is_list(lambda[2])) throw Error("invalid private dictionary filter lambda");
            const auto predicate=list(lambda[2]);
            if (predicate.size()!=3 || !dictionary_filter(source,List{form[2],predicate[1]}) ||
                std::find(params.begin(),params.end(),"filter")!=params.end() ||
                std::find(params.begin(),params.end(),"fn")!=params.end() ||
                std::find(params.begin(),params.end(),"dictionary-contains?")!=params.end() ||
                (slots+=4)>managed_slot_limit)
                throw Error("invalid private dictionary filter source");
            return List{Symbol{"managed-captured-dictionary-filter"},form[1],
                lower_managed_expression(form[2],slots,params),lower_managed_expression(predicate[1],slots,params)};
        }
    }
    if (allow_let) if (const auto lexical=managed_lexical_let(form)) {
        const auto names=managed_params(Value(lexical->names));
        if (names.size()!=1 || names.front()==tree.self || names.front()=="let" ||
            std::find(params.begin(),params.end(),"let")!=params.end() ||
            std::find(params.begin(),params.end(),names.front())!=params.end())
            throw Error("invalid or shadowed private tail let");
        auto initializer=lower_private_lexical_tail(lexical->initializers.front(),slots,params,tree,arity,false,false);
        params.push_back(names.front());
        auto body=lower_private_lexical_tail(lexical->body,slots,params,tree,arity,tail,false);
        return List{Symbol{"managed-tail-let"},lexical->names.front(),std::move(initializer),std::move(body)};
    }
    const auto* head=std::get_if<Symbol>(&form.front().data);
    if (!head || head->lexical_context) throw Error("invalid private tail operation");
    const auto& name=head->name();
    if (std::find(params.begin(),params.end(),name)!=params.end())
        throw Error("shadowing private tail operation");
    const auto* private_member=private_tail_callee(form,tree.self);
    const auto own=name==tree.self;
    const auto conditional=managed_if(form);
    const auto* op=pair_operation(form.front());
    if (own && (!tail || form.size()!=arity+1))
        throw Error("invalid private self tail application");
    if (!private_member && !own && !conditional &&
        (!op || !op->accepts(form.size()-1) ||
         (op->thunk!=PairThunk::Cons && op->thunk!=PairThunk::Car && op->thunk!=PairThunk::Cdr &&
          op->thunk!=PairThunk::Reverse && op->thunk!=PairThunk::IsNull)))
        throw Error("unsupported private tail operation");
    tree.begin(slots);
    List lowered{own ? Value(Symbol{"managed-self-tail"}) :
                 private_member ? Value(Symbol{"managed-verified-arguments"}) : form.front()};
    for (std::size_t i=1;i<form.size();++i)
        lowered.push_back(lower_private_lexical_tail(form[i],slots,params,tree,arity,
            conditional && i>=2 && tail,conditional && i>=2 && allow_let));
    tree.finish(slots);
    if (private_member) {
        if (tree.sites.size()==4) throw Error("private tail call-site limit exceeded");
        tree.sites.push_back({slots-1,name,static_cast<unsigned>(form.size()-1),source});
    }
    return lowered;
}
bool original_wiki_intersection_shape(std::string_view self,const List& params,const Value& source) {
    if (self!="%wiki-intersect" || params.size()!=3 || !is_list(source) ||
        !std::all_of(params.begin(),params.end(),standalone_callable_name)) return false;
    const auto outer=list(source);
    if (!managed_if(outer) || outer[1]!=Value(List{Symbol{"null?"},params[0]}) ||
        !std::holds_alternative<Nil>(outer[2].data) || !is_list(outer[3])) return false;
    const auto inner=list(outer[3]);
    if (!managed_if(inner) || inner[1]!=Value(List{Symbol{"null?"},params[1]}) ||
        inner[2]!=params[0] || !is_list(inner[3])) return false;
    const auto block=managed_lexical_let(list(inner[3]));
    if (!block || block->names.size()!=1 || !is_list(block->body)) return false;
    const auto keys=block->names[0];
    const auto initializer=native_pair::private_dictionary_import(self,List{params[2],params[1]},
        block->initializers.front());
    if (!initializer || list(initializer->lookup)[1]!=params[2]) return false;
    const auto tail=list(block->body);
    return tail.size()==4 && tail[0]==Value(Symbol{std::string(self)}) &&
        dictionary_filter(tail[1],List{params[0],keys}).has_value() &&
        tail[2]==Value(List{Symbol{"cdr"},params[1]}) && tail[3]==params[2];
}
std::optional<PrivateLexicalTailPlan> private_lexical_tail_plan(const Value& signature,std::string_view self,
                                                               const Value& body) {
    const auto dictionary_intersection=self=="%wiki-intersect" && is_list(signature) &&
        original_wiki_intersection_shape(self,list(signature),body);
    if (!self.starts_with('%') || !standalone_callable_name(Value(Symbol{std::string(self.substr(1))})) ||
        (!dictionary_intersection && !two_tail_let(self,body)) || !is_list(signature)) return std::nullopt;
    const auto formal=list(signature);
    if (formal.size()!=3 || !std::all_of(formal.begin(),formal.end(),[](const auto& value) {
            return std::holds_alternative<Symbol>(value.data);
        })) return std::nullopt;
    try {
        const auto params=managed_params(signature);
        auto slots=3u;
        VerifiedImportTree tree{self,{}};
        auto code=lower_private_lexical_tail(body,slots,params,tree,3,true,true);
        if (dictionary_intersection) {
            if (tree.sites.size()!=1 || tree.sites[0].name!="%wiki-key-set" || tree.sites[0].arity!=1) return std::nullopt;
        } else if (tree.sites.size()!=4) return std::nullopt;
        return PrivateLexicalTailPlan{ManagedTailPlan{std::move(code),3},std::move(tree.sites)};
    } catch (const Error&) { return std::nullopt; }
}
struct NestedTailScopes {
    unsigned lexicals=0, edges=0;
    bool lazy=false;
    std::vector<native_pair::VerifiedImportSite> calls;
};
Value lower_nested_tail_operand(const Value& source,unsigned& slots,
        const std::vector<std::string>& params,std::string_view self,NestedTailScopes& state) {
    if (state.lazy && std::holds_alternative<Pair>(source.data) && is_list(source)) {
        const auto call=list(source);
        if (!call.empty() && std::holds_alternative<Symbol>(call.front().data)) {
            const auto& name=symbol(call.front());
            if (name=="lazy-list?" || name=="force" || name=="take-step") {
                const auto arity=name=="take-step" ? 3u : 1u;
                if (call.size()!=arity+1 || std::find(params.begin(),params.end(),name)!=params.end())
                    throw Error("invalid managed lazy take operand");
                List args{Symbol{"managed-verified-arguments"}};
                if (name=="force") {
                    const auto* key=raw_slot_key(call[1]);
                    if (!key || *key!=Value(Symbol{"promise"}))
                        throw Error("managed lazy take requires the checked promise field");
                    auto operand=lower_lexical_raw_slot(call[1],slots,params,self);
                    if (!operand) throw Error("invalid managed lazy take promise operand");
                    args.push_back(std::move(*operand));
                } else for (std::size_t n=1;n<call.size();++n) {
                    if (!std::holds_alternative<Symbol>(call[n].data))
                        throw Error("managed lazy take import requires a local argument");
                    args.push_back(lower_managed_expression(call[n],slots,params));
                }
                if (++slots>managed_slot_limit || state.calls.size()>=3)
                    throw Error("managed lazy take operand site limit exceeded");
                state.calls.push_back({slots-1,name,arity,source});
                return args;
            }
        }
    }
    return lower_managed_expression(source,slots,params);
}
Value lower_nested_self_tail(const Value& source,unsigned& slots,std::vector<std::string> params,
    std::string_view self,unsigned arity,NestedTailScopes& state,unsigned depth=0) {
    if (depth>=10) throw Error("managed nested tail source nesting exceeds limit");
    if (!std::holds_alternative<Pair>(source.data))
        return lower_managed_expression(source,slots,params);
    const auto form=list(source);
    if (const auto lexical=managed_lexical_let(form)) {
        const auto names=managed_params(Value(lexical->names));
        if (names.size()!=1 || names.front()==self || names.front()=="let" ||
            std::find(params.begin(),params.end(),"let")!=params.end() ||
            std::find(params.begin(),params.end(),names.front())!=params.end())
            throw Error("invalid or shadowing managed nested tail binding");
        auto init=lower_nested_tail_operand(lexical->initializers.front(),slots,params,self,state);
        params.push_back(names.front());
        auto body=lower_nested_self_tail(lexical->body,slots,std::move(params),self,arity,state,depth+1);
        // Structural source sites are stored in lexical postorder.
        const auto scope=state.lexicals++;
        if (state.lexicals>2) throw Error("too many managed nested tail scopes");
        return List{Symbol{"managed-nested-tail-let"},lexical->names.front(),std::move(init),std::move(body),
                    std::int64_t(scope)};
    }
    if (managed_if(form)) {
        auto test=lower_nested_tail_operand(form[1],slots,params,self,state);
        auto yes=lower_nested_self_tail(form[2],slots,params,self,arity,state,depth+1);
        auto no=lower_nested_self_tail(form[3],slots,std::move(params),self,arity,state,depth+1);
        if (++slots>managed_slot_limit) throw Error("managed nested tail slot limit exceeded");
        return List{form.front(),std::move(test),std::move(yes),std::move(no)};
    }
    if (!form.empty() && form[0]==Value(Symbol{std::string(self)})) {
        if (params.size()!=arity+2 || form.size()!=arity+1 || ++state.edges!=1)
            throw Error("invalid managed nested self-tail edge");
        List result{Symbol{"managed-self-tail"}};
        for (std::size_t n=1;n<form.size();++n)
            result.push_back(lower_managed_expression(form[n],slots,params));
        if (++slots>managed_slot_limit) throw Error("managed nested tail slot limit exceeded");
        return result;
    }
    return lower_nested_tail_operand(source,slots,params,self,state);
}
std::optional<ManagedTailPlan> named_nested_tail_plan(const Value& signature,std::string_view self,
                                                     const Value& body,
        std::vector<native_pair::VerifiedImportSite>* imports=nullptr) {
    if (!standalone_callable_name(Symbol{std::string(self)}) || !is_list(signature) ||
        !std::holds_alternative<Pair>(body.data) || !is_list(body) ||
        !managed_if(list(body)) || has_lexical_context(body)) return {};
    try {
        const auto params=managed_params(signature);
        const auto arity=static_cast<unsigned>(params.size());
        if (!arity || arity>8 ||
            std::find(params.begin(),params.end(),self)!=params.end()) return {};
        auto slots=arity;
        NestedTailScopes state;
        state.lazy=self=="lazy-take-step" && arity==3;
        auto lowered=lower_nested_self_tail(body,slots,params,self,arity,state);
        if (state.lexicals!=2 || state.edges!=1) return {};
        if (state.lazy) {
            if (state.calls.size()!=3 || state.calls[0].name!="lazy-list?" ||
                state.calls[1].name!="force" || state.calls[2].name!="take-step") return {};
            if (imports) *imports=std::move(state.calls);
        }
        return ManagedTailPlan{std::move(lowered),arity};
    } catch (const Error&) { return {}; }
}
struct VerifiedNamedArgumentsPlan {
    Value body;
    unsigned arity;
};
std::optional<VerifiedNamedArgumentsPlan> named_verified_arguments(const List& forms) {
    if (forms.size()!=4 || forms.front()!=Value(Symbol{"defn"}) || !standalone_callable_name(forms[1])
        || !std::holds_alternative<Pair>(forms.back().data)) return std::nullopt;
    const auto self=symbol(forms[1]);
    const auto sites=verified_named_argument_sites(self,forms.back());
    if (sites.count!=1) return std::nullopt;
    const auto signature=list(forms[2]);
    if (signature.empty() || signature.size()>8 ||
        !std::all_of(signature.begin(),signature.end(),[](const auto& parameter) {
            return std::holds_alternative<Symbol>(parameter.data);
        })) return std::nullopt;
    const auto params=managed_params(forms[2]);
    if (std::find(params.begin(),params.end(),sites.name)!=params.end()
        || (has_literal_error_branch(forms.back()) &&
             (self=="error" || std::find(params.begin(),params.end(),"error")!=params.end())))
        return std::nullopt;
    const auto arity=static_cast<unsigned>(params.size());
    auto slots=arity;
    return VerifiedNamedArgumentsPlan{lower_verified_terminal_branch(forms.back(),slots,params,self),arity};
}
struct VerifiedImportTreePlan {
    Value body;
    unsigned arity;
    std::vector<native_pair::VerifiedImportSite> sites;
};
Value lower_native_callsite(const Value& source,unsigned& slots,std::vector<std::string> params,
                            VerifiedImportTree& tree,unsigned depth=0) {
    if (std::holds_alternative<Pair>(source.data)) {
        const auto form=list(source);
        if (managed_if(form)) {
            tree.begin(slots);
            auto condition=lower_verified_argument(form[1],slots,params,&tree);
            auto yes=lower_native_callsite(form[2],slots,params,tree,depth);
            auto no=lower_native_callsite(form[3],slots,std::move(params),tree,depth);
            tree.finish(slots);
            return List{form.front(),std::move(condition),std::move(yes),std::move(no)};
        }
        if (const auto lexical=managed_lexical_let(form)) {
            if (depth>=managed_lexical_depth || std::find(params.begin(),params.end(),"let")!=params.end())
                throw Error("invalid or shadowed managed call-site binding");
            List initializers;
            for (const auto& initializer:lexical->initializers)
                initializers.push_back(lower_verified_argument(initializer,slots,params,&tree));
            for (const auto& name:managed_params(Value(lexical->names))) {
                if (std::find(params.begin(),params.end(),name)!=params.end())
                    throw Error("shadowing managed call-site binding");
                params.push_back(name);
            }
            auto body=lower_native_callsite(lexical->body,slots,std::move(params),tree,depth+1);
            return initializers.size()==1
                ? Value(List{Symbol{"let"},lexical->names.front(),std::move(initializers.front()),std::move(body)})
                : Value(List{Symbol{"let-parallel"},lexical->names,std::move(initializers),std::move(body)});
        }
    }
    return lower_verified_argument(source,slots,params,&tree);
}
std::optional<VerifiedImportTreePlan> named_verified_branch_dispatch(
    std::string_view self,const Value& signature,const Value& body) {
    const auto condition=list(body);
    if (!managed_if(condition) || !std::holds_alternative<Pair>(condition[1].data) ||
        !std::holds_alternative<Pair>(condition[2].data) ||
        !std::holds_alternative<Pair>(condition[3].data))
        return std::nullopt;
    const auto parameters=list(signature);
    if (parameters.size()!=2 || !std::holds_alternative<Symbol>(parameters[0].data) ||
        !std::holds_alternative<Symbol>(parameters[1].data) || parameters[0]==parameters[1])
        return std::nullopt;
    const auto test=list(condition[1]), yes=list(condition[2]), no=list(condition[3]);
    const auto* predicate=verified_import_tree_target(self,test);
    const auto* when_true=verified_import_tree_target(self,yes);
    const auto* when_false=verified_import_tree_target(self,no);
    if (!predicate || !when_true || !when_false || when_true->name()==when_false->name() ||
        test.size()!=2 || test[1]!=parameters[1] || yes.size()!=4 || no.size()!=4)
        return std::nullopt;
    for (const auto* branch : {&yes,&no}) {
        if ((*branch)[1]!=parameters[0] || (*branch)[2]!=parameters[1] ||
            !std::holds_alternative<Nil>((*branch)[3].data))
            return std::nullopt;
    }
    const auto params=managed_params(signature);
    unsigned slots=2;
    VerifiedImportTree tree{self,{}};
    auto lowered=lower_native_callsite(body,slots,params,tree,managed_lexical_depth);
    return VerifiedImportTreePlan{std::move(lowered),2,std::move(tree.sites)};
}
std::optional<VerifiedImportTreePlan> named_verified_import_tree(
    std::string_view self,const Value& signature,const Value& body) {
    if (self=="at" || self=="error" || !std::holds_alternative<Pair>(body.data)) return std::nullopt;
    if (std::holds_alternative<Nil>(signature.data)) {
        // A closed caller can operate on verified imports without executing any
        // source when compiling, or assuming a module path or loading policy.
        unsigned slots=0;
        VerifiedImportTree tree{self,{}};
        tree.may_own_predicate=bool(verified_import_tree_target(self,list(body)));
        try {
            // Only a lexical entry may introduce an environment; the ordinary
            // callsite trace map must not hide a nested lexical scope.
            const auto form=list(body);
            if (form.size()==2 && form.front()==Value(Symbol{"force"}) && is_list(form[1])) {
                const auto promise=list(form[1]);
                tree.owns_force_operand=promise.size()==2 && promise.front()==Value(Symbol{"make-promise"}) &&
                    native_pair::literal_owned_nullary_action(promise[1]);
            }
            if (form.size()>=2 && form.size()<=3 && std::holds_alternative<Pair>(form[0].data) &&
                std::all_of(form.begin()+1,form.end(),[](const auto& value) {
                    return std::holds_alternative<std::int64_t>(value.data);
                })) {
                const auto call=list(form[0]);
                if (const auto* target=verified_import_tree_target(self,call)) {
                    tree.may_own_predicate=true;
                    const bool live_minus=form.size()==3 && call.size()==2 && call[1]==Value(Symbol{"-"});
                    auto inner=lower_verified_import(form[0],call,*target,slots,{},tree,0,live_minus);
                    if (tree.sites.size()!=1) return std::nullopt;
                    List code{Symbol{"managed-dynamic-result"},std::move(inner)};
                    for (auto it=form.begin()+1;it!=form.end();++it)
                        code.push_back(lower_verified_argument(*it,slots,{},&tree));
                    tree.begin(slots);
                    tree.finish(slots);
                    return VerifiedImportTreePlan{Value(std::move(code)),0,std::move(tree.sites)};
                }
                return std::nullopt;
            }
            const auto depth=managed_lexical_let(form) ? 0u : managed_lexical_depth;
            auto lowered=lower_native_callsite(body,slots,{},tree,depth);
            if (tree.owned_predicates && tree.sites.size()!=(tree.owns_force_operand ? 2u : 1u))
                return std::nullopt;
            if (!tree.sites.empty()) return VerifiedImportTreePlan{std::move(lowered),0,std::move(tree.sites)};
        } catch (const Error&) {}
        return std::nullopt;
    }
    const auto lexical=managed_lexical_let(list(body));
    if (!lexical) return named_verified_branch_dispatch(self,signature,body);
    if (lexical->names.size()<2 || !std::holds_alternative<Pair>(lexical->body.data)) return std::nullopt;
    const auto condition=list(lexical->body);
    if (!managed_if(condition) || !std::holds_alternative<Pair>(condition[2].data)
        || !std::holds_alternative<Pair>(condition[3].data)) return std::nullopt;
    const auto yes=list(condition[2]), no=list(condition[3]);
    const bool fail_first=literal_error_branch(yes);
    const auto& terminal=fail_first ? no : yes;
    if (!literal_error_branch(fail_first ? yes : no)) return std::nullopt;
    const auto* terminal_callee=verified_import_tree_target(self,terminal);
    if (!terminal_callee) return std::nullopt;
    const auto parameter_list=list(signature);
    if (parameter_list.empty() || parameter_list.size()>8 ||
        !std::all_of(parameter_list.begin(),parameter_list.end(),[](const auto& parameter) {
            return std::holds_alternative<Symbol>(parameter.data);
        })) return std::nullopt;
    auto params=managed_params(signature);
    if (std::find(params.begin(),params.end(),"let")!=params.end()) return std::nullopt;
    const auto arity=static_cast<unsigned>(params.size());
    auto slots=arity;
    VerifiedImportTree tree{self,{}};
    List initializers;
    for (const auto& initializer:lexical->initializers) {
        if (!std::holds_alternative<Pair>(initializer.data)) return std::nullopt;
        const auto call=list(initializer);
        const auto* callee=verified_import_tree_target(self,call);
        if (!callee) return std::nullopt;
        initializers.push_back(lower_verified_import(initializer,call,*callee,slots,params,tree,0));
    }
    for (const auto& name:managed_params(Value(lexical->names))) {
        if (std::find(params.begin(),params.end(),name)!=params.end()) return std::nullopt;
        params.push_back(name);
    }
    if (std::find(params.begin(),params.end(),"error")!=params.end())
        throw Error("invalid managed import tree condition");
    auto test=lower_managed_expression(condition[1],slots,params);
    const auto arm=[&](bool is_error,const Value& expression) {
        return is_error ? lower_named_error_branches(expression,slots,params)
                        : lower_verified_import(expression,terminal,*terminal_callee,slots,params,tree,0);
    };
    auto lowered_yes=arm(fail_first,condition[2]);
    auto lowered_no=arm(!fail_first,condition[3]);
    if (++slots>managed_slot_limit) throw Error("managed native slot limit exceeded");
    return VerifiedImportTreePlan{
        List{Symbol{"let-parallel"},lexical->names,std::move(initializers),
             List{condition.front(),std::move(test),std::move(lowered_yes),std::move(lowered_no)}},
        arity,std::move(tree.sites)};
}
const Value* raw_slot_key(const Value& body) {
    if (!std::holds_alternative<Pair>(body.data) || !is_list(body)) return nullptr;
    const auto call=list(body);
    if (((call.size()!=3 || call[0]!=Value(Symbol{"raw-slot"})) &&
         (call.size()!=4 || call[0]!=Value(Symbol{"raw-set-slot"}))) ||
        !std::holds_alternative<Symbol>(call[1].data) ||
        !std::holds_alternative<Pair>(call[2].data) || !is_list(call[2])) return nullptr;
    const auto& quoted=std::get<Pair>(call[2].data);
    const auto* key=std::get_if<Pair>(&quoted->tail.data);
    if (quoted->head!=Value(Symbol{"quote"}) || !key || !*key ||
        !std::holds_alternative<Nil>((*key)->tail.data) ||
        !std::holds_alternative<Symbol>((*key)->head.data)) return nullptr;
    return &(*key)->head;
}
std::optional<Value> named_literal_raw_slot(const List& forms) {
    if (forms.size()!=4 || forms[0]!=Value(Symbol{"defn"}) ||
        !standalone_callable_name(forms[1]) || forms[1]==Value(Symbol{"raw-slot"})) return std::nullopt;
    const auto key=raw_slot_key(forms[3]);
    if (!key || list(forms[3]).front()!=Value(Symbol{"raw-slot"})) return std::nullopt;
    const auto params=list(forms[2]);
    const auto body=list(forms[3]);
    if (params.size()!=1 || params.front()!=body[1] || params.front()==Value(Symbol{"raw-slot"}) ||
        managed_params(forms[2]).size()!=1 || has_lexical_context(Value(forms))) return std::nullopt;
    return *key;
}
struct NamedLiteralRawSetSlot {
    Value key;
    std::optional<Value> assigned;
    unsigned arity;
};
std::optional<NamedLiteralRawSetSlot> named_literal_raw_set_slot(const List& forms) {
    if (forms.size()!=4 || forms[0]!=Value(Symbol{"defn"}) || !standalone_callable_name(forms[1]) ||
        forms[1]==Value(Symbol{"raw-set-slot"}) || has_lexical_context(Value(forms))) return std::nullopt;
    const auto key=raw_slot_key(forms[3]);
    if (!key) return std::nullopt;
    const auto body=list(forms[3]);
    if (body[0]!=Value(Symbol{"raw-set-slot"})) return std::nullopt;
    const auto params=list(forms[2]);
    if (params.empty() || params.front()!=body[1] ||
        std::find(params.begin(),params.end(),Value(Symbol{"raw-set-slot"}))!=params.end() ||
        managed_params(forms[2]).size()!=params.size()) return std::nullopt;
    if (params.size()==2 && params[1]==body[3]) return NamedLiteralRawSetSlot{*key,std::nullopt,2};
    if (params.size()!=1) return std::nullopt;
    if (std::holds_alternative<Nil>(body[3].data) || std::holds_alternative<std::int64_t>(body[3].data))
        return NamedLiteralRawSetSlot{*key,body[3],1};
    if (!std::holds_alternative<Pair>(body[3].data) || !is_list(body[3])) return std::nullopt;
    const auto quoted=list(body[3]);
    if (quoted.size()!=2 || quoted[0]!=Value(Symbol{"quote"}) ||
        !std::holds_alternative<Symbol>(quoted[1].data)) return std::nullopt;
    return NamedLiteralRawSetSlot{*key,quoted[1],1};
}
struct NamedLiteralAt {
    unsigned arity,source;
    std::int64_t index;
};
std::optional<NamedLiteralAt> named_literal_at(const List& forms) {
    if (forms.size()!=4 || forms[0]!=Value(Symbol{"defn"}) || !standalone_callable_name(forms[1])
        || forms[1]==Value(Symbol{"at"}) || !std::holds_alternative<Pair>(forms.back().data)
        || !literal_at_call(list(forms.back())))
        return std::nullopt;
    const auto params=managed_params(forms[2]);
    if (std::find(params.begin(),params.end(),"at")!=params.end()) return std::nullopt;
    const auto body=list(forms.back());
    const auto position=std::find(params.begin(),params.end(),symbol(body[1]));
    if (position==params.end()) return std::nullopt;
    if (params.size()+2>managed_slot_limit) throw Error("managed native slot limit exceeded");
    return NamedLiteralAt{static_cast<unsigned>(params.size()),static_cast<unsigned>(position-params.begin()),
                           std::get<std::int64_t>(body[2].data)};
}
bool named_local_nullary_call(const List& definition) {
    if (definition.size()!=4 || definition[0]!=Value(Symbol{"defn"}) ||
        !std::holds_alternative<Symbol>(definition[1].data)) return false;
    const auto signature=list(definition[2]);
    return signature.size()==1 && standalone_callable_name(signature.front()) &&
        native_pair::literal_named_local_nullary_body(definition.back(),symbol(signature.front())) &&
        managed_params(definition[2]).size()==1;
}
bool named_map_list_pair(const List& definition) {
    if (definition.size()!=4 || definition[0]!=Value(Symbol{"defn"}) ||
        !std::holds_alternative<Symbol>(definition[1].data) ||
        !native_pair::literal_named_map_list_pair(definition.back())) return false;
    const auto& name=symbol(definition[1]);
    if (name=="map" || name=="list") return false;
    const auto signature=list(definition[2]);
    const auto call=list(definition.back());
    if (signature.size()!=2 || signature[0]!=call[2] || signature[1]!=call[3]) return false;
    const auto params=managed_params(definition[2]);
    return std::find(params.begin(),params.end(),"map")==params.end() &&
           std::find(params.begin(),params.end(),"list")==params.end();
}
struct NamedQuotedTail {
    unsigned arity;
    Primitive binding;
};
std::optional<NamedQuotedTail> named_quoted_tail(const List& forms) {
    if (forms.size()!=4 || forms[0]!=Value(Symbol{"defn"})
        || !std::holds_alternative<Symbol>(forms[1].data)) return std::nullopt;
    const auto binding=native_pair::literal_quoted_tail(forms[3]);
    if (!binding) return std::nullopt;
    const auto params=managed_params(forms[2]);
    const auto name=*binding==Primitive::Cdr ? "cdr" : "rest";
    if (symbol(forms[1])==name || std::find(params.begin(),params.end(),name)!=params.end())
        throw Error("compiled definition shadows required tail selector");
    if (params.size()+2>managed_slot_limit) throw Error("managed native slot limit exceeded");
    return NamedQuotedTail{static_cast<unsigned>(params.size()),*binding};
}
std::optional<std::int64_t> standalone_text_length(const List& form) {
    if (form.size()!=2 || form[0]!=Value(Symbol{"text-length"})
        || !std::holds_alternative<Text>(form[1].data)) return std::nullopt;
    return native_pair::text_byte_length(form[1]);
}
std::optional<std::int64_t> standalone_quoted_at(const List& form) {
    if (form.size()!=3 || form[0]!=Value(Symbol{"at"})
        || !std::holds_alternative<Pair>(form[1].data)
        || !std::holds_alternative<std::int64_t>(form[2].data)) return std::nullopt;
    const auto quoted=list(form[1]);
    if (quoted.size()!=2 || quoted[0]!=Value(Symbol{"quote"})) return std::nullopt;
    // The full spine must be proper and the index in range, exactly as at requires.
    // Only a scalar may escape this fold; a pair would need literal-site identity.
    const auto& value=native_pair::list_at(quoted[1],form[2]);
    if (const auto* integer=std::get_if<std::int64_t>(&value.data)) return *integer;
    return std::nullopt;
}
std::optional<std::int64_t> standalone_text_codepoint_length(const List& form) {
    if (form.size()!=2 || form[0]!=Value(Symbol{"text-codepoint-length"})
        || !std::holds_alternative<Text>(form[1].data)) return std::nullopt;
    return native_pair::text_codepoint_length(form[1]);
}
struct UnicodeConversion {
    enum class Operation { GraphemeLength, GraphemeSlice, TextToCodepoints, CodepointsToText };
    Operation operation;
    std::variant<std::int64_t,std::string> payload;
};
std::optional<UnicodeConversion> standalone_unicode_conversion(const List& form) {
    if (form.size()<2) return std::nullopt;
    using Op=UnicodeConversion::Operation;
    constexpr auto limit=laxis::native::managed_payload_limit;
    const auto& name=form[0];
    const auto& input=form[1];
    if (std::holds_alternative<Text>(input.data)) {
        if (name==Value(Symbol{"text-grapheme-length"}) && form.size()==2)
            return UnicodeConversion{Op::GraphemeLength,native_pair::text_grapheme_length(input)};
        if (name==Value(Symbol{"text-grapheme-slice"}) && form.size()==4
            && std::holds_alternative<std::int64_t>(form[2].data)
            && std::holds_alternative<std::int64_t>(form[3].data)) {
            auto bytes=native_pair::text_grapheme_slice(input,form[2],form[3]);
            if (bytes.size()>limit) throw Error("managed native payload size limit");
            return UnicodeConversion{Op::GraphemeSlice,std::move(bytes)};
        }
        if (name==Value(Symbol{"text->codepoints"}) && form.size()==2) {
            const auto scalars=native_pair::text_to_codepoints(input);
            if (scalars.size()>limit/4) throw Error("managed native payload size limit");
            std::string bytes;
            bytes.reserve(scalars.size()*4);
            for (auto scalar:scalars)
                for (unsigned shift=0;shift<32;shift+=8) bytes.push_back(static_cast<char>((scalar>>shift)&0xff));
            return UnicodeConversion{Op::TextToCodepoints,std::move(bytes)};
        }
    }
    if (name!=Value(Symbol{"codepoints->text"}) || form.size()!=2 || !std::holds_alternative<Pair>(input.data))
        return std::nullopt;
    const auto quoted=list(input);
    if (quoted.size()!=2 || quoted[0]!=Value(Symbol{"quote"})) return std::nullopt;
    const auto scalars=list(quoted[1]);
    if (!std::all_of(scalars.begin(),scalars.end(),[](const auto& value) {
            return std::holds_alternative<std::int64_t>(value.data);
        })) return std::nullopt;
    auto bytes=native_pair::codepoints_to_text(quoted[1]);
    if (bytes.size()>limit) throw Error("managed native payload size limit");
    return UnicodeConversion{Op::CodepointsToText,std::move(bytes)};
}
struct LiteralTextSlice {
    native_pair::TextSliceKind kind;
    std::string_view bytes;
};
std::optional<LiteralTextSlice> standalone_text_slice(const List& form) {
    if (form.size()!=4 || !std::holds_alternative<Text>(form[1].data)
        || !std::holds_alternative<std::int64_t>(form[2].data)
        || !std::holds_alternative<std::int64_t>(form[3].data)) return std::nullopt;
    using native_pair::TextSliceKind;
    TextSliceKind kind;
    if (form[0]==Value(Symbol{"text-slice"})) kind=TextSliceKind::Bytes;
    else if (form[0]==Value(Symbol{"text-utf8-slice"})) kind=TextSliceKind::Utf8;
    else return std::nullopt;
    const auto bytes=native_pair::text_slice(kind,form[1],form[2],form[3]);
    if (bytes.size()>laxis::native::managed_payload_limit)
        throw Error("managed native payload size limit");
    return LiteralTextSlice{kind,bytes};
}
using UnicodeLiteral = std::variant<bool,std::int64_t,std::string>;
std::optional<UnicodeLiteral> standalone_unicode_literal(const List& form) {
    if (form.size()<2 || !std::holds_alternative<Text>(form[1].data)) return std::nullopt;
    const auto& name=form[0];
    if (name==Value(Symbol{"text-valid-utf8?"}) && form.size()==2)
        return native_pair::text_valid_utf8(form[1]);
    if (name==Value(Symbol{"text-codepoint-ref"}) && form.size()==3
        && std::holds_alternative<std::int64_t>(form[2].data))
        return native_pair::text_codepoint_ref(form[1],form[2]);
    if (name==Value(Symbol{"text-codepoint-slice"}) && form.size()==4
        && std::holds_alternative<std::int64_t>(form[2].data) && std::holds_alternative<std::int64_t>(form[3].data)) {
        auto bytes=native_pair::text_codepoint_slice(form[1],form[2],form[3]);
        if (bytes.size()>laxis::native::managed_payload_limit) throw Error("managed native payload size limit");
        return UnicodeLiteral{std::move(bytes)};
    }
    return std::nullopt;
}
std::optional<std::string> standalone_text_plus(const List& form) {
    if (form.size()!=3 || form[0]!=Value(Symbol{"text+"})) return std::nullopt;
    const auto* left=std::get_if<Text>(&form[1].data);
    const auto* right=std::get_if<Text>(&form[2].data);
    if (!left || !right) return std::nullopt;
    constexpr auto limit=laxis::native::managed_payload_limit;
    if (left->storage->size()>limit || right->storage->size()>limit-left->storage->size())
        throw Error("managed native payload size limit");
    // Literal bytes are static; the Text object and its storage are fresh on each execution.
    return *left->storage+*right->storage;
}
std::optional<List> literal_i64_array(const Value& form) {
    if (!std::holds_alternative<Pair>(form.data)) return std::nullopt;
    auto array=list(form);
    if (array.empty() || array.front()!=Value(Symbol{"array"})) return std::nullopt;
    if (!std::all_of(std::next(array.begin()),array.end(),[](const Value& value) {
        return std::holds_alternative<std::int64_t>(value.data);
    })) return std::nullopt;
    native_pair::literal_i64_array_size(array.size()-1);
    return array;
}
std::optional<std::int64_t> standalone_literal_array_size(const List& form) {
    if (form.size()!=2 || form[0]!=Value(Symbol{"array-size"})) return std::nullopt;
    const auto array=literal_i64_array(form[1]);
    if (!array) return std::nullopt;
    // The structural count is observable, but the array identity never escapes.
    return static_cast<std::int64_t>(array->size()-1);
}
std::optional<std::int64_t> standalone_literal_array_ref(const List& form) {
    if (form.size()!=3 || form[0]!=Value(Symbol{"array-ref"})
        || !std::holds_alternative<std::int64_t>(form[2].data)) return std::nullopt;
    const auto array=literal_i64_array(form[1]);
    if (!array) return std::nullopt;
    const auto at=native_pair::literal_i64_array_index(form[2],array->size()-1);
    return std::get<std::int64_t>((*array)[at+1].data);
}
std::optional<bool> standalone_literal_array_empty(const List& form) {
    if (form.size()!=2 || form[0]!=Value(Symbol{"array-empty?"})) return std::nullopt;
    const auto array=literal_i64_array(form[1]);
    if (!array) return std::nullopt;
    return array->size()==1;
}
struct LiteralSequenceProjection {
    native_pair::ProjectedSequence kind;
    native_pair::SequenceProjection operation;
    bool from_list;
    List values;
};
std::optional<LiteralSequenceProjection> standalone_sequence_projection(const List& form) {
    using namespace native_pair;
    if (form.size()!=2 || !std::holds_alternative<Pair>(form[1].data)) return std::nullopt;
    const auto* observer=std::get_if<Symbol>(&form[0].data);
    if (!observer || observer->lexical_context) return std::nullopt;
    const auto& name=observer->name();
    const auto kind=name.starts_with("array") ? ProjectedSequence::Array : ProjectedSequence::Vector;
    const bool array=kind==ProjectedSequence::Array;
    SequenceProjection operation;
    if (name==(array?"array->list":"vector->list")) operation=SequenceProjection::List;
    else if (name==(array?"array?":"vector?")) operation=SequenceProjection::Predicate;
    else if (name=="vector-size") operation=SequenceProjection::Size;
    else return std::nullopt;
    const auto input=list(form[1]);
    if (input.empty()) return std::nullopt;
    const bool from_list=input[0]==Value(Symbol{array?"list->array":"list->vector"});
    List values;
    if (from_list) {
        if (input.size()!=2 || !std::holds_alternative<Pair>(input[1].data)) return std::nullopt;
        const auto quoted=list(input[1]);
        if (quoted.size()!=2 || quoted[0]!=Value(Symbol{"quote"})) return std::nullopt;
        values=list(quoted[1]);
    } else {
        if (input[0]!=Value(Symbol{array?"array":"vector"})) return std::nullopt;
        values.assign(std::next(input.begin()),input.end());
    }
    if (!std::all_of(values.begin(),values.end(),[](const Value& value) {
        return std::holds_alternative<std::int64_t>(value.data);
    })) return std::nullopt;
    native_pair::literal_i64_array_size(values.size()); // Same ordinary sequence capacity.
    if (operation==SequenceProjection::List) {
        if (values.empty()) operation=SequenceProjection::EmptyList;
        else if (values.size()>=managed_slot_limit) return std::nullopt;
    }
    return LiteralSequenceProjection{kind,operation,from_list,std::move(values)};
}
struct LiteralCircular {
    native_pair::CircularCall outer;
    native_pair::CircularCall edit;
    native_pair::CircularCall make;
    Value result;
};
std::optional<LiteralCircular> standalone_circular(const List& form) {
    using namespace native_pair;
    if (form.size()<2 || !std::holds_alternative<Pair>(form[1].data)) return std::nullopt;
    const auto operation=[](const Value& value) {
        const auto* head=std::get_if<Symbol>(&value.data);
        if (!head || head->lexical_context) return CircularCall::None;
        const auto name=head->name();
        if (!name.starts_with("circular-list") && name!="list->circular-list") return CircularCall::None;
        for (auto ord=1u;ord<=static_cast<unsigned>(CircularCall::Back);++ord) {
            const auto op=static_cast<CircularCall>(ord);
            if (name==circular_call_name(op)) return op;
        }
        return CircularCall::None;
    };
    const auto all_i64=[](auto first,auto last) {
        return std::all_of(first,last,[](const auto& value) {
            return std::holds_alternative<std::int64_t>(value.data);
        });
    };
    const auto outer=operation(form[0]);
    switch (outer) {
        case CircularCall::ToList: case CircularCall::Predicate: case CircularCall::Size:
        case CircularCall::Empty: case CircularCall::Front: case CircularCall::Back:
            if (form.size()!=2) return std::nullopt;
            break;
        case CircularCall::Ref:
            if (form.size()!=3 || !std::holds_alternative<std::int64_t>(form[2].data)) return std::nullopt;
            break;
        default: return std::nullopt;
    }
    auto input=list(form[1]);
    if (input.empty()) return std::nullopt;
    auto edit=operation(input[0]);
    List arguments;
    if (edit==CircularCall::Make || edit==CircularCall::FromList) {
        edit=CircularCall::None;
        arguments.assign(std::next(form.begin(),2),form.end());
    } else {
        if (outer!=CircularCall::ToList || input.size()<2 || !std::holds_alternative<Pair>(input[1].data)) return std::nullopt;
        std::size_t arity;
        switch (edit) {
            case CircularCall::Set: case CircularCall::Insert: arity=4; break;
            case CircularCall::Append: case CircularCall::Prepend: case CircularCall::Remove:
            case CircularCall::Rotate: arity=3; break;
            case CircularCall::PopBack: case CircularCall::PopFront: case CircularCall::Reverse: arity=2; break;
            default: return std::nullopt;
        }
        if (input.size()!=arity || !all_i64(std::next(input.begin(),2),input.end())) return std::nullopt;
        arguments.assign(std::next(input.begin(),2),input.end());
        input=list(input[1]);
        if (input.empty()) return std::nullopt;
    }
    const auto make=operation(input[0]);
    List values;
    if (make==CircularCall::Make) values.assign(std::next(input.begin()),input.end());
    else if (make==CircularCall::FromList && input.size()==2 && std::holds_alternative<Pair>(input[1].data)) {
        const auto quoted=list(input[1]);
        if (quoted.size()!=2 || quoted[0]!=Value(Symbol{"quote"})) return std::nullopt;
        values=list(quoted[1]);
    } else return std::nullopt;
    if (!all_i64(values.begin(),values.end())) return std::nullopt;
    auto result=circular_literal_result(outer,edit,values,arguments);
    if (outer==CircularCall::ToList && list(result).size()>=managed_slot_limit) return std::nullopt;
    return LiteralCircular{outer,edit,make,std::move(result)};
}
struct LiteralTuplePlan {
    native_pair::LiteralTuple operation;
    List values;
};
std::optional<LiteralTuplePlan> standalone_literal_tuple(const List& form) {
    using native_pair::LiteralTuple;
    if (form.size()!=2 || !std::holds_alternative<Pair>(form[1].data)) return std::nullopt;
    const auto* outer=std::get_if<Symbol>(&form[0].data);
    if (!outer || outer->lexical_context) return std::nullopt;
    auto mode=LiteralTuple::ToList;
    if (outer->name()=="tuple?") mode=LiteralTuple::Predicate;
    else if (outer->name()=="tuple-size") mode=LiteralTuple::Size;
    else if (outer->name()!="tuple->list") return std::nullopt;
    const auto input=list(form[1]);
    if (input.empty()) return std::nullopt;
    List values;
    if (input[0]==Value(Symbol{"tuple"})) {
        values.assign(std::next(input.begin()),input.end());
    } else if (mode==LiteralTuple::ToList && input[0]==Value(Symbol{"list->tuple"}) && input.size()==2
               && std::holds_alternative<Pair>(input[1].data)) {
        const auto quoted=list(input[1]);
        if (quoted.size()!=2 || quoted[0]!=Value(Symbol{"quote"})) return std::nullopt;
        values=list(quoted[1]);
        mode=LiteralTuple::QuotedToList;
    } else return std::nullopt;
    if (!std::all_of(values.begin(),values.end(),[](const auto& value) {
        return std::holds_alternative<std::int64_t>(value.data);
    })) return std::nullopt;
    if ((mode==LiteralTuple::ToList || mode==LiteralTuple::QuotedToList) && values.size()>=managed_slot_limit)
        return std::nullopt;
    native_pair::literal_i64_array_size(values.size()); // Same collection capacity and count as array.
    return LiteralTuplePlan{mode,std::move(values)};
}
struct LiteralDeque {
    native_pair::DequeCall outer,inner;
    List values;
    std::int64_t size;
};
std::optional<LiteralDeque> standalone_literal_deque(const List& form) {
    using native_pair::DequeCall;
    if (form.size()!=2 || !std::holds_alternative<Pair>(form[1].data)) return std::nullopt;
    std::optional<DequeCall> outer;
    for (auto call : {DequeCall::ToList,DequeCall::IsDeque,DequeCall::Size,DequeCall::Empty})
        if (form[0]==Value(Symbol{native_pair::deque_call_name(call)})) { outer=call; break; }
    if (!outer) return std::nullopt;
    auto inner=list(form[1]);
    if (inner.empty()) return std::nullopt;
    auto constructor=DequeCall::Make;
    List values;
    if (inner[0]==Value(Symbol{"deque"})) {
        values.assign(inner.begin()+1,inner.end());
    } else if (*outer==DequeCall::ToList && inner[0]==Value(Symbol{"list->deque"}) &&
               inner.size()==2 && std::holds_alternative<Pair>(inner[1].data)) {
        const auto quoted=list(inner[1]);
        if (quoted.size()!=2 || quoted[0]!=Value(Symbol{"quote"})) return std::nullopt;
        values=list(quoted[1]);
        constructor=DequeCall::FromList;
    } else return std::nullopt;
    if (!std::all_of(values.begin(),values.end(),[](const auto& value) {
        return std::holds_alternative<std::int64_t>(value.data);
    })) return std::nullopt;
    const auto size=native_pair::literal_i64_deque_size(values.size());
    if (*outer==DequeCall::ToList && values.size()>=managed_slot_limit) return std::nullopt;
    return LiteralDeque{*outer,constructor,std::move(values),size};
}
struct LiteralQueue {
    native_pair::QueueOperation operation, constructor;
    List values;
};
std::optional<LiteralQueue> standalone_literal_queue(const List& form) {
    using native_pair::QueueOperation;
    if (form.size()!=2 || !std::holds_alternative<Symbol>(form[0].data)
        || !std::holds_alternative<Pair>(form[1].data)) return std::nullopt;
    const auto& name=symbol(form[0]);
    QueueOperation operation;
    if (name=="queue->list") operation=QueueOperation::ToList;
    else if (name=="queue?") operation=QueueOperation::Predicate;
    else if (name=="queue-size") operation=QueueOperation::Size;
    else if (name=="queue-empty?") operation=QueueOperation::Empty;
    else return std::nullopt;
    auto operands=list(form[1]);
    if (operands.empty()) return std::nullopt;
    QueueOperation constructor;
    List values;
    if (operands[0]==Value(Symbol{"queue"})) {
        constructor=QueueOperation::Make;
        values.assign(operands.begin()+1,operands.end());
    } else if (operands[0]==Value(Symbol{"list->queue"}) && operands.size()==2
               && std::holds_alternative<Pair>(operands[1].data)) {
        const auto quoted=list(operands[1]);
        if (quoted.size()!=2 || quoted[0]!=Value(Symbol{"quote"})) return std::nullopt;
        constructor=QueueOperation::FromList;
        values=list(quoted[1]);
    } else return std::nullopt;
    if (!std::all_of(values.begin(),values.end(),[](const Value& value) {
        return std::holds_alternative<std::int64_t>(value.data);
    })) return std::nullopt;
    if (operation==QueueOperation::ToList && values.size()>63) return std::nullopt;
    native_pair::literal_i64_queue_size(values.size());
    return LiteralQueue{operation,constructor,std::move(values)};
}
struct SortedTreeBindings {
    unsigned dictionary=0;
    unsigned red_black=0;
};
struct LiteralSortedDictionary {
    Value result;
    SortedTreeBindings bindings;
};
bool sorted_dictionary_atom(const Value& value) {
    if (const auto* symbol=std::get_if<Symbol>(&value.data))
        return !symbol->lexical_context && symbol->name().size()<=laxis::native::managed_payload_limit;
    return std::holds_alternative<std::int64_t>(value.data) || std::holds_alternative<Nil>(value.data)
        || std::holds_alternative<bool>(value.data);
}
std::optional<Value> sorted_dictionary_operand(const Value& value) {
    if (std::holds_alternative<Pair>(value.data)) {
        const auto quote=list(value);
        if (quote.size()==2 && quote[0]==Value(Symbol{"quote"}) && sorted_dictionary_atom(quote[1]))
            return quote[1];
    } else if (!std::holds_alternative<Symbol>(value.data) && sorted_dictionary_atom(value)) return value;
    return std::nullopt;
}
std::optional<Value> fold_sorted_literal(const List& form,SortedTreeBindings& bindings,unsigned depth,bool nested) {
    using namespace native_pair;
    using Op=SortedDictionary;
    if (form.empty() || depth>8 || form.size()>17) return std::nullopt;
    const auto* symbol=std::get_if<Symbol>(&form[0].data);
    if (!symbol || symbol->lexical_context) return std::nullopt;
    const auto name=symbol->name();
    const bool red_black=name.starts_with("red-black-tree");
    const auto& names=red_black ? red_black_tree_names : sorted_dictionary_names;
    const auto found=std::find(std::begin(names),std::end(names),name);
    if (found==std::end(names)) return std::nullopt;
    const auto operation=static_cast<Op>(found-std::begin(names));
    const auto tree_result=operation==Op::Make || operation==Op::FromPairs || operation==Op::Set || operation==Op::Remove;
    if (tree_result!=nested) return std::nullopt;
    List args;
    SortedTreeBindings dependencies;
    if (operation==Op::Make) {
        if (form.size()%2!=1) return std::nullopt;
    } else if (operation==Op::FromPairs) {
        if (form.size()!=2 || !std::holds_alternative<Pair>(form[1].data)) return std::nullopt;
        const auto quote=list(form[1]);
        if (quote.size()!=2 || quote[0]!=Value(Symbol{"quote"})) return std::nullopt;
        const auto pairs=list(quote[1]);
        if (pairs.size()>8) return std::nullopt;
        for (const auto& pair:pairs) {
            const auto* cell=std::get_if<Pair>(&pair.data);
            if (!cell || !sorted_dictionary_atom((*cell)->head) || !sorted_dictionary_atom((*cell)->tail))
                return std::nullopt;
        }
        args.push_back(quote[1]);
    } else {
        const auto valid_arity=operation==Op::Get ? form.size()==3 || form.size()==4
            : operation==Op::Contains || operation==Op::Remove ? form.size()==3
            : operation==Op::Set ? form.size()==4 : form.size()==2;
        if (!valid_arity || !std::holds_alternative<Pair>(form[1].data)) return std::nullopt;
        auto inner=fold_sorted_literal(list(form[1]),dependencies,depth+1,true);
        if (!inner) return std::nullopt;
        args.push_back(std::move(*inner));
    }
    const auto first=operation==Op::Make ? 1u : operation==Op::FromPairs ? static_cast<unsigned>(form.size()) : 2u;
    for (auto i=first;i<form.size();++i) {
        auto operand=sorted_dictionary_operand(form[i]);
        if (!operand) return std::nullopt;
        args.push_back(std::move(*operand));
    }
    auto result=fold_sorted_dictionary(operation,args);
    auto& operation_bindings=red_black ? dependencies.red_black : dependencies.dictionary;
    operation_bindings|=sorted_dictionary_bit(operation);
    bindings.dictionary|=dependencies.dictionary;
    bindings.red_black|=dependencies.red_black;
    return result;
}
std::optional<LiteralSortedDictionary> standalone_sorted_dictionary(const List& form) {
    SortedTreeBindings bindings;
    auto result=fold_sorted_literal(form,bindings,0,false);
    if (!result) return std::nullopt;
    return LiteralSortedDictionary{std::move(*result),bindings};
}
struct LiteralGraph {
    Value result;
    unsigned required;
};
std::optional<Value> fold_graph_literal(const List& form,unsigned& required,unsigned depth,bool nested) {
    using namespace native_pair;
    if (form.empty() || depth>8) return std::nullopt;
    const auto* head=std::get_if<Symbol>(&form[0].data);
    if (!head || head->lexical_context) return std::nullopt;
    const auto name=head->name();
    if (!name.starts_with("graph") && name!="collection?") return std::nullopt;
    const auto found=std::find(std::begin(graph_call_names),std::end(graph_call_names),name);
    if (found==std::end(graph_call_names)) return std::nullopt;
    const auto operation=static_cast<GraphCall>(found-std::begin(graph_call_names));
    const auto graph_result=operation==GraphCall::Make || operation==GraphCall::AddVertex || operation==GraphCall::AddEdge;
    if (nested!=graph_result) return std::nullopt;
    const auto argc=operation==GraphCall::Make ? 0u : operation==GraphCall::Collection ? 1u :
        operation==GraphCall::AddEdge ? 3u : 2u;
    if (form.size()!=argc+1) return std::nullopt;
    unsigned dependencies=graph_call_bit(operation);
    List args;
    if (argc) {
        if (!std::holds_alternative<Pair>(form[1].data)) return std::nullopt;
        auto inner=fold_graph_literal(list(form[1]),dependencies,depth+1,true);
        if (!inner) return std::nullopt;
        args.push_back(std::move(*inner));
        for (auto i=2u;i<form.size();++i) {
            auto operand=sorted_dictionary_operand(form[i]);
            if (!operand) return std::nullopt;
            args.push_back(std::move(*operand));
        }
    }
    auto result=fold_graph_call(operation,args);
    required|=dependencies;
    return result;
}
std::optional<LiteralGraph> standalone_graph(const List& form) {
    unsigned required=0;
    auto result=fold_graph_literal(form,required,0,false);
    if (!result) return std::nullopt;
    return LiteralGraph{std::move(*result),required};
}
struct LiteralStack {
    native_pair::StackBinding outer, inner;
    List values;
};
std::optional<LiteralStack> standalone_literal_stack(const List& form) {
    using native_pair::StackBinding;
    if (form.size()!=2 || !std::holds_alternative<Pair>(form[1].data)) return std::nullopt;
    StackBinding outer;
    if (form[0]==Value(Symbol{"stack->list"})) outer=StackBinding::ToList;
    else if (form[0]==Value(Symbol{"stack?"})) outer=StackBinding::Predicate;
    else if (form[0]==Value(Symbol{"stack-size"})) outer=StackBinding::Size;
    else return std::nullopt;
    const auto constructor=list(form[1]);
    if (constructor.empty()) return std::nullopt;
    LiteralStack plan{outer,StackBinding::Make,{}};
    if (constructor[0]==Value(Symbol{"stack"})) {
        plan.values.assign(std::next(constructor.begin()),constructor.end());
    } else if (outer==StackBinding::ToList && constructor.size()==2 &&
               constructor[0]==Value(Symbol{"list->stack"}) &&
               std::holds_alternative<Pair>(constructor[1].data)) {
        const auto quote=list(constructor[1]);
        if (quote.size()!=2 || quote[0]!=Value(Symbol{"quote"})) return std::nullopt;
        plan.inner=StackBinding::FromList;
        plan.values=list(quote[1]);
    } else return std::nullopt;
    if (plan.values.size()>=managed_slot_limit ||
        !std::all_of(plan.values.begin(),plan.values.end(),[](const auto& value) {
            return std::holds_alternative<std::int64_t>(value.data);
        })) return std::nullopt;
    // The slot bound is below collection capacity. Flat i64 operands are immutable.
    // No stack object or quoted operand escapes, but the result list must be fresh.
    return plan;
}
struct LiteralTextSearch {
    native_pair::TextSearch operation;
    std::int64_t result;
};
std::optional<LiteralTextSearch> standalone_text_search(const List& forms) {
    if (forms.size()!=3) return std::nullopt;
    const auto* head=std::get_if<Symbol>(&forms[0].data);
    const auto* haystack=std::get_if<Text>(&forms[1].data);
    const auto* needle=std::get_if<Text>(&forms[2].data);
    if (!head || head->lexical_context || !haystack || !needle) return std::nullopt;
    const auto op=native_pair::text_search_operation(head->name());
    if (!op) return std::nullopt;
    return LiteralTextSearch{*op,native_pair::text_search_result(*op,*haystack->storage,*needle->storage)};
}
struct SequenceEmpty {
    native_pair::EmptySequence kind;
    bool empty;
};
std::optional<SequenceEmpty> standalone_sequence_empty(const List& form) {
    using native_pair::EmptySequence;
    if (form.size()!=2 || !std::holds_alternative<Pair>(form[1].data)) return std::nullopt;
    const auto* predicate=std::get_if<Symbol>(&form[0].data);
    if (!predicate || predicate->lexical_context) return std::nullopt;
    EmptySequence kind;
    std::string_view constructor;
    if (predicate->name()=="vector-empty?") { kind=EmptySequence::Vector; constructor="vector"; }
    else if (predicate->name()=="tuple-empty?") { kind=EmptySequence::Tuple; constructor="tuple"; }
    else return std::nullopt;
    const auto input=list(form[1]);
    if (input.empty()) return std::nullopt;
    const auto* head=std::get_if<Symbol>(&input[0].data);
    if (!head || head->lexical_context || head->name()!=constructor) return std::nullopt;
    if (!std::all_of(std::next(input.begin()),input.end(),[](const Value& value) {
        return std::holds_alternative<std::int64_t>(value.data);
    })) return std::nullopt;
    return SequenceEmpty{kind,native_pair::literal_i64_array_size(input.size()-1)==0};
}
struct IndexedLiteralPlan {
    native_pair::LiteralIndexed operation;
    bool filled;
    List values;
};
std::optional<IndexedLiteralPlan> standalone_indexed_literal(const List& form) {
    using namespace native_pair;
    if (form.size()<2) return std::nullopt;
    const auto* head=std::get_if<Symbol>(&form[0].data);
    if (!head || head->lexical_context) return std::nullopt;
    const auto& name=head->name();
    const bool to_list=name=="deque->list" || name=="array->list" || name=="vector->list";
    if (!to_list && name!="vector-ref" && name!="tuple-ref" && name!="deque-ref" && name!="deque-front")
        return std::nullopt;
    List call;
    if (to_list) {
        if (form.size()!=2 || !std::holds_alternative<Pair>(form[1].data)) return std::nullopt;
        call=list(form[1]);
    } else call=form;
    if (call.empty()) return std::nullopt;
    const auto* op_name=std::get_if<Symbol>(&call[0].data);
    if (!op_name || op_name->lexical_context) return std::nullopt;
    const auto op=literal_indexed_operation(op_name->name());
    if (!op || *op==LiteralIndexed::MakeVector || literal_indexed_is_scalar(*op)==to_list
        || call.size()-1!=literal_indexed_arity(*op) || !std::holds_alternative<Pair>(call[1].data))
        return std::nullopt;
    const auto kind=std::string_view(literal_indexed_kind(*op));
    if (to_list && name!=std::string(kind)+"->list") return std::nullopt;
    const auto constructor=list(call[1]);
    if (constructor.empty()) return std::nullopt;
    const auto integer_literal=[](const Value& v) {return std::holds_alternative<std::int64_t>(v.data);};
    if (!std::all_of(call.begin()+2,call.end(),integer_literal)
        || !std::all_of(constructor.begin()+1,constructor.end(),integer_literal)) return std::nullopt;
    if (*op==LiteralIndexed::VectorRef && constructor[0]==Value(Symbol{"make-vector"}) && constructor.size()==3)
        return IndexedLiteralPlan{*op,true,{fold_filled_vector_ref(constructor[1],constructor[2],call[2])}};
    if (constructor[0]!=Value(Symbol{std::string(kind)})) return std::nullopt;
    auto values=fold_literal_indexed(*op,List(constructor.begin()+1,constructor.end()),List(call.begin()+2,call.end()));
    if (to_list && values.size()>=managed_slot_limit) return std::nullopt;
    return IndexedLiteralPlan{*op,false,std::move(values)};
}
struct LinearPlan {
    native_pair::LinearOperation operation;
    bool list_result;
    List values;
};
std::optional<LinearPlan> standalone_linear(const List& form) {
    using native_pair::LinearOperation;
    if (form.size()!=2 || !std::holds_alternative<Symbol>(form[0].data)
        || !std::holds_alternative<Pair>(form[1].data)) return std::nullopt;
    const auto& outer=symbol(form[0]);
    auto operands=list(form[1]);
    if (operands.empty()) return std::nullopt;
    LinearOperation operation;
    std::string_view constructor;
    bool list_result=false;
    if (outer=="deque-back") { operation=LinearOperation::DequeBack; constructor="deque"; }
    else if (outer=="queue-peek") { operation=LinearOperation::QueuePeek; constructor="queue"; }
    else if (outer=="stack-peek") { operation=LinearOperation::StackPeek; constructor="stack"; }
    else if (outer=="stack-empty?") { operation=LinearOperation::StackEmpty; constructor="stack"; }
    else if (outer=="collection?") { operation=LinearOperation::CollectionPredicate; constructor="array"; }
    else if (outer=="vector-length") { operation=LinearOperation::VectorLength; constructor="vector"; }
    else if ((outer=="queue->list" || outer=="stack->list") && operands.size()>=2
             && std::holds_alternative<Symbol>(operands[0].data)
             && std::holds_alternative<Pair>(operands[1].data)) {
        const auto modifier=std::move(operands);
        const auto& name=symbol(modifier[0]);
        const bool queue=outer=="queue->list";
        const bool push=name==(queue?"queue-enqueue":"stack-push");
        const bool pop=name==(queue?"queue-dequeue":"stack-pop");
        if (!(push && modifier.size()==3) && !(pop && modifier.size()==2)) return std::nullopt;
        list_result=true;
        constructor=queue ? "queue" : "stack";
        operation=queue ? (push?LinearOperation::QueueEnqueue:LinearOperation::QueueDequeue)
                        : (push?LinearOperation::StackPush:LinearOperation::StackPop);
        operands=list(modifier[1]);
        if (push) {
            if (!std::holds_alternative<std::int64_t>(modifier[2].data)) return std::nullopt;
            operands.push_back(modifier[2]);
        }
    } else return std::nullopt;
    if (operands.empty() || !std::holds_alternative<Symbol>(operands[0].data)
        || symbol(operands[0])!=constructor) return std::nullopt;
    List values(operands.begin()+1,operands.end());
    if (!std::all_of(values.begin(),values.end(),[](const auto& value) {
        return std::holds_alternative<std::int64_t>(value.data);
    })) return std::nullopt;
    native_pair::literal_i64_array_size(values.size()); // All sequence families share this capacity rule.
    switch (operation) {
    case LinearOperation::DequeBack:
    case LinearOperation::QueuePeek:
    case LinearOperation::StackPeek:
    case LinearOperation::QueueDequeue:
    case LinearOperation::StackPop:
        if (values.empty()) return std::nullopt;
        break;
    default: break;
    }
    if (operation==LinearOperation::QueueDequeue) values.erase(values.begin());
    else if (operation==LinearOperation::StackPop) values.pop_back();
    if (list_result && values.size()>=managed_slot_limit) return std::nullopt;
    return LinearPlan{operation,list_result,std::move(values)};
}
struct LiteralDictionary {
    Value result;
    unsigned dependencies;
};
bool literal_dictionary_atom(const Value& value) {
    if (const auto* symbol=std::get_if<Symbol>(&value.data)) return !symbol->lexical_context;
    if (const auto* text=std::get_if<Text>(&value.data))
        return text->storage->size()<=laxis::native::managed_payload_limit;
    return std::holds_alternative<Nil>(value.data) || std::holds_alternative<bool>(value.data)
        || std::holds_alternative<std::int64_t>(value.data);
}
std::optional<Value> dictionary_operand(const Value& value,bool pairs=false) {
    if (std::holds_alternative<Symbol>(value.data)) return std::nullopt;
    if (literal_dictionary_atom(value)) return value;
    if (!std::holds_alternative<Pair>(value.data)) return std::nullopt;
    const auto quoted=list(value);
    if (quoted.size()!=2 || quoted[0]!=Value(Symbol{"quote"})) return std::nullopt;
    if (literal_dictionary_atom(quoted[1])) return quoted[1];
    if (!pairs) return std::nullopt;
    const auto entries=list(quoted[1]);
    if (entries.size()>1) return std::nullopt;
    for (const auto& entry:entries)
        if (!std::holds_alternative<Pair>(entry.data) || !literal_dictionary_atom(car(entry)) ||
            !literal_dictionary_atom(cdr(entry))) return std::nullopt;
    return quoted[1];
}
std::optional<native_pair::DictionaryCall> dictionary_call_name(const Value& name) {
    using native_pair::DictionaryCall;
    if (name==Value(Symbol{"dictionary"})) return DictionaryCall::Make;
    if (name==Value(Symbol{"dictionary-from-pairs"})) return DictionaryCall::FromPairs;
    if (name==Value(Symbol{"dictionary?"})) return DictionaryCall::Predicate;
    if (name==Value(Symbol{"dictionary-get"})) return DictionaryCall::Get;
    if (name==Value(Symbol{"dictionary-contains?"})) return DictionaryCall::Contains;
    if (name==Value(Symbol{"dictionary-size"})) return DictionaryCall::Size;
    if (name==Value(Symbol{"dictionary-items"})) return DictionaryCall::Items;
    if (name==Value(Symbol{"dictionary-set"})) return DictionaryCall::Set;
    if (name==Value(Symbol{"dictionary-remove"})) return DictionaryCall::Remove;
    if (name==Value(Symbol{"dictionary-keys"})) return DictionaryCall::Keys;
    if (name==Value(Symbol{"dictionary-values"})) return DictionaryCall::Values;
    return std::nullopt;
}
std::optional<LiteralDictionary> standalone_literal_dictionary(const List& form) {
    using native_pair::DictionaryCall;
    using native_pair::literal_dictionary_call;
    if (form.empty()) return std::nullopt;
    const auto outer=dictionary_call_name(form[0]);
    if (!outer || *outer==DictionaryCall::Make || *outer==DictionaryCall::FromPairs ||
        *outer==DictionaryCall::Set || *outer==DictionaryCall::Remove || form.size()<2) return std::nullopt;
    unsigned requirements=static_cast<unsigned>(*outer), shift=8;
    const auto require=[&](DictionaryCall operation) {
        if (shift>=32) throw Error("literal dictionary nesting exceeds supported depth");
        requirements|=static_cast<unsigned>(operation)<<shift;
        shift+=8;
    };
    const auto collect=[&](const Value& expression,bool update, const auto& self) -> std::optional<Value> {
        if (!std::holds_alternative<Pair>(expression.data)) return std::nullopt;
        const auto call=list(expression);
        if (call.empty()) return std::nullopt;
        const auto inner=dictionary_call_name(call[0]);
        if (!inner) return std::nullopt;
        require(*inner);
        List args;
        if (*inner==DictionaryCall::Make) {
            if (call.size()!=1 && call.size()!=3) return std::nullopt;
        } else if (*inner==DictionaryCall::FromPairs) {
            if (call.size()!=2) return std::nullopt;
        } else if (update && (*inner==DictionaryCall::Set || *inner==DictionaryCall::Remove)) {
            if (call.size()!=(*inner==DictionaryCall::Set ? 4u : 3u)) return std::nullopt;
            const auto map=self(call[1],false,self);
            if (!map) return std::nullopt;
            args.push_back(*map);
        } else return std::nullopt;
        for (std::size_t i=args.empty() ? 1:2;i<call.size();++i) {
            const auto value=dictionary_operand(call[i],*inner==DictionaryCall::FromPairs);
            if (!value) return std::nullopt;
            args.push_back(*value);
        }
        const auto map=literal_dictionary_call(*inner,args);
        // Keep list projections deterministic without embedding unordered map iteration order.
        if (std::get<HashMapRef>(map.data)->entries.size()>1) return std::nullopt;
        return map;
    };
    try {
        const auto map=collect(form[1],true,collect);
        if (!map) return std::nullopt;
        List args{*map};
        for (std::size_t i=2;i<form.size();++i) {
            const auto value=dictionary_operand(form[i]);
            if (!value) return std::nullopt;
            args.push_back(*value);
        }
        return LiteralDictionary{literal_dictionary_call(*outer,args),requirements};
    } catch (const Error&) {
        return std::nullopt;
    }
}
struct LiteralDoublyList {
    native_pair::DoublyListCall outer, edit, constructor;
    Value result;
};
std::optional<LiteralDoublyList> standalone_literal_doubly_list(const List& form) {
    using namespace native_pair;
    if (form.size()<2 || !std::holds_alternative<Pair>(form[1].data)) return std::nullopt;
    auto match=[](const Value& value,DoublyListCall call) {
        const auto* name=std::get_if<Symbol>(&value.data);
        return name && !name->lexical_context && name->name()==doubly_list_name(call);
    };
    DoublyListCall outer=DoublyListCall::None;
    for (auto call: {DoublyListCall::ToList,DoublyListCall::Predicate,DoublyListCall::Size,DoublyListCall::Empty,
                     DoublyListCall::Ref,DoublyListCall::Front,DoublyListCall::Back})
        if (match(form[0],call)) { outer=call; break; }
    if (outer==DoublyListCall::None || form.size()!=(outer==DoublyListCall::Ref?3u:2u)) return std::nullopt;
    auto inner=list(form[1]);
    if (inner.empty()) return std::nullopt;
    DoublyListCall edit=DoublyListCall::None;
    List arguments(form.begin()+2,form.end());
    if (outer==DoublyListCall::ToList) {
        for (auto call: {DoublyListCall::Set,DoublyListCall::Append,DoublyListCall::Prepend,DoublyListCall::PopBack,
                         DoublyListCall::PopFront,DoublyListCall::Insert,DoublyListCall::Remove,DoublyListCall::Reverse}) {
            if (!match(inner[0],call)) continue;
            const auto arity=call==DoublyListCall::Set || call==DoublyListCall::Insert ? 4u :
                             call==DoublyListCall::Append || call==DoublyListCall::Prepend || call==DoublyListCall::Remove ? 3u : 2u;
            if (inner.size()!=arity || !std::holds_alternative<Pair>(inner[1].data)) return std::nullopt;
            edit=call;
            arguments.assign(inner.begin()+2,inner.end());
            auto constructor=list(inner[1]);
            inner=std::move(constructor);
            break;
        }
    }
    if (inner.empty()) return std::nullopt;
    List values;
    DoublyListCall constructor;
    if (match(inner[0],DoublyListCall::Make)) {
        constructor=DoublyListCall::Make;
        values.assign(inner.begin()+1,inner.end());
    } else if (edit==DoublyListCall::None && match(inner[0],DoublyListCall::FromList)
               && inner.size()==2 && std::holds_alternative<Pair>(inner[1].data)) {
        constructor=DoublyListCall::FromList;
        const auto quoted=list(inner[1]);
        if (quoted.size()!=2 || quoted[0]!=Value(Symbol{"quote"})) return std::nullopt;
        values=list(quoted[1]);
    } else return std::nullopt;
    const auto literal=[](const Value& value) { return std::holds_alternative<std::int64_t>(value.data); };
    if (values.size()>=managed_slot_limit || !std::all_of(values.begin(),values.end(),literal)
        || !std::all_of(arguments.begin(),arguments.end(),literal)) return std::nullopt;
    auto result=project_literal_doubly_list(outer,edit,values,arguments);
    if (outer==DoublyListCall::ToList && list(result).size()>=managed_slot_limit) return std::nullopt;
    return LiteralDoublyList{outer,edit,constructor,std::move(result)};
}
struct SortedSetPlan {
    native_pair::SortedSetOperation projection, constructor, modifier;
    List values;
};
std::optional<SortedSetPlan> standalone_sorted_set(const List& form) {
    using Op=native_pair::SortedSetOperation;
    if ((form.size()!=2 && form.size()!=3) || !std::holds_alternative<Symbol>(form[0].data)
        || !std::holds_alternative<Pair>(form[1].data)) return std::nullopt;
    const auto& name=symbol(form[0]);
    Op projection;
    if (name=="sorted-set->list") projection=Op::ToList;
    else if (name=="sorted-set-contains?") projection=Op::Contains;
    else if (name=="sorted-set-min") projection=Op::Min;
    else if (name=="sorted-set-max") projection=Op::Max;
    else if (name=="sorted-set-valid?") projection=Op::Valid;
    else if (name=="sorted-set?") projection=Op::Predicate;
    else if (name=="sorted-set-size") projection=Op::Size;
    else if (name=="sorted-set-empty?") projection=Op::Empty;
    else return std::nullopt;
    const bool keyed=projection==Op::Contains;
    if (form.size()!=(keyed?3:2) || (keyed && !std::holds_alternative<std::int64_t>(form[2].data)))
        return std::nullopt;
    Value key=keyed ? form[2] : Value(Nil{});
    auto ctor=list(form[1]);
    Op modifier=Op::None;
    if (projection==Op::ToList && ctor.size()==3 &&
        (ctor[0]==Value(Symbol{"sorted-set-add"}) || ctor[0]==Value(Symbol{"sorted-set-remove"}))) {
        if (!std::holds_alternative<Pair>(ctor[1].data) || !std::holds_alternative<std::int64_t>(ctor[2].data))
            return std::nullopt;
        modifier=ctor[0]==Value(Symbol{"sorted-set-add"}) ? Op::Add : Op::Remove;
        key=ctor[2];
        ctor=list(ctor[1]);
    }
    if (ctor.empty()) return std::nullopt;
    Op constructor;
    List values;
    if (ctor[0]==Value(Symbol{"sorted-set"})) {
        constructor=Op::Make;
        values.assign(ctor.begin()+1,ctor.end());
    } else if (ctor.size()==2 && ctor[0]==Value(Symbol{"list->sorted-set"}) && std::holds_alternative<Pair>(ctor[1].data)) {
        constructor=Op::FromList;
        const auto quote=list(ctor[1]);
        if (quote.size()!=2 || quote[0]!=Value(Symbol{"quote"})) return std::nullopt;
        values=list(quote[1]);
    } else return std::nullopt;
    if (!std::all_of(values.begin(),values.end(),[](const auto& value) {
        return std::holds_alternative<std::int64_t>(value.data);
    })) return std::nullopt;
    if (values.empty() && (projection==Op::Min || projection==Op::Max)) return std::nullopt;
    auto output=native_pair::literal_i64_sorted_set(projection,constructor,modifier,values,key);
    if (projection==Op::ToList && output.size()>=managed_slot_limit) return std::nullopt;
    return SortedSetPlan{projection,constructor,modifier,std::move(output)};
}
struct LiteralHeapPlan {
    Value result;
    unsigned required;
};
std::optional<LiteralHeapPlan> standalone_literal_heap(const List& form) {
    using namespace native_pair;
    if (form.size()!=2 || !std::holds_alternative<Pair>(form[1].data)) return std::nullopt;
    const auto* head=std::get_if<Symbol>(&form[0].data);
    if (!head || head->lexical_context || !head->name().starts_with("priority-queue")) return std::nullopt;
    auto observer=LiteralHeap::Count;
    for (auto op:{LiteralHeap::Peek,LiteralHeap::ToList,LiteralHeap::Size,LiteralHeap::Predicate,LiteralHeap::Empty})
        if (head->name()==literal_heap_names[static_cast<unsigned>(op)]) { observer=op; break; }
    if (observer==LiteralHeap::Count) return std::nullopt;
    auto input=list(form[1]);
    if (input.empty()) return std::nullopt;
    auto edit=LiteralHeap::Make;
    List operands;
    if (input[0]==Value(Symbol{"priority-queue-push"}) || input[0]==Value(Symbol{"priority-queue-pop"})) {
        const bool push=input[0]==Value(Symbol{"priority-queue-push"});
        if (input.size()!=(push?4u:2u) || !std::holds_alternative<Pair>(input[1].data)) return std::nullopt;
        edit=push?LiteralHeap::Push:LiteralHeap::Pop;
        auto initial=list(input[1]);
        operands.assign(input.begin()+2,input.end());
        input=std::move(initial);
    }
    if (input.empty() || input[0]!=Value(Symbol{"priority-queue"})) return std::nullopt;
    const auto integer=[](const Value& value){return std::holds_alternative<std::int64_t>(value.data);};
    if (!std::all_of(input.begin()+1,input.end(),integer) ||
        !std::all_of(operands.begin(),operands.end(),integer)) return std::nullopt;
    // A materialized list requires four sites per dotted entry and one nil tail.
    if (observer==LiteralHeap::ToList && ((input.size()-1)/2+(edit==LiteralHeap::Push))>(managed_slot_limit-1)/4)
        return std::nullopt;
    return LiteralHeapPlan{fold_literal_heap(observer,edit,List(input.begin()+1,input.end()),operands),
                           heap_mask(observer)|heap_mask(edit)|heap_mask(LiteralHeap::Make)};
}
struct LiteralTriePlan {
    Value result;
    unsigned required;
};
std::optional<LiteralTriePlan> standalone_literal_trie(const List& form) {
    using namespace native_pair;
    if (form.size()<2 || !std::holds_alternative<Pair>(form[1].data)) return std::nullopt;
    const auto* head=std::get_if<Symbol>(&form[0].data);
    if (!head || head->lexical_context) return std::nullopt;
    auto observer=LiteralTrie::Count;
    if (head->name()=="trie-lookup" && (form.size()==3 || form.size()==4)) observer=LiteralTrie::Lookup;
    else if (head->name()=="trie-prefix" && form.size()==3) observer=LiteralTrie::Prefix;
    else if (head->name()=="collection?" && form.size()==2) observer=LiteralTrie::Collection;
    else return std::nullopt;
    const auto input=list(form[1]);
    const auto make=[](const List& values) {return values.size()==1 && values[0]==Value(Symbol{"trie"});};
    if (observer==LiteralTrie::Collection) {
        if (make(input)) return LiteralTriePlan{true,trie_mask(observer)|trie_mask(LiteralTrie::Make)};
        return std::nullopt;
    }
    const auto* query=std::get_if<Text>(&form[2].data);
    if (!query || input.size()!=4 || input[0]!=Value(Symbol{"trie-insert"}) ||
        !std::holds_alternative<Pair>(input[1].data) || !make(list(input[1])) ||
        !std::holds_alternative<std::int64_t>(input[3].data) ||
        (form.size()==4 && !std::holds_alternative<std::int64_t>(form[3].data))) return std::nullopt;
    const auto* stored=std::get_if<Text>(&input[2].data);
    if (!stored || stored->storage->size()>laxis::native::managed_payload_limit || query->storage->size()>laxis::native::managed_payload_limit)
        return std::nullopt;
    return LiteralTriePlan{fold_literal_trie(observer,input[2],input[3],List(form.begin()+2,form.end())),
                           trie_mask(observer)|trie_mask(LiteralTrie::Make)|trie_mask(LiteralTrie::Insert)};
}
struct TextLinePlan {
    native_pair::TextLineOperation operation;
    Value result;
};
std::optional<TextLinePlan> standalone_text_line(const List& form) {
    using Op=native_pair::TextLineOperation;
    if ((form.size()!=2 && form.size()!=3) || !std::holds_alternative<Symbol>(form[0].data)
        || !std::holds_alternative<Pair>(form[1].data)) return std::nullopt;
    const auto& name=symbol(form[0]);
    Op operation;
    if (name=="text-line-index?") operation=Op::Predicate;
    else if (name=="text-line-count") operation=Op::Count;
    else if (name=="text-line-at") operation=Op::At;
    else return std::nullopt;
    if (form.size()!=(operation==Op::At?3:2) ||
        (operation==Op::At && !std::holds_alternative<std::int64_t>(form[2].data))) return std::nullopt;
    const auto input=list(form[1]);
    if (input.size()!=2 || input.front()!=Value(Symbol{"text-line-index"})
        || !std::holds_alternative<Text>(input[1].data)) return std::nullopt;
    auto value=native_pair::literal_text_line(operation,input[1],operation==Op::At?form[2]:Value(Nil{}));
    if (const auto* text=std::get_if<Text>(&value.data); text && text->storage->size()>laxis::native::managed_payload_limit)
        throw Error("managed native payload size limit");
    return TextLinePlan{operation,std::move(value)};
}
struct LayoutScalarPlan {
    native_pair::LayoutScalar operation;
    std::int64_t result;
};
std::optional<LayoutScalarPlan> standalone_layout_scalar(const List& form) {
    using Op=native_pair::LayoutScalar;
    if (form.empty() || !std::holds_alternative<Symbol>(form[0].data)) return std::nullopt;
    const auto& name=symbol(form[0]);
    Op operation;
    std::size_t arity;
    if (name=="anchor") { operation=Op::Anchor; arity=4; }
    else if (name=="center") { operation=Op::Center; arity=2; }
    else if (name=="rgb") { operation=Op::Rgb; arity=3; }
    else if (name=="canvas?") { operation=Op::CanvasPredicate; arity=1; }
    else if (name=="window?") { operation=Op::WindowPredicate; arity=1; }
    else if (name=="socket?") { operation=Op::SocketPredicate; arity=1; }
    else return std::nullopt;
    if (form.size()!=arity+1 || !std::all_of(form.begin()+1,form.end(),[](const auto& value) {
        return std::holds_alternative<std::int64_t>(value.data);
    })) return std::nullopt;
    const auto value=arity==1 ? static_cast<std::int64_t>(native_pair::resource_type(operation,form[1]))
        : native_pair::layout_number(operation,List(form.begin()+1,form.end()));
    return LayoutScalarPlan{operation,value};
}
struct OrdinarySetPlan {
    native_pair::OrdinarySetCall outer,edit,constructor,right_constructor;
    List result;
};
std::optional<OrdinarySetPlan> standalone_ordinary_set(const List& form) {
    using namespace native_pair;
    using Op=OrdinarySetCall;
    if (form.size()<2 || !std::holds_alternative<Pair>(form[1].data)) return std::nullopt;
    auto match=[](const Value& value,Op call) {
        const auto* name=std::get_if<Symbol>(&value.data);
        return name && !name->lexical_context && name->name()==ordinary_set_name(call);
    };
    Op outer=Op::None;
    for (auto call: {Op::ToList,Op::Contains,Op::Predicate,Op::Size,Op::Empty,Op::Subset,Op::SubsetStep})
        if (match(form[0],call)) { outer=call; break; }
    const bool subset=outer==Op::Subset || outer==Op::SubsetStep;
    if (outer==Op::None || form.size()!=((outer==Op::Contains || subset)?3u:2u)) return std::nullopt;
    const auto literal=[](const Value& value) { return std::holds_alternative<std::int64_t>(value.data); };
    if (outer==Op::Contains && !literal(form[2])) return std::nullopt;
    const auto pure=[&](const List& values) {
        return values.size()<managed_slot_limit && std::all_of(values.begin(),values.end(),literal);
    };
    auto quoted=[&](const Value& expression)->std::optional<List> {
        if (!std::holds_alternative<Pair>(expression.data)) return std::nullopt;
        const auto form=list(expression);
        if (form.size()!=2 || form[0]!=Value(Symbol{"quote"})) return std::nullopt;
        auto values=list(form[1]);
        if (!pure(values)) return std::nullopt;
        return values;
    };
    auto constructor=[&](const Value& expression)->std::optional<std::pair<Op,List>> {
        if (!std::holds_alternative<Pair>(expression.data)) return std::nullopt;
        const auto form=list(expression);
        if (form.empty()) return std::nullopt;
        if (match(form[0],Op::Make)) {
            List values(form.begin()+1,form.end());
            if (!pure(values)) return std::nullopt;
            return std::pair{Op::Make,std::move(values)};
        }
        if (match(form[0],Op::FromList) && form.size()==2)
            if (auto values=quoted(form[1])) return std::pair{Op::FromList,std::move(*values)};
        return std::nullopt;
    };
    if (subset) {
        auto right=constructor(form[2]);
        if (!right) return std::nullopt;
        if (outer==Op::SubsetStep) {
            auto values=quoted(form[1]);
            if (!values) return std::nullopt;
            return OrdinarySetPlan{outer,Op::None,Op::None,right->first,
                project_literal_ordinary_set(outer,Op::None,*values,Nil{},Nil{},right->second)};
        }
        auto left=constructor(form[1]);
        if (!left) return std::nullopt;
        return OrdinarySetPlan{outer,Op::None,left->first,right->first,
            project_literal_ordinary_set(outer,Op::None,left->second,Nil{},Nil{},right->second)};
    }
    const auto input=list(form[1]);
    if (input.empty()) return std::nullopt;
    const Value* left_form=&form[1];
    Op edit=Op::None;
    Value key=Nil{};
    std::optional<std::pair<Op,List>> right;
    for (auto call: {Op::Add,Op::Remove,Op::Union,Op::Intersection,Op::Difference,Op::SymmetricDifference}) {
        if (!match(input[0],call)) continue;
        if (input.size()!=3) return std::nullopt;
        edit=call;
        left_form=&input[1];
        if (edit==Op::Add || edit==Op::Remove) {
            if (!literal(input[2])) return std::nullopt;
            key=input[2];
        } else {
            // No host hash iteration order can escape an algebra projection.
            if (outer!=Op::Size && outer!=Op::Contains && outer!=Op::Empty) return std::nullopt;
            right=constructor(input[2]);
            if (!right) return std::nullopt;
        }
        break;
    }
    const auto left=constructor(*left_form);
    if (!left) return std::nullopt;
    const auto query=outer==Op::Contains?form[2]:Value(Nil{});
    auto result=project_literal_ordinary_set(outer,edit,left->second,key,query,right?right->second:List{});
    // Host and target hash iteration orders need not agree.
    if (outer==Op::ToList && result.size()>1) return std::nullopt;
    return OrdinarySetPlan{outer,edit,left->first,right?right->first:Op::None,std::move(result)};
}
struct LiteralArrayList {
    native_pair::ArrayListCall outer,inner;
    List values;
    std::int64_t scalar=0;
};
std::optional<List> literal_array_list_values(const Value& operand,bool& from_list) {
    if (!std::holds_alternative<Pair>(operand.data)) return std::nullopt;
    const auto constructor=list(operand);
    if (constructor.empty()) return std::nullopt;
    List values;
    if (constructor[0]==Value(Symbol{"array-list"}))
        values.assign(std::next(constructor.begin()),constructor.end());
    else if (constructor.size()==2 && constructor[0]==Value(Symbol{"list->array-list"}) &&
        std::holds_alternative<Pair>(constructor[1].data)) {
        const auto quoted=list(constructor[1]);
        if (quoted.size()!=2 || quoted[0]!=Value(Symbol{"quote"})) return std::nullopt;
        values=list(quoted[1]);
        from_list=true;
    } else return std::nullopt;
    if (values.size()>=managed_slot_limit ||
        !std::all_of(values.begin(),values.end(),[](const auto& value) {
            return std::holds_alternative<std::int64_t>(value.data);
        })) return std::nullopt;
    return values;
}
std::optional<LiteralArrayList> standalone_literal_array_list(const List& form) {
    using native_pair::ArrayListCall;
    if (form.size()<2) return std::nullopt;
    ArrayListCall outer;
    if (form.size()==2 && form[0]==Value(Symbol{"array-list->list"})) outer=ArrayListCall::ToList;
    else if (form.size()==2 && form[0]==Value(Symbol{"array-list?"})) outer=ArrayListCall::Predicate;
    else if (form.size()==2 && form[0]==Value(Symbol{"array-list-size"})) outer=ArrayListCall::Size;
    else if (form.size()==3 && form[0]==Value(Symbol{"array-list-ref"}) &&
        std::holds_alternative<std::int64_t>(form[2].data)) outer=ArrayListCall::Ref;
    else return std::nullopt;
    try {
        bool from_list=false;
        auto values=literal_array_list_values(form[1],from_list);
        if (!values) return std::nullopt;
        const auto inner=from_list ? ArrayListCall::FromList : ArrayListCall::Make;
        auto scalar=static_cast<std::int64_t>(values->size());
        if (outer==ArrayListCall::Ref)
            scalar=std::get<std::int64_t>((*values)[native_pair::literal_array_list_index(form[2],values->size())].data);
        // Flat i64 operands are immutable; the array is neither returned nor aliased.
        return LiteralArrayList{outer,inner,std::move(*values),scalar};
    } catch (const Error&) {
        return std::nullopt;
    }
}
struct ScopedArrayList {
    native_pair::ArrayListCall mutation,projection;
    List values,mutation_args,projection_args;
};
std::optional<ScopedArrayList> standalone_scoped_array_list(const List& form) {
    using native_pair::ArrayListCall;
    if ((form.size()!=3 && form.size()!=4) || form[0]!=Value(Symbol{"let"}) ||
        !std::holds_alternative<Pair>(form[1].data) || !std::holds_alternative<Pair>(form[2].data))
        return std::nullopt;
    try {
        const auto bindings=list(form[1]);
        if (bindings.size()!=1 || !std::holds_alternative<Pair>(bindings[0].data)) return std::nullopt;
        const auto binding=list(bindings[0]);
        if (binding.size()!=2 || !std::holds_alternative<Symbol>(binding[0].data)) return std::nullopt;
        const auto& local=binding[0];
        bool from_list=false;
        auto initial=literal_array_list_values(binding[1],from_list);
        if (!initial || from_list || initial->size()>managed_slot_limit-8) return std::nullopt;
        const auto edit=list(form[2]);
        if (edit.size()<2 || edit[1]!=local || edit[0]==local) return std::nullopt;
        const auto integer_tail=[](const List& call) {
            return std::all_of(std::next(call.begin(),2),call.end(),[](const auto& value) {
                return std::holds_alternative<std::int64_t>(value.data);
            });
        };
        ArrayListCall mutation;
        if (edit.size()==4 && edit[0]==Value(Symbol{"array-list-set!"})) mutation=ArrayListCall::Set;
        else if (edit.size()==3 && edit[0]==Value(Symbol{"array-list-add!"})) mutation=ArrayListCall::Add;
        else if (edit.size()==3 && edit[0]==Value(Symbol{"array-list-reserve!"})) mutation=ArrayListCall::Reserve;
        else if (edit.size()==2 && edit[0]==Value(Symbol{"array-list-pop!"})) mutation=ArrayListCall::Pop;
        else return std::nullopt;
        if (!integer_tail(edit)) return std::nullopt;
        const List mutation_args(std::next(edit.begin(),2),edit.end());
        if (form.size()==3) {
            if (mutation!=ArrayListCall::Pop) return std::nullopt;
            return ScopedArrayList{mutation,ArrayListCall::Pop,std::move(*initial),mutation_args,{}};
        }
        if (mutation==ArrayListCall::Pop || !std::holds_alternative<Pair>(form[3].data)) return std::nullopt;
        const auto read=list(form[3]);
        if (read.size()<2 || read[1]!=local || read[0]==local || !integer_tail(read)) return std::nullopt;
        ArrayListCall projection;
        if (read.size()==2 && read[0]==Value(Symbol{"array-list->list"})) projection=ArrayListCall::ToList;
        else if (read.size()==3 && read[0]==Value(Symbol{"array-list-ref"})) projection=ArrayListCall::Ref;
        else return std::nullopt;
        // Only a scalar or a snapshot of the local array-list can escape. Allocation,
        // mutation, reserve and bounds failures remain the ordinary runtime operations.
        return ScopedArrayList{mutation,projection,std::move(*initial),mutation_args,
            List(std::next(read.begin(),2),read.end())};
    } catch (const Error&) {
        return std::nullopt;
    }
}
struct LiteralSequence {
    native_pair::LiteralSequenceCall call;
    List values;
    unsigned dependency=0;
};
std::optional<List> quoted_i64_list(const Value& value) {
    if (!std::holds_alternative<Pair>(value.data)) return std::nullopt;
    const auto quote=list(value);
    if (quote.size()!=2 || quote[0]!=Value(Symbol{"quote"})) return std::nullopt;
    auto values=list(quote[1]);
    if (values.size()>=managed_slot_limit || !std::all_of(values.begin(),values.end(),[](const auto& value) {
            return std::holds_alternative<std::int64_t>(value.data);
        })) return std::nullopt;
    return values;
}
std::optional<LiteralSequence> standalone_literal_sequence(const List& form) {
    using Call=native_pair::LiteralSequenceCall;
    const auto integer=[](const Value& arg) { return std::holds_alternative<std::int64_t>(arg.data); };
    if (form.empty()) return std::nullopt;
    if (form[0]==Value(Symbol{"range"}) && form.size()>=2 && form.size()<=4
        && std::all_of(form.begin()+1,form.end(),integer)) {
        return LiteralSequence{Call::Range,native_pair::range_values(List(form.begin()+1,form.end()),managed_slot_limit-1)};
    }
    if (form[0]==Value(Symbol{"with-at"}) && form.size()==4 && integer(form[2]) && integer(form[3])) {
        if (quoted_i64_list(form[1])) {
            const auto quote=list(form[1]);
            return LiteralSequence{Call::WithAt,native_pair::with_at_values(List{quote[1],form[2],form[3]})};
        }
    }
    using native_pair::Primitive;
    if (form[0]==Value(Symbol{"reduce"}) && form.size()==4 && form[1]==Value(Symbol{"+"}) && integer(form[3])) {
        if (auto values=quoted_i64_list(form[2])) {
            auto result=form[3];
            for (const auto& value:*values) result=numeric_binary('+',result,value);
            return LiteralSequence{Call::Reduce,List{std::move(result)},native_pair::mask(Primitive::Add)};
        }
    }
    if (form[0]==Value(Symbol{"for/list"}) && form.size()==3) {
        const auto clauses=list(form[1]);
        if (clauses.size()!=1) return std::nullopt;
        const auto binding=list(clauses[0]);
        if (binding.size()!=2 || !standalone_callable_name(binding[0])
            || binding[0]==Value(Symbol{"where"}) || binding[0]!=form[2]) return std::nullopt;
        if (auto values=quoted_i64_list(binding[1])) return LiteralSequence{Call::ForList,std::move(*values)};
        return std::nullopt;
    }
    const auto map=form[0]==Value(Symbol{"map"});
    const auto mapcar=form[0]==Value(Symbol{"mapcar"});
    const auto filter=form[0]==Value(Symbol{"filter"});
    const auto remove_if_not=form[0]==Value(Symbol{"remove-if-not"});
    if (!(map || mapcar || filter || remove_if_not) || form.size()!=3 || !std::holds_alternative<Pair>(form[1].data))
        return std::nullopt;
    auto values=quoted_i64_list(form[2]);
    if (!values) return std::nullopt;
    const auto closure=list(form[1]);
    if (closure.size()!=3 || closure[0]!=Value(Symbol{"fn"}) || !std::holds_alternative<Pair>(closure[2].data))
        return std::nullopt;
    const auto params=list(closure[1]);
    const auto body=list(closure[2]);
    if (params.size()!=1 || !standalone_callable_name(params[0]) || params[0]==Value(Symbol{"&rest"})
        || params[0]==Value(Symbol{"&body"}) || body.size()!=3 || body[1]!=params[0] || !integer(body[2]))
        return std::nullopt;
    const auto spec=pair_operation(body[0]);
    const auto map_output=map || mapcar;
    if (!spec || (map_output ? spec->binding!=Primitive::Add && spec->binding!=Primitive::Multiply
                             : spec->binding!=Primitive::Greater && spec->binding!=Primitive::NumericEqual))
        return std::nullopt;
    // Prove the callback's entire body by syntax. Never create or run a closure in the compiler.
    List result;
    result.reserve(values->size());
    for (const auto& value:*values) {
        if (map_output)
            result.push_back(numeric_binary(spec->binding==Primitive::Add ? '+' : '*',value,body[2]));
        else if (spec->binding==Primitive::NumericEqual ? numeric_equal(value,body[2])
                                                        : truth(numeric_binary('>',value,body[2])))
            result.push_back(value);
    }
    const auto call=map ? Call::Map : mapcar ? Call::Mapcar : filter ? Call::Filter : Call::RemoveIfNot;
    return LiteralSequence{call,std::move(result),values->empty() ? 0u : native_pair::mask(spec->binding)};
}
struct HeadlessCanvasPlan {
    native_pair::HeadlessCanvas operation;
    Value operand;
    std::vector<HeadlessCanvasPlan> children;
};
std::optional<HeadlessCanvasPlan> standalone_headless_canvas(const List& form) {
    using namespace native_pair;
    if (form.size()<2) return std::nullopt;
    const auto* head=std::get_if<Symbol>(&form[0].data);
    if (!head || head->lexical_context ||
        (head->name()!="pixel" && head->name()!="canvas?" && head->name()!="canvas-size" && head->name()!="save-image")) return std::nullopt;
    unsigned nodes=0;
    auto read=[&](auto&& self,const List& forms,bool observer,bool pixel_input)->std::optional<HeadlessCanvasPlan> {
        if (forms.empty() || ++nodes>managed_slot_limit) return std::nullopt;
        const auto* name=std::get_if<Symbol>(&forms[0].data);
        if (!name || name->lexical_context) return std::nullopt;
        const auto* first=std::begin(headless_canvas_names);
        const auto* last=std::end(headless_canvas_names);
        const auto* found=std::find(first,last,name->name());
        if (found==last) return std::nullopt;
        const auto index=static_cast<unsigned>(found-first);
        const auto op=static_cast<HeadlessCanvas>(index);
        const auto is_observer=op==HeadlessCanvas::Size || op==HeadlessCanvas::Pixel || op==HeadlessCanvas::Predicate || op==HeadlessCanvas::SaveImage;
        if (observer!=is_observer || (forms.size()!=headless_canvas_arity[index]+1 &&
                                      !(op==HeadlessCanvas::Make && forms.size()==4))) return std::nullopt;
        HeadlessCanvasPlan plan{op};
        for(std::size_t i=1;i<forms.size();++i) {
            if (op==HeadlessCanvas::LoadImage || (op==HeadlessCanvas::SaveImage && i==2)) {
                if (op==HeadlessCanvas::LoadImage && !pixel_input) return std::nullopt;
                if (!std::holds_alternative<Text>(forms[i].data) || ++nodes>managed_slot_limit)
                    return std::nullopt;
                plan.children.push_back({HeadlessCanvas::Count,forms[i],{}});
                continue;
            }
            const bool canvas_argument=(op!=HeadlessCanvas::Make && i==1) || (op==HeadlessCanvas::Image && i==2);
            if (canvas_argument) {
                if (!std::holds_alternative<Pair>(forms[i].data)) return std::nullopt;
                auto child=self(self,list(forms[i]),false,observer && op==HeadlessCanvas::Pixel);
                if (!child || (op==HeadlessCanvas::SaveImage && child->operation!=HeadlessCanvas::Make))
                    return std::nullopt;
                plan.children.push_back(std::move(*child));
            } else {
                const auto* number=std::get_if<std::int64_t>(&forms[i].data);
                if (!number || ++nodes>managed_slot_limit) return std::nullopt;
                plan.children.push_back({HeadlessCanvas::Count,*number,{}});
            }
        }
        return plan;
    };
    return read(read,form,true,false);
}
struct ConditionExpression {
    std::optional<native_pair::ConditionCall> call;
    Value literal;
    std::vector<ConditionExpression> arguments;
};
struct ConditionPlan {
    ConditionExpression expression;
    std::string bindings;
    bool list_projection;
};
std::optional<ConditionPlan> standalone_condition(const List& forms) {
    using namespace native_pair;
    using Op=ConditionCall;
    std::string bindings;
    unsigned slots=0;
    auto decode=[&](auto& self,const Value& value)->std::optional<ConditionExpression> {
        if (++slots>managed_slot_limit) return std::nullopt;
        if (std::holds_alternative<Nil>(value.data) || std::holds_alternative<bool>(value.data)
            || std::holds_alternative<std::int64_t>(value.data) || std::holds_alternative<double>(value.data))
            return ConditionExpression{std::nullopt,value,{}};
        if (const auto* text=std::get_if<Text>(&value.data); text && text->storage->size()<=4096)
            return ConditionExpression{std::nullopt,value,{}};
        if (!std::holds_alternative<Pair>(value.data)) return std::nullopt;
        const auto body=list(value);
        if (body.empty()) return std::nullopt;
        const auto* name=std::get_if<Symbol>(&body[0].data);
        if (!name || name->lexical_context) return std::nullopt;
        if (name->name()=="quote" && body.size()==2) {
            if (const auto* symbol=std::get_if<Symbol>(&body[1].data); symbol && !symbol->lexical_context
                && symbol->name().size()<=4096) return ConditionExpression{std::nullopt,body[1],{}};
            --slots;
            if (!std::holds_alternative<Pair>(body[1].data)) return self(self,body[1]);
            return std::nullopt;
        }
        for (unsigned i=0;i<static_cast<unsigned>(Op::Count);++i) {
            const auto call=static_cast<Op>(i);
            if (name->name()!=condition_call_name(call)) continue;
            const auto count=body.size()-1;
            if (call==Op::Make ? count<2 || count>4 :
                call==Op::ExInfo ? count<2 || count>3 : count!=1) return std::nullopt;
            const auto code=static_cast<char>(i);
            if (bindings.find(code)==std::string::npos) bindings.push_back(code);
            ConditionExpression result{call,Nil{},{}};
            for (std::size_t j=1;j<body.size();++j) {
                auto arg=self(self,body[j]);
                if (!arg) return std::nullopt;
                result.arguments.push_back(std::move(*arg));
            }
            return result;
        }
        return std::nullopt;
    };
    if (forms.empty() || !std::holds_alternative<Symbol>(forms.front().data)) return std::nullopt;
    const auto& name=std::get<Symbol>(forms.front().data).name();
    const bool list_projection=name=="list?";
    if (list_projection && (forms.size()!=2 || !std::holds_alternative<Pair>(forms[1].data)
        || car(forms[1])!=Value(Symbol{"condition-trace"}))) return std::nullopt;
    if (!list_projection && name!="condition" && name!="ex-info" && name!="condition?" && name!="condition-type"
        && name!="ex-message" && name!="ex-data" && name!="ex-cause" && name!="condition-trace") return std::nullopt;
    auto expression=decode(decode,list_projection?forms[1]:Value(forms));
    if (!expression || !expression->call || (list_projection && slots==managed_slot_limit)) return std::nullopt;
    return ConditionPlan{std::move(*expression),std::move(bindings),list_projection};
}
struct LiteralSharedLazyRead {
    Value value;
    std::int64_t index;
};
std::optional<LiteralSharedLazyRead> standalone_literal_shared_lazy_read(const List& form) {
    if (form.size()!=3 || form[0]!=Value(Symbol{"array-ref"}) ||
        !std::holds_alternative<Pair>(form[1].data)) return std::nullopt;
    const auto* index=std::get_if<std::int64_t>(&form[2].data);
    if (!index) return std::nullopt;
    try {
        const auto make=list(form[1]);
        if (make.size()!=2 || make[0]!=Value(Symbol{"shared-lazy-array"}) ||
            !std::holds_alternative<Pair>(make[1].data)) return std::nullopt;
        const auto quoted=list(make[1]);
        if (quoted.size()!=2 || quoted[0]!=Value(Symbol{"quote"})) return std::nullopt;
        const auto entries=list(quoted[1]);
        if (entries.size()!=1 || !std::holds_alternative<Pair>(entries[0].data)) return std::nullopt;
        const auto descriptor=list(entries[0]);
        if (descriptor.size()!=2 || descriptor[0]!=Value(Symbol{"literal"})) return std::nullopt;
        if (!std::holds_alternative<std::int64_t>(descriptor[1].data) &&
            !std::holds_alternative<Nil>(descriptor[1].data) &&
            !std::holds_alternative<bool>(descriptor[1].data)) return std::nullopt;
        return LiteralSharedLazyRead{descriptor[1],*index};
    } catch (const Error&) {
        return std::nullopt;
    }
}
struct LiteralMetaPlan {
    native_pair::LiteralMeta operation;
    std::string bytes;
    std::int64_t scalar=0;
};
std::optional<LiteralMetaPlan> standalone_literal_meta(const List& form) {
    using Op=native_pair::LiteralMeta;
    if (form.empty() || !std::holds_alternative<Symbol>(form[0].data)) return std::nullopt;
    const auto& name=symbol(form[0]);
    if (name=="syntax-context" && form.size()==1) return LiteralMetaPlan{Op::SyntaxContext,{},0};
    if (form.size()!=2) return std::nullopt;
    if (name=="function?") {
        if (!std::holds_alternative<Pair>(form[1].data)) return std::nullopt;
        const auto fn=list(form[1]);
        if (fn.size()!=3 || fn[0]!=Value(Symbol{"fn"}) || !std::holds_alternative<Nil>(fn[1].data)
            || !std::holds_alternative<std::int64_t>(fn[2].data)) return std::nullopt;
        return LiteralMetaPlan{Op::FunctionPredicate,{},std::get<std::int64_t>(fn[2].data)};
    }
    Op operation;
    const Value* read_arg=nullptr;
    auto read_value=[](const Value& source)->std::optional<Value> {
        if (!std::holds_alternative<Pair>(source.data)) return std::nullopt;
        const auto read=list(source);
        if (read.size()!=2 || read[0]!=Value(Symbol{"read"}) || !std::holds_alternative<Text>(read[1].data))
            return std::nullopt;
        return read[1];
    };
    std::optional<Value> argument;
    if (name=="read") { operation=Op::Read; read_arg=&form[1]; }
    else if (name=="syntax?" || name=="syntax->datum" || name=="syntax-contextual?") {
        operation=name=="syntax?" ? Op::SyntaxPredicate : name=="syntax->datum" ? Op::Datum : Op::Contextual;
        argument=read_value(form[1]);
        if (!argument) return std::nullopt;
        read_arg=&*argument;
    } else if (name=="syntax-location" || name=="syntax-map") {
        operation=name=="syntax-location" ? Op::Location : Op::SourceMap;
        argument=read_value(form[1]);
        if (!argument) return std::nullopt;
        read_arg=&*argument;
    } else if (name=="list?" && std::holds_alternative<Pair>(form[1].data)) {
        const auto inner=list(form[1]);
        if (inner.size()!=2) return std::nullopt;
        if (inner[0]==Value(Symbol{"syntax-location"})) operation=Op::ListLocation;
        else if (inner[0]==Value(Symbol{"syntax-map"})) operation=Op::ListSourceMap;
        else return std::nullopt;
        argument=read_value(inner[1]);
        if (!argument) return std::nullopt;
        read_arg=&*argument;
    } else if (name=="not" && std::holds_alternative<Pair>(form[1].data)) {
        const auto inner=list(form[1]);
        if (inner.size()!=2 || inner[0]!=Value(Symbol{"syntax-contextual?"})) return std::nullopt;
        operation=Op::NotContextual;
        argument=read_value(inner[1]);
        if (!argument) return std::nullopt;
        read_arg=&*argument;
    } else return std::nullopt;
    const auto* text=std::get_if<Text>(&read_arg->data);
    if (!text || text->storage->size()>laxis::native::managed_payload_limit
        || !native_pair::safe_literal_read_source(*text->storage)) return std::nullopt;
    const auto syntax=native_pair::read_literal_syntax(*text->storage);
    if (operation==Op::SyntaxPredicate) return LiteralMetaPlan{operation,{},bool(syntax.origin)};
    if (operation==Op::Contextual || operation==Op::NotContextual) {
        const auto contextual=has_lexical_context(syntax);
        return LiteralMetaPlan{operation,{},operation==Op::Contextual ? contextual : !contextual};
    }
    if (operation==Op::Datum) static_cast<void>(syntax_datum(syntax)); // Verify nesting limit before emission.
    return LiteralMetaPlan{operation,*text->storage,0};
}
std::optional<std::int64_t> standalone_literal_compile_time(const List& form) {
    if (form.size()!=2 || form[0]!=Value(Symbol{"compile-time"}) ||
        !std::holds_alternative<Pair>(form[1].data)) return std::nullopt;
    const auto body=list(form[1]);
    if (body.size()!=3 || body[0]!=Value(Symbol{"+"}) ||
        !std::holds_alternative<std::int64_t>(body[1].data) ||
        !std::holds_alternative<std::int64_t>(body[2].data)) return std::nullopt;
    return std::get<std::int64_t>(numeric_binary('+',body[1],body[2]).data);
}
struct ObjectSlotPlan {
    Symbol name;
    List slots;
    Value initializer;
    native_pair::ObjectCall read;
    Symbol key;
    std::optional<native_pair::ObjectCall> write;
    std::optional<Value> written;
};
std::optional<ObjectSlotPlan> standalone_object_slot(const List& form) {
    using Call=native_pair::ObjectCall;
    auto id=[](const Value& value)->const Symbol* {
        const auto* symbol=std::get_if<Symbol>(&value.data);
        return symbol && !symbol->lexical_context && symbol->name().size()<=256 ? symbol : nullptr;
    };
    auto is=[&](const Value& value,std::string_view expected) {
        const auto* name=id(value);
        return name && name->name()==expected;
    };
    auto quoted=[&](const Value& value)->std::optional<Symbol> {
        if (!std::holds_alternative<Pair>(value.data)) return std::nullopt;
        const auto call=list(value);
        if (call.size()!=2 || !is(call[0],"quote")) return std::nullopt;
        const auto* name=id(call[1]);
        return name?std::optional<Symbol>(*name):std::nullopt;
    };
    if (form.size()!=3 || !is(form[0],"do") || !std::holds_alternative<Pair>(form[1].data)
        || !std::holds_alternative<Pair>(form[2].data)) return std::nullopt;
    const auto def=list(form[1]);
    const auto body=list(form[2]);
    if (def.size()!=4 || !is(def[0],"defclass") || !std::holds_alternative<Nil>(def[2].data) || body.empty())
        return std::nullopt;
    const auto* name=id(def[1]);
    if (!name) return std::nullopt;
    auto slots=list(def[3]);
    if (slots.size()!=1 || !id(slots.front())) return std::nullopt;
    const Value* creation;
    std::optional<Call> write;
    std::optional<Value> written;
    std::optional<Symbol> edited_key;
    const List* reader=&body;
    List nested_read;
    if (is(body[0],"let")) {
        if (body.size()!=4 || !std::holds_alternative<Pair>(body[1].data)
            || !std::holds_alternative<Pair>(body[2].data) || !std::holds_alternative<Pair>(body[3].data))
            return std::nullopt;
        const auto locals=list(body[1]);
        if (locals.size()!=1 || !std::holds_alternative<Pair>(locals[0].data)) return std::nullopt;
        const auto binding=list(locals[0]);
        if (binding.size()!=2) return std::nullopt;
        const auto* local=id(binding[0]);
        if (!local || local->name()=="slot" || local->name()=="raw-slot"
            || local->name()=="set-slot" || local->name()=="raw-set-slot") return std::nullopt;
        const auto edit=list(body[2]);
        nested_read=list(body[3]);
        if (edit.size()!=4 || nested_read.size()!=3 || !is(edit[1],local->name())
            || !is(nested_read[1],local->name()) || !std::holds_alternative<std::int64_t>(edit[3].data))
            return std::nullopt;
        if (is(edit[0],"set-slot")) write=Call::SetSlot;
        else if (is(edit[0],"raw-set-slot")) write=Call::RawSetSlot;
        else return std::nullopt;
        written=edit[3];
        edited_key=quoted(edit[2]);
        if (!edited_key) return std::nullopt;
        // The binding vector is temporary; own its initializer before reading it below.
        if (!std::holds_alternative<Pair>(binding[1].data)) return std::nullopt;
        const auto initializer=list(binding[1]);
        if (initializer.size()!=3 || !is(initializer[0],"new") || !is(initializer[1],name->name())
            || !std::holds_alternative<std::int64_t>(initializer[2].data)) return std::nullopt;
        reader=&nested_read;
        auto key=quoted((*reader)[2]);
        if (!key || key->name()!=edited_key->name()) return std::nullopt;
        Call access;
        if (is((*reader)[0],"slot")) access=Call::Slot;
        else if (is((*reader)[0],"raw-slot")) access=Call::RawSlot;
        else return std::nullopt;
        return ObjectSlotPlan{*name,std::move(slots),initializer[2],access,*key,write,written};
    }
    if (body.size()!=3) return std::nullopt;
    creation=&body[1];
    if (!std::holds_alternative<Pair>(creation->data)) return std::nullopt;
    const auto initializer=list(*creation);
    if (initializer.size()!=3 || !is(initializer[0],"new") || !is(initializer[1],name->name())
        || !std::holds_alternative<std::int64_t>(initializer[2].data)) return std::nullopt;
    auto key=quoted(body[2]);
    if (!key) return std::nullopt;
    Call access;
    if (is(body[0],"slot")) access=Call::Slot;
    else if (is(body[0],"raw-slot")) access=Call::RawSlot;
    else return std::nullopt;
    return ObjectSlotPlan{*name,std::move(slots),initializer[2],access,*key,std::nullopt,std::nullopt};
}
struct ClassPlan {
    native_pair::ObjectCall result;
    Symbol name;
    List slots;
    bool define;
    std::optional<Value> initializer;
};
std::optional<ClassPlan> standalone_class(const List& form) {
    using Call=native_pair::ObjectCall;
    auto is=[](const Value& value,std::string_view expected) {
        const auto* symbol=std::get_if<Symbol>(&value.data);
        return symbol && !symbol->lexical_context && symbol->name()==expected;
    };
    auto slots=[](const Value& value)->std::optional<List> {
        auto names=list(value);
        if (names.size()>8) return std::nullopt;
        for (const auto& name:names) {
            const auto* symbol=std::get_if<Symbol>(&name.data);
            if (!symbol || symbol->lexical_context || symbol->name().size()>256) return std::nullopt;
        }
        return names;
    };
    auto unquote_atom=[&](const Value& value)->std::optional<Value> {
        if (!std::holds_alternative<Pair>(value.data)) return std::nullopt;
        const auto fields=list(value);
        if (fields.size()!=2 || !is(fields[0],"quote")) return std::nullopt;
        return fields[1];
    };
    if (form.size()==2 && (is(form[0],"class?") || is(form[0],"class-info"))) {
        if (!std::holds_alternative<Pair>(form[1].data)) return std::nullopt;
        const auto constructor=list(form[1]);
        if (constructor.size()!=4 || !is(constructor[0],"class")
            || !std::holds_alternative<Nil>(constructor[2].data)) return std::nullopt;
        const auto name=unquote_atom(constructor[1]);
        const auto names=unquote_atom(constructor[3]);
        if (!name || !names) return std::nullopt;
        const auto* id=std::get_if<Symbol>(&name->data);
        auto members=slots(*names);
        if (!id || id->lexical_context || id->name().size()>256 || !members) return std::nullopt;
        return ClassPlan{is(form[0],"class?")?Call::ClassPredicate:Call::Info,*id,std::move(*members),false,std::nullopt};
    }
    if (form.size()!=3 || !is(form[0],"do") || !std::holds_alternative<Pair>(form[1].data)
        || !std::holds_alternative<Pair>(form[2].data)) return std::nullopt;
    const auto definition=list(form[1]);
    const auto result=list(form[2]);
    if (definition.size()!=4 || !is(definition[0],"defclass")
        || !std::holds_alternative<Nil>(definition[2].data) || result.size()<2) return std::nullopt;
    const auto* name=std::get_if<Symbol>(&definition[1].data);
    auto members=slots(definition[3]);
    if (!name || name->lexical_context || name->name().size()>256 || !members) return std::nullopt;
    if (result.size()==2 && is(result[0],"class?") && is(result[1],name->name()))
        return ClassPlan{Call::ClassPredicate,*name,std::move(*members),true,std::nullopt};
    Call operation;
    const Value* creation;
    List selection;
    if (result.size()==2 && is(result[0],"object?")) {
        operation=Call::ObjectPredicate;
        creation=&result[1];
    } else if (result.size()==3 && is(result[0],"instance?") && is(result[2],name->name())) {
        operation=Call::Instance;
        creation=&result[1];
    } else if (result.size()==3 && is(result[0],"eq?") && is(result[1],name->name())
               && std::holds_alternative<Pair>(result[2].data)) {
        selection=list(result[2]);
        if (selection.size()!=2 || !is(selection[0],"class-of")) return std::nullopt;
        operation=Call::Identity;
        creation=&selection[1];
    } else return std::nullopt;
    if (!std::holds_alternative<Pair>(creation->data)) return std::nullopt;
    const auto operands=list(*creation);
    if (operands.size()<2 || operands.size()>3 || !is(operands[0],"new") || !is(operands[1],name->name()))
        return std::nullopt;
    std::optional<Value> initializer;
    if (operands.size()==3) {
        if (!std::holds_alternative<std::int64_t>(operands[2].data)) return std::nullopt;
        initializer=operands[2];
    }
    return ClassPlan{operation,*name,std::move(*members),true,std::move(initializer)};
}
struct ProtectedPlan {
    Value body;
    List cleanup;
    std::optional<std::int64_t> initial;
    bool attach_cause=false;
};
std::optional<ProtectedPlan> standalone_protected(const List& form) {
    if (form.size()<3 || !std::holds_alternative<Symbol>(form[0].data)) return std::nullopt;
    const auto& op=symbol(form[0]);
    const auto literal=[](const Value& value) {
        return std::holds_alternative<std::int64_t>(value.data) || std::holds_alternative<bool>(value.data)
            || std::holds_alternative<Nil>(value.data) || std::holds_alternative<Unit>(value.data);
    };
    if (op=="try") {
        if (form.size()!=3 || !literal(form[1]) || !std::holds_alternative<Pair>(form[2].data)) return std::nullopt;
        const auto parts=list(form[2]);
        if (parts.size()<2 || parts.front()!=Value(Symbol{"finally"}) || !std::all_of(parts.begin()+1,parts.end(),literal))
            return std::nullopt;
        return ProtectedPlan{form[1],List(parts.begin()+1,parts.end()),{},true};
    }
    if (op=="unwind-protect") {
        if (!std::all_of(form.begin()+1,form.end(),literal)) return std::nullopt;
        return ProtectedPlan{form[1],List(form.begin()+2,form.end()),{},false};
    }
    if (op!="let" || form.size()!=4 || !std::holds_alternative<Pair>(form[1].data)
        || !std::holds_alternative<Pair>(form[2].data) || !std::holds_alternative<Symbol>(form[3].data))
        return std::nullopt;
    const auto bindings=list(form[1]);
    if (bindings.size()!=1 || !std::holds_alternative<Pair>(bindings[0].data)) return std::nullopt;
    const auto binding=list(bindings[0]);
    if (binding.size()!=2 || binding[0]!=form[3] || !std::holds_alternative<std::int64_t>(binding[1].data)) return std::nullopt;
    const auto protect=list(form[2]);
    if (protect.size()<3 || protect[0]!=Value(Symbol{"unwind-protect"}) || !literal(protect[1])) return std::nullopt;
    ProtectedPlan plan{protect[1],{},std::get<std::int64_t>(binding[1].data),false};
    for (auto it=protect.begin()+2;it!=protect.end();++it) {
        if (!std::holds_alternative<Pair>(it->data)) return std::nullopt;
        const auto write=list(*it);
        if (write.size()!=3 || write[0]!=Value(Symbol{"set"}) || write[1]!=binding[0]
            || !std::holds_alternative<std::int64_t>(write[2].data)) return std::nullopt;
        plan.cleanup.push_back(write[2]);
    }
    return plan;
}
struct FreshSyncPlan {
    native_pair::FreshSyncCall constructor;
    std::int64_t capacity;
    std::vector<std::pair<native_pair::FreshSyncCall,std::optional<std::int64_t>>> calls;
    std::optional<std::int64_t> tail;
};
std::optional<FreshSyncPlan> standalone_fresh_sync(const List& form) {
    using native_pair::FreshSyncCall;
    if (form.size()<2) return std::nullopt;
    const auto projection=form[0]==Value(Symbol{"collection?"});
    const auto scoped=form[0]==Value(Symbol{"let"});
    const auto direct_acquire=form[0]==Value(Symbol{"semaphore-acquire!"});
    if (!projection && !scoped && !direct_acquire) return std::nullopt;
    const auto pair=[](const Value& value){ return std::holds_alternative<Pair>(value.data); };
    const auto integer=[](const Value& value){ return std::get_if<std::int64_t>(&value.data); };
    const auto build=[&](const Value& value)->std::optional<FreshSyncPlan> {
        if (!pair(value)) return std::nullopt;
        const auto ctor=list(value);
        if (ctor.size()!=2) return std::nullopt;
        const auto* cap=integer(ctor[1]);
        // Keep stack-frame operations small and deterministic; runtime validation/allocation is unchanged.
        if (!cap || *cap<0 || *cap>64) return std::nullopt;
        if (ctor[0]==Value(Symbol{"checkpoint"})) return FreshSyncPlan{FreshSyncCall::CheckpointMake,*cap,{},{}};
        if (*cap==0) return std::nullopt;
        if (ctor[0]==Value(Symbol{"bounded-queue"})) return FreshSyncPlan{FreshSyncCall::QueueMake,*cap,{},{}};
        if (ctor[0]==Value(Symbol{"semaphore"})) return FreshSyncPlan{FreshSyncCall::SemaphoreMake,*cap,{},{}};
        return std::nullopt;
    };
    try {
        if (projection) {
            if (form.size()!=2) return std::nullopt;
            auto plan=build(form[1]);
            if (plan) plan->calls.emplace_back(FreshSyncCall::Collection,std::nullopt);
            return plan;
        }
        if (direct_acquire) {
            if (form.size()!=3 || form[2]!=Value(std::int64_t{0})) return std::nullopt;
            auto plan=build(form[1]);
            if (!plan || plan->constructor!=FreshSyncCall::SemaphoreMake) return std::nullopt;
            plan->calls.emplace_back(FreshSyncCall::SemaphoreAcquire,0);
            return plan;
        }
        if (form.size()<3 || form.size()>5 || !pair(form[1])) return std::nullopt;
        const auto bindings=list(form[1]);
        if (bindings.size()!=1 || !pair(bindings[0])) return std::nullopt;
        const auto entry=list(bindings[0]);
        if (entry.size()!=2 || !std::holds_alternative<Symbol>(entry[0].data)) return std::nullopt;
        const auto& local=entry[0];
        auto plan=build(entry[1]);
        if (!plan) return std::nullopt;
        for (auto it=std::next(form.begin(),2);it!=form.end();++it) {
            if (!pair(*it)) {
                if (std::next(it)!=form.end() || plan->constructor!=FreshSyncCall::CheckpointMake ||
                    plan->calls.empty() || !integer(*it)) return std::nullopt;
                plan->tail=*integer(*it);
                break;
            }
            const auto operation=list(*it);
            if (operation.size()<2 || operation[1]!=local || operation[0]==local) return std::nullopt;
            if (plan->constructor==FreshSyncCall::QueueMake) {
                if (operation[0]==Value(Symbol{"bounded-queue-enqueue!"}) && operation.size()==3 && integer(operation[2]))
                    plan->calls.emplace_back(FreshSyncCall::QueueEnqueue,*integer(operation[2]));
                else if (operation[0]==Value(Symbol{"bounded-queue-dequeue!"}) && operation.size()==2)
                    plan->calls.emplace_back(FreshSyncCall::QueueDequeue,std::nullopt);
                else return std::nullopt;
            }
            else if (plan->constructor==FreshSyncCall::CheckpointMake) {
                if (operation[0]==Value(Symbol{"checkpoint-arrive!"}) && operation.size()==2)
                    plan->calls.emplace_back(FreshSyncCall::CheckpointArrive,std::nullopt);
                else if (operation[0]==Value(Symbol{"checkpoint-await"}) && operation.size()==3 &&
                    operation[2]==Value(std::int64_t{0}))
                    plan->calls.emplace_back(FreshSyncCall::CheckpointAwait,0);
                else return std::nullopt;
            }
            else {
                if (operation[0]==Value(Symbol{"semaphore-acquire!"}) && operation.size()==3 &&
                    operation[2]==Value(std::int64_t{0}))
                    plan->calls.emplace_back(FreshSyncCall::SemaphoreAcquire,0);
                else if (operation[0]==Value(Symbol{"semaphore-release!"}) && operation.size()==2)
                    plan->calls.emplace_back(FreshSyncCall::SemaphoreRelease,std::nullopt);
                else return std::nullopt;
            }
        }
        // No expression can alias the fresh local or pass it outside these primitives.
        return plan;
    } catch (const Error&) {
        return std::nullopt;
    }
}
struct ParallelArithmeticPlan {
    struct Branch { char operation; std::int64_t left,right; };
    std::array<Branch,2> branches;
};
std::optional<ParallelArithmeticPlan> standalone_parallel_arithmetic(const List& form) {
    if (form.size()!=3 || form.front()!=Value(Symbol{"parallel"})) return std::nullopt;
    ParallelArithmeticPlan result;
    for (std::size_t i=0;i<result.branches.size();++i) {
        if (!std::holds_alternative<Pair>(form[i+1].data)) return std::nullopt;
        const auto call=list(form[i+1]);
        if (call.size()!=3) return std::nullopt;
        const auto* op=std::get_if<Symbol>(&call[0].data);
        const auto* left=std::get_if<std::int64_t>(&call[1].data);
        const auto* right=std::get_if<std::int64_t>(&call[2].data);
        if (!op || op->lexical_context || op->name().size()!=1 || !left || !right) return std::nullopt;
        const auto operation=op->name().front();
        if (operation!='+' && operation!='-' && operation!='*') return std::nullopt;
        result.branches[i]={operation,*left,*right};
    }
    return result;
}
struct ObservationPlan {
    native_pair::RuntimeObservation operation;
    Value result;
    List operands;
};
std::optional<ObservationPlan> standalone_runtime_observation(const List& form) {
    using namespace native_pair;
    if (form.size()<2) return std::nullopt;
    const auto i64=[](const Value& value){return std::holds_alternative<std::int64_t>(value.data);};
    const auto is_call=[](const Value& value,std::string_view expected,std::size_t arity) {
        if (!std::holds_alternative<Pair>(value.data)) return false;
        const auto fields=list(value);
        return fields.size()==arity+1 && fields[0]==Value(Symbol{std::string(expected)});
    };
    if (form[0]==Value(Symbol{"eq?"}) && form.size()==3 &&
        is_call(form[1],"car",1) && is_call(form[2],"quote",1)) {
        const auto left=list(form[1]), right=list(form[2]);
        if (is_call(left[1],"graphics-capabilities",0) && std::holds_alternative<Symbol>(right[1].data))
            return ObservationPlan{RuntimeObservation::GraphicsCapabilities,right[1],{}};
    }
    if (form[0]==Value(Symbol{"list?"}) && form.size()==2 && is_call(form[1],"stack-trace",0))
        return ObservationPlan{RuntimeObservation::StackTrace,Nil{},{}};
    if (form[0]==Value(Symbol{"integer?"}) && form.size()==2 && is_call(form[1],"value-size",0))
        return ObservationPlan{RuntimeObservation::ValueSize,Nil{},{}};
    if (form[0]==Value(Symbol{"print"}) && form.size()==2 && i64(form[1]))
        return ObservationPlan{RuntimeObservation::Print,Nil{},List{form[1]}};
    if (const auto* head=std::get_if<Symbol>(&form[0].data);
        head && !head->lexical_context && head->name()=="read-text-file" && form.size()==2 && std::holds_alternative<Text>(form[1].data))
        return ObservationPlan{RuntimeObservation::ReadTextFile,Nil{},List{form[1]}};
    if (form[0]==Value(Symbol{"do"}) && form.size()==3 && i64(form[2]) && is_call(form[1],"assert-equal",2)) {
        auto check=list(form[1]);
        if (!i64(check[1])) return std::nullopt;
        if (i64(check[2])) return ObservationPlan{RuntimeObservation::AssertEqual,form[2],List{check[1],check[2]}};
        if (is_call(check[2],"+",2)) {
            const auto add=list(check[2]);
            if (i64(add[1]) && i64(add[2]))
                return ObservationPlan{RuntimeObservation::AssertEqual,form[2],List{check[1],add[1],add[2]}};
        }
    }
    return std::nullopt;
}
struct ScopedRandom {
    std::string name;
    std::int64_t bound,expected;
};
std::optional<native_pair::ContextCall> standalone_context_observation(const List& form) {
    using Call=native_pair::ContextCall;
    if (form.size()!=2 || !std::holds_alternative<Symbol>(form[0].data)
        || !std::holds_alternative<Pair>(form[1].data)) return std::nullopt;
    const auto& outer=std::get<Symbol>(form[0].data);
    if (outer.lexical_context || (outer.name()!="symbol?" && outer.name()!="integer?")) return std::nullopt;
    const auto args=list(form[1]);
    if (args.size()!=1) return std::nullopt;
    const auto* name=std::get_if<Symbol>(&args.front().data);
    if (!name || name->lexical_context) return std::nullopt;
    if (outer.name()=="symbol?")
        return name->name()=="gensym" ? std::optional<Call>(Call::Gensym) : std::nullopt;
    for (auto call: {Call::Worker,Call::HeapObjects,Call::HeapScopes})
        if (name->name()==native_pair::context_call_name(call)) return call;
    return std::nullopt;
}
std::optional<ScopedRandom> standalone_scoped_random(const List& form) {
    auto is=[](const Value& value,std::string_view expected) {
        const auto* name=std::get_if<Symbol>(&value.data);
        return name && !name->lexical_context && name->name()==expected;
    };
    auto pair=[](const Value& value) { return std::holds_alternative<Pair>(value.data); };
    if (form.size()!=3 || !is(form[0],"let") || !pair(form[1]) || !pair(form[2])) return std::nullopt;
    const auto definitions=list(form[1]);
    const auto test=list(form[2]);
    if (definitions.size()!=1 || !pair(definitions[0]) || test.size()!=3 || !is(test[0],"="))
        return std::nullopt;
    const auto definition=list(definitions[0]);
    if (definition.size()!=2 || !pair(definition[1])) return std::nullopt;
    const auto* name=std::get_if<Symbol>(&definition[0].data);
    const auto* expected=std::get_if<std::int64_t>(&test[1].data);
    if (!name || name->lexical_context || name->name()=="=" || name->name().size()>256 || !expected || !is(test[2],name->name()))
        return std::nullopt;
    const auto initializer=list(definition[1]);
    if (initializer.size()!=2 || !is(initializer[0],"random")) return std::nullopt;
    const auto* bound=std::get_if<std::int64_t>(&initializer[1].data);
    if (!bound || *bound<=0) return std::nullopt;
    return ScopedRandom{name->name(),*bound,*expected};
}
const Text* standalone_source_load(const List& forms) {
    if (forms.size()!=2 || forms[0]!=Value(Symbol{"load"})) return nullptr;
    const auto* name=std::get_if<Text>(&forms[1].data);
    return name && checked_native_load_name(*name->storage) ? name : nullptr;
}
struct NativeIrProjection {
    bool emit;
    std::int64_t left,right;
};
std::optional<NativeIrProjection> standalone_native_ir_projection(const List& form) {
    if (form.size()!=2 || !std::holds_alternative<Pair>(form[1].data)) return std::nullopt;
    const auto emit=form[0]==Value(Symbol{"string?"});
    if (!emit && form[0]!=Value(Symbol{"car"})) return std::nullopt;
    auto ir=list(form[1]);
    if (emit) {
        if (ir.size()!=2 || ir[0]!=Value(Symbol{"native-emit-ir"}) ||
            !std::holds_alternative<Pair>(ir[1].data)) return std::nullopt;
        ir=list(ir[1]);
    }
    if (ir.size()!=2 || ir[0]!=Value(Symbol{"native-ir"}) ||
        !std::holds_alternative<Pair>(ir[1].data)) return std::nullopt;
    const auto quote=list(ir[1]);
    if (quote.size()!=2 || quote[0]!=Value(Symbol{"quote"}) ||
        !std::holds_alternative<Pair>(quote[1].data)) return std::nullopt;
    const auto expression=list(quote[1]);
    if (expression.size()!=3 || expression[0]!=Value(Symbol{"+"})) return std::nullopt;
    const auto* a=std::get_if<std::int64_t>(&expression[1].data);
    const auto* b=std::get_if<std::int64_t>(&expression[2].data);
    if (!a || !b) return std::nullopt;
    return NativeIrProjection{emit,*a,*b};
}
struct RuntimeMetadataPlan {
    native_pair::RuntimeMetadata operation;
    std::int64_t value;
};
std::optional<RuntimeMetadataPlan> standalone_runtime_metadata(const List& form) {
    using Call=native_pair::RuntimeMetadata;
    auto is=[](const Value& value,std::string_view expected) {
        const auto* name=std::get_if<Symbol>(&value.data);
        return name && !name->lexical_context && name->name()==expected;
    };
    if (form.size()<2 || !std::holds_alternative<Pair>(form[1].data)) return std::nullopt;
    if (form.size()==2 && is(form[0],"length")) {
        const auto args=list(form[1]);
        if (args.size()!=1) return std::nullopt;
        if (is(args[0],"parallel-stats")) return RuntimeMetadataPlan{Call::ParallelStatsLength,0};
        if (is(args[0],"pool-stats")) return RuntimeMetadataPlan{Call::PoolStatsLength,0};
        return std::nullopt;
    }
    if (form.size()!=3 || !is(form[0],"do")) return std::nullopt;
    const auto first=list(form[1]);
    if (first.size()==1 && is(first[0],"collect")) {
        if (const auto* result=std::get_if<std::int64_t>(&form[2].data)) return RuntimeMetadataPlan{Call::CollectThen,*result};
        return std::nullopt;
    }
    if (first.size()!=2 || !is(first[0],"parallel-limit") || !std::holds_alternative<Pair>(form[2].data)) return std::nullopt;
    const auto* bound=std::get_if<std::int64_t>(&first[1].data);
    const auto second=list(form[2]);
    if (!bound || *bound<1 || *bound>32 || second.size()!=1 || !is(second[0],"parallel-limit")) return std::nullopt;
    return RuntimeMetadataPlan{Call::ParallelLimit,*bound};
}
struct FunctionInspectionPlan {
    native_pair::LiteralFunctionInspection operation;
    std::string parameter;
    std::int64_t arity=0;
};
std::optional<FunctionInspectionPlan> standalone_function_inspection(const List& form) {
    using native_pair::LiteralFunctionInspection;
    if (form.size()!=2 || !std::holds_alternative<Pair>(form[1].data)) return std::nullopt;
    const auto kind=form[0]==Value(Symbol{"car"});
    const auto predicate=form[0]==Value(Symbol{"function?"});
    if (!kind && !predicate) return std::nullopt;
    try {
        const auto call=list(form[1]);
        if (call.size()!=2) return std::nullopt;
        if (predicate) {
            if (call[0]!=Value(Symbol{"generic"})) return std::nullopt;
            const auto* arity=std::get_if<std::int64_t>(&call[1].data);
            if (!arity) return std::nullopt;
            return FunctionInspectionPlan{LiteralFunctionInspection::GenericPredicate,{},*arity};
        }
        if (call[0]!=Value(Symbol{"function-info"}) || !std::holds_alternative<Pair>(call[1].data))
            return std::nullopt;
        const auto fn=list(call[1]);
        if (fn.size()!=3 || fn[0]!=Value(Symbol{"fn"}) || !std::holds_alternative<Pair>(fn[1].data))
            return std::nullopt;
        const auto parameters=list(fn[1]);
        if (parameters.size()!=1 || parameters[0]!=fn[2]) return std::nullopt;
        const auto* parameter=std::get_if<Symbol>(&parameters[0].data);
        if (!parameter || parameter->lexical_context || parameter->name().empty() ||
            parameter->name()=="&rest" || parameter->name()=="&body" ||
            parameter->name().size()>laxis::native::managed_payload_limit) return std::nullopt;
        // The literal closure keeps the declared binding and body. Only its kind
        // is exposed; no invocation or runtime interpretation of the body occurs.
        return FunctionInspectionPlan{LiteralFunctionInspection::IdentityKind,parameter->name()};
    } catch (const Error&) {
        return std::nullopt;
    }
}
struct LiteralEvalAdd { std::int64_t left,right; };
std::optional<LiteralEvalAdd> standalone_literal_eval_add(const List& form) {
    if (form.size()!=2 || form[0]!=Value(Symbol{"eval"}) || !std::holds_alternative<Pair>(form[1].data))
        return std::nullopt;
    const auto quoted=list(form[1]);
    if (quoted.size()!=2 || quoted[0]!=Value(Symbol{"quote"}) || !std::holds_alternative<Pair>(quoted[1].data))
        return std::nullopt;
    const auto expression=list(quoted[1]);
    if (expression.size()!=3 || expression[0]!=Value(Symbol{"+"})) return std::nullopt;
    const auto* left=std::get_if<std::int64_t>(&expression[1].data);
    const auto* right=std::get_if<std::int64_t>(&expression[2].data);
    if (!left || !right) return std::nullopt;
    return LiteralEvalAdd{*left,*right};
}
struct LocalEventPlan {
    std::string event,parameter,binder;
    std::optional<std::int64_t> increment;
    std::int64_t argument;
};
std::optional<LocalEventPlan> standalone_local_event(const List& form) {
    auto symbol_name=[](const Value& value)->const std::string* {
        const auto* symbol=std::get_if<Symbol>(&value.data);
        if (!symbol || symbol->lexical_context || symbol->name().empty() || symbol->name().size()>128
            || symbol->name().find(char(0))!=std::string::npos) return nullptr;
        return &symbol->name();
    };
    auto is=[&](const Value& value,std::string_view expected) {
        const auto* name=symbol_name(value);
        return name && *name==expected;
    };
    auto pair=[](const Value& value) { return std::holds_alternative<Pair>(value.data); };
    auto quote=[&](const Value& value)->std::optional<std::string> {
        if (!pair(value)) return std::nullopt;
        const auto fields=list(value);
        if (fields.size()!=2 || !is(fields[0],"quote")) return std::nullopt;
        const auto* name=symbol_name(fields[1]);
        return name?std::optional<std::string>(*name):std::nullopt;
    };
    if (form.size()<3 || !pair(form[1]) || !pair(form.back())) return std::nullopt;
    List registration;
    std::string binder;
    if (form.size()==3 && is(form[0],"do")) {
        registration=list(form[1]);
    } else if (form.size()==4 && is(form[0],"let") && pair(form[2])) {
        const auto bindings=list(form[1]);
        if (bindings.size()!=1 || !pair(bindings[0])) return std::nullopt;
        const auto binding=list(bindings[0]);
        const auto remove=list(form[2]);
        if (binding.size()!=2 || !pair(binding[1]) || remove.size()!=2 || !is(remove[0],"off-event"))
            return std::nullopt;
        const auto* name=symbol_name(binding[0]);
        if (!name || *name=="emit-event" || *name=="off-event" || !is(remove[1],*name)) return std::nullopt;
        binder=*name;
        registration=list(binding[1]);
    } else return std::nullopt;
    const auto emit=list(form.back());
    if (registration.size()!=3 || !is(registration[0],"on-event") || !pair(registration[2])
        || emit.size()!=3 || !is(emit[0],"emit-event")) return std::nullopt;
    const auto first=quote(registration[1]);
    const auto second=quote(emit[1]);
    const auto* argument=std::get_if<std::int64_t>(&emit[2].data);
    if (!first || !second || *first!=*second || !argument) return std::nullopt;
    const auto callback=list(registration[2]);
    if (callback.size()!=3 || !is(callback[0],"fn") || !pair(callback[1])) return std::nullopt;
    const auto params=list(callback[1]);
    if (params.size()!=1) return std::nullopt;
    const auto* parameter=symbol_name(params[0]);
    if (!parameter) return std::nullopt;
    if (is(callback[2],*parameter))
        return LocalEventPlan{*first,*parameter,std::move(binder),std::nullopt,*argument};
    if (!pair(callback[2]) || *parameter=="+" || !binder.empty()) return std::nullopt;
    const auto body=list(callback[2]);
    if (body.size()!=3 || !is(body[0],"+") || !is(body[1],*parameter)) return std::nullopt;
    const auto* increment=std::get_if<std::int64_t>(&body[2].data);
    if (!increment) return std::nullopt;
    return LocalEventPlan{*first,*parameter,std::move(binder),*increment,*argument};
}
struct SyntaxScopePlan {
    Value datum, body;
};
std::optional<SyntaxScopePlan> standalone_syntax_scope(const List& forms) {
    if (forms.size()!=3 || forms[0]!=Value(Symbol{"with-syntax-context"})
        || !std::holds_alternative<Pair>(forms[1].data)) return std::nullopt;
    const auto quoted=list(forms[1]);
    if (quoted.size()!=2 || quoted[0]!=Value(Symbol{"quote"})) return std::nullopt;
    // The body cannot observe or escape the temporary scope or its datum's
    // syntax origins. Other bodies need a native lexical-environment ABI.
    const auto& body=forms[2];
    if (!std::holds_alternative<std::int64_t>(body.data) && !std::holds_alternative<bool>(body.data)
        && !std::holds_alternative<Nil>(body.data) && !std::holds_alternative<Unit>(body.data))
        return std::nullopt;
    if (!is_list(quoted[1])) return std::nullopt;
    unsigned slots=2; // The body literal and its dedicated result slot.
    auto bounded=[&](auto& self,const Value& value)->bool {
        if (++slots>managed_slot_limit) return false;
        if (const auto* pair=std::get_if<Pair>(&value.data))
            return *pair && self(self,(*pair)->head) && self(self,(*pair)->tail);
        if (const auto* symbol=std::get_if<Symbol>(&value.data))
            return !symbol->lexical_context && symbol->name().size()<=laxis::native::managed_payload_limit;
        return std::holds_alternative<Nil>(value.data) || std::holds_alternative<std::int64_t>(value.data)
            || std::holds_alternative<bool>(value.data);
    };
    if (!bounded(bounded,quoted[1])) return std::nullopt;
    return SyntaxScopePlan{quoted[1],body};
}
struct OwnedLiteralPlan {
    std::vector<std::int64_t> words;
    unsigned dependency=0;
    bool dotted=false;
};
std::optional<OwnedLiteralPlan> standalone_owned_literal(const List& form) {
    if (form.size()!=2 || !std::holds_alternative<Pair>(form[1].data)) return std::nullopt;
    OwnedLiteralPlan plan;
    const Value* datum=&form[1];
    if (form[0]!=Value(Symbol{"quote"})) {
        const auto* entry=pair_operation(form[0]);
        if (!entry || entry->thunk!=PairThunk::Cdr) return std::nullopt;
        const auto quoted=list(form[1]);
        if (quoted.size()!=2 || quoted[0]!=Value(Symbol{"quote"}) ||
            !std::holds_alternative<Pair>(quoted[1].data)) return std::nullopt;
        plan.dependency=native_pair::mask(entry->binding);
        datum=&std::get<Pair>(std::get<Pair>(form[1].data)->tail.data)->head;
    }
    while (const auto* pair=std::get_if<Pair>(&datum->data)) {
        if (plan.words.size()==64) return std::nullopt;
        const auto* head=std::get_if<std::int64_t>(&(*pair)->head.data);
        if (!head) return std::nullopt;
        plan.words.push_back(*head);
        datum=&(*pair)->tail;
    }
    if (!plan.dependency) {
        const auto* tail=std::get_if<std::int64_t>(&datum->data);
        if (!tail || plan.words.size()==64) return std::nullopt;
        plan.words.push_back(*tail);
        plan.dotted=true;
    } else if (!std::holds_alternative<Nil>(datum->data)) return std::nullopt;
    return plan;
}
struct VirtualTimerCallbackPlan {
    native_pair::NativeTimerKind kind;
    std::string target,parameter,binder;
    std::int64_t initial,operand,delay,duration;
};
std::optional<VirtualTimerCallbackPlan> standalone_virtual_timer_callback(const List& form) {
    using Kind=native_pair::NativeTimerKind;
    auto symbol_name=[](const Value& value)->const std::string* {
        const auto* name=std::get_if<Symbol>(&value.data);
        if (!name || name->lexical_context || name->name().empty() || name->name().size()>128
            || name->name().find(char(0))!=std::string::npos) return nullptr;
        return &name->name();
    };
    auto is=[&](const Value& value,std::string_view expected) {
        const auto* name=symbol_name(value);
        return name && *name==expected;
    };
    auto pair=[](const Value& value) { return std::holds_alternative<Pair>(value.data); };
    if (form.size()!=5 || !is(form[0],"do") || !pair(form[1]) || !pair(form[2]) || !pair(form[3])) return std::nullopt;
    const auto definition=list(form[1]);
    const auto advance=list(form[3]);
    if (definition.size()!=3 || !is(definition[0],"def") || advance.size()!=2 || !is(advance[0],"advance-time-ms"))
        return std::nullopt;
    const auto* target=symbol_name(definition[1]);
    const auto* initial=std::get_if<std::int64_t>(&definition[2].data);
    const auto* duration=std::get_if<std::int64_t>(&advance[1].data);
    if (!target || !initial || !duration || *duration<0 || *duration>3600000 || !is(form[4],*target))
        return std::nullopt;
    for (const auto* reserved: {"do","def","let","fn","set","+","after-ms","every-ms","cancel-timer","advance-time-ms"})
        if (*target==reserved) return std::nullopt;
    auto scheduling=list(form[2]);
    if (scheduling.empty()) return std::nullopt;
    Kind kind;
    std::string binder;
    if (is(scheduling[0],"after-ms")) kind=Kind::Once;
    else if (is(scheduling[0],"every-ms")) kind=Kind::Periodic;
    else if (scheduling.size()==3 && is(scheduling[0],"let") && pair(scheduling[1]) && pair(scheduling[2])) {
        const auto bindings=list(scheduling[1]);
        const auto off=list(scheduling[2]);
        if (bindings.size()!=1 || !pair(bindings[0]) || off.size()!=2 || !is(off[0],"cancel-timer")) return std::nullopt;
        const auto bind=list(bindings[0]);
        if (bind.size()!=2 || !pair(bind[1])) return std::nullopt;
        const auto* id=symbol_name(bind[0]);
        if (!id || *id=="cancel-timer" || !is(off[1],*id)) return std::nullopt;
        binder=*id;
        scheduling=list(bind[1]);
        if (scheduling.empty() || !is(scheduling[0],"after-ms")) return std::nullopt;
        kind=Kind::Cancelled;
    } else return std::nullopt;
    if (scheduling.size()!=3 || !pair(scheduling[2])) return std::nullopt;
    const auto* delay=std::get_if<std::int64_t>(&scheduling[1].data);
    const auto callback=list(scheduling[2]);
    if (!delay || *delay<1 || *delay>3600000 || callback.size()!=3 || !is(callback[0],"fn") || !pair(callback[2]))
        return std::nullopt;
    const auto set=list(callback[2]);
    if (set.size()!=3 || !is(set[0],"set") || !is(set[1],*target)) return std::nullopt;
    if (kind==Kind::Cancelled) {
        const auto* value=std::get_if<std::int64_t>(&set[2].data);
        if (!value || !std::holds_alternative<Nil>(callback[1].data)) return std::nullopt;
        return VirtualTimerCallbackPlan{kind,*target,{},std::move(binder),*initial,*value,*delay,*duration};
    }
    if (!pair(callback[1]) || !pair(set[2])) return std::nullopt;
    const auto params=list(callback[1]);
    const auto addition=list(set[2]);
    if (params.size()!=1 || addition.size()!=3 || !is(addition[0],"+") || !is(addition[1],*target)) return std::nullopt;
    const auto* parameter=symbol_name(params[0]);
    const auto* increment=std::get_if<std::int64_t>(&addition[2].data);
    if (!parameter || *parameter=="+" || *parameter=="set" || *parameter==*target || !increment) return std::nullopt;
    return VirtualTimerCallbackPlan{kind,*target,*parameter,{},*initial,*increment,*delay,*duration};
}
struct WarningSignalPlan {
    std::string message;
    std::int64_t tail;
};
std::optional<WarningSignalPlan> standalone_warning_signal(const List& form) {
    auto is=[](const Value& value,std::string_view expected) {
        const auto* name=std::get_if<Symbol>(&value.data);
        return name && !name->lexical_context && name->name()==expected;
    };
    auto pair=[](const Value& value) { return std::holds_alternative<Pair>(value.data); };
    if (form.size()!=3 || !is(form[0],"do") || !pair(form[1])) return std::nullopt;
    const auto* tail=std::get_if<std::int64_t>(&form[2].data);
    const auto signal=list(form[1]);
    if (!tail || signal.size()!=2 || !is(signal[0],"signal") || !pair(signal[1])) return std::nullopt;
    const auto condition=list(signal[1]);
    if (condition.size()!=3 || !is(condition[0],"condition") || !pair(condition[1])) return std::nullopt;
    const auto type=list(condition[1]);
    const auto* text=std::get_if<Text>(&condition[2].data);
    if (type.size()!=2 || !is(type[0],"quote") || !is(type[1],":warning")
        || !text || text->storage->size()>4096) return std::nullopt;
    return WarningSignalPlan{*text->storage,*tail};
}
struct ForwardedAdd {
    native_pair::ForwardingCall dispatcher;
    std::int64_t result;
};
std::optional<ForwardedAdd> standalone_forwarded_add(const List& form) {
    using native_pair::ForwardingCall;
    if (form.size()<2 || form[1]!=Value(Symbol{"+"})) return std::nullopt;
    auto fold=[](ForwardingCall call,const Value& left,const Value& right)->std::optional<ForwardedAdd> {
        if (!std::holds_alternative<std::int64_t>(left.data) || !std::holds_alternative<std::int64_t>(right.data))
            return std::nullopt;
        const auto result=numeric_binary('+',left,right);
        if (const auto* integer=std::get_if<std::int64_t>(&result.data)) return ForwardedAdd{call,*integer};
        return std::nullopt;
    };
    if (form[0]==Value(Symbol{"funcall"}) && form.size()==4)
        return fold(ForwardingCall::Funcall,form[2],form[3]);
    if (form[0]!=Value(Symbol{"apply"}) || form.size()!=3 || !std::holds_alternative<Pair>(form[2].data))
        return std::nullopt;
    const auto quoted=list(form[2]);
    if (quoted.size()!=2 || quoted[0]!=Value(Symbol{"quote"}) || !is_list(quoted[1]))
        return std::nullopt;
    const auto args=list(quoted[1]);
    if (args.size()!=2) return std::nullopt;
    return fold(ForwardingCall::Apply,args[0],args[1]);
}
struct QuotedI64 {
    std::int64_t value;
    unsigned dependencies;
};
template<bool Length = false>
std::optional<QuotedI64> standalone_quoted_i64(const List& form) {
    if (form.size()!=2 || !std::holds_alternative<Pair>(form[1].data)) return std::nullopt;
    const auto* entry=pair_operation(form[0]);
    if (!entry || entry->thunk!=(Length ? PairThunk::Length : PairThunk::Car)) return std::nullopt;
    const auto quoted=list(form[1]);
    if (quoted.size()!=2 || quoted[0]!=Value(Symbol{"quote"})) return std::nullopt;
    if constexpr (Length) {
        return QuotedI64{native_pair::list_length(quoted[1]),native_pair::mask(entry->binding)};
    }
    if (!std::holds_alternative<Pair>(quoted[1].data)) return std::nullopt;
    const auto head=car(quoted[1]);
    const auto* value=std::get_if<std::int64_t>(&head.data);
    if (!value) return std::nullopt;
    // Keep this preview to flat integer literals; the selected scalar cannot reveal pair identity.
    const auto* rest=&quoted[1];
    while (const auto* pair=std::get_if<Pair>(&rest->data)) {
        if (!std::holds_alternative<std::int64_t>((*pair)->head.data)) return std::nullopt;
        rest=&(*pair)->tail;
    }
    if (!std::holds_alternative<Nil>(rest->data)) return std::nullopt;
    return QuotedI64{*value,native_pair::mask(entry->binding)};
}
constexpr unsigned quoted_reverse_dependencies=native_pair::mask(Primitive::Reverse);
std::optional<List> standalone_quoted_reverse(const List& form) {
    if (form.size()!=2 || form[0]!=Value(Symbol{"reverse"})
        || !std::holds_alternative<Pair>(form[1].data)) return std::nullopt;
    const auto quoted=list(form[1]);
    if (quoted.size()!=2 || quoted[0]!=Value(Symbol{"quote"})) return std::nullopt;
    auto values=list(quoted[1]);
    if (values.empty() || values.size()>=managed_slot_limit
        || !std::all_of(values.begin(),values.end(),[](const auto& value) {
            return std::holds_alternative<std::int64_t>(value.data);
        })) return std::nullopt;
    // Only the order is static. The result spine is freshly allocated on each execution.
    std::reverse(values.begin(),values.end());
    return values;
}
constexpr unsigned quoted_append_dependencies=native_pair::mask(Primitive::Append);
std::optional<List> standalone_quoted_append(const List& form) {
    if (form.size()!=3 || form[0]!=Value(Symbol{"append"})) return std::nullopt;
    List values;
    for (std::size_t i=1;i<form.size();++i) {
        if (!std::holds_alternative<Pair>(form[i].data)) return std::nullopt;
        const auto quoted=list(form[i]);
        if (quoted.size()!=2 || quoted[0]!=Value(Symbol{"quote"})) return std::nullopt;
        const auto part=list(quoted[1]);
        if (part.size()>=managed_slot_limit-values.size()
            || !std::all_of(part.begin(),part.end(),[](const auto& value) {
                return std::holds_alternative<std::int64_t>(value.data);
            })) return std::nullopt;
        values.insert(values.end(),part.begin(),part.end());
    }
    // A guarded first scalar slot requires a nonempty output. All pairs are built at runtime.
    if (values.empty()) return std::nullopt;
    return values;
}
struct ScopedValues {
    List initializers;
    Value body;
};
std::optional<ScopedValues> standalone_let_values(const List& forms) {
    if (forms.size()!=3 || forms[0]!=Value(Symbol{"let-values"})) return std::nullopt;
    const auto bindings=list(forms[1]);
    if (bindings.size()!=1) return std::nullopt;
    const auto binding=list(bindings[0]);
    if (binding.size()!=2 || !std::holds_alternative<Pair>(binding[1].data)) return std::nullopt;
    const auto producer=list(binding[1]);
    if (producer.empty() || producer[0]!=Value(Symbol{"values"})) return std::nullopt;
    const auto names=list(binding[0]);
    if (names.size()!=producer.size()-1) throw Error("multiple value count mismatch");
    std::vector<std::string> scope;
    for (const auto& name:names) {
        const auto key=symbol(name);
        if (std::find(scope.begin(),scope.end(),key)!=scope.end())
            throw Error("duplicate multiple-value binding");
        scope.push_back(key);
    }
    unsigned slots=0;
    ScopedValues plan;
    // The initializers all see the enclosing scope; newly bound slots are visible only to the body.
    for (std::size_t i=1;i<producer.size();++i)
        plan.initializers.push_back(lower_managed_expression(producer[i],slots,{}));
    plan.body=lower_managed_expression(forms[2],slots,scope);
    return plan;
}
struct VirtualClockPlan {
    native_pair::VirtualClock operation;
    std::int64_t operand;
};
std::optional<VirtualClockPlan> standalone_virtual_clock(const List& form) {
    using native_pair::VirtualClock;
    const auto named=[](const Value& value,std::string_view expected) {
        const auto* symbol=std::get_if<Symbol>(&value.data);
        return symbol && !symbol->lexical_context && symbol->name()==expected;
    };
    const auto read=[&](const Value& expression) {
        const auto* call=std::get_if<Pair>(&expression.data);
        return call && *call && named((*call)->head,"clock-ms") && std::holds_alternative<Nil>((*call)->tail.data);
    };
    if (form.size()==1 && named(form[0],"clock-ms")) return VirtualClockPlan{VirtualClock::Read,0};
    if (form.size()!=3) return std::nullopt;
    if (named(form[0],"=") && read(form[1])) {
        if (const auto* expected=std::get_if<std::int64_t>(&form[2].data))
            return VirtualClockPlan{VirtualClock::Equal,*expected};
    }
    if (!named(form[0],"do") || !read(form[2]) || !std::holds_alternative<Pair>(form[1].data))
        return std::nullopt;
    const auto advance=list(form[1]);
    if (advance.size()!=2) return std::nullopt;
    const auto* duration=std::get_if<std::int64_t>(&advance[1].data);
    if (!duration) return std::nullopt;
    if (named(advance.front(),"advance-time-ms"))
        return VirtualClockPlan{VirtualClock::AdvanceRead,*duration};
    if (named(advance.front(),"run-for-ms"))
        return VirtualClockPlan{VirtualClock::RunRead,*duration};
    return std::nullopt;
}
// A closed, unit-step signed induction variable. No body effects can escape its let.
struct ScopedLoop {
    std::int64_t start;
    std::int64_t bound;
    unsigned dependencies;
};
std::optional<ScopedLoop> standalone_loop(const List& forms) {
    if (forms.size()!=4 || forms[0]!=Value(Symbol{"let"})) return std::nullopt;
    const auto bindings=list(forms[1]);
    if (bindings.size()!=1) return std::nullopt;
    const auto binding=list(bindings[0]);
    if (binding.size()!=2 || !standalone_callable_name(binding[0]) || forms[3]!=binding[0]
        || !std::holds_alternative<Pair>(forms[2].data)) return std::nullopt;
    const auto loop=list(forms[2]);
    if (loop.size()!=3 || loop[0]!=Value(Symbol{"loop"})
        || !std::holds_alternative<Pair>(loop[1].data)
        || !std::holds_alternative<Pair>(loop[2].data)) return std::nullopt;
    const auto test=list(loop[1]), assignment=list(loop[2]);
    const auto& variable=binding[0];
    if (test.size()!=3 || test[0]!=Value(Symbol{"<"}) || test[1]!=variable
        || assignment.size()!=3 || assignment[0]!=Value(Symbol{"set"})
        || assignment[1]!=variable || !std::holds_alternative<Pair>(assignment[2].data))
        return std::nullopt;
    const auto step=list(assignment[2]);
    if (step.size()!=3 || step[0]!=Value(Symbol{"+"}) || step[1]!=variable
        || step[2]!=Value(std::int64_t{1})) return std::nullopt;
    const auto* start=std::get_if<std::int64_t>(&binding[1].data);
    const auto* bound=std::get_if<std::int64_t>(&test[2].data);
    if (!start || !bound) return std::nullopt;
    using native_pair::Primitive;
    auto dependencies=native_pair::mask(Primitive::Less);
    if (*start<*bound) {
        // Bound native work and prove the induction never wraps. The unsigned difference
        // is the exact positive distance, even when the interval starts below zero.
        if (std::uint64_t(*bound)-std::uint64_t(*start)>64) return std::nullopt;
        dependencies |= native_pair::mask(Primitive::Add);
    }
    return ScopedLoop{*start,*bound,dependencies};
}
unsigned required_primitives(const Value& ir) {
    const auto fields=list(ir);
    if (fields[0]==Value(Symbol{"argument"}) || fields[0]==Value(Symbol{"literal"})) return 0;
    const auto* entry=pair_operation(fields[0]);
    unsigned result=entry ? native_pair::mask(entry->binding) : 0;
    for (std::size_t i=1;i<fields.size();++i) result |= required_primitives(fields[i]);
    return result;
}

class PairAssemblySink {
    std::ostringstream code_;
    std::optional<OwnedLiteralPlan> owned_literal_;
    std::vector<std::string> symbols_;
    unsigned next_label_=0;
public:
    void argument(unsigned index,std::uint64_t value) {
        code_ << "    movz x" << index << ", #" << (value & 65535) << '\n';
        for (unsigned shift=16;shift<64;shift+=16) {
            const auto part=(value>>shift)&65535;
            if(part) code_ << "    movk x" << index << ", #" << part << ", lsl #" << shift << '\n';
        }
    }
    void frame() { code_ << "    mov x0, x19\n"; }
    void data(std::string_view bytes,unsigned reg=2) {
        const auto idx=symbols_.size();
        symbols_.emplace_back(bytes);
        code_ << "    adrp x" << reg << ", .Lsymbol" << idx
            << "\n    add x" << reg << ", x" << reg << ", :lo12:.Lsymbol" << idx << '\n';
    }
    void call(PairThunk thunk) {
        static constexpr std::string_view names[]{"cons","car","cdr","scalar","symbol","list","is_list","is_cons","length","reverse","append","identity_equal","to_bigint","is_string","is_bigint","text","is_symbol","is_number","is_float","is_integer","truth","copy","is_boolean","logical_not","is_null","numeric_equal","less","greater","divide","remainder","add","subtract","multiply","sqrt","real_pow","at_constant","require_self_tail","tail_rebind","invoke_verified","raise_literal_error","capture_verified_args","invoke_verified_args","guarded_at_constant","map_list_pair","owned_predicate","owned_iterator","live_class_test","guarded_raw_slot","live_class_construct","guarded_raw_set_slot","guarded_named_codepoints_to_text","guarded_text_map","guarded_named_text_contains","guarded_named_sorted_set","guarded_named_dictionary_get","guarded_named_dictionary_from_pairs","guarded_pair_accessor","guarded_named_text_plus","guarded_named_text_length"};
        static_assert(std::size(names)==static_cast<unsigned>(PairThunk::Count));
        code_ << "    bl laxis_rt_" << names[static_cast<unsigned>(thunk)] << "_v1\n    cbnz w0, .Lexit\n";
    }
    void template_list() { code_ << "    bl laxis_rt_template_v1\n    cbnz w0, .Lexit\n"; }
    void top_level_binding(const char* operation, unsigned target, const std::string& name,
                           std::optional<unsigned> source = std::nullopt) {
        frame();
        argument(1,target);
        data(name);
        argument(3,name.size());
        if (source) argument(4,*source);
        code_ << "    bl laxis_rt_" << operation << "_v1\n    cbnz w0, .Lexit\n";
    }
    void text_length(std::int64_t count,unsigned result) {
        frame();
        argument(1,result);
        argument(2,static_cast<std::uint64_t>(count));
        code_ << "    bl laxis_rt_guarded_text_length_v1\n    cbnz w0, .Lexit\n";
    }
    void quoted_at(std::int64_t value,unsigned result) {
        frame();
        argument(1,result);
        argument(2,static_cast<std::uint64_t>(value));
        code_ << "    bl laxis_rt_guarded_at_v1\n    cbnz w0, .Lexit\n";
    }
    void text_codepoint_length(std::int64_t count,unsigned result) {
        frame();
        argument(1,result);
        argument(2,static_cast<std::uint64_t>(count));
        code_ << "    bl laxis_rt_guarded_text_codepoint_length_v1\n    cbnz w0, .Lexit\n";
    }
    void unicode_conversion(const UnicodeConversion& plan,unsigned result) {
        frame();
        argument(1,result);
        using Op=UnicodeConversion::Operation;
        switch (plan.operation) {
        case Op::GraphemeLength:
            argument(2,static_cast<std::uint64_t>(std::get<std::int64_t>(plan.payload)));
            code_ << "    bl laxis_rt_guarded_text_grapheme_length_v1\n";
            break;
        case Op::GraphemeSlice:
        case Op::TextToCodepoints:
        case Op::CodepointsToText: {
            const auto& bytes=std::get<std::string>(plan.payload);
            data(bytes);
            argument(3,bytes.size());
            const auto operation=plan.operation==Op::GraphemeSlice ? "text_grapheme_slice"
                : plan.operation==Op::TextToCodepoints ? "text_to_codepoints" : "codepoints_to_text";
            code_ << "    bl laxis_rt_guarded_" << operation << "_v1\n";
            break;
        }}
        code_ << "    cbnz w0, .Lexit\n";
    }
    void text_slice(const LiteralTextSlice& slice,unsigned result) {
        frame();
        argument(1,result);
        data(slice.bytes);
        argument(3,slice.bytes.size());
        code_ << (slice.kind==native_pair::TextSliceKind::Bytes
            ? "    bl laxis_rt_guarded_text_slice_v1\n" : "    bl laxis_rt_guarded_text_utf8_slice_v1\n")
            << "    cbnz w0, .Lexit\n";
    }
    void unicode_literal(const UnicodeLiteral& plan,unsigned result) {
        frame();
        argument(1,result);
        const char* operation;
        if (const auto* valid=std::get_if<bool>(&plan)) {
            argument(2,*valid);
            operation="text_valid_utf8";
        } else if (const auto* scalar=std::get_if<std::int64_t>(&plan)) {
            argument(2,static_cast<std::uint64_t>(*scalar));
            operation="text_codepoint_ref";
        } else {
            const auto& bytes=std::get<std::string>(plan);
            data(bytes);
            argument(3,bytes.size());
            operation="text_codepoint_slice";
        }
        code_ << "    bl laxis_rt_guarded_" << operation << "_v1\n    cbnz w0, .Lexit\n";
    }
    void text_plus(const std::string& bytes,unsigned result) {
        frame();
        argument(1,result);
        data(bytes);
        argument(3,bytes.size());
        code_ << "    bl laxis_rt_guarded_text_plus_v1\n    cbnz w0, .Lexit\n";
    }
    void literal_array_size(std::int64_t value,unsigned result) {
        frame();
        argument(1,result);
        argument(2,static_cast<std::uint64_t>(value));
        code_ << "    bl laxis_rt_guarded_array_size_v1\n    cbnz w0, .Lexit\n";
    }
    void sequence_projection(const LiteralSequenceProjection& plan,std::int64_t value,unsigned result) {
        frame();
        argument(1,result);
        argument(2,static_cast<unsigned>(plan.kind));
        argument(3,static_cast<unsigned>(plan.operation));
        argument(4,plan.from_list);
        argument(5,static_cast<std::uint64_t>(value));
        code_ << "    bl laxis_rt_guarded_sequence_projection_v1\n    cbnz w0, .Lexit\n";
    }
    void literal_circular(const LiteralCircular& plan,std::int64_t value,bool nil,unsigned result) {
        frame();
        argument(1,result);
        argument(2,static_cast<unsigned>(plan.outer));
        argument(3,static_cast<unsigned>(plan.edit));
        argument(4,static_cast<unsigned>(plan.make));
        argument(5,static_cast<std::uint64_t>(value));
        argument(6,nil);
        code_ << "    bl laxis_rt_guarded_circular_v1\n    cbnz w0, .Lexit\n";
    }
    void literal_tuple(native_pair::LiteralTuple operation,std::int64_t value,bool empty,unsigned result) {
        frame();
        argument(1,result);
        argument(2,static_cast<unsigned>(operation));
        argument(3,static_cast<std::uint64_t>(value));
        argument(4,empty);
        code_ << "    bl laxis_rt_guarded_tuple_v1\n    cbnz w0, .Lexit\n";
    }
    void require_deque_calls(const LiteralDeque& plan) {
        frame();
        argument(1,static_cast<unsigned>(plan.outer));
        argument(2,static_cast<unsigned>(plan.inner));
        code_ << "    bl laxis_rt_require_deque_calls_v1\n    cbnz w0, .Lexit\n";
    }
    void deque_scalar(const LiteralDeque& plan,unsigned result) {
        using native_pair::DequeCall;
        frame();
        argument(1,result);
        argument(2,static_cast<unsigned>(plan.outer));
        argument(3,static_cast<unsigned>(plan.inner));
        argument(4,plan.outer==DequeCall::Size ? static_cast<std::uint64_t>(plan.size) :
                   static_cast<std::uint64_t>(plan.outer==DequeCall::IsDeque || plan.size==0));
        code_ << "    bl laxis_rt_guarded_deque_scalar_v1\n    cbnz w0, .Lexit\n";
    }
    void literal_queue(const LiteralQueue& plan,unsigned result,unsigned kind,std::int64_t value) {
        frame();
        argument(1,result);
        argument(2,static_cast<unsigned>(plan.operation));
        argument(3,static_cast<unsigned>(plan.constructor));
        argument(4,kind);
        argument(5,static_cast<std::uint64_t>(value));
        code_ << "    bl laxis_rt_guarded_queue_v1\n    cbnz w0, .Lexit\n";
    }
    void require_sorted_dictionary(const SortedTreeBindings& bindings) {
        frame();
        argument(1,bindings.dictionary);
        if (bindings.red_black) {
            argument(2,bindings.red_black);
            code_ << "    bl laxis_rt_require_red_black_tree_v1\n    cbnz w0, .Lexit\n";
        } else {
            code_ << "    bl laxis_rt_require_sorted_dictionary_v1\n    cbnz w0, .Lexit\n";
        }
    }
    void require_graph(unsigned required) {
        frame();
        argument(1,required);
        code_ << "    bl laxis_rt_require_graph_v1\n    cbnz w0, .Lexit\n";
    }
    void literal_stack(const LiteralStack& plan,std::int64_t value,unsigned result) {
        frame();
        argument(1,result);
        argument(2,static_cast<unsigned>(plan.outer));
        argument(3,static_cast<unsigned>(plan.inner));
        argument(4,static_cast<std::uint64_t>(value));
        argument(5,plan.outer==native_pair::StackBinding::ToList && plan.values.empty());
        code_ << "    bl laxis_rt_guarded_literal_stack_v1\n    cbnz w0, .Lexit\n";
    }
    void text_search(const LiteralTextSearch& plan,unsigned result) {
        frame();
        argument(1,result);
        argument(2,static_cast<unsigned>(plan.operation));
        argument(3,static_cast<std::uint64_t>(plan.result));
        code_ << "    bl laxis_rt_guarded_text_search_v1\n    cbnz w0, .Lexit\n";
    }
    void literal_array_ref(std::int64_t value,unsigned result) {
        frame();
        argument(1,result);
        argument(2,static_cast<std::uint64_t>(value));
        code_ << "    bl laxis_rt_guarded_array_ref_v1\n    cbnz w0, .Lexit\n";
    }
    void literal_array_empty(bool value,unsigned result) {
        frame();
        argument(1,result);
        argument(2,value);
        code_ << "    bl laxis_rt_guarded_array_empty_v1\n    cbnz w0, .Lexit\n";
    }
    void sequence_empty(const SequenceEmpty& plan,unsigned result) {
        frame();
        argument(1,result);
        argument(2,static_cast<unsigned>(plan.kind));
        argument(3,plan.empty);
        code_ << "    bl laxis_rt_guarded_sequence_empty_v1\n    cbnz w0, .Lexit\n";
    }
    void indexed_literal(const IndexedLiteralPlan& plan,unsigned result) {
        frame();
        argument(1,result);
        argument(2,static_cast<unsigned>(plan.operation));
        argument(3,(plan.filled?1:0)|(plan.values.empty()?2:0));
        argument(4,plan.values.empty()?0:static_cast<std::uint64_t>(std::get<std::int64_t>(plan.values.front().data)));
        code_ << "    bl laxis_rt_guarded_indexed_literal_v1\n    cbnz w0, .Lexit\n";
    }
    void linear(const LinearPlan& plan,unsigned result,unsigned kind,std::int64_t value) {
        frame();
        argument(1,result);
        argument(2,static_cast<unsigned>(plan.operation));
        argument(3,kind);
        argument(4,static_cast<std::uint64_t>(value));
        code_ << "    bl laxis_rt_guarded_linear_v1\n    cbnz w0, .Lexit\n";
    }
    void literal_dictionary(unsigned dependencies,unsigned result) {
        frame();
        argument(1,result);
        argument(2,dependencies);
        code_ << "    bl laxis_rt_guarded_literal_dictionary_v1\n    cbnz w0, .Lexit\n";
    }
    void literal_doubly_list(const LiteralDoublyList& plan,std::int64_t value,bool empty,unsigned result) {
        frame();
        argument(1,result);
        argument(2,static_cast<unsigned>(plan.outer));
        argument(3,static_cast<unsigned>(plan.edit));
        argument(4,static_cast<unsigned>(plan.constructor));
        argument(5,static_cast<std::uint64_t>(value));
        argument(6,empty);
        code_ << "    bl laxis_rt_guarded_doubly_list_v1\n    cbnz w0, .Lexit\n";
    }
    void sorted_set(const SortedSetPlan& plan,unsigned result,unsigned kind,std::int64_t value) {
        frame();
        argument(1,result);
        argument(2,static_cast<unsigned>(plan.projection));
        argument(3,static_cast<unsigned>(plan.constructor));
        argument(4,static_cast<unsigned>(plan.modifier));
        argument(5,kind);
        argument(6,static_cast<std::uint64_t>(value));
        code_ << "    bl laxis_rt_guarded_sorted_set_v1\n    cbnz w0, .Lexit\n";
    }
    void require_class_definition() {
        frame();
        code_ << "    bl laxis_rt_require_class_definition_v1\n    cbnz w0, .Lexit\n";
    }
    void require_object_let() {
        frame();
        code_ << "    bl laxis_rt_require_object_let_v1\n    cbnz w0, .Lexit\n";
    }
    void require_object_calls(std::string_view calls) {
        frame();
        argument(1,calls.size());
        data(calls);
        code_ << "    bl laxis_rt_require_object_calls_v1\n    cbnz w0, .Lexit\n";
    }
    void object_call(native_pair::ObjectCall call,std::string_view operands,unsigned result) {
        frame();
        argument(1,result);
        data(operands);
        argument(3,operands.size());
        argument(4,static_cast<unsigned>(call));
        code_ << "    bl laxis_rt_object_call_v1\n    cbnz w0, .Lexit\n";
    }
    void text_line(const TextLinePlan& plan,unsigned target) {
        frame();
        argument(1,target);
        if (const auto* text=std::get_if<Text>(&plan.result.data)) {
            data(*text->storage);
            argument(3,text->storage->size());
            code_ << "    bl laxis_rt_guarded_text_line_at_v1\n";
        } else {
            argument(2,static_cast<unsigned>(plan.operation));
            const auto v=plan.operation==native_pair::TextLineOperation::Predicate
                ? static_cast<std::int64_t>(std::get<bool>(plan.result.data)) : std::get<std::int64_t>(plan.result.data);
            argument(3,static_cast<std::uint64_t>(v));
            code_ << "    bl laxis_rt_guarded_text_line_scalar_v1\n";
        }
        code_ << "    cbnz w0, .Lexit\n";
    }
    void layout_scalar(const LayoutScalarPlan& plan,unsigned target) {
        frame();
        argument(1,target);
        argument(2,static_cast<unsigned>(plan.operation));
        argument(3,static_cast<std::uint64_t>(plan.result));
        code_ << "    bl laxis_rt_guarded_layout_scalar_v1\n    cbnz w0, .Lexit\n";
    }
    void ordinary_set(const OrdinarySetPlan& plan,std::int64_t value,bool empty,unsigned result) {
        frame();
        argument(1,result);
        argument(2,static_cast<unsigned>(plan.outer));
        argument(3,static_cast<unsigned>(plan.edit));
        argument(4,static_cast<unsigned>(plan.constructor));
        argument(5,static_cast<unsigned>(plan.right_constructor));
        argument(6,static_cast<std::uint64_t>(value));
        argument(7,empty);
        code_ << "    bl laxis_rt_guarded_ordinary_set_v1\n    cbnz w0, .Lexit\n";
    }
    void literal_array_list(const LiteralArrayList& plan,std::int64_t value,unsigned result) {
        frame();
        argument(1,result);
        argument(2,static_cast<unsigned>(plan.outer));
        argument(3,static_cast<unsigned>(plan.inner));
        argument(4,static_cast<std::uint64_t>(value));
        argument(5,plan.outer==native_pair::ArrayListCall::ToList && plan.values.empty());
        code_ << "    bl laxis_rt_guarded_literal_array_list_v1\n    cbnz w0, .Lexit\n";
    }
    void scoped_array_list_call(native_pair::ArrayListCall operation,const std::string& indices,unsigned result) {
        frame();
        argument(1,result);
        data(indices);
        argument(3,indices.size());
        argument(4,static_cast<unsigned>(operation));
        code_ << "    bl laxis_rt_scoped_array_list_call_v1\n    cbnz w0, .Lexit\n";
    }
    void literal_sequence(const LiteralSequence& plan,std::int64_t first,unsigned target) {
        frame();
        argument(1,target);
        argument(2,static_cast<unsigned>(plan.call));
        argument(3,static_cast<std::uint64_t>(first));
        argument(4,plan.values.empty());
        argument(5,plan.dependency);
        code_ << "    bl laxis_rt_guarded_literal_sequence_v1\n    cbnz w0, .Lexit\n";
    }
    void headless_canvas(native_pair::HeadlessCanvas op,std::string_view slots,unsigned result) {
        frame();
        argument(1,result);
        data(slots);
        argument(3,slots.size());
        argument(4,static_cast<unsigned>(op));
        code_ << "    bl laxis_rt_headless_canvas_v1\n    cbnz w0, .Lexit\n";
    }
    void require_conditions(std::string_view bindings) {
        frame();
        argument(1,bindings.size());
        data(bindings);
        code_ << "    bl laxis_rt_require_condition_calls_v1\n    cbnz w0, .Lexit\n";
    }
    void condition_call(native_pair::ConditionCall call,std::string_view operands,unsigned result) {
        frame();
        argument(1,result);
        data(operands);
        argument(3,operands.size());
        argument(4,static_cast<unsigned>(call));
        code_ << "    bl laxis_rt_condition_call_v1\n    cbnz w0, .Lexit\n";
    }
    void literal_shared_lazy_create(unsigned source,unsigned result) {
        frame();
        argument(1,result);
        argument(2,source);
        code_ << "    bl laxis_rt_shared_lazy_literal_v1\n    cbnz w0, .Lexit\n";
    }
    void literal_shared_lazy_read(unsigned source,std::int64_t index,unsigned result) {
        frame();
        argument(1,result);
        argument(2,source);
        argument(3,static_cast<std::uint64_t>(index));
        code_ << "    bl laxis_rt_shared_lazy_read_v1\n    cbnz w0, .Lexit\n";
    }
    void literal_meta(const LiteralMetaPlan& plan,unsigned target) {
        frame();
        argument(1,target);
        argument(2,static_cast<unsigned>(plan.operation));
        using Op=native_pair::LiteralMeta;
        if (plan.operation==Op::Read || plan.operation==Op::Datum || plan.operation==Op::Location
            || plan.operation==Op::SourceMap || plan.operation==Op::ListLocation || plan.operation==Op::ListSourceMap) {
            data(plan.bytes,3);
            argument(4,plan.bytes.size());
            code_ << "    bl laxis_rt_guarded_literal_read_v1\n";
        } else {
            argument(3,static_cast<std::uint64_t>(plan.scalar));
            code_ << "    bl laxis_rt_guarded_literal_meta_value_v1\n";
        }
        code_ << "    cbnz w0, .Lexit\n";
    }
    void literal_compile_time(std::int64_t value,unsigned result) {
        frame();
        argument(1,result);
        argument(2,static_cast<std::uint64_t>(value));
        code_ << "    bl laxis_rt_guarded_literal_compile_time_v1\n    cbnz w0, .Lexit\n";
    }
    void require_literal_heap(unsigned required) {
        frame();
        argument(1,required);
        code_ << "    bl laxis_rt_require_literal_heap_v1\n    cbnz w0, .Lexit\n";
    }
    void require_literal_trie(unsigned required) {
        frame();
        argument(1,required);
        code_ << "    bl laxis_rt_require_literal_trie_v1\n    cbnz w0, .Lexit\n";
    }
    void fresh_sync_call(native_pair::FreshSyncCall operation,unsigned result,unsigned first,std::optional<unsigned> second={}) {
        frame();
        argument(1,result);
        argument(2,static_cast<unsigned>(operation));
        argument(3,second ? 2 : 1);
        argument(4,first);
        if (second) argument(5,*second);
        code_ << "    bl laxis_rt_fresh_sync_call_v1\n    cbnz w0, .Lexit\n";
    }
    void protected_region(unsigned result,bool attach_cause) {
        frame();
        argument(1,result);
        code_ << "    adr x2, .Lprotected_body\n    adr x3, .Lprotected_cleanup\n";
        argument(4,attach_cause);
        code_ << "    bl laxis_rt_protected_region_v1\n    cbnz w0, .Lexit\n    b .Lprotected_done\n";
    }
    void protected_section(std::string_view name) {
        code_ << ".Lprotected_" << name << ":\n"
              << "    stp x19, x30, [sp, #-16]!\n    mov x19, x0\n";
    }
    void protected_return() { code_ << "    mov w0, #0\n    b .Lexit\n"; }
    void protected_done() { code_ << ".Lprotected_done:\n"; }
    void keep_original(unsigned target) {
        frame();
        argument(1,target);
        code_ << "    bl laxis_rt_guarded_keep_original_v1\n    cbnz w0, .Lexit\n";
    }
    void guarded_is_list(unsigned target,unsigned source) {
        frame();
        argument(1,target);
        argument(2,source);
        code_ << "    bl laxis_rt_guarded_is_list_v1\n    cbnz w0, .Lexit\n";
    }
    void native_parallel_arithmetic(const ParallelArithmeticPlan& plan,unsigned result) {
        frame();
        argument(1,result);
        std::string operands;
        for (const auto& branch:plan.branches) {
            operands.push_back(branch.operation);
            for (const auto value:{branch.left,branch.right}) {
                const auto bits=static_cast<std::uint64_t>(value);
                for (unsigned i=0;i<8;++i) operands.push_back(static_cast<char>(bits>>(i*8)));
            }
        }
        data(operands);
        argument(3,operands.size());
        code_ << "    adr x4, .Lparallel_arithmetic_0\n    adr x5, .Lparallel_arithmetic_1\n"
              << "    bl laxis_rt_parallel_arithmetic_v1\n    cbnz w0, .Lexit\n    b .Lparallel_arithmetic_done\n";
        for (std::size_t i=0;i<plan.branches.size();++i) {
            const auto operation=plan.branches[i].operation;
            code_ << ".Lparallel_arithmetic_" << i << ":\n    "
                  << (operation=='+' ? "add" : operation=='-' ? "sub" : "mul")
                  << " x0, x0, x1\n    ret\n";
        }
        code_ << ".Lparallel_arithmetic_done:\n";
    }
    void runtime_observation(native_pair::RuntimeObservation op,std::string_view slots,unsigned result,unsigned deps) {
        frame();
        argument(1,result);
        if(slots.empty()) argument(2,0);
        else data(slots);
        argument(3,slots.size());
        argument(4,static_cast<unsigned>(op));
        argument(5,deps);
        code_ << "    bl laxis_rt_runtime_observation_v1\n    cbnz w0, .Lexit\n";
    }
    void context_observation(native_pair::ContextCall call,unsigned result) {
        frame();
        argument(1,result);
        argument(2,static_cast<unsigned>(call));
        code_ << "    bl laxis_rt_guarded_context_observation_v1\n    cbnz w0, .Lexit\n";
    }
    void scoped_random(const ScopedRandom& plan,unsigned result) {
        frame();
        argument(1,result);
        data(plan.name);
        argument(3,plan.name.size());
        argument(4,static_cast<std::uint64_t>(plan.bound));
        argument(5,static_cast<std::uint64_t>(plan.expected));
        code_ << "    bl laxis_rt_scoped_random_v1\n    cbnz w0, .Lexit\n";
    }
    void native_module_call(std::string_view payload,unsigned result) {
        if (payload.size()>laxis::native::checked_module_payload_limit) throw Error("checked native module call payload limit");
        frame();
        argument(1,result);
        data(payload);
        argument(3,payload.size());
        code_ << "    bl laxis_rt_checked_module_call_v1\n    cbnz w0, .Lexit\n";
    }
    void load_source(std::string_view name,unsigned result) {
        frame();
        argument(1,result);
        data(name);
        argument(3,name.size());
        code_ << "    bl laxis_rt_load_checked_source_v1\n    cbnz w0, .Lexit\n";
    }
    void native_ir_projection(const NativeIrProjection& plan,unsigned result) {
        frame();
        argument(1,result);
        argument(2,plan.emit);
        argument(3,static_cast<std::uint64_t>(plan.left));
        argument(4,static_cast<std::uint64_t>(plan.right));
        code_ << "    bl laxis_rt_guarded_native_ir_projection_v1\n    cbnz w0, .Lexit\n";
    }
    void runtime_metadata(const RuntimeMetadataPlan& plan,unsigned result) {
        frame();
        argument(1,result);
        argument(2,static_cast<unsigned>(plan.operation));
        argument(3,static_cast<std::uint64_t>(plan.value));
        code_ << "    bl laxis_rt_guarded_runtime_metadata_v1\n    cbnz w0, .Lexit\n";
    }
    void function_inspection(const FunctionInspectionPlan& plan,unsigned result) {
        frame();
        argument(1,result);
        if (plan.operation==native_pair::LiteralFunctionInspection::IdentityKind) {
            data(plan.parameter);
            argument(3,plan.parameter.size());
            code_ << "    bl laxis_rt_guarded_identity_function_kind_v1\n    cbnz w0, .Lexit\n";
        } else {
            argument(2,static_cast<std::uint64_t>(plan.arity));
            code_ << "    bl laxis_rt_guarded_generic_function_v1\n    cbnz w0, .Lexit\n";
        }
    }
    void literal_eval_add(const LiteralEvalAdd& plan,unsigned result) {
        frame();
        code_ << "    bl laxis_rt_require_eval_add_v1\n    cbnz w0, .Lexit\n";
        // An i64 ADD wraps modulo 2^64, like the canonical runtime primitive.
        frame();
        argument(1,result);
        argument(2,static_cast<std::uint64_t>(plan.left));
        argument(3,static_cast<std::uint64_t>(plan.right));
        code_ << "    add x3, x2, x3\n";
        argument(2,1);
        call(PairThunk::Scalar);
    }
    void guarded_at_constant() {
        code_ << "    bl laxis_rt_guarded_at_constant_v1\n    cbnz w0, .Lexit\n";
    }
    void native_local_event(const LocalEventPlan& plan,unsigned result) {
        frame();
        argument(1,result);
        const auto names=plan.event+char(0)+plan.parameter+char(0)+plan.binder;
        data(names);
        argument(3,names.size());
        argument(4,plan.increment.has_value());
        argument(5,static_cast<std::uint64_t>(plan.increment.value_or(0)));
        argument(6,static_cast<std::uint64_t>(plan.argument));
        code_ << "    bl laxis_rt_native_local_event_v1\n    cbnz w0, .Lexit\n";
    }
    void syntax_scope(unsigned result,unsigned context) {
        frame();
        argument(1,result);
        argument(2,context);
        code_ << "    adr x3, .Lsyntax_context_body\n"
              << "    bl laxis_rt_syntax_context_scope_v1\n    cbnz w0, .Lexit\n    b .Lsyntax_context_done\n"
              << ".Lsyntax_context_body:\n"
              << "    stp x19, x30, [sp, #-16]!\n    mov x19, x0\n";
    }
    void syntax_scope_done() {
        code_ << "    mov w0, #0\n    b .Lexit\n.Lsyntax_context_done:\n";
    }
    void owned_literal(const OwnedLiteralPlan& plan,unsigned result) {
        owned_literal_=plan;
        frame();
        argument(1,result);
        code_ << "    adrp x2, laxis_value_literal_v1\n"
              << "    add x2, x2, :lo12:laxis_value_literal_v1\n";
        argument(3,plan.dependency);
        argument(4,plan.words.size());
        argument(5,plan.dotted);
        code_ << "    bl laxis_rt_owned_literal_v1\n    cbnz w0, .Lexit\n";
    }
    void native_virtual_timer(const VirtualTimerCallbackPlan& plan,unsigned result) {
        frame();
        argument(1,result);
        std::string operands;
        for (const auto value:{plan.initial,plan.operand,plan.delay,plan.duration}) {
            const auto bits=static_cast<std::uint64_t>(value);
            for (unsigned i=0;i<8;++i) operands.push_back(static_cast<char>(bits>>(i*8)));
        }
        operands+=plan.target+char(0)+plan.parameter+char(0)+plan.binder;
        data(operands);
        argument(3,operands.size());
        argument(4,static_cast<unsigned>(plan.kind));
        code_ << "    bl laxis_rt_native_virtual_timer_v1\n    cbnz w0, .Lexit\n";
    }
    void defsymbol_origin(std::string_view bytes,unsigned result) {
        frame();
        argument(1,result);
        data(bytes);
        argument(3,bytes.size());
        code_ << "    bl laxis_rt_literal_defsymbol_v1\n    cbnz w0, .Lexit\n";
    }
    void compiler_macro_origin(std::string_view bytes,unsigned result) {
        frame();
        argument(1,result);
        data(bytes);
        argument(3,bytes.size());
        code_ << "    bl laxis_rt_literal_compiler_macro_v1\n    cbnz w0, .Lexit\n";
    }
    void setter_origin(std::string_view bytes,unsigned result) {
        frame();
        argument(1,result);
        data(bytes);
        argument(3,bytes.size());
        code_ << "    bl laxis_rt_literal_setter_v1\n    cbnz w0, .Lexit\n";
    }
    void native_lazy_builder(std::string_view origin,std::string_view artifact,unsigned result) {
        frame();
        argument(1,result);
        data(origin);
        argument(3,origin.size());
        data(artifact,4);
        argument(5,artifact.size());
        code_ << "    bl laxis_rt_literal_lazy_builder_v1\n    cbnz w0, .Lexit\n";
    }
    void native_phase_module(std::string_view origin,std::string_view artifact,unsigned result) {
        frame();
        argument(1,result);
        data(origin);
        argument(3,origin.size());
        data(artifact,4);
        argument(5,artifact.size());
        code_ << "    bl laxis_rt_literal_phase_module_v1\n    cbnz w0, .Lexit\n";
    }
    void operative_origin(std::string_view bytes,unsigned result) {
        frame();
        argument(1,result);
        data(bytes);
        argument(3,bytes.size());
        code_ << "    bl laxis_rt_literal_operative_v1\n    cbnz w0, .Lexit\n";
    }
    void reader_dispatch_origin(std::string_view bytes,unsigned result) {
        frame();
        argument(1,result);
        data(bytes);
        argument(3,bytes.size());
        code_ << "    bl laxis_rt_literal_reader_dispatch_v1\n    cbnz w0, .Lexit\n";
    }
    void handler_restart_origin(std::string_view bytes,unsigned result) {
        frame();
        argument(1,result);
        data(bytes);
        argument(3,bytes.size());
        code_ << "    bl laxis_rt_literal_handler_restart_v1\n    cbnz w0, .Lexit\n";
    }
    void syntax_quote_origin(std::string_view bytes,unsigned result) {
        frame();
        argument(1,result);
        data(bytes);
        argument(3,bytes.size());
        code_ << "    bl laxis_rt_literal_syntax_quote_v1\n    cbnz w0, .Lexit\n";
    }
    void macroexpand_origin(std::string_view bytes,unsigned result) {
        frame();
        argument(1,result);
        data(bytes);
        argument(3,bytes.size());
        code_ << "    bl laxis_rt_literal_macroexpand_v1\n    cbnz w0, .Lexit\n";
    }
    void native_warning_signal(const WarningSignalPlan& plan,unsigned result) {
        frame();
        argument(1,result);
        data(plan.message);
        argument(3,plan.message.size());
        argument(4,static_cast<std::uint64_t>(plan.tail));
        code_ << "    bl laxis_rt_native_warning_signal_v1\n    cbnz w0, .Lexit\n";
    }
    void throw_catch_origin(std::string_view bytes,unsigned result) {
        frame();
        argument(1,result);
        data(bytes);
        argument(3,bytes.size());
        code_ << "    bl laxis_rt_literal_throw_catch_v1\n    cbnz w0, .Lexit\n";
    }
    void macro_inspect_origin(std::string_view bytes,unsigned result) {
        frame();
        argument(1,result);
        data(bytes);
        argument(3,bytes.size());
        code_ << "    bl laxis_rt_literal_macro_inspect_v1\n    cbnz w0, .Lexit\n";
    }
    void active_macro_origin(std::string_view bytes,unsigned result) {
        frame();
        argument(1,result);
        data(bytes);
        argument(3,bytes.size());
        code_ << "    bl laxis_rt_literal_active_macro_v1\n    cbnz w0, .Lexit\n";
    }
    void raw_macro_origin(std::string_view bytes,unsigned result) {
        frame();
        argument(1,result);
        data(bytes);
        argument(3,bytes.size());
        code_ << "    bl laxis_rt_literal_raw_macro_v1\n    cbnz w0, .Lexit\n";
    }
    void macro_add_origin(std::string_view bytes,unsigned result) {
        frame();
        argument(1,result);
        data(bytes);
        argument(3,bytes.size());
        code_ << "    sub sp, sp, #16\n    mov x4, sp\n"
              << "    bl laxis_rt_prepare_macro_add_v1\n    cbnz w0, .Lmacro_add_fail\n"
              << "    ldp x9, x10, [sp], #16\n    add x3, x9, x10\n";
        frame();
        argument(1,result);
        argument(2,1); // existing signed i64 Value constructor
        code_ << "    bl laxis_rt_scalar_v1\n    cbnz w0, .Lexit\n    b .Lmacro_add_done\n"
              << ".Lmacro_add_fail:\n    add sp, sp, #16\n    b .Lexit\n.Lmacro_add_done:\n";
    }
    void prepare_variadic_macro(std::string_view bytes,unsigned target,unsigned second) {
        frame();
        argument(1,target);
        data(bytes);
        argument(3,bytes.size());
        argument(4,second);
        code_ << "    bl laxis_rt_prepare_variadic_macro_v1\n    cbnz w0, .Lexit\n";
    }
    void restart_inspect_origin(std::string_view bytes,unsigned result) {
        frame();
        argument(1,result);
        data(bytes);
        argument(3,bytes.size());
        code_ << "    bl laxis_rt_literal_restart_inspect_v1\n    cbnz w0, .Lexit\n";
    }
    void restart_transfer_origin(std::string_view bytes,unsigned result) {
        frame();
        argument(1,result);
        data(bytes);
        argument(3,bytes.size());
        code_ << "    bl laxis_rt_literal_restart_transfer_v1\n    cbnz w0, .Lexit\n";
    }
    void forwarded_add(const ForwardedAdd& plan,unsigned result) {
        frame();
        argument(1,result);
        argument(2,static_cast<unsigned>(plan.dispatcher));
        argument(3,plan.result);
        code_ << "    bl laxis_rt_guarded_forwarded_add_v1\n    cbnz w0, .Lexit\n";
    }
    void quoted_i64(const QuotedI64& plan,unsigned result) {
        frame();
        argument(1,result);
        argument(2,plan.dependencies);
        argument(3,plan.value);
        // Keep the existing guarded constant relocation for selector previews.
        code_ << "    bl laxis_rt_guarded_quoted_head_v1\n    cbnz w0, .Lexit\n";
    }
    void unit_predicate(unsigned dst,bool result) {
        frame();
        argument(1,dst);
        argument(2,result);
        code_ << "    bl laxis_rt_guarded_unit_predicate_v1\n    cbnz w0, .Lexit\n";
    }
    void require_values(unsigned dependencies) {
        frame();
        argument(1,dependencies);
        code_ << "    bl laxis_rt_require_values_v1\n    cbnz w0, .Lexit\n";
    }
    void virtual_clock(const VirtualClockPlan& plan,unsigned result) {
        frame();
        argument(1,result);
        argument(2,static_cast<unsigned>(plan.operation));
        argument(3,static_cast<std::uint64_t>(plan.operand));
        code_ << "    bl laxis_rt_guarded_virtual_clock_v1\n    cbnz w0, .Lexit\n";
    }
    void require_named_cond() {
        frame();
        code_ << "    bl laxis_rt_require_named_cond_v1\n    cbnz w0, .Lexit\n";
    }
    void require_named_do() {
        frame();
        code_ << "    bl laxis_rt_require_named_do_v1\n    cbnz w0, .Lexit\n";
    }
    void require_named_let() {
        frame();
        code_ << "    bl laxis_rt_require_named_let_v1\n    cbnz w0, .Lexit\n";
    }
    void scoped_loop(const ScopedLoop& loop, unsigned result) {
        frame();
        argument(1,loop.dependencies);
        code_ << "    bl laxis_rt_require_scoped_loop_v1\n    cbnz w0, .Lexit\n";
        argument(3,loop.start);
        argument(4,loop.bound);
        code_ << ".Lloop_test:\n    cmp x3, x4\n    b.ge .Lloop_done\n"
              << "    add x3, x3, #1\n    b .Lloop_test\n.Lloop_done:\n";
        frame();
        argument(1,result);
        argument(2,1);
        call(PairThunk::Scalar);
    }
    void named_call() {
        code_ << "    bl laxis_rt_call_native_top_level_v1\n    cbnz w0, .Lexit\n";
    }
    unsigned false_branch(unsigned source) {
        frame();
        argument(1,source);
        const auto label=next_label_++;
        code_ << "    bl laxis_rt_truth_v1\n    cbz w0, .Lif" << label << '\n';
        return label;
    }
    unsigned jump() {
        const auto label=next_label_++;
        code_ << "    b .Lif" << label << '\n';
        return label;
    }
    void bind(unsigned label) { code_ << ".Lif" << label << ":\n"; }
    std::string finish(unsigned slots,unsigned result,unsigned dependencies,unsigned arity) {
        std::ostringstream out;
        out << ".text\n.p2align 2\n.global laxis_value_entry_v1\n.type laxis_value_entry_v1, %function\nlaxis_value_entry_v1:\n"
            << "    stp x19, x30, [sp, #-16]!\n    mov x19, x0\n"
            << code_.str() << ".Lexit:\n    ldp x19, x30, [sp], #16\n    ret\n"
            << ".size laxis_value_entry_v1, .-laxis_value_entry_v1\n"
            << ".section .rodata\n.p2align 2\n.global laxis_value_slots_v1\nlaxis_value_slots_v1: .long " << slots
            << "\n.global laxis_value_dependencies_v1\nlaxis_value_dependencies_v1: .long " << dependencies
            << "\n.global laxis_value_result_slot_v1\nlaxis_value_result_slot_v1: .long " << result << '\n';
        if(arity) out << ".global laxis_value_arity_v1\nlaxis_value_arity_v1: .long " << arity << '\n';
        if (owned_literal_) {
            out << ".p2align 3\n.global laxis_value_literal_v1\nlaxis_value_literal_v1:\n";
            for(const auto word:owned_literal_->words) out << "    .quad " << word << '\n';
            out << ".global laxis_value_literal_words_v1\nlaxis_value_literal_words_v1: .long "
                << owned_literal_->words.size() << '\n'
                << ".global laxis_value_literal_flags_v1\nlaxis_value_literal_flags_v1: .long "
                << owned_literal_->dotted << '\n';
        }
        for (std::size_t i=0;i<symbols_.size();++i) {
            out << ".Lsymbol" << i << ":\n";
            for (unsigned char c:symbols_[i]) out << "    .byte " << unsigned(c) << '\n';
            out << "    .byte 0\n";
        }
        out << ".section .note.GNU-stack,\"\",%progbits\n";
        return out.str();
    }
};

template<class Sink>
class HostedPairs {
    Sink sink_;
    unsigned slots_ = 0;
    unsigned dependencies_ = 0;
    unsigned root_arity_ = 0;
    std::optional<unsigned> tail_entry_;
    unsigned slot() {
        if (slots_ == managed_slot_limit) throw Error("managed native slot limit exceeded");
        return slots_++;
    }
    void target(unsigned dst) {
        sink_.frame();
        sink_.argument(1,dst);
    }
    unsigned literal(const Value& v) {
        const auto dst=slot();
        if constexpr (std::is_same_v<Sink,laxis::native::PairMachineSink>) {
            if (std::holds_alternative<BigInt>(v.data)) {
                sink_.retain_bigint(dst);
                return dst;
            }
        }
        target(dst);
        if (auto name=std::get_if<Symbol>(&v.data)) {
            sink_.data(name->name());
            sink_.argument(3,name->name().size());
            sink_.call(PairThunk::Symbol);
        } else if (const auto* text=std::get_if<Text>(&v.data)) {
            sink_.data(*text->storage);
            sink_.argument(3,text->storage->size());
            sink_.call(PairThunk::Text);
        } else {
            if (auto n=std::get_if<std::int64_t>(&v.data)) { sink_.argument(2,1);sink_.argument(3,*n); }
            else if (auto b=std::get_if<bool>(&v.data)) { sink_.argument(2,2);sink_.argument(3,*b); }
            else if (std::holds_alternative<Nil>(v.data)) { sink_.argument(2,0);sink_.argument(3,0); }
            else if (std::holds_alternative<Unit>(v.data)) { sink_.argument(2,3);sink_.argument(3,0); }
            else if (auto f=std::get_if<double>(&v.data)) { sink_.argument(2,4);sink_.argument(3,std::bit_cast<std::uint64_t>(*f)); }
            else throw Error("unsupported hosted pair literal");
            sink_.call(PairThunk::Scalar);
        }
        return dst;
    }
    std::vector<unsigned> scoped_arguments_;
    unsigned indexed(PairThunk thunk,const std::string& indices) {
        const auto dst=slot();
        target(dst);
        sink_.data(indices);
        sink_.argument(3,indices.size());
        sink_.call(thunk);
        return dst;
    }
    static unsigned width(const Value& ir) {
        const auto form=list(ir);
        const auto op=symbol(form.front());
        if (op=="argument") return 0;
        if (op=="literal" || op=="managed-owned-predicate" || op=="managed-owned-iterator") return 1;
        if (op=="managed-captured-dictionary-filter") return 4+width(form[2])+width(form[3]);
        if (op=="let" || op=="managed-tail-let" || op=="managed-nested-tail-let")
            return width(form[2])+width(form[3]);
        if (op=="let-parallel") {
            auto slots=width(form[3]);
            for (const auto& initializer:list(form[2])) slots+=width(initializer);
            return slots;
        }
        if (op=="managed-lexical-raw-writes") {
            unsigned slots=0;
            for (std::size_t i=1;i<form.size();++i) slots+=width(form[i]);
            return slots;
        }
        if (op=="at-constant" || op=="managed-lexical-at" || op=="managed-named-dictionary-at")
            return 2+width(form[1]);
        if (op=="managed-text-map") return 3+width(form[2]);
        if (op=="managed-named-sorted-set") return 1+width(form[2])+width(form[3]);
        unsigned slots=1;
        for (std::size_t i=1;i<form.size();++i) slots+=width(form[i]);
        return slots;
    }
    unsigned raw_slot(unsigned object,unsigned key,std::optional<unsigned> replacement={}) {
        const auto result=slot();
        target(result);
        sink_.argument(2,object);
        sink_.argument(3,key);
        if (replacement) sink_.argument(4,*replacement);
        sink_.call(replacement ? PairThunk::GuardedRawSetSlot : PairThunk::GuardedRawSlot);
        return result;
    }
    void copy(unsigned dst,unsigned src) {
        target(dst);
        sink_.argument(2,src);
        sink_.call(PairThunk::Copy);
    }
    unsigned expression(const Value& ir) {
        const auto fields=list(ir);
        const auto op=symbol(fields[0]);
        if (op=="literal") return literal(fields[1]);
        if (op=="let" || op=="let-parallel" || op=="managed-tail-let" || op=="managed-nested-tail-let") {
            if (op=="managed-tail-let" || op=="managed-nested-tail-let") {
                if constexpr (std::is_same_v<Sink,PairAssemblySink>) {
                    throw Error("managed native tail let requires verified artifact activation");
                } else {
                    if (!tail_entry_) throw Error("managed native tail let without an entry");
                    const auto site=op=="managed-tail-let" ? 0u : static_cast<unsigned>(integer(fields[4]));
                    target(laxis::native::tail_let_guard_site-site);
                    sink_.call(PairThunk::TailGuard);
                }
            }
            const auto initializers=op!="let-parallel" ? List{fields[2]} : list(fields[2]);
            std::vector<unsigned> values;
            for (const auto& initializer:initializers)
                values.push_back(expression(initializer));
            const auto previous=scoped_arguments_.size();
            if (scoped_arguments_.empty())
                for (unsigned i=0;i<root_arity_;++i) scoped_arguments_.push_back(i);
            scoped_arguments_.insert(scoped_arguments_.end(),values.begin(),values.end());
            const auto result=expression(fields[3]);
            scoped_arguments_.resize(previous);
            return result;
        }
        if (op=="argument") {
            const auto idx=static_cast<unsigned>(integer(fields[1]));
            return scoped_arguments_.empty() ? idx : scoped_arguments_.at(idx);
        }
        if (op=="managed-verified-terminal" || op=="managed-local-predicate") {
            if constexpr (std::is_same_v<Sink,PairAssemblySink>) {
                throw Error("managed native terminal requires verified artifact activation");
            } else {
                if (!tail_entry_) throw Error("managed native terminal without an entry");
                // Only a local argument slot is carried. The thunk resolves the caller's
                // verified source-site target before reading this pre-materialized value.
                if (op=="managed-local-predicate") {
                    target(slots_+width(fields[1]));
                    sink_.argument(2,0); // The authenticated local predicate parameter.
                    sink_.call(PairThunk::CaptureVerifiedArgs);
                }
                const auto argument=expression(fields[1]);
                const auto dst=slot();
                target(dst);
                sink_.argument(2,argument);
                sink_.call(PairThunk::InvokeVerified);
                return dst;
            }
        }
        if (op=="managed-closed-source-quote") {
            if constexpr (std::is_same_v<Sink,PairAssemblySink>)
                throw Error("closed source quote requires verified artifact activation");
            else return slot(); // Authenticated source value is rooted by activation.
        }
        if (op=="managed-owned-quote") {
            if constexpr (std::is_same_v<Sink,PairAssemblySink>) {
                throw Error("owned native predicate quote requires verified artifact activation");
            } else {
                const auto dst=slot();
                sink_.retain_predicate_quote(dst);
                return dst;
            }
        }
        if (op=="managed-owned-iterator") {
            if constexpr (std::is_same_v<Sink,PairAssemblySink>) {
                throw Error("owned native iterator requires verified artifact activation");
            } else {
                const auto dst=slot();
                const auto source=native_pair::inspect_iterator_body(fields[1]);
                sink_.own_child(dst,native_pair::emit_iterator_body(source),laxis::native::OwnedChildRole::Iterator);
                target(dst);
                sink_.argument(2,0); // Closed cursor comes from the authenticated factory parameter.
                sink_.call(PairThunk::OwnedIterator);
                return dst;
            }
        }
        if (op=="managed-owned-predicate") {
            if constexpr (std::is_same_v<Sink,PairAssemblySink>) {
                throw Error("owned native predicate requires verified artifact activation");
            } else {
                const auto dst=slot();
                sink_.own_child(dst,laxis::native::compile_owned_native_predicate(fields[1]),laxis::native::OwnedChildRole::Predicate);
                target(dst);
                sink_.call(PairThunk::OwnedPredicate);
                return dst;
            }
        }
        if (op=="managed-verified-arguments") {
            if constexpr (std::is_same_v<Sink,PairAssemblySink>) {
                throw Error("managed native call requires verified artifact activation");
            } else {
                auto source_site=slots_;
                for (std::size_t i=1;i<fields.size();++i) source_site+=width(fields[i]);
                target(source_site);
                sink_.argument(2,fields.size()-1);
                sink_.call(PairThunk::CaptureVerifiedArgs);
                std::string arguments;
                arguments.reserve(fields.size()-1);
                for (std::size_t i=1;i<fields.size();++i)
                    arguments.push_back(static_cast<char>(expression(fields[i])));
                if (slot()!=source_site) throw Error("managed verified call source site mismatch");
                target(source_site);
                sink_.data(arguments);
                sink_.argument(3,arguments.size());
                sink_.call(PairThunk::InvokeVerifiedArgs);
                return source_site;
            }
        }
        if (op=="managed-semaphore-operand") {
            if constexpr (std::is_same_v<Sink,PairAssemblySink>) {
                throw Error("managed semaphore operand requires verified artifact activation");
            } else {
                sink_.require_semaphore_operand();
                const auto capacity=expression(fields[1]);
                const auto dst=slot();
                target(dst);
                sink_.argument(2,capacity);
                sink_.call(PairThunk::TailGuard);
                return dst;
            }
        }
        if (op=="managed-live-minus-callback") {
            if constexpr (std::is_same_v<Sink,PairAssemblySink>) {
                throw Error("managed live callback requires verified artifact activation");
            } else {
                const auto dst=slot();
                target(dst);
                sink_.call(PairThunk::TailGuard);
                return dst;
            }
        }
        if (op=="managed-dynamic-result") {
            if constexpr (std::is_same_v<Sink,PairAssemblySink>) {
                throw Error("managed dynamic result requires verified artifact activation");
            } else {
                sink_.require_dynamic_result_call();
                const auto callee=expression(fields[1]);
                for (std::size_t i=2;i<fields.size();++i)
                    if (expression(fields[i])!=callee+i-1)
                        throw Error("invalid managed dynamic result operand slot");
                const auto dst=slot();
                target(dst);
                sink_.argument(2,callee);
                sink_.call(PairThunk::InvokeVerified);
                return dst;
            }
        }
        if (op=="managed-verified-at") {
            if constexpr (std::is_same_v<Sink,PairAssemblySink>) {
                throw Error("managed native argument at requires verified artifact activation");
            } else {
                const auto source=expression(fields[1]);
                slot(); // The immediate index has a source site but needs no Value materialization.
                const auto result=slot();
                target(result);
                sink_.argument(2,source);
                sink_.argument(3,static_cast<std::uint64_t>(integer(list(fields[2])[1])));
                sink_.call(PairThunk::GuardedAtConstant);
                return result;
            }
        }
        if (op=="managed-literal-error") {
            if constexpr (std::is_same_v<Sink,PairAssemblySink>) {
                throw Error("managed native error requires verified artifact activation");
            } else {
                const auto message=expression(fields[1]);
                const auto failure_site=slot();
                target(failure_site);
                sink_.argument(2,message);
                sink_.call(PairThunk::RaiseLiteralError);
                return failure_site;
            }
        }
        if (op=="managed-lexical-raw-writes") {
            if constexpr (std::is_same_v<Sink,PairAssemblySink>) sink_.require_named_do();
            for (std::size_t i=1;i+1<fields.size();++i) expression(fields[i]);
            return expression(fields.back());
        }
        if (op=="managed-lexical-raw-slot" || op=="managed-lexical-raw-set-slot") {
            const auto object=expression(fields[1]);
            const auto key=expression(fields[2]);
            return fields.size()==4 ? raw_slot(object,key,expression(fields[3])) : raw_slot(object,key);
        }
        if (op=="managed-checked-cdr") {
            const auto source=expression(fields[1]);
            const auto result=slot();
            target(result);
            sink_.argument(2,source);
            sink_.argument(3,1);
            sink_.call(PairThunk::GuardedPairAccessor);
            return result;
        }
        if (op=="managed-captured-dictionary-filter") {
            if constexpr (std::is_same_v<Sink,PairAssemblySink>) {
                throw Error("compiled captured filter requires a verified artifact");
            } else {
                const auto list_slot=expression(fields[2]);
                const auto capture_slot=expression(fields[3]);
                slot(); slot(); slot(); // Callback signature, body and fn source sites are metadata-only.
                const auto result=slot();
                const auto lambda=list(fields[1]);
                const auto predicate=list(lambda[2]);
                sink_.own_child(result,laxis::native::compile_pair_program(List{Symbol{"defn"},
                    Symbol{"%owned-dictionary-membership"},List{predicate[1],car(lambda[1])},lambda[2]}),
                    laxis::native::OwnedChildRole::CapturedCall);
                target(result);
                sink_.argument(2,list_slot);
                sink_.argument(3,capture_slot);
                sink_.call(PairThunk::GuardedTextMap); // Scoped intersection table only.
                return result;
            }
        }
        if (op=="managed-text-map") {
            using laxis::native::TextMapStep;
            const auto mapped=slots_+1;
            const auto result=slots_+2;
            target(result);
            sink_.argument(2,laxis::native::named_codepoints_guard_source);
            sink_.call(PairThunk::GuardedNamedCodepointsToText);
            const auto step=[&](unsigned site,TextMapStep operation,unsigned operand) {
                target(site);
                sink_.argument(2,static_cast<unsigned>(operation));
                sink_.argument(3,operand);
                sink_.call(PairThunk::GuardedTextMap);
            };
            step(mapped,TextMapStep::Capture,0);
            const auto source=expression(fields[2]);
            const auto decoded=slot();
            step(decoded,TextMapStep::Decode,source);
            if (slot()!=mapped || slot()!=result) throw Error("invalid native text map slots");
            step(mapped,TextMapStep::Map,decoded);
            target(result);
            sink_.argument(2,mapped);
            sink_.call(PairThunk::GuardedNamedCodepointsToText);
            return result;
        }
        if (op=="managed-named-dictionary-get" || op=="managed-named-dictionary-contains") {
            const auto map=expression(fields[1]);
            const auto key_form=list(fields[2]);
            const auto accessor=dictionary_key_accessor(key_form[0]);
            unsigned key;
            if (accessor) {
                // Capture the canonical outer callable before visiting the key.
                // All other operands are lexical reads or the original nil literal.
                const auto result=slots_+1+(fields.size()==4 ? width(fields[3]) : 0);
                target(result);
                sink_.argument(2,laxis::native::dictionary_lookup_guard_map);
                sink_.argument(3,0);
                sink_.argument(4,laxis::native::no_dictionary_fallback);
                sink_.call(PairThunk::GuardedNamedDictionaryGet);
                const auto input=expression(key_form[1]);
                key=slot();
                target(key);
                sink_.argument(2,input);
                sink_.argument(3,*accessor);
                sink_.call(PairThunk::GuardedPairAccessor);
            } else key=expression(fields[2]);
            const auto fallback=op=="managed-named-dictionary-contains" ? laxis::native::dictionary_contains_mode
                : fields.size()==4 ? expression(fields[3]) : laxis::native::no_dictionary_fallback;
            const auto result=slot();
            target(result);
            sink_.argument(2,map);
            sink_.argument(3,key);
            sink_.argument(4,fallback);
            sink_.call(PairThunk::GuardedNamedDictionaryGet);
            return result;
        }
        if (op=="managed-named-sorted-set") {
            const auto set=expression(fields[2]);
            const auto key=expression(fields[3]);
            const auto result=slot();
            target(result);
            sink_.argument(2,static_cast<unsigned>(named_sorted_set_operator(fields[1]).value()));
            sink_.argument(3,set);
            sink_.argument(4,key);
            sink_.call(PairThunk::GuardedNamedSortedSet);
            return result;
        }
        if (op=="managed-named-text-contains") {
            const auto result=slots_+width(fields[1])+width(fields[2]);
            target(result);
            sink_.argument(2,laxis::native::named_codepoints_guard_source);
            sink_.call(PairThunk::GuardedNamedTextContains);
            const auto haystack=expression(fields[1]);
            const auto needle=expression(fields[2]);
            if (slot()!=result) throw Error("managed text membership source-site mismatch");
            target(result);
            sink_.argument(2,haystack);
            sink_.argument(3,needle);
            sink_.call(PairThunk::GuardedNamedTextContains);
            return result;
        }
        if (op=="managed-named-codepoints-to-text") {
            // Resolve the converter before evaluating its (possibly failing) operand.
            const auto result=slots_+width(fields[1]);
            target(result);
            sink_.argument(2,laxis::native::named_codepoints_guard_source);
            sink_.call(PairThunk::GuardedNamedCodepointsToText);
            const auto source=expression(fields[1]);
            if (slot()!=result) throw Error("managed codepoint conversion source-site mismatch");
            target(result);
            sink_.argument(2,source);
            sink_.call(PairThunk::GuardedNamedCodepointsToText);
            return result;
        }
        if (op=="managed-named-text-length") {
            const auto source=expression(fields[1]);
            const auto result=slot();
            target(result);
            sink_.argument(2,source);
            sink_.call(PairThunk::GuardedNamedTextLength);
            return result;
        }
        if (op=="managed-named-text-plus" || op=="managed-named-text-apply") {
            const auto left=expression(fields[1]);
            const auto right=op=="managed-named-text-apply" ? laxis::native::text_plus_apply_mode : expression(fields[2]);
            const auto result=slot();
            target(result);
            sink_.argument(2,left);
            sink_.argument(3,right);
            sink_.call(PairThunk::GuardedNamedTextPlus);
            return result;
        }
        if (op=="managed-named-dictionary-from-pairs") {
            const auto source=expression(fields[1]);
            const auto result=slot();
            target(result);
            sink_.argument(2,source);
            sink_.call(PairThunk::GuardedNamedDictionaryFromPairs);
            return result;
        }
        if (op=="at-constant" || op=="managed-lexical-at" || op=="managed-named-dictionary-at") {
            if (op=="managed-named-dictionary-at") {
                target(slots_+width(fields[1])+1);
                sink_.argument(2,laxis::native::guard_at_source);
                sink_.argument(3,0);
                if constexpr (std::is_same_v<Sink,PairAssemblySink>) sink_.guarded_at_constant();
                else sink_.call(PairThunk::GuardedAtConstant);
            }
            const auto source=expression(fields[1]);
            (void)slot(); // Align with the original literal index source site.
            const auto result=slot();
            target(result);
            sink_.argument(2,source);
            sink_.argument(3,static_cast<std::uint64_t>(integer(fields[2])));
            if constexpr (std::is_same_v<Sink,PairAssemblySink>) sink_.guarded_at_constant();
            else sink_.call(op=="at-constant" ? PairThunk::AtConstant : PairThunk::GuardedAtConstant);
            return result;
        }
        if (op=="managed-self-tail") {
            if constexpr (std::is_same_v<Sink,PairAssemblySink>) {
                throw Error("managed self-tail requires native artifact activation");
            } else {
                if (!tail_entry_) throw Error("managed native self-tail without an entry");
                auto trace=slots_;
                for (std::size_t i=1;i<fields.size();++i) trace+=width(fields[i]);
                // A Lisp call resolves the operator before evaluating its arguments.
                target(trace);
                sink_.call(PairThunk::TailGuard);
                std::string arguments;
                arguments.reserve(fields.size()-1);
                for (std::size_t i=1;i<fields.size();++i)
                    arguments.push_back(static_cast<char>(expression(fields[i])));
                if (slot()!=trace) throw Error("managed self-tail source site mismatch");
                target(trace);
                sink_.data(arguments);
                sink_.argument(3,arguments.size());
                sink_.call(PairThunk::TailRebind);
                sink_.backedge(*tail_entry_);
                return trace; // The following branch-join move is unreachable on a taken tail edge.
            }
        }
        if (op=="managed-cond") {
            const auto result=slots_+width(ir)-1;
            std::vector<decltype(sink_.jump())> joins;
            for (std::size_t i=1;i+2<fields.size();i+=2) {
                const auto test=expression(fields[i]);
                const auto next=sink_.false_branch(test);
                copy(result,expression(fields[i+1]));
                joins.push_back(sink_.jump());
                sink_.bind(next);
            }
            // The final literal true test cannot fail or be rebound.
            (void)slot(); // Retain its exact ordinary source-site position.
            copy(result,expression(fields.back()));
            if (slot()!=result) throw Error("managed cond source-site mismatch");
            for (const auto join:joins) sink_.bind(join);
            return result;
        }
        if (op=="if") {
            const auto test=expression(fields[1]);
            const auto otherwise=sink_.false_branch(test);
            const auto join=slots_+width(fields[2])+width(fields[3]);
            copy(join,expression(fields[2]));
            const auto done=sink_.jump();
            sink_.bind(otherwise);
            const auto no=expression(fields[3]);
            const auto dst=slot();
            copy(dst,no);
            sink_.bind(done);
            return dst;
        }
        const auto* entry=pair_operation(fields[0]);
        if (!entry) throw Error("invalid managed native IR operation");
        dependencies_ |= native_pair::mask(entry->binding);
        if (entry->indexed_operands()) {
            std::string indices;
            indices.reserve(fields.size()-1);
            for (std::size_t i=1;i<fields.size();++i)
                indices.push_back(static_cast<char>(expression(fields[i])));
            return indexed(entry->thunk,indices);
        }
        const auto a=expression(fields[1]);
        const auto b=entry->arity()==2 ? expression(fields[2]) : 0;
        const auto dst=slot();
        target(dst);
        sink_.argument(2,a);
        if (entry->arity()==2) sink_.argument(3,b);
        sink_.call(entry->thunk);
        return dst;
    }
public:
    auto emit_definition(const TopLevelDefinition& definition) {
        const auto value=literal(definition.literal);
        auto result=slot();
        sink_.top_level_binding("define_top_level",result,definition.name.name(),value);
        if (definition.read_after_definition) {
            result=slot();
            sink_.top_level_binding("lookup_top_level",result,definition.name.name());
        }
        return sink_.finish(slots_,result,0,0);
    }
    auto emit_literal_list(const List& values,unsigned dependencies=0) {
        if (values.empty()) {
            const auto result=literal(Nil{});
            return sink_.finish(slots_,result,dependencies,0);
        }
        std::string indices;
        indices.reserve(values.size());
        for (const auto& value:values) {
            if (indices.empty() && dependencies) {
                // Check the reverse binding while materializing a result element we need anyway.
                const auto dst=slot();
                sink_.quoted_i64({std::get<std::int64_t>(value.data),dependencies},dst);
                indices.push_back(static_cast<char>(dst));
            } else {
                indices.push_back(static_cast<char>(literal(value)));
            }
        }
        // Construct directly; neither quoting nor reverse consults the current list binding.
        const auto result=indexed(PairThunk::List,indices);
        return sink_.finish(slots_,result,dependencies,0);
    }
    auto emit_unquote(const List& elements) {
        std::string indices;
        indices.reserve(elements.size());
        for (const auto& element:elements) indices.push_back(static_cast<char>(expression(element)));
        // Only evaluated operands contribute binding dependencies, never the template itself.
        const auto result=indexed(PairThunk::List,indices);
        return sink_.finish(slots_,result,dependencies_,0);
    }
    auto emit_virtual_clock(const VirtualClockPlan& plan) {
        const auto result=slot();
        sink_.virtual_clock(plan,result);
        return sink_.finish(slots_,result,0,0);
    }
    auto emit_scoped_loop(const ScopedLoop& plan) {
        const auto result=slot();
        sink_.scoped_loop(plan,result);
        return sink_.finish(slots_,result,plan.dependencies,0);
    }
    auto emit_wiki_join(const native_pair::WikiJoinSource& plan) {
        using namespace native_pair;
        if constexpr (std::is_same_v<Sink,PairAssemblySink>) {
            throw Error("compiled Wiki join requires a verified artifact");
        } else {
            slots_=2;
            const auto checked_slot=[&](unsigned expected) {
                if (slot()!=expected) throw Error("invalid generated Wiki join source site");
                target(expected);
            };
            const auto step=[&](unsigned destination,WikiJoinStep action,unsigned source=0) {
                target(destination);
                sink_.argument(2,static_cast<unsigned>(action));
                sink_.argument(3,source);
                sink_.call(PairThunk::GuardedTextMap); // Scoped Wiki join table.
            };
            const auto access=[&](unsigned destination,unsigned side) {
                checked_slot(destination);
                sink_.argument(2,JoinItems);
                sink_.argument(3,side);
                sink_.call(PairThunk::GuardedPairAccessor);
            };
            const auto text=[&](unsigned destination,unsigned left,unsigned right) {
                target(destination);
                sink_.argument(2,left);
                sink_.argument(3,right);
                sink_.call(PairThunk::GuardedNamedTextPlus);
            };
            checked_slot(JoinEmptyTest);
            sink_.argument(2,JoinItems);
            sink_.call(PairThunk::IsNull);
            const auto nonempty=sink_.false_branch(JoinEmptyTest);
            if (literal(Text{""})!=JoinEmptyText) throw Error("invalid generated empty Wiki text");
            copy(JoinResult,JoinEmptyText);
            const auto done=sink_.jump();
            sink_.bind(nonempty);
            step(JoinText,WikiJoinStep::CheckText);
            access(JoinHead,0);
            step(JoinApplied,WikiJoinStep::CheckApply);
            if (slot()!=JoinLambdaSignature || slot()!=JoinLambdaBody || slot()!=JoinLambda)
                throw Error("invalid generated Wiki join callback slots");
            const auto lambda=list(plan.lambda);
            sink_.own_child(JoinLambda,laxis::native::compile_pair_program(List{Symbol{"defn"},
                Symbol{"%owned-wiki-text"},List{Symbol{plan.separator},car(lambda[1])},lambda[2]}),
                laxis::native::OwnedChildRole::CapturedCall);
            step(JoinLambda,WikiJoinStep::CaptureMap);
            access(JoinTail,1);
            if (slot()!=JoinMapped || slot()!=JoinApplied || slot()!=JoinText || slot()!=JoinResult)
                throw Error("invalid generated Wiki join result slots");
            step(JoinMapped,WikiJoinStep::RunMap,JoinTail);
            text(JoinApplied,JoinMapped,laxis::native::text_plus_apply_mode);
            text(JoinText,JoinHead,JoinApplied);
            copy(JoinResult,JoinText);
            sink_.bind(done);
            sink_.argument(0,0);
            return sink_.finish(slots_,JoinResult,mask(Primitive::IsNull),2);
        }
    }
    auto emit_dictionary_filter(const native_pair::DictionaryFilterSource& plan) {
        if constexpr (std::is_same_v<Sink,PairAssemblySink>) {
            throw Error("compiled dictionary filter requires a verified artifact");
        } else {
            slots_=2;
            const auto result=slot();
            const auto lambda=list(plan.lambda);
            sink_.own_child(result,laxis::native::compile_pair_program(List{Symbol{"defn"},
                Symbol{"%owned-dictionary-membership"},List{Symbol{plan.captured},car(lambda[1])},lambda[2]}),
                laxis::native::OwnedChildRole::CapturedCall);
            target(result);
            sink_.argument(2,plan.collection_slot);
            sink_.argument(3,0);
            sink_.call(PairThunk::GuardedTextMap); // Scoped table: captured native filter.
            return sink_.finish(slots_,result,0,2);
        }
    }
    auto emit_dictionary_map_pairs(const Value& body) {
        if constexpr (std::is_same_v<Sink,PairAssemblySink>) {
            throw Error("compiled dictionary map requires a verified artifact");
        } else {
            slots_=1;
            const auto mapped=slot();
            const auto result=slot();
            const auto lambda=list(list(body)[1])[1];
            const auto fields=list(lambda);
            sink_.own_child(mapped,laxis::native::compile_pair_program(List{Symbol{"defn"},
                Symbol{"%owned-pair-map"},fields[1],fields[2]}),laxis::native::OwnedChildRole::Predicate);
            target(result);
            sink_.argument(2,laxis::native::dictionary_constructor_guard_source);
            sink_.call(PairThunk::GuardedNamedDictionaryFromPairs);
            target(mapped);
            sink_.argument(2,0);
            sink_.argument(3,0);
            sink_.call(PairThunk::GuardedTextMap); // Scoped table: saved unary lambda and map.
            target(result);
            sink_.argument(2,mapped);
            sink_.call(PairThunk::GuardedNamedDictionaryFromPairs);
            return sink_.finish(slots_,result,0,1);
        }
    }
    auto emit_private_dictionary_import(const native_pair::PrivateDictionaryImport& plan,const Value& signature) {
        if constexpr (std::is_same_v<Sink,PairAssemblySink>) {
            throw Error("compiled private dictionary call requires a verified artifact");
        } else {
            slots_=2;
            if (plan.order==native_pair::PrivateDictionaryOrder::NormalizeThenLookup) {
                const auto params=managed_params(signature);
                const auto outer=list(plan.call);
                const auto map=static_cast<unsigned>(params[0]!=symbol(outer[1]));
                const auto key=slot();
                const auto empty=slot();
                const auto result=slot();
                // Resolve the outer operator before normalizing the key, as ordinary calls do.
                target(result);
                sink_.argument(2,laxis::native::dictionary_lookup_guard_map);
                sink_.argument(3,0);
                sink_.argument(4,laxis::native::no_dictionary_fallback);
                sink_.call(PairThunk::GuardedNamedDictionaryGet);
                target(key);
                sink_.argument(2,1);
                sink_.call(PairThunk::CaptureVerifiedArgs);
                target(key);
                sink_.data(std::string{static_cast<char>(1u-map)});
                sink_.argument(3,1);
                sink_.call(PairThunk::InvokeVerifiedArgs);
                target(empty);
                sink_.argument(2,0);
                sink_.argument(3,0);
                sink_.call(PairThunk::Scalar);
                target(result);
                sink_.argument(2,map);
                sink_.argument(3,key);
                sink_.argument(4,empty);
                sink_.call(PairThunk::GuardedNamedDictionaryGet);
                return sink_.finish(slots_,result,0,2);
            }
            auto checked_slots=slots_;
            const auto operation=lower_named_dictionary_lookup(list(plan.lookup),checked_slots,managed_params(signature));
            const auto result=checked_slots;
            target(result);
            sink_.argument(2,1);
            sink_.call(PairThunk::CaptureVerifiedArgs);
            const auto keys=expression(operation);
            if (slot()!=result) throw Error("invalid private key-set result slot");
            target(result);
            sink_.data(std::string{static_cast<char>(keys)});
            sink_.argument(3,1);
            sink_.call(PairThunk::InvokeVerifiedArgs);
            return sink_.finish(slots_,result,0,2);
        }
    }
    auto emit_private_scanner() {
        using namespace native_pair;
        if constexpr (std::is_same_v<Sink,PairAssemblySink>) {
            throw Error("compiled private scanner call requires a verified artifact");
        } else {
            slots_=1;
            target(PrivateScannerResult);
            sink_.argument(2,3);
            sink_.call(PairThunk::CaptureVerifiedArgs);
            const auto decoded=slot();
            target(decoded);
            sink_.argument(2,static_cast<unsigned>(laxis::native::TextMapStep::Decode));
            sink_.argument(3,PrivateScannerArgument);
            sink_.call(PairThunk::GuardedTextMap);
            const auto first=literal(Nil{});
            const auto second=literal(Nil{});
            const auto result=slot();
            if (decoded!=PrivateScannerDecoded || first!=PrivateScannerNilA || second!=PrivateScannerNilB ||
                result!=PrivateScannerResult)
                throw Error("invalid private scanner operand slots");
            target(result);
            sink_.data(std::string{static_cast<char>(decoded),static_cast<char>(first),static_cast<char>(second)});
            sink_.argument(3,3);
            sink_.call(PairThunk::InvokeVerifiedArgs);
            return sink_.finish(slots_,result,0,1);
        }
    }
    auto emit_private_predicate(const native_pair::PrivateForwardImport& plan) {
        using namespace native_pair;
        if constexpr (std::is_same_v<Sink,PairAssemblySink>) {
            throw Error("compiled private predicate requires a verified artifact");
        } else {
            slots_=PrivateForwardSlots;
            target(PrivateForwardInner);
            sink_.argument(2,1);
            sink_.call(PairThunk::CaptureVerifiedArgs);
            target(PrivateForwardInner);
            sink_.data(std::string{static_cast<char>(PrivateForwardArgument)});
            sink_.argument(3,1);
            sink_.call(PairThunk::InvokeVerifiedArgs);
            const auto outcome=[&](const Value& value) {
                return std::holds_alternative<Symbol>(value.data) ? PrivateForwardArgument : literal(value);
            };
            const auto otherwise=sink_.false_branch(PrivateForwardInner);
            copy(PrivateForwardOuter,outcome(plan.predicate_branches->first));
            const auto done=sink_.jump();
            sink_.bind(otherwise);
            copy(PrivateForwardOuter,outcome(plan.predicate_branches->second));
            sink_.bind(done);
            sink_.argument(0,0);
            return sink_.finish(slots_,PrivateForwardOuter,0,1);
        }
    }
    auto emit_named_managed_tail(const ManagedTailPlan& plan) {
        tail_entry_=sink_.tail_entry();
        return emit(plan.body,plan.arity);
    }
    auto emit_named_literal_raw_set_slot(const NamedLiteralRawSetSlot& plan) {
        slots_=plan.arity;
        const auto key_slot=literal(plan.key);
        const auto assigned=plan.assigned ? literal(*plan.assigned) : 1;
        const auto result=raw_slot(0,key_slot,assigned);
        return sink_.finish(slots_,result,0,plan.arity);
    }
    auto emit_named_raw_thunk_call() {
        slots_=1;
        const auto key=literal(Symbol{"thunk"});
        const auto callable=raw_slot(0,key);
        const auto result=slot();
        target(result);
        sink_.argument(2,callable);
        sink_.call(PairThunk::InvokeVerified);
        return sink_.finish(slots_,result,0,1);
    }
    auto emit_named_literal_raw_slot(const Value& key) {
        slots_=1;
        const auto key_slot=literal(key);
        const auto result=raw_slot(0,key_slot);
        return sink_.finish(slots_,result,0,1);
    }
    template<bool Textual>
    auto emit_named_literal_at(const NamedLiteralAt& plan) {
        slots_=plan.arity;
        slot(); // Keep the index literal's source site without materializing it in a slot.
        const auto result=slot();
        target(result);
        sink_.argument(2,plan.source);
        sink_.argument(3,static_cast<std::uint64_t>(plan.index));
        if constexpr (Textual) sink_.guarded_at_constant();
        else sink_.call(PairThunk::AtConstant);
        return sink_.finish(slots_,result,0,plan.arity);
    }
    static laxis::native::PairProgram emit_owned_captured_callback(const native_pair::CapturedCallFactorySource& plan) {
            laxis::native::PairMachineSink callback;
            const auto invoke=[&](unsigned target,unsigned first,unsigned second) {
                callback.frame();
                callback.argument(1,target);
                callback.argument(2,first);
                callback.argument(3,second);
                callback.call(PairThunk::InvokeVerified);
            };
            if (plan.shape==native_pair::CapturedCallShape::ComposeUnary) {
                callback.frame();
                callback.argument(1,2);
                callback.argument(2,0);
                callback.call(PairThunk::CaptureVerifiedArgs); // Read outer f, without evaluating it.
                invoke(1,0,0); // Evaluate g(x).
                invoke(2,1,0); // Evaluate the saved f on that result.
            } else if (plan.shape==native_pair::CapturedCallShape::UncurryBinary) {
                invoke(2,0,0); // Evaluate and retain f(x).
                invoke(2,1,0); // Invoke that exact function on y.
            } else if (plan.curry()) {
                // Both unary stages share this sealed machine entry and use
                // distinct authenticated tables (construct then apply).
                invoke(2,0,0);
            } else invoke(2,1,0); // Reverse the machine's two argument slots.
            return callback.finish(3,2,0,plan.callback_arity());
    }
    auto emit_owned_captured_call_factory(const native_pair::CapturedCallFactorySource& plan) {
        if constexpr (std::is_same_v<Sink,PairAssemblySink>) {
            throw Error("owned captured call requires verified artifact activation");
        } else {
            slots_=plan.capture_count();
            const auto result=slot();
            sink_.own_child(result,emit_owned_captured_callback(plan),
                            laxis::native::OwnedChildRole::CapturedCall);
            target(result);
            sink_.argument(2,0);
            sink_.call(PairThunk::OwnedIterator); // Rebound only in the captured factory table.
            return sink_.finish(slots_,result,0,plan.capture_count());
        }
    }
    auto emit_named_nested_class_constructor() {
        if constexpr (std::is_same_v<Sink,PairAssemblySink>) {
            throw Error("nested class construction requires verified artifact activation");
        } else {
            slots_=1;
            const auto joined=2u;
            target(joined);
            sink_.argument(2,0);
            sink_.call(PairThunk::LiveClassConstruct); // Capture new and its live class first.
            const auto nested=expression(List{Symbol{"managed-verified-arguments"},
                                              List{Symbol{"argument"},std::int64_t{0}}});
            const auto result=slot();
            target(result);
            sink_.argument(2,nested);
            sink_.call(PairThunk::LiveClassConstruct);
            return sink_.finish(slots_,result,0,1);
        }
    }
    auto emit_named_live_class_constructor(const Value& message) {
        if constexpr (std::is_same_v<Sink,PairAssemblySink>) {
            throw Error("live class construction requires verified artifact activation");
        } else {
            slots_=1;
            const auto checked=[&] {
                const auto dst=slot();
                target(dst);
                sink_.argument(2,0);
                sink_.call(PairThunk::LiveClassConstruct);
                return dst;
            };
            const auto is_function=checked();
            const auto otherwise=sink_.false_branch(is_function);
            const auto object=checked();
            const auto join=slots_+2;
            copy(join,object);
            const auto done=sink_.jump();
            sink_.bind(otherwise);
            const auto message_slot=literal(message);
            const auto failure=slot();
            target(failure);
            sink_.argument(2,message_slot);
            sink_.call(PairThunk::RaiseLiteralError);
            const auto result=slot();
            copy(result,failure);
            sink_.bind(done);
            return sink_.finish(slots_,result,0,1);
        }
    }
    auto emit_named_live_class_test() {
        if constexpr (std::is_same_v<Sink,PairAssemblySink>) {
            throw Error("live class test requires verified artifact activation");
        } else {
            slots_=1;
            const auto test=slot();
            target(test);
            sink_.argument(2,0);
            sink_.argument(3,0);
            sink_.call(PairThunk::LiveClassTest);
            const auto otherwise=sink_.false_branch(test);
            slot(); // Authenticated class-of source site within the taken branch.
            const auto comparison=slot();
            target(comparison);
            sink_.argument(2,0);
            sink_.argument(3,1);
            sink_.call(PairThunk::LiveClassTest);
            const auto join=slots_+1;
            copy(join,comparison);
            const auto done=sink_.jump();
            sink_.bind(otherwise);
            const auto fallback=literal(Value(false));
            const auto result=slot();
            copy(result,fallback);
            sink_.bind(done);
            return sink_.finish(slots_,result,0,1);
        }
    }
    auto emit_scoped_callback_finally() {
        if constexpr (std::is_same_v<Sink,PairAssemblySink>) {
            throw Error("scoped native callback finally requires verified artifact activation");
        } else {
            slots_=2;
            const auto result=slot();
            target(result);
            // The private activation table selects the checked protected
            // region, without adding an ABI slot for other native programs.
            sink_.call(PairThunk::InvokeVerified);
            return sink_.finish(slots_,result,0,2);
        }
    }
    auto emit_named_local_nullary() {
        slots_=1;
        const auto result=slot();
        target(result);
        sink_.argument(2,0);
        // A verified, activation-local thunk table gives this slot its nullary
        // dynamic-call behavior; no new instruction format or global symbol.
        sink_.call(PairThunk::InvokeVerified);
        return sink_.finish(slots_,result,0,1);
    }
    auto emit_named_force_slot() {
        slots_=1;
        const auto force=slot();
        target(force);
        sink_.call(PairThunk::TailGuard);
        const auto raw=slot();
        target(raw);
        sink_.argument(2,0);
        sink_.call(PairThunk::GuardedRawSlot);
        const auto result=slot();
        target(result);
        sink_.argument(2,force);
        sink_.argument(3,raw);
        sink_.call(PairThunk::InvokeVerifiedArgs);
        return sink_.finish(slots_,result,0,1);
    }
    auto emit_named_map_dynamic() {
        slots_=2;
        const auto map=slot();
        target(map);
        sink_.call(PairThunk::CaptureVerifiedArgs);
        const auto result=slot();
        target(result);
        sink_.argument(2,map);
        sink_.call(PairThunk::InvokeVerifiedArgs);
        return sink_.finish(slots_,result,0,2);
    }
    auto emit_named_map_car() {
        slots_=1;
        const auto map=slot();
        target(map);
        sink_.call(PairThunk::CaptureVerifiedArgs);
        const auto callback=slot();
        target(callback);
        sink_.call(PairThunk::TailGuard);
        const auto result=slot();
        target(result);
        sink_.argument(2,map);
        sink_.argument(3,callback);
        sink_.call(PairThunk::InvokeVerifiedArgs);
        return sink_.finish(slots_,result,0,1);
    }
    auto emit_named_lexical_car() {
        slots_=1;
        const auto callback=slot();
        target(callback);
        sink_.call(PairThunk::TailGuard);
        const auto result=slot();
        target(result);
        sink_.argument(2,callback);
        sink_.call(PairThunk::InvokeVerified);
        return sink_.finish(slots_,result,0,1);
    }
    auto emit_named_map_list_pair() {
        slots_=2;
        const auto result=slot();
        target(result);
        sink_.argument(2,0);
        sink_.argument(3,1);
        sink_.call(PairThunk::MapListPair);
        return sink_.finish(slots_,result,0,2);
    }
    auto emit_named_quoted_tail(const NamedQuotedTail& plan) {
        slots_=plan.arity;
        const auto quoted=slot(); // Seeded by the verified callable's site owner.
        const auto result=slot();
        target(result);
        sink_.argument(2,quoted);
        sink_.call(PairThunk::Cdr);
        return sink_.finish(slots_,result,native_pair::mask(plan.binding),plan.arity);
    }
    auto emit_text_length(std::int64_t count) {
        const auto result=slot();
        sink_.text_length(count,result);
        return sink_.finish(slots_,result,0,0);
    }
    auto emit_quoted_at(std::int64_t value) {
        const auto result=slot();
        sink_.quoted_at(value,result);
        return sink_.finish(slots_,result,0,0);
    }
    auto emit_text_codepoint_length(std::int64_t count) {
        const auto result=slot();
        sink_.text_codepoint_length(count,result);
        return sink_.finish(slots_,result,0,0);
    }
    auto emit_unicode_conversion(const UnicodeConversion& plan) {
        const auto result=slot();
        sink_.unicode_conversion(plan,result);
        return sink_.finish(slots_,result,0,0);
    }
    auto emit_text_slice(const LiteralTextSlice& slice) {
        const auto result=slot();
        sink_.text_slice(slice,result);
        return sink_.finish(slots_,result,0,0);
    }
    auto emit_unicode_literal(const UnicodeLiteral& plan) {
        const auto result=slot();
        sink_.unicode_literal(plan,result);
        return sink_.finish(slots_,result,0,0);
    }
    auto emit_text_plus(const std::string& bytes) {
        const auto result=slot();
        sink_.text_plus(bytes,result);
        return sink_.finish(slots_,result,0,0);
    }
    auto emit_literal_array_size(std::int64_t value) {
        const auto result=slot();
        sink_.literal_array_size(value,result);
        return sink_.finish(slots_,result,0,0);
    }
    auto emit_sequence_projection(const LiteralSequenceProjection& plan) {
        using native_pair::SequenceProjection;
        const auto result=slot();
        if (plan.operation!=SequenceProjection::List) {
            const auto value=plan.operation==SequenceProjection::Size ? static_cast<std::int64_t>(plan.values.size()) : 0;
            sink_.sequence_projection(plan,value,result);
            return sink_.finish(slots_,result,0,0);
        }
        // The intermediate collection never escapes; construct a fresh spine directly.
        sink_.sequence_projection(plan,std::get<std::int64_t>(plan.values.front().data),result);
        std::string indices(1,static_cast<char>(result));
        for (auto it=std::next(plan.values.begin()); it!=plan.values.end(); ++it)
            indices.push_back(static_cast<char>(literal(*it)));
        const auto list=indexed(PairThunk::List,indices);
        return sink_.finish(slots_,list,0,0);
    }
    auto emit_literal_circular(const LiteralCircular& plan) {
        const auto first=slot();
        if (plan.outer!=native_pair::CircularCall::ToList) {
            const auto* flag=std::get_if<bool>(&plan.result.data);
            sink_.literal_circular(plan,flag ? *flag : std::get<std::int64_t>(plan.result.data),false,first);
            return sink_.finish(slots_,first,0,0);
        }
        const auto values=list(plan.result);
        sink_.literal_circular(plan,values.empty() ? 0 : std::get<std::int64_t>(values.front().data),values.empty(),first);
        if (values.empty()) return sink_.finish(slots_,first,0,0);
        std::string indices(1,static_cast<char>(first));
        indices.reserve(values.size());
        for (auto element=std::next(values.begin());element!=values.end();++element)
            indices.push_back(static_cast<char>(literal(*element)));
        const auto result=indexed(PairThunk::List,indices);
        return sink_.finish(slots_,result,0,0);
    }
    auto emit_literal_tuple(const LiteralTuplePlan& plan) {
        using native_pair::LiteralTuple;
        const bool scalar=plan.operation==LiteralTuple::Size || plan.operation==LiteralTuple::Predicate;
        const auto first=slot();
        const auto value=scalar ? static_cast<std::int64_t>(plan.values.size())
            : plan.values.empty() ? std::int64_t{0} : std::get<std::int64_t>(plan.values.front().data);
        sink_.literal_tuple(plan.operation,value,!scalar && plan.values.empty(),first);
        if (scalar || plan.values.empty()) return sink_.finish(slots_,first,0,0);
        std::string indices(1,static_cast<char>(first));
        indices.reserve(plan.values.size());
        for (auto element=std::next(plan.values.begin());element!=plan.values.end();++element)
            indices.push_back(static_cast<char>(literal(*element)));
        const auto result=indexed(PairThunk::List,indices);
        return sink_.finish(slots_,result,0,0);
    }
    auto emit_literal_deque(const LiteralDeque& plan) {
        if (plan.outer==native_pair::DequeCall::ToList) {
            sink_.require_deque_calls(plan);
            return emit_literal_list(plan.values);
        }
        const auto result=slot();
        sink_.deque_scalar(plan,result);
        return sink_.finish(slots_,result,0,0);
    }
    auto emit_literal_queue(const LiteralQueue& plan) {
        using native_pair::QueueOperation;
        auto result=slot();
        if (plan.operation==QueueOperation::ToList && !plan.values.empty()) {
            // Validate both live operations while materializing the first result cell's scalar.
            sink_.literal_queue(plan,result,1,std::get<std::int64_t>(plan.values.front().data));
            std::string indices;
            indices.reserve(plan.values.size());
            indices.push_back(static_cast<char>(result));
            for (auto v=plan.values.begin()+1;v!=plan.values.end();++v)
                indices.push_back(static_cast<char>(literal(*v)));
            result=indexed(PairThunk::List,indices);
        } else {
            switch (plan.operation) {
                case QueueOperation::ToList: sink_.literal_queue(plan,result,0,0); break;
                case QueueOperation::Predicate: sink_.literal_queue(plan,result,2,1); break;
                case QueueOperation::Empty: sink_.literal_queue(plan,result,2,plan.values.empty()); break;
                case QueueOperation::Size: sink_.literal_queue(plan,result,1,plan.values.size()); break;
                default: throw Error("invalid standalone native queue operation");
            }
        }
        return sink_.finish(slots_,result,0,0);
    }
    unsigned emit_fresh_tree(const Value& tree) {
        const auto emit=[&](auto&& self,const Value& value)->unsigned {
            if (const auto* pair=std::get_if<Pair>(&value.data)) {
                const auto head=self(self,(*pair)->head);
                const auto tail=self(self,(*pair)->tail);
                const auto result=slot();
                target(result);
                sink_.argument(2,head);
                sink_.argument(3,tail);
                sink_.call(PairThunk::Cons);
                return result;
            }
            return literal(value);
        };
        return emit(emit,tree);
    }
    auto emit_sorted_dictionary(const LiteralSortedDictionary& plan) {
        sink_.require_sorted_dictionary(plan.bindings);
        const auto result=emit_fresh_tree(plan.result);
        return sink_.finish(slots_,result,0,0);
    }
    auto emit_literal_heap(const LiteralHeapPlan& plan) {
        sink_.require_literal_heap(plan.required);
        const auto result=emit_fresh_tree(plan.result);
        return sink_.finish(slots_,result,0,0);
    }
    auto emit_literal_trie(const LiteralTriePlan& plan) {
        sink_.require_literal_trie(plan.required);
        const auto result=emit_fresh_tree(plan.result);
        return sink_.finish(slots_,result,0,0);
    }
    auto emit_graph(const LiteralGraph& plan) {
        sink_.require_graph(plan.required);
        const auto result=emit_fresh_tree(plan.result);
        return sink_.finish(slots_,result,0,0);
    }
    auto emit_literal_stack(const LiteralStack& plan) {
        using native_pair::StackBinding;
        const auto first=slot();
        if (plan.outer!=StackBinding::ToList || plan.values.empty()) {
            sink_.literal_stack(plan,static_cast<std::int64_t>(plan.values.size()),first);
            return sink_.finish(slots_,first,0,0);
        }
        sink_.literal_stack(plan,std::get<std::int64_t>(plan.values.front().data),first);
        std::string indices(1,static_cast<char>(first));
        indices.reserve(plan.values.size());
        for (auto it=std::next(plan.values.begin());it!=plan.values.end();++it)
            indices.push_back(static_cast<char>(literal(*it)));
        const auto result=indexed(PairThunk::List,indices);
        return sink_.finish(slots_,result,0,0);
    }
    auto emit_text_search(const LiteralTextSearch& plan) {
        const auto result=slot();
        sink_.text_search(plan,result);
        return sink_.finish(slots_,result,0,0);
    }
    auto emit_literal_array_ref(std::int64_t value) {
        const auto result=slot();
        sink_.literal_array_ref(value,result);
        return sink_.finish(slots_,result,0,0);
    }
    auto emit_literal_array_empty(bool value) {
        const auto result=slot();
        sink_.literal_array_empty(value,result);
        return sink_.finish(slots_,result,0,0);
    }
    auto emit_sequence_empty(const SequenceEmpty& plan) {
        const auto result=slot();
        sink_.sequence_empty(plan,result);
        return sink_.finish(slots_,result,0,0);
    }
    auto emit_indexed_literal(const IndexedLiteralPlan& plan) {
        const auto first=slot();
        sink_.indexed_literal(plan,first);
        if (native_pair::literal_indexed_is_scalar(plan.operation) || plan.values.empty())
            return sink_.finish(slots_,first,0,0);
        std::string indices(1,static_cast<char>(first));
        indices.reserve(plan.values.size());
        for (auto element=std::next(plan.values.begin());element!=plan.values.end();++element)
            indices.push_back(static_cast<char>(literal(*element)));
        const auto result=indexed(PairThunk::List,indices);
        return sink_.finish(slots_,result,0,0);
    }
    auto emit_linear(const LinearPlan& plan) {
        using native_pair::LinearOperation;
        auto result=slot();
        if (plan.list_result && !plan.values.empty()) {
            sink_.linear(plan,result,1,std::get<std::int64_t>(plan.values.front().data));
            std::string indices;
            indices.reserve(plan.values.size());
            indices.push_back(static_cast<char>(result));
            for (auto v=plan.values.begin()+1;v!=plan.values.end();++v)
                indices.push_back(static_cast<char>(literal(*v)));
            result=indexed(PairThunk::List,indices);
        } else if (plan.list_result) sink_.linear(plan,result,0,0);
        else if (plan.operation==LinearOperation::StackEmpty)
            sink_.linear(plan,result,2,plan.values.empty());
        else if (plan.operation==LinearOperation::CollectionPredicate)
            sink_.linear(plan,result,2,1);
        else if (plan.operation==LinearOperation::VectorLength)
            sink_.linear(plan,result,1,static_cast<std::int64_t>(plan.values.size()));
        else {
            const auto& value=plan.operation==LinearOperation::QueuePeek ? plan.values.front() : plan.values.back();
            sink_.linear(plan,result,1,std::get<std::int64_t>(value.data));
        }
        return sink_.finish(slots_,result,0,0);
    }
    auto emit_literal_dictionary(const LiteralDictionary& plan) {
        const auto gate=slot();
        sink_.literal_dictionary(plan.dependencies,gate);
        const auto build=[&](const Value& value,const auto& self) -> unsigned {
            if (!std::holds_alternative<Pair>(value.data)) return literal(value);
            const auto a=self(car(value),self), b=self(cdr(value),self);
            const auto dst=slot();
            target(dst);
            sink_.argument(2,a);
            sink_.argument(3,b);
            sink_.call(PairThunk::Cons);
            return dst;
        };
        const auto result=std::holds_alternative<Nil>(plan.result.data) ? gate : build(plan.result,build);
        return sink_.finish(slots_,result,0,0);
    }
    auto emit_literal_doubly_list(const LiteralDoublyList& plan) {
        const auto result=slot();
        if (plan.outer!=native_pair::DoublyListCall::ToList) {
            const auto* predicate=std::get_if<bool>(&plan.result.data);
            sink_.literal_doubly_list(plan,predicate ? *predicate : std::get<std::int64_t>(plan.result.data),false,result);
            return sink_.finish(slots_,result,0,0);
        }
        const auto values=list(plan.result);
        if (values.empty()) {
            sink_.literal_doubly_list(plan,0,true,result);
            return sink_.finish(slots_,result,0,0);
        }
        // The intermediate linked collection never escapes. Build an observable fresh spine.
        sink_.literal_doubly_list(plan,std::get<std::int64_t>(values.front().data),false,result);
        std::string indices(1,static_cast<char>(result));
        for (auto it=std::next(values.begin()); it!=values.end(); ++it)
            indices.push_back(static_cast<char>(literal(*it)));
        const auto output=indexed(PairThunk::List,indices);
        return sink_.finish(slots_,output,0,0);
    }
    auto emit_sorted_set(const SortedSetPlan& plan) {
        using Op=native_pair::SortedSetOperation;
        auto result=slot();
        if (plan.projection==Op::ToList && !plan.values.empty()) {
            sink_.sorted_set(plan,result,1,std::get<std::int64_t>(plan.values.front().data));
            std::string indices;
            indices.reserve(plan.values.size());
            indices.push_back(static_cast<char>(result));
            for (auto v=plan.values.begin()+1;v!=plan.values.end();++v)
                indices.push_back(static_cast<char>(literal(*v)));
            result=indexed(PairThunk::List,indices);
        } else if (plan.projection==Op::ToList) sink_.sorted_set(plan,result,0,0);
        else if (const auto* boolean=std::get_if<bool>(&plan.values.front().data))
            sink_.sorted_set(plan,result,2,*boolean);
        else sink_.sorted_set(plan,result,1,std::get<std::int64_t>(plan.values.front().data));
        return sink_.finish(slots_,result,0,0);
    }
    auto emit_text_line(const TextLinePlan& plan) {
        const auto result=slot();
        sink_.text_line(plan,result);
        return sink_.finish(slots_,result,0,0);
    }
    auto emit_layout_scalar(const LayoutScalarPlan& plan) {
        const auto result=slot();
        sink_.layout_scalar(plan,result);
        return sink_.finish(slots_,result,0,0);
    }
    auto emit_ordinary_set(const OrdinarySetPlan& plan) {
        const auto result=slot();
        if (plan.result.empty()) {
            sink_.ordinary_set(plan,0,true,result);
            return sink_.finish(slots_,result,0,0);
        }
        const auto& value=plan.result.front();
        const auto* predicate=std::get_if<bool>(&value.data);
        sink_.ordinary_set(plan,predicate ? *predicate : std::get<std::int64_t>(value.data),false,result);
        if (plan.outer!=native_pair::OrdinarySetCall::ToList) return sink_.finish(slots_,result,0,0);
        const auto output=indexed(PairThunk::List,std::string(1,static_cast<char>(result)));
        return sink_.finish(slots_,output,0,0);
    }
    auto emit_literal_array_list(const LiteralArrayList& plan) {
        const auto first=slot();
        if (plan.outer!=native_pair::ArrayListCall::ToList || plan.values.empty()) {
            sink_.literal_array_list(plan,plan.scalar,first);
            return sink_.finish(slots_,first,0,0);
        }
        sink_.literal_array_list(plan,std::get<std::int64_t>(plan.values.front().data),first);
        std::string indices(1,static_cast<char>(first));
        indices.reserve(plan.values.size());
        for (auto it=std::next(plan.values.begin());it!=plan.values.end();++it)
            indices.push_back(static_cast<char>(literal(*it)));
        const auto result=indexed(PairThunk::List,indices);
        return sink_.finish(slots_,result,0,0);
    }
    auto emit_scoped_array_list(const ScopedArrayList& plan) {
        using native_pair::ArrayListCall;
        const auto call=[&](ArrayListCall operation,const List& args,std::optional<unsigned> local=std::nullopt) {
            std::string indices;
            indices.reserve(args.size()+local.has_value());
            if (local) indices.push_back(static_cast<char>(*local));
            for (const auto& value:args) indices.push_back(static_cast<char>(literal(value)));
            const auto result=slot();
            sink_.scoped_array_list_call(operation,indices,result);
            return result;
        };
        const auto local=call(ArrayListCall::Make,plan.values);
        const auto changed=call(plan.mutation,plan.mutation_args,local);
        const auto result=plan.projection==ArrayListCall::Pop ? changed : call(plan.projection,plan.projection_args,local);
        return sink_.finish(slots_,result,0,0);
    }
    auto emit_literal_sequence(const LiteralSequence& plan) {
        const auto first=slot();
        if (plan.values.empty()) {
            sink_.literal_sequence(plan,0,first);
            return sink_.finish(slots_,first,0,0);
        }
        sink_.literal_sequence(plan,std::get<std::int64_t>(plan.values.front().data),first);
        if (plan.call==native_pair::LiteralSequenceCall::Reduce) return sink_.finish(slots_,first,0,0);
        std::string indices(1,static_cast<char>(first));
        for (auto i=1u;i<plan.values.size();++i)
            indices.push_back(static_cast<char>(literal(plan.values[i])));
        const auto result=indexed(PairThunk::List,indices);
        return sink_.finish(slots_,result,0,0);
    }
    auto emit_headless_canvas(const HeadlessCanvasPlan& plan) {
        const auto emit=[&](auto&& self,const HeadlessCanvasPlan& node)->unsigned {
            if (node.operation==native_pair::HeadlessCanvas::Count) return literal(node.operand);
            std::string slots;
            slots.reserve(node.children.size());
            for (const auto& operand:node.children) slots.push_back(static_cast<char>(self(self,operand)));
            const auto result=slot();
            sink_.headless_canvas(node.operation,slots,result);
            return result;
        };
        const auto result=emit(emit,plan);
        return sink_.finish(slots_,result,0,0);
    }
    auto emit_condition(const ConditionPlan& plan) {
        sink_.require_conditions(plan.bindings);
        auto emit=[&](auto& self,const ConditionExpression& node)->unsigned {
            if (!node.call) return literal(node.literal);
            std::string operands;
            for (const auto& operand:node.arguments)
                operands.push_back(static_cast<char>(self(self,operand)));
            const auto result=slot();
            sink_.condition_call(*node.call,operands,result);
            return result;
        };
        const auto result=emit(emit,plan.expression);
        if (!plan.list_projection) return sink_.finish(slots_,result,0,0);
        const auto test=slot();
        sink_.guarded_is_list(test,result);
        return sink_.finish(slots_,test,0,0);
    }
    auto emit_literal_shared_lazy_read(const LiteralSharedLazyRead& plan) {
        const auto input=literal(plan.value);
        const auto array=slot();
        sink_.literal_shared_lazy_create(input,array);
        const auto result=slot();
        sink_.literal_shared_lazy_read(array,plan.index,result);
        return sink_.finish(slots_,result,0,0);
    }
    auto emit_literal_meta(const LiteralMetaPlan& plan) {
        const auto result=slot();
        sink_.literal_meta(plan,result);
        return sink_.finish(slots_,result,0,0);
    }
    auto emit_literal_compile_time(std::int64_t value) {
        const auto result=slot();
        sink_.literal_compile_time(value,result);
        return sink_.finish(slots_,result,0,0);
    }
    unsigned emit_object_primitive(native_pair::ObjectCall call,std::initializer_list<unsigned> args) {
        std::string indices;
        for (auto arg:args) indices.push_back(static_cast<char>(arg));
        const auto result=slot();
        sink_.object_call(call,indices,result);
        return result;
    }
    unsigned emit_root_class(const Symbol& id,const List& slot_names,bool define) {
        using Call=native_pair::ObjectCall;
        const auto name=literal(id);
        const auto parent=literal(Nil{});
        std::string slots;
        for (const auto& member:slot_names) slots.push_back(static_cast<char>(literal(member)));
        const auto members=slots.empty()?literal(Nil{}):indexed(PairThunk::List,slots);
        const auto type=emit_object_primitive(Call::Class,{name,parent,members});
        if (define) {
            const auto registered=slot();
            sink_.top_level_binding("define_top_level",registered,id.name(),type);
        }
        return type;
    }
    auto emit_object_slot(const ObjectSlotPlan& plan) {
        using Call=native_pair::ObjectCall;
        const auto code=[](Call call) { return static_cast<char>(call); };
        sink_.require_class_definition();
        sink_.require_object_calls(std::string(1,code(Call::Class)));
        emit_root_class(plan.name,plan.slots,true);
        if (plan.write) {
            sink_.require_object_let();
            sink_.require_object_calls(std::string(1,code(Call::New)));
        } else sink_.require_object_calls(std::string{code(plan.read),code(Call::New)});
        const auto type=slot();
        sink_.top_level_binding("lookup_top_level",type,plan.name.name());
        const auto object=emit_object_primitive(Call::New,{type,literal(plan.initializer)});
        const auto key=literal(plan.key);
        if (plan.write) {
            sink_.require_object_calls(std::string(1,code(*plan.write)));
            emit_object_primitive(*plan.write,{object,key,literal(*plan.written)});
            sink_.require_object_calls(std::string(1,code(plan.read)));
        }
        const auto value=emit_object_primitive(plan.read,{object,key});
        return sink_.finish(slots_,value,0,0);
    }
    auto emit_class(const ClassPlan& plan) {
        using Call=native_pair::ObjectCall;
        const auto code=[](Call call) { return static_cast<char>(call); };
        if (plan.define) {
            sink_.require_class_definition();
            sink_.require_object_calls(std::string(1,code(Call::Class)));
        } else {
            sink_.require_object_calls(std::string{code(plan.result),code(Call::Class)});
        }
        const auto type=emit_root_class(plan.name,plan.slots,plan.define);
        if (plan.define) {
            std::string calls(1,code(plan.result));
            if (plan.result==Call::Identity) calls.push_back(code(Call::Of));
            if (plan.result!=Call::ClassPredicate) calls.push_back(code(Call::New));
            sink_.require_object_calls(calls);
        }
        unsigned result;
        if (plan.result==Call::ClassPredicate || plan.result==Call::Info) {
            result=emit_object_primitive(plan.result,{type});
        } else {
            const auto object=plan.initializer?emit_object_primitive(Call::New,{type,literal(*plan.initializer)}):emit_object_primitive(Call::New,{type});
            if (plan.result==Call::ObjectPredicate) result=emit_object_primitive(plan.result,{object});
            else if (plan.result==Call::Instance) result=emit_object_primitive(plan.result,{object,type});
            else {
                const auto actual=emit_object_primitive(Call::Of,{object});
                result=emit_object_primitive(Call::Identity,{type,actual});
            }
        }
        return sink_.finish(slots_,result,0,0);
    }
    auto emit_protected(const ProtectedPlan& plan) {
        std::optional<unsigned> local;
        if (plan.initial) local=literal(*plan.initial);
        const auto result=slot();
        sink_.protected_region(result,plan.attach_cause);
        sink_.protected_section("body");
        copy(result,literal(plan.body));
        sink_.protected_return();
        sink_.protected_section("cleanup");
        for (const auto& operation:plan.cleanup) {
            const auto value=literal(operation);
            if (local) copy(*local,value);
        }
        sink_.protected_return();
        sink_.protected_done();
        return sink_.finish(slots_,local.value_or(result),0,0);
    }
    auto emit_keep_original() {
        const auto result=slot();
        sink_.keep_original(result);
        return sink_.finish(slots_,result,0,0);
    }
    auto emit_fresh_sync(const FreshSyncPlan& plan) {
        const auto capacity=literal(plan.capacity);
        const auto object=slot();
        sink_.fresh_sync_call(plan.constructor,object,capacity);
        unsigned result=object;
        for (const auto& [operation,argument]:plan.calls) {
            std::optional<unsigned> operand;
            if (argument) operand=literal(*argument);
            result=slot();
            sink_.fresh_sync_call(operation,result,object,operand);
        }
        if (plan.tail) result=literal(*plan.tail);
        return sink_.finish(slots_,result,0,0);
    }
    auto emit_parallel_arithmetic(const ParallelArithmeticPlan& plan) {
        const auto result=slot();
        sink_.native_parallel_arithmetic(plan,result);
        return sink_.finish(slots_,result,0,0);
    }
    auto emit_runtime_observation(const ObservationPlan& plan) {
        using namespace native_pair;
        const auto call=[&](std::string_view args,unsigned deps) {
            const auto result=slot();
            sink_.runtime_observation(plan.operation,args,result,deps);
            return result;
        };
        const auto unary=[&](PairThunk op,unsigned argument) {
            const auto result=slot();
            target(result);
            sink_.argument(2,argument);
            sink_.call(op);
            return result;
        };
        const auto binary=[&](PairThunk op,unsigned a,unsigned b) {
            const auto result=slot();
            target(result);
            sink_.argument(2,a);
            sink_.argument(3,b);
            sink_.call(op);
            return result;
        };
        unsigned result=0;
        switch(plan.operation) {
        case RuntimeObservation::GraphicsCapabilities: {
            const auto list_slot=call({},mask(Primitive::Car)|mask(Primitive::IdentityEqual));
            const auto first=unary(PairThunk::Car,list_slot);
            result=binary(PairThunk::IdentityEqual,first,literal(plan.result));
            break;
        }
        case RuntimeObservation::ValueSize:
            result=unary(PairThunk::IsInteger,call({},mask(Primitive::IsInteger)));
            break;
        case RuntimeObservation::StackTrace:
            result=unary(PairThunk::IsList,call({},mask(Primitive::IsList)));
            break;
        case RuntimeObservation::Print:
        case RuntimeObservation::ReadTextFile:
            result=call(std::string(1,static_cast<char>(literal(plan.operands[0]))),0);
            break;
        case RuntimeObservation::AssertEqual: {
            std::string args(1,static_cast<char>(literal(plan.operands[0])));
            unsigned value=literal(plan.operands[1]), deps=0;
            if(plan.operands.size()==3) {
                value=binary(PairThunk::Add,value,literal(plan.operands[2]));
                deps=mask(Primitive::Add);
            }
            args.push_back(static_cast<char>(value));
            (void)call(args,deps);
            result=literal(plan.result);
            break;
        }
        default: throw Error("invalid native runtime observation");
        }
        return sink_.finish(slots_,result,0,0);
    }
    auto emit_context_observation(native_pair::ContextCall call) {
        const auto result=slot();
        sink_.context_observation(call,result);
        return sink_.finish(slots_,result,0,0);
    }
    auto emit_scoped_random(const ScopedRandom& plan) {
        const auto result=slot();
        sink_.scoped_random(plan,result);
        return sink_.finish(slots_,result,0,0);
    }
    auto emit_native_module_call(const Value& request) {
        const auto result=slot();
        sink_.native_module_call(repr(request),result);
        return sink_.finish(slots_,result,0,0);
    }
    auto emit_load_source(const Text& name) {
        const auto result=slot();
        sink_.load_source(*name.storage,result);
        return sink_.finish(slots_,result,0,0);
    }
    auto emit_native_ir_projection(const NativeIrProjection& plan) {
        const auto result=slot();
        sink_.native_ir_projection(plan,result);
        return sink_.finish(slots_,result,0,0);
    }
    auto emit_runtime_metadata(const RuntimeMetadataPlan& plan) {
        const auto result=slot();
        sink_.runtime_metadata(plan,result);
        return sink_.finish(slots_,result,0,0);
    }
    auto emit_function_inspection(const FunctionInspectionPlan& plan) {
        const auto result=slot();
        sink_.function_inspection(plan,result);
        return sink_.finish(slots_,result,0,0);
    }
    auto emit_literal_eval_add(const LiteralEvalAdd& plan) {
        const auto result=slot();
        sink_.literal_eval_add(plan,result);
        return sink_.finish(slots_,result,0,0);
    }
    auto emit_local_event(const LocalEventPlan& plan) {
        const auto result=slot();
        sink_.native_local_event(plan,result);
        return sink_.finish(slots_,result,0,0);
    }
    auto emit_syntax_scope(const SyntaxScopePlan& plan) {
        const auto materialize=[&](auto& self,const Value& datum)->unsigned {
            const auto* pair=std::get_if<Pair>(&datum.data);
            if (!pair) return literal(datum);
            const auto head=self(self,(*pair)->head);
            const auto tail=self(self,(*pair)->tail);
            const auto result=slot();
            target(result);
            sink_.argument(2,head);
            sink_.argument(3,tail);
            sink_.call(PairThunk::Cons);
            return result;
        };
        const auto context=materialize(materialize,plan.datum);
        const auto result=slot();
        sink_.syntax_scope(result,context);
        copy(result,literal(plan.body));
        sink_.syntax_scope_done();
        return sink_.finish(slots_,result,0,0);
    }
    auto emit_owned_literal(const OwnedLiteralPlan& plan) {
        (void)slot(); // Source site slot is supplied by the owning loader.
        const auto result=slot();
        sink_.owned_literal(plan,result);
        return sink_.finish(slots_,result,plan.dependency,0);
    }
    auto emit_virtual_timer_callback(const VirtualTimerCallbackPlan& plan) {
        const auto result=slot();
        sink_.native_virtual_timer(plan,result);
        return sink_.finish(slots_,result,0,0);
    }
    auto emit_defsymbol_origin(std::string_view bytes) {
        const auto result=slot();
        sink_.defsymbol_origin(bytes,result);
        return sink_.finish(slots_,result,0,0);
    }
    auto emit_compiler_macro_origin(std::string_view bytes) {
        const auto result=slot();
        sink_.compiler_macro_origin(bytes,result);
        return sink_.finish(slots_,result,0,0);
    }
    auto emit_setter_origin(std::string_view bytes) {
        const auto result=slot();
        sink_.setter_origin(bytes,result);
        return sink_.finish(slots_,result,0,0);
    }
    auto emit_lazy_builder_origin(std::string_view origin) {
        const auto form=list(native_pair::materialize_literal_lazy_builder_form(origin));
        const auto declaration=list(list(form[1]).front());
        const auto make=list(declaration[1]);
        const auto fn=list(make[2]);
        const auto artifact=laxis::native::make_pair_file_artifact(repr(List{
            Symbol{"defn"},Symbol{"%owned-lazy-transform"},fn[1],fn[2]}));
        const auto result=slot();
        sink_.native_lazy_builder(origin,
            std::string_view(reinterpret_cast<const char*>(artifact.data()),artifact.size()),result);
        return sink_.finish(slots_,result,0,0);
    }
    auto emit_phase_module_origin(std::string_view origin) {
        const auto form=list(native_pair::materialize_literal_phase_module_form(origin));
        const auto declaration=list(form[1]);
        const auto runtime=list(declaration[3]);
        const auto artifact=laxis::native::make_pair_file_artifact(repr(runtime[2]));
        const auto result=slot();
        sink_.native_phase_module(origin,
            std::string_view(reinterpret_cast<const char*>(artifact.data()),artifact.size()),result);
        return sink_.finish(slots_,result,0,0);
    }
    auto emit_operative_origin(std::string_view bytes) {
        const auto result=slot();
        sink_.operative_origin(bytes,result);
        return sink_.finish(slots_,result,0,0);
    }
    auto emit_reader_dispatch_origin(std::string_view bytes) {
        const auto result=slot();
        sink_.reader_dispatch_origin(bytes,result);
        return sink_.finish(slots_,result,0,0);
    }
    auto emit_handler_restart_origin(std::string_view bytes) {
        const auto result=slot();
        sink_.handler_restart_origin(bytes,result);
        return sink_.finish(slots_,result,0,0);
    }
    auto emit_syntax_quote_origin(std::string_view bytes) {
        const auto result=slot();
        sink_.syntax_quote_origin(bytes,result);
        return sink_.finish(slots_,result,0,0);
    }
    auto emit_macroexpand_origin(std::string_view bytes) {
        const auto result=slot();
        sink_.macroexpand_origin(bytes,result);
        return sink_.finish(slots_,result,0,0);
    }
    auto emit_warning_signal(const WarningSignalPlan& plan) {
        const auto result=slot();
        sink_.native_warning_signal(plan,result);
        return sink_.finish(slots_,result,0,0);
    }
    auto emit_throw_catch_origin(std::string_view bytes) {
        const auto result=slot();
        sink_.throw_catch_origin(bytes,result);
        return sink_.finish(slots_,result,0,0);
    }
    auto emit_macro_inspect_origin(std::string_view bytes) {
        const auto result=slot();
        sink_.macro_inspect_origin(bytes,result);
        return sink_.finish(slots_,result,0,0);
    }
    auto emit_active_macro_origin(std::string_view bytes) {
        const auto result=slot();
        sink_.active_macro_origin(bytes,result);
        return sink_.finish(slots_,result,0,0);
    }
    auto emit_raw_macro_origin(std::string_view bytes) {
        const auto result=slot();
        sink_.raw_macro_origin(bytes,result);
        return sink_.finish(slots_,result,0,0);
    }
    auto emit_macro_add_origin(std::string_view bytes) {
        const auto result=slot();
        sink_.macro_add_origin(bytes,result);
        return sink_.finish(slots_,result,0,0);
    }
    auto emit_variadic_macro(native_pair::VariadicMacroPayload plan) {
        const auto first=slot();
        if (!plan.as_list) {
            sink_.prepare_variadic_macro(plan.bytes,first,native_pair::variadic_scalar_result_slot);
            return sink_.finish(slots_,first,0,0);
        }
        const auto second=slot();
        sink_.prepare_variadic_macro(plan.bytes,first,second);
        const auto result=indexed(PairThunk::List,std::string{static_cast<char>(first),static_cast<char>(second)});
        return sink_.finish(slots_,result,0,0);
    }
    auto emit_restart_inspect_origin(std::string_view bytes) {
        const auto result=slot();
        sink_.restart_inspect_origin(bytes,result);
        return sink_.finish(slots_,result,0,0);
    }
    auto emit_restart_transfer_origin(std::string_view bytes) {
        const auto result=slot();
        sink_.restart_transfer_origin(bytes,result);
        return sink_.finish(slots_,result,0,0);
    }
    auto emit_forwarded_add(const ForwardedAdd& plan) {
        const auto result=slot();
        sink_.forwarded_add(plan,result);
        return sink_.finish(slots_,result,native_pair::mask(Primitive::Add),0);
    }
    auto emit_quoted_i64(const QuotedI64& plan) {
        const auto result=slot();
        sink_.quoted_i64(plan,result);
        return sink_.finish(slots_,result,plan.dependencies,0);
    }
    auto emit_unit_predicate(bool result) {
        const auto dst=slot();
        sink_.unit_predicate(dst,result);
        return sink_.finish(slots_,dst,0,0);
    }
    template<bool GuardInCode=true>
    auto emit_type_of(const std::string& type_name, std::optional<unsigned> arity=std::nullopt) {
        slots_=arity.value_or(0);
        if (arity) slot(); // Keep the unevaluated constant operand's source site.
        if constexpr (!GuardInCode) {
            // The verified artifact activation checks the binding before entry.
            const auto result=literal(Symbol{type_name});
            return sink_.finish(slots_,result,0,*arity);
        } else {
            const auto result=slot();
            // Textual assembly can run outside the verified loader.
            sink_.top_level_binding("guarded_type_symbol",result,type_name);
            return sink_.finish(slots_,result,0,arity.value_or(0));
        }
    }
    auto emit_let_values(const ScopedValues& plan) {
        auto required=required_primitives(plan.body);
        for (const auto& initializer:plan.initializers) required |= required_primitives(initializer);
        sink_.require_values(required);
        for (const auto& initializer:plan.initializers)
            scoped_arguments_.push_back(expression(initializer));
        const auto result=expression(plan.body);
        return sink_.finish(slots_,result,dependencies_,0);
    }
    auto emit_named_call(const TopLevelFunctionCall& call) {
        const auto fn=slot();
        sink_.top_level_binding("activate_top_level",fn,call.artifact);
        const auto value=literal(call.argument);
        const auto result=slot();
        target(result);
        sink_.argument(2,fn);
        sink_.argument(3,value);
        sink_.named_call();
        return sink_.finish(slots_,result,0,0);
    }
    auto emit_splicing(const UnquoteTemplate& plan) {
        static_assert(managed_slot_limit <= native_pair::template_splice_flag);
        std::string indices;
        indices.reserve(plan.elements.size());
        for (std::size_t i=0;i<plan.elements.size();++i) {
            const auto part=expression(plan.elements[i]);
            indices.push_back(static_cast<char>(part | (plan.spliced[i] ? native_pair::template_splice_flag : 0)));
        }
        const auto result=slot();
        target(result);
        sink_.data(indices);
        sink_.argument(3,indices.size());
        sink_.template_list();
        return sink_.finish(slots_,result,dependencies_,0);
    }
    auto emit_assignment(const TopLevelAssignment& assignment) {
        const auto initial=literal(assignment.definition.literal);
        const auto result=slot();
        const auto& name=assignment.definition.name.name();
        sink_.top_level_binding("define_top_level",result,name,initial);
        const auto updated=literal(assignment.literal);
        sink_.top_level_binding("assign_top_level",result,name,updated);
        sink_.top_level_binding("lookup_top_level",result,name);
        return sink_.finish(slots_,result,0,0);
    }
    auto emit_local_assignment(const Value& initializer,const Value& rhs,const Value& result,unsigned arity) {
        slots_=arity;
        const auto initial=expression(initializer);
        const auto local=slot();
        copy(local,initial); // The lexical cell never aliases the argument/initializer slot.
        for (unsigned i=0;i<arity;++i) scoped_arguments_.push_back(i);
        scoped_arguments_.push_back(local);
        copy(local,expression(rhs));
        const auto out=expression(result);
        return sink_.finish(slots_,out,dependencies_,arity);
    }
    auto emit(const Value& input,unsigned arity) {
        slots_=arity;
        root_arity_=arity;
        if constexpr (std::is_same_v<Sink,PairAssemblySink>) {
            const auto body=list(input);
            if (conditional_lexical_scope<true>(body)) sink_.require_named_let();
            if (body.front()==Value(Symbol{"managed-cond"})) sink_.require_named_cond();
        }
        const auto result=expression(input);
        if (!width(input)) sink_.argument(0,0);
        return sink_.finish(slots_,result,dependencies_,arity);
    }
};

void validate_lexical_raw_slot(const List& code,unsigned& slots,const std::vector<std::string>& params,
                               const ManagedPairOp* shadowed,std::string_view self,bool write=false) {
    const std::string_view name=write ? "raw-set-slot" : "raw-slot";
    if (code.size()!=(write ? 4u : 3u) || self==name || std::find(params.begin(),params.end(),name)!=params.end())
        throw Error("invalid managed native raw slot expression");
    const auto object=list(code[1]), key=list(code[2]);
    if (object.size()!=2 || object.front()!=Value(Symbol{"argument"}) ||
        key.size()!=2 || key.front()!=Value(Symbol{"literal"}) || !std::holds_alternative<Symbol>(key[1].data))
        throw Error("invalid managed native raw slot operands");
    validate_managed_expression(code[1],slots,params,shadowed);
    validate_managed_expression(code[2],slots,params,shadowed);
    if (write) {
        const auto replacement=list(code[3]);
        if (replacement.size()!=2 || (replacement.front()!=Value(Symbol{"argument"}) &&
                replacement.front()!=Value(Symbol{"literal"})))
            throw Error("invalid managed native raw slot replacement");
        validate_managed_expression(code[3],slots,params,shadowed);
    }
    if (++slots>managed_slot_limit) throw Error("managed native slot limit exceeded");
}
void validate_managed_lexical_tree(const Value& source,unsigned& slots,std::vector<std::string> params,
                                   const ManagedPairOp* shadowed,std::string_view self,bool retain_bigints,
                                   unsigned& verified_initializers,bool lexical_at,unsigned depth=0,bool root=true) {
    const auto entry=list(source);
    if (entry.empty()) throw Error("invalid managed native lexical expression");
    const auto scope=entry.front()==Value(Symbol{"let"}) || entry.front()==Value(Symbol{"let-parallel"});
    if (scope) {
        if (entry.size()!=4 || depth>=managed_lexical_depth)
            throw Error("invalid managed native lexical binding");
        const auto multiple=entry.front()==Value(Symbol{"let-parallel"});
        const auto names=multiple ? list(entry[1]) : List{entry[1]};
        const auto initializers=multiple ? list(entry[2]) : List{entry[2]};
        if ((multiple && (names.size()<2 || names.size()>managed_lexical_limit))
            || names.size()!=initializers.size()
            || !std::all_of(names.begin(),names.end(),[](const auto& name) {
                return std::holds_alternative<Symbol>(name.data);
            }) || std::find(params.begin(),params.end(),"let")!=params.end())
            throw Error("invalid managed native lexical binding");
        for (const auto& initializer:initializers) {
            const auto code=list(initializer);
            if (!code.empty() && code.front()==Value(Symbol{"managed-verified-arguments"})) {
                if (++verified_initializers>1 || code.size()<2 || code.size()>9 || ++slots>managed_slot_limit)
                    throw Error("invalid managed native verified initializer");
                if (code.size()==2) {
                    const auto read=list(code[1]);
                    if (read.empty() || read.front()!=Value(Symbol{"managed-lexical-raw-slot"}))
                        throw Error("invalid guarded raw-slot initializer expression");
                    validate_lexical_raw_slot(read,slots,params,shadowed,self);
                } else for (std::size_t i=1;i<code.size();++i) {
                    const auto argument=list(code[i]);
                    if (argument.size()!=2 || argument.front()!=Value(Symbol{"argument"}))
                        throw Error("managed native verified initializer requires local arguments");
                    validate_managed_expression(code[i],slots,params,shadowed,false,retain_bigints);
                }
            } else if (!code.empty() && code.front()==Value(Symbol{"managed-lexical-raw-slot"}))
                validate_lexical_raw_slot(code,slots,params,shadowed,self);
            else validate_managed_expression(initializer,slots,params,shadowed,false,retain_bigints,lexical_at);
        }
        for (const auto& name:managed_params(Value(names))) {
            if (std::find(params.begin(),params.end(),name)!=params.end())
                throw Error("invalid or shadowing managed native lexical binding");
            params.push_back(name);
        }
        const auto body=list(entry[3]);
        if (!body.empty() && body.front()==Value(Symbol{"managed-lexical-raw-writes"})) {
            if (!root || multiple || list(initializers.front()).front()!=Value(Symbol{"argument"}) ||
                self=="do" || std::find(params.begin(),params.end(),"do")!=params.end() ||
                body.size()<3 || body.size()>max_lexical_raw_writes+2)
                throw Error("invalid managed native lexical write sequence");
            for (std::size_t i=1;i+1<body.size();++i) {
                const auto write=list(body[i]);
                if (write.empty() || write.front()!=Value(Symbol{"managed-lexical-raw-set-slot"}))
                    throw Error("invalid managed native lexical write");
                validate_lexical_raw_slot(write,slots,params,shadowed,self,true);
            }
            validate_managed_expression(body.back(),slots,params,shadowed,false,retain_bigints);
        } else validate_managed_lexical_tree(entry[3],slots,std::move(params),shadowed,self,retain_bigints,verified_initializers,lexical_at,depth+1,false);
    } else if (managed_if(entry)) {
        if (++slots>managed_slot_limit) throw Error("managed native slot limit exceeded");
        validate_managed_expression(entry[1],slots,params,shadowed,false,retain_bigints,lexical_at && depth!=0);
        validate_managed_lexical_tree(entry[2],slots,params,shadowed,self,retain_bigints,verified_initializers,lexical_at,depth,false);
        validate_managed_lexical_tree(entry[3],slots,std::move(params),shadowed,self,retain_bigints,verified_initializers,lexical_at,depth,false);
    } else if (entry.front()==Value(Symbol{"managed-literal-error"})) {
        if (entry.size()!=2 || self=="error" || std::find(params.begin(),params.end(),"error")!=params.end())
            throw Error("invalid managed native lexical error");
        const auto message=list(entry[1]);
        if (message.size()!=2 || message.front()!=Value(Symbol{"literal"}) ||
            !std::holds_alternative<Text>(message[1].data))
            throw Error("invalid managed native lexical error message");
        if (++slots>managed_slot_limit) throw Error("managed native slot limit exceeded");
        validate_managed_expression(entry[1],slots,params,shadowed,false,retain_bigints);
    } else validate_managed_expression(source,slots,params,shadowed,false,retain_bigints,lexical_at && depth!=0);
}

unsigned validate_managed_pair_ir(const List& fields,bool retain_bigints=false) {
    if (fields.size()!=5 || !(std::holds_alternative<Nil>(fields[1].data)
            || std::holds_alternative<Symbol>(fields[1].data))
            || (fields[3]!=Value(Symbol{":value"})
                && (!std::holds_alternative<Symbol>(fields[1].data) || !managed_scalar_type(fields[3]))))
        throw Error("invalid managed native IR header");
    if (has_lexical_context(Value(fields))) throw Error("contextual syntax is not yet supported by native IR");
    const auto entry=list(fields[4]);
    const bool standalone_literal = std::holds_alternative<Nil>(fields[1].data)
        && entry.size()==2 && entry.front()==Value(Symbol{"literal"});
    const bool named_literal=std::holds_alternative<Symbol>(fields[1].data) &&
        std::holds_alternative<Nil>(fields[2].data) &&
        (fields[3]==Value(Symbol{":value"}) || fields[3]==Value(Symbol{":i64"})) &&
        entry.size()==2 && entry.front()==Value(Symbol{"literal"}) &&
        std::holds_alternative<std::int64_t>(entry[1].data);
    const bool identity=std::holds_alternative<Symbol>(fields[1].data)
        && entry.size()==2 && entry.front()==Value(Symbol{"argument"})
        && managed_identity_signature(fields[2],fields[3]);
    const bool named_conditional=std::holds_alternative<Symbol>(fields[1].data)
        && fields[3]==Value(Symbol{":value"}) && managed_if(entry);
    const bool named_let=std::holds_alternative<Symbol>(fields[1].data)
        && fields[3]==Value(Symbol{":value"}) && conditional_lexical_scope<true>(entry);
    const bool named_codepoints=std::holds_alternative<Symbol>(fields[1].data) &&
        fields[1]!=Value(Symbol{"codepoints->text"}) && fields[1]!=Value(Symbol{"text-contains?"}) &&
        fields[3]==Value(Symbol{":value"});
    if (!entry.empty() && entry.front()==Value(Symbol{"managed-cond"})) {
        const auto params=managed_params(fields[2]);
        if (!std::holds_alternative<Symbol>(fields[1].data) || fields[3]!=Value(Symbol{":value"}) ||
            fields[1]==Value(Symbol{"cond"}) || std::find(params.begin(),params.end(),"cond")!=params.end() ||
            entry.size()<3 || !(entry.size()%2) || entry[entry.size()-2]!=Value(List{Symbol{"literal"},true}))
            throw Error("invalid managed cond IR");
        const auto* self=pair_operation(fields[1]);
        const auto* shadowed=managed_self_guard(self) ? self : nullptr;
        auto slots=static_cast<unsigned>(params.size()+1);
        for (std::size_t i=1;i<entry.size();++i)
            validate_managed_expression(entry[i],slots,params,shadowed,false,retain_bigints,false,named_codepoints);
        return static_cast<unsigned>(params.size());
    }
    if (!entry.empty() && entry.front()==Value(Symbol{"managed-named-text-length"})) {
        const auto params=managed_params(fields[2]);
        if (fields[3]!=Value(Symbol{":value"}) || !std::holds_alternative<Symbol>(fields[1].data) ||
            fields[1]==Value(Symbol{"text-length"}) || entry.size()!=2 ||
            std::find(params.begin(),params.end(),"text-length")!=params.end() || params.size()+1>managed_slot_limit)
            throw Error("invalid named text-length IR");
        const auto argument=list(entry[1]);
        if (argument.size()!=2 || argument.front()!=Value(Symbol{"argument"}))
            throw Error("text-length IR requires lexical text");
        auto slots=static_cast<unsigned>(params.size()+1);
        validate_managed_expression(entry[1],slots,params,nullptr);
        return static_cast<unsigned>(params.size());
    }
    if (!entry.empty() && entry.front()==Value(Symbol{"managed-named-text-apply"})) {
        const auto params=managed_params(fields[2]);
        const auto shadows=[&](const char* op) {
            return fields[1]==Value(Symbol{op}) || std::find(params.begin(),params.end(),op)!=params.end();
        };
        if (fields[3]!=Value(Symbol{":value"}) || !std::holds_alternative<Symbol>(fields[1].data) ||
            shadows("apply") || shadows("text+") || entry.size()!=2 || params.size()+1>managed_slot_limit)
            throw Error("invalid named text apply IR");
        const auto argument=list(entry[1]);
        if (argument.size()!=2 || argument.front()!=Value(Symbol{"argument"}))
            throw Error("applied text+ IR requires a lexical argument list");
        auto slots=static_cast<unsigned>(params.size()+1);
        validate_managed_expression(entry[1],slots,params,nullptr);
        return static_cast<unsigned>(params.size());
    }
    if (!entry.empty() && entry.front()==Value(Symbol{"managed-named-text-plus"})) {
        const auto params=managed_params(fields[2]);
        if (fields[3]!=Value(Symbol{":value"}) || !std::holds_alternative<Symbol>(fields[1].data) ||
            fields[1]==Value(Symbol{"text+"}) || entry.size()!=3 ||
            std::find(params.begin(),params.end(),"text+")!=params.end() || params.size()+1>managed_slot_limit)
            throw Error("invalid named text+ IR");
        auto slots=static_cast<unsigned>(params.size()+1);
        for (const auto i:{1u,2u}) {
            const auto argument=list(entry[i]);
            if (argument.size()!=2 || argument.front()!=Value(Symbol{"argument"}))
                throw Error("text+ IR requires lexical operands");
            validate_managed_expression(entry[i],slots,params,nullptr);
        }
        return static_cast<unsigned>(params.size());
    }
    if (!entry.empty() && entry.front()==Value(Symbol{"managed-named-dictionary-from-pairs"})) {
        const auto params=managed_params(fields[2]);
        const auto operation="dictionary-from-pairs";
        if (fields[3]!=Value(Symbol{":value"}) || !std::holds_alternative<Symbol>(fields[1].data) ||
            fields[1]==Value(Symbol{operation}) || entry.size()!=2 ||
            std::find(params.begin(),params.end(),operation)!=params.end() || params.size()+1>managed_slot_limit)
            throw Error("invalid named dictionary-from-pairs IR");
        const auto argument=list(entry[1]);
        if (argument.size()!=2 || argument.front()!=Value(Symbol{"argument"}))
            throw Error("dictionary-from-pairs IR requires a lexical list");
        auto slots=static_cast<unsigned>(params.size()+1);
        validate_managed_expression(entry[1],slots,params,nullptr);
        return static_cast<unsigned>(params.size());
    }
    if (!entry.empty() && entry.front()==Value(Symbol{"managed-named-dictionary-at"})) {
        const auto params=managed_params(fields[2]);
        if (fields[3]!=Value(Symbol{":value"}) || !std::holds_alternative<Symbol>(fields[1].data) ||
            fields[1]==Value(Symbol{"at"}) || std::find(params.begin(),params.end(),"at")!=params.end() ||
            entry.size()!=3 || !std::holds_alternative<std::int64_t>(entry[2].data) ||
            params.size()+4>managed_slot_limit || !is_list(entry[1]))
            throw Error("invalid named dictionary index IR");
        const auto lookup=list(entry[1]);
        if (lookup.empty() || lookup.front()!=Value(Symbol{"managed-named-dictionary-get"}))
            throw Error("invalid dictionary index lookup");
        const List nested{fields[0],fields[1],fields[2],fields[3],entry[1]};
        return validate_managed_pair_ir(nested,retain_bigints);
    }
    const bool dictionary_contains=!entry.empty() && entry.front()==Value(Symbol{"managed-named-dictionary-contains"});
    if (dictionary_contains || (!entry.empty() && entry.front()==Value(Symbol{"managed-named-dictionary-get"}))) {
        const auto params=managed_params(fields[2]);
        const auto operation=dictionary_contains ? "dictionary-contains?" : "dictionary-get";
        if (fields[3]!=Value(Symbol{":value"}) || !std::holds_alternative<Symbol>(fields[1].data) ||
            fields[1]==Value(Symbol{operation}) || (entry.size()!=3 && (dictionary_contains || entry.size()!=4)) ||
            std::find(params.begin(),params.end(),operation)!=params.end() ||
            params.size()+1>managed_slot_limit)
            throw Error("invalid named dictionary lookup IR");
        auto slots=static_cast<unsigned>(params.size()+1);
        for (std::size_t i=1;i<entry.size();++i) {
            const auto argument=list(entry[i]);
            const auto accessor=i==2 && !dictionary_contains && argument.size()==2 &&
                dictionary_key_accessor(argument[0]).has_value();
            if (accessor) {
                const auto input=list(argument[1]);
                if (fields[1]==argument[0] || input.size()!=2 || input.front()!=Value(Symbol{"argument"}))
                    throw Error("dictionary key accessor requires a lexical pair");
            } else if (argument.size()!=2 || (argument.front()!=Value(Symbol{"argument"}) &&
                !(i==3 && argument.front()==Value(Symbol{"literal"}) && std::holds_alternative<Nil>(argument[1].data))))
                throw Error("dictionary lookup IR requires lexical map/key and lexical or nil default");
            validate_managed_expression(entry[i],slots,params,nullptr);
        }
        return static_cast<unsigned>(params.size());
    }
    if (!entry.empty() && entry.front()==Value(Symbol{"managed-named-sorted-set"})) {
        const auto params=managed_params(fields[2]);
        if (fields[3]!=Value(Symbol{":value"}) || !std::holds_alternative<Symbol>(fields[1].data) ||
            entry.size()!=4 || !named_sorted_set_operator(entry[1]) || fields[1]==entry[1] ||
            std::find(params.begin(),params.end(),symbol(entry[1]))!=params.end() || params.size()+1>managed_slot_limit)
            throw Error("invalid named sorted set IR");
        auto slots=static_cast<unsigned>(params.size());
        for (auto i:{2u,3u}) {
            const auto argument=list(entry[i]);
            if (argument.size()!=2 || argument.front()!=Value(Symbol{"argument"}))
                throw Error("sorted set IR requires lexical set and key");
            validate_managed_expression(entry[i],slots,params,nullptr);
        }
        return slots;
    }
    if (!entry.empty() && entry.front()==Value(Symbol{"managed-text-map"})) {
        const auto params=managed_params(fields[2]);
        if (!named_codepoints || entry.size()!=3 || !text_map_bindings(symbol(fields[1]),entry[1],params)
            || params.size()+3>managed_slot_limit || !is_list(entry[2]))
            throw Error("invalid native text map IR");
        const auto argument=list(entry[2]);
        if (argument.size()!=2 || argument.front()!=Value(Symbol{"argument"}))
            throw Error("invalid native text map input");
        auto slots=static_cast<unsigned>(params.size());
        validate_managed_expression(entry[2],slots,params,nullptr);
        return slots;
    }
    if (!managed_pair_root(entry) && !standalone_literal && !named_literal && !identity && !named_conditional && !named_let
        && !(named_codepoints &&
             ((entry.size()==2 && entry.front()==Value(Symbol{"managed-named-codepoints-to-text"})) ||
              (entry.size()==3 && entry.front()==Value(Symbol{"managed-named-text-contains"})))))
        throw Error("invalid managed native IR entry");
    auto params=managed_params(fields[2]);
    const auto arity=static_cast<unsigned>(params.size());
    if(arity && std::holds_alternative<Nil>(fields[1].data))
        throw Error("managed native expression IR cannot have parameters");
    unsigned slots=arity;
    const auto* self=pair_operation(fields[1]);
    const auto* shadowed=managed_self_guard(self) ? self : nullptr;
    if (named_let) {
        unsigned verified_initializers=0;
        validate_managed_lexical_tree(fields[4],slots,params,shadowed,symbol(fields[1]),
            retain_bigints,verified_initializers,fields[1]!=Value(Symbol{"at"}));
    } else if (!standalone_literal || !std::holds_alternative<Unit>(entry[1].data)) {
        const bool arithmetic_at=std::holds_alternative<Symbol>(fields[1].data) && fields[1]!=Value(Symbol{"at"})
            && managed_arithmetic_call(entry);
        validate_managed_expression(fields[4],slots,params,shadowed,arithmetic_at,retain_bigints,
                                     false,named_codepoints,
                                     named_conditional && fields[1]!=Value(Symbol{"dictionary-contains?"}) &&
                                     fields[1]!=Value(Symbol{"text-length"}));
    }
    return arity;
}

void emit_managed_pair_ir(const List& fields, std::ostream& output) {
    const auto arity=validate_managed_pair_ir(fields);
    output << HostedPairs<PairAssemblySink>().emit(fields[4],arity);
}

void emit_node(Node node, std::size_t arity, std::ostream& output) {
    std::ostringstream assembly;
    assembly << ".text\n.p2align 2\n.global lisp_entry\n.type lisp_entry, %function\nlisp_entry:\n";
    Arm64Emitter(assembly).emit(optimize(std::move(node)), arity);
    assembly << "    ret\n.size lisp_entry, .-lisp_entry\n.section .note.GNU-stack,\"\",%progbits\n";
    output << assembly.str();
}

}
bool native_literal_compile_time(const Value& value) {
    const auto* form=std::get_if<Pair>(&value.data);
    return form && (*form)->head==Value(Symbol{"compile-time"}) && !has_lexical_context(value)
        && standalone_literal_compile_time(list(value)).has_value();
}
namespace {
constexpr char bundled_force_preview_ir[] = "native-bundled-force-preview-ir-v1";

void emit_bundled_force_preview(const Value& source, std::ostream& output) {
    if (!native_pair::bundled_force_expression(source))
        throw Error("invalid bundled Force preview source");
    const auto program=laxis::native::compile_closed_pair_expression(source);
    if (!program) throw Error("unsupported bundled Force preview source");
    std::ostringstream assembly;
    assembly << "// Managed ARM64 inspection only; use the verified .lxc loader to execute.\n"
             << "// x0: bundled Force activation frame; x1: bundled Force thunk table.\n"
             << "// Words include the owned callback; this is not a standalone lisp_entry.\n"
             << ".text\n.p2align 2\n.Lmanaged_force_entry:\n";
    assembly << std::hex;
    for (const auto word : program->words) assembly << "    .inst 0x" << word << '\n';
    assembly << ".section .note.GNU-stack,\"\",%progbits\n";
    output << assembly.str();
}
}

template<bool Debug>
Value native_ir_impl(const Value& value) {
    if(has_lexical_context(value))throw Error("contextual syntax is not yet supported by native IR");
    if (native_pair::bundled_force_expression(value))
        return List{Symbol{bundled_force_preview_ir},Nil{},Nil{},Symbol{":value"},value};
    Lowerer<Debug> lowerer;
    auto forms=std::holds_alternative<Pair>(value.data)?list(value):List{};
    if (standalone_owned_literal(forms))
        return List{Symbol{"native-owned-literal-ir-v1"},Nil{},Nil{},Symbol{":value"},value};
    if (standalone_literal_unit_predicate(forms))
        return List{Symbol{"native-unit-predicate-ir-v1"},Nil{},Nil{},Symbol{":value"},value};
    if (standalone_virtual_clock(forms))
        return List{Symbol{"native-virtual-clock-ir-v1"},Nil{},Nil{},Symbol{":value"},value};
    if (standalone_loop(forms))
        return List{Symbol{"native-scoped-loop-ir-v1"},Nil{},Nil{},Symbol{":value"},value};
    if (named_literal_raw_set_slot(forms))
        return List{Symbol{"native-named-raw-set-slot-ir-v1"},Nil{},Nil{},Symbol{":value"},value};
    if (named_literal_raw_slot(forms))
        return List{Symbol{"native-named-raw-slot-ir-v1"},Nil{},Nil{},Symbol{":value"},value};
    if (named_literal_at(forms))
        return List{Symbol{"native-named-at-ir-v1"},Nil{},Nil{},Symbol{":value"},value};
    if (named_literal_type_of(forms))
        return List{Symbol{"native-named-type-of-ir-v1"},Nil{},Nil{},Symbol{":value"},value};
    if (standalone_type_of(forms))
        return List{Symbol{"native-type-of-ir-v1"},Nil{},Nil{},Symbol{":value"},value};
    if (standalone_text_length(forms))
        return List{Symbol{"native-text-length-ir-v1"},Nil{},Nil{},Symbol{":value"},value};
    if (standalone_quoted_at(forms))
        return List{Symbol{"native-quoted-at-ir-v1"},Nil{},Nil{},Symbol{":value"},value};
    if (standalone_text_codepoint_length(forms))
        return List{Symbol{"native-text-codepoint-length-ir-v1"},Nil{},Nil{},Symbol{":value"},value};
    if (standalone_unicode_conversion(forms))
        return List{Symbol{"native-unicode-conversion-ir-v1"},Nil{},Nil{},Symbol{":value"},value};
    if (standalone_text_slice(forms))
        return List{Symbol{"native-text-slice-ir-v1"},Nil{},Nil{},Symbol{":value"},value};
    if (standalone_unicode_literal(forms))
        return List{Symbol{"native-unicode-literal-ir-v1"},Nil{},Nil{},Symbol{":value"},value};
    if (standalone_text_plus(forms))
        return List{Symbol{"native-text-plus-ir-v1"},Nil{},Nil{},Symbol{":value"},value};
    if (standalone_literal_array_size(forms))
        return List{Symbol{"native-literal-array-size-ir-v1"},Nil{},Nil{},Symbol{":value"},value};
    if (standalone_sequence_projection(forms))
        return List{Symbol{"native-sequence-projection-ir-v1"},Nil{},Nil{},Symbol{":value"},value};
    if (standalone_circular(forms))
        return List{Symbol{"native-literal-circular-ir-v1"},Nil{},Nil{},Symbol{":value"},value};
    if (standalone_literal_tuple(forms))
        return List{Symbol{"native-literal-tuple-ir-v1"},Nil{},Nil{},Symbol{":value"},value};
    if (standalone_literal_deque(forms))
        return List{Symbol{"native-literal-deque-ir-v1"},Nil{},Nil{},Symbol{":value"},value};
    if (standalone_literal_queue(forms))
        return List{Symbol{"native-literal-queue-ir-v1"},Nil{},Nil{},Symbol{":value"},value};
    if (standalone_sorted_dictionary(forms))
        return List{Symbol{"native-sorted-dictionary-ir-v1"},Nil{},Nil{},Symbol{":value"},value};
    if (standalone_graph(forms))
        return List{Symbol{"native-literal-graph-ir-v1"},Nil{},Nil{},Symbol{":value"},value};
    if (standalone_literal_stack(forms))
        return List{Symbol{"native-literal-stack-ir-v1"},Nil{},Nil{},Symbol{":value"},value};
    if (standalone_text_search(forms))
        return List{Symbol{"native-text-search-ir-v1"},Nil{},Nil{},Symbol{":value"},value};
    if (standalone_literal_array_ref(forms))
        return List{Symbol{"native-literal-array-ref-ir-v1"},Nil{},Nil{},Symbol{":value"},value};
    if (standalone_literal_array_empty(forms))
        return List{Symbol{"native-literal-array-empty-ir-v1"},Nil{},Nil{},Symbol{":value"},value};
    if (standalone_sequence_empty(forms))
        return List{Symbol{"native-sequence-empty-ir-v1"},Nil{},Nil{},Symbol{":value"},value};
    if (standalone_indexed_literal(forms))
        return List{Symbol{"native-indexed-literal-ir-v1"},Nil{},Nil{},Symbol{":value"},value};
    if (standalone_linear(forms))
        return List{Symbol{"native-linear-ir-v1"},Nil{},Nil{},Symbol{":value"},value};
    if (standalone_literal_dictionary(forms))
        return List{Symbol{"native-literal-dictionary-ir-v1"},Nil{},Nil{},Symbol{":value"},value};
    if (standalone_literal_doubly_list(forms))
        return List{Symbol{"native-literal-doubly-list-ir-v1"},Nil{},Nil{},Symbol{":value"},value};
    if (standalone_sorted_set(forms))
        return List{Symbol{"native-sorted-set-ir-v1"},Nil{},Nil{},Symbol{":value"},value};
    if (standalone_literal_heap(forms))
        return List{Symbol{"native-literal-heap-ir-v1"},Nil{},Nil{},Symbol{":value"},value};
    if (standalone_literal_trie(forms))
        return List{Symbol{"native-literal-trie-ir-v1"},Nil{},Nil{},Symbol{":value"},value};
    if (standalone_text_line(forms))
        return List{Symbol{"native-text-line-ir-v1"},Nil{},Nil{},Symbol{":value"},value};
    if (standalone_layout_scalar(forms))
        return List{Symbol{"native-layout-scalar-ir-v1"},Nil{},Nil{},Symbol{":value"},value};
    if (standalone_ordinary_set(forms))
        return List{Symbol{"native-ordinary-set-ir-v1"},Nil{},Nil{},Symbol{":value"},value};
    if (standalone_literal_array_list(forms))
        return List{Symbol{"native-literal-array-list-ir-v1"},Nil{},Nil{},Symbol{":value"},value};
    if (standalone_scoped_array_list(forms))
        return List{Symbol{"native-scoped-array-list-ir-v1"},Nil{},Nil{},Symbol{":value"},value};
    if (standalone_literal_sequence(forms))
        return List{Symbol{"native-literal-sequence-ir-v1"},Nil{},Nil{},Symbol{":value"},value};
    if (standalone_headless_canvas(forms))
        return List{Symbol{"native-headless-canvas-ir-v1"},Nil{},Nil{},Symbol{":value"},value};
    if (standalone_condition(forms))
        return List{Symbol{"native-condition-ir-v1"},Nil{},Nil{},Symbol{":value"},value};
    if (standalone_literal_shared_lazy_read(forms))
        return List{Symbol{"native-shared-lazy-literal-ir-v1"},Nil{},Nil{},Symbol{":value"},value};
    if (standalone_literal_meta(forms))
        return List{Symbol{"native-literal-meta-ir-v1"},Nil{},Nil{},Symbol{":value"},value};
    if (standalone_literal_compile_time(forms))
        return List{Symbol{"native-literal-compile-time-ir-v1"},Nil{},Nil{},Symbol{":value"},value};
    if (standalone_object_slot(forms))
        return List{Symbol{"native-object-slot-ir-v1"},Nil{},Nil{},Symbol{":value"},value};
    if (standalone_class(forms))
        return List{Symbol{"native-object-class-ir-v1"},Nil{},Nil{},Symbol{":value"},value};
    if (standalone_fresh_sync(forms))
        return List{Symbol{"native-fresh-sync-ir-v1"},Nil{},Nil{},Symbol{":value"},value};
    if (standalone_protected(forms))
        return List{Symbol{"native-protected-scope-ir-v1"},Nil{},Nil{},Symbol{":value"},value};
    if (forms.size()==1 && forms.front()==Value(Symbol{"keep-original"}))
        return List{Symbol{"native-keep-original-ir-v1"},Nil{},Nil{},Symbol{":value"},value};
    if (standalone_parallel_arithmetic(forms))
        return List{Symbol{"native-parallel-arithmetic-ir-v1"},Nil{},Nil{},Symbol{":value"},value};
    if (standalone_runtime_observation(forms))
        return List{Symbol{"native-runtime-observation-ir-v1"},Nil{},Nil{},Symbol{":value"},value};
    if (standalone_context_observation(forms))
        return List{Symbol{"native-context-observation-ir-v1"},Nil{},Nil{},Symbol{":value"},value};
    if (standalone_scoped_random(forms))
        return List{Symbol{"native-scoped-random-ir-v1"},Nil{},Nil{},Symbol{":value"},value};
    if (checked_native_module_request(value))
        return List{Symbol{"native-checked-module-wrapper-ir-v1"},Nil{},Nil{},Symbol{":value"},value};
    if (standalone_source_load(forms) && !has_lexical_context(value))
        return List{Symbol{"native-load-source-ir-v1"},Nil{},Nil{},Symbol{":value"},value};
    if (standalone_native_ir_projection(forms))
        return List{Symbol{"native-ir-projection-ir-v1"},Nil{},Nil{},Symbol{":value"},value};
    if (standalone_runtime_metadata(forms))
        return List{Symbol{"native-runtime-metadata-ir-v1"},Nil{},Nil{},Symbol{":value"},value};
    if (standalone_function_inspection(forms))
        return List{Symbol{"native-function-inspection-ir-v1"},Nil{},Nil{},Symbol{":value"},value};
    if (standalone_literal_eval_add(forms))
        return List{Symbol{"native-literal-eval-add-ir-v1"},Nil{},Nil{},Symbol{":value"},value};
    if (standalone_local_event(forms))
        return List{Symbol{"native-local-event-ir-v1"},Nil{},Nil{},Symbol{":value"},value};
    if (standalone_syntax_scope(forms))
        return List{Symbol{"native-syntax-scope-ir-v1"},Nil{},Nil{},Symbol{":value"},value};
    if (standalone_virtual_timer_callback(forms))
        return List{Symbol{"native-virtual-timer-callback-ir-v1"},Nil{},Nil{},Symbol{":value"},value};
    if (auto origin=native_pair::literal_lazy_builder_ir(value)) return *origin;
    if (native_pair::is_literal_lazy_builder_ir(value)) {
        static_cast<void>(native_pair::literal_lazy_builder_ir_bytes(value));
        return value;
    }
    if (auto origin=native_pair::literal_phase_module_ir(value)) return *origin;
    if (native_pair::is_literal_phase_module_ir(value)) {
        static_cast<void>(native_pair::literal_phase_module_ir_bytes(value));
        return value;
    }
    if (auto origin=native_pair::literal_defsymbol_ir(value)) return *origin;
    if (native_pair::is_literal_defsymbol_ir(value)) {
        static_cast<void>(native_pair::literal_defsymbol_ir_bytes(value));
        return value;
    }
    if (auto origin=native_pair::literal_compiler_macro_ir(value)) return *origin;
    if (native_pair::is_literal_compiler_macro_ir(value)) {
        static_cast<void>(native_pair::literal_compiler_macro_ir_bytes(value));
        return value;
    }
    if (auto origin=native_pair::literal_setter_ir(value)) return *origin;
    if (native_pair::is_literal_setter_ir(value)) {
        static_cast<void>(native_pair::literal_setter_ir_bytes(value));
        return value;
    }
    if (auto origin=native_pair::literal_operative_ir(value)) return *origin;
    if (native_pair::is_literal_operative_ir(value)) {
        static_cast<void>(native_pair::literal_operative_ir_bytes(value));
        return value;
    }
    if (auto origin=native_pair::literal_reader_dispatch_ir(value)) return *origin;
    if (native_pair::is_literal_reader_dispatch_ir(value)) {
        static_cast<void>(native_pair::literal_reader_dispatch_ir_bytes(value));
        return value;
    }
    if (auto origin=native_pair::literal_handler_restart_ir(value)) return *origin;
    if (native_pair::is_literal_handler_restart_ir(value)) {
        static_cast<void>(native_pair::literal_handler_restart_ir_bytes(value));
        return value;
    }
    if (auto origin=native_pair::literal_syntax_quote_ir(value)) return *origin;
    if (native_pair::is_literal_syntax_quote_ir(value)) {
        static_cast<void>(native_pair::literal_syntax_quote_ir_bytes(value));
        return value;
    }
    if (auto origin=native_pair::literal_macroexpand_ir(value)) return *origin;
    if (native_pair::is_literal_macroexpand_ir(value)) {
        static_cast<void>(native_pair::literal_macroexpand_ir_bytes(value));
        return value;
    }
    if (auto origin=native_pair::literal_throw_catch_ir(value)) return *origin;
    if (native_pair::is_literal_throw_catch_ir(value)) {
        static_cast<void>(native_pair::literal_throw_catch_ir_bytes(value));
        return value;
    }
    if (auto origin=native_pair::literal_macro_inspect_ir(value)) return *origin;
    if (native_pair::is_literal_macro_inspect_ir(value)) {
        static_cast<void>(native_pair::literal_macro_inspect_ir_bytes(value));
        return value;
    }
    if (auto origin=native_pair::literal_active_macro_ir(value)) return *origin;
    if (native_pair::is_literal_active_macro_ir(value)) {
        static_cast<void>(native_pair::literal_active_macro_ir_bytes(value));
        return value;
    }
    if (auto origin=native_pair::literal_raw_macro_ir(value)) return *origin;
    if (native_pair::is_literal_raw_macro_ir(value)) {
        static_cast<void>(native_pair::literal_raw_macro_ir_bytes(value));
        return value;
    }
    if (auto origin=native_pair::literal_macro_add_ir(value)) return *origin;
    if (native_pair::is_literal_macro_add_ir(value)) {
        static_cast<void>(native_pair::literal_macro_add_ir_bytes(value));
        return value;
    }
    if (auto origin=native_pair::literal_variadic_macro_ir(value)) return *origin;
    if (native_pair::is_literal_variadic_macro_ir(value)) {
        static_cast<void>(native_pair::literal_variadic_macro_payload(value));
        return value;
    }
    if (standalone_warning_signal(forms))
        return List{Symbol{"native-warning-signal-ir-v1"},Nil{},Nil{},Symbol{":value"},value};
    if (auto origin=native_pair::literal_restart_inspect_ir(value)) return *origin;
    if (native_pair::is_literal_restart_inspect_ir(value)) {
        static_cast<void>(native_pair::literal_restart_inspect_ir_bytes(value));
        return value;
    }
    if (auto origin=native_pair::literal_restart_transfer_ir(value)) return *origin;
    if (native_pair::is_literal_restart_transfer_ir(value)) {
        static_cast<void>(native_pair::literal_restart_transfer_ir_bytes(value));
        return value;
    }
    if (standalone_forwarded_add(forms))
        return List{Symbol{"native-forwarded-add-ir-v1"},Nil{},Nil{},Symbol{":value"},value};
    if (standalone_quoted_i64<true>(forms))
        return List{Symbol{"native-quoted-length-ir-v1"},Nil{},Nil{},Symbol{":value"},value};
    if (standalone_quoted_i64(forms))
        return List{Symbol{"native-quoted-head-ir-v1"},Nil{},Nil{},Symbol{":value"},value};
    if (standalone_let_values(forms))
        return List{Symbol{"native-let-values-ir-v1"},Nil{},Nil{},Symbol{":value"},value};
    if (standalone_function_call(forms))
        return List{Symbol{"native-top-level-defn-ir-v1"},Nil{},Nil{},Symbol{":value"},value};
    if (standalone_definition(forms)) return List{Symbol{"native-top-level-def-ir-v1"},Nil{},Nil{},Symbol{":value"},value};
    if (standalone_assignment(forms)) return List{Symbol{"native-top-level-set-ir-v1"},Nil{},Nil{},Symbol{":value"},value};
    if (standalone_quoted_append(forms))
        return List{Symbol{"native-quoted-append-ir-v1"},Nil{},Nil{},Symbol{":value"},value};
    if (standalone_quoted_reverse(forms))
        return List{Symbol{"native-quoted-reverse-ir-v1"},Nil{},Nil{},Symbol{":value"},value};
    if (standalone_literal_quasiquote(forms))
        return List{Symbol{"native-quasiquote-ir-v1"},Nil{},Nil{},Symbol{":value"},value};
    if (standalone_unquote(forms))
        return List{Symbol{"native-unquote-ir-v1"},Nil{},Nil{},Symbol{":value"},value};
    if (standalone_unquote(forms,true))
        return List{Symbol{"native-unquote-splicing-ir-v1"},Nil{},Nil{},Symbol{":value"},value};
    if (standalone_managed_atom(value) || standalone_hosted(forms)) return managed_pair_ir(value);
    if (const auto* body=hosted_assembly_body(forms)) return managed_pair_ir(*body,forms[1],forms[2],
                              forms.size()==5 ? forms[3] : Value(Symbol{":value"}));
    auto head=forms.empty()?nullptr:std::get_if<Symbol>(&forms[0].data);
    if(head && head->name()=="defn") {
        auto node=lowerer.function(forms);return List{Symbol{"native-ir-v1"},forms[1],forms[2],forms[3],encode_node(node)};
    }
    auto node=lowerer.expression(value);return List{Symbol{"native-ir-v1"},Nil{},Nil{},type_value(node.type),encode_node(node)};
}
Value native_ir(const Value& value) { return native_ir_impl<false>(value); }
Value native_ir_debug(const Value& value) { return native_ir_impl<true>(value); }
bool native_pair::managed_lexical_write_form(const Value& body) {
    if (!std::holds_alternative<Pair>(body.data) || !is_list(body)) return false;
    if (const auto lexical=managed_lexical_let(list(body))) return !!lexical_sequence(lexical->body);
    return false;
}
bool native_pair::managed_lexical_let_form(const Value& body) {
    return std::holds_alternative<Pair>(body.data) && conditional_lexical_scope<false>(list(body));
}
std::optional<Value> native_pair::literal_named_nested_class_constructor(
    std::string_view self,std::string_view parameter,const Value& body) {
    if (has_lexical_context(body) || !std::holds_alternative<Pair>(body.data) || !is_list(body))
        return std::nullopt;
    const auto form=list(body);
    if (form.size()!=3 || form[0]!=Value(Symbol{"new"}) ||
        !std::holds_alternative<Symbol>(form[1].data) || symbol(form[1])==parameter ||
        !std::holds_alternative<Pair>(form[2].data) || !is_list(form[2]) || parameter=="new")
        return std::nullopt;
    const auto operands=list(form[2]);
    const auto* callable=verified_import_tree_target(self,operands);
    if (!callable || operands.size()!=2 || callable->name()==parameter || callable->name()=="new" ||
        operands[1]!=Value(Symbol{std::string(parameter)}))
        return std::nullopt;
    return form[2];
}
bool native_pair::literal_named_live_class_constructor(std::string_view parameter,const Value& body) {
    if (has_lexical_context(body) || !std::holds_alternative<Pair>(body.data) || !is_list(body))
        return false;
    const auto form=list(body);
    if (!managed_if(form) || !std::holds_alternative<Pair>(form[1].data) ||
        !std::holds_alternative<Pair>(form[2].data) || !std::holds_alternative<Pair>(form[3].data) ||
        !is_list(form[1]) || !is_list(form[2]) || !is_list(form[3]))
        return false;
    const Value local=Symbol{std::string(parameter)};
    const auto call=list(form[2]);
    if (form[1]!=Value(List{Symbol{"function?"},local}) || call.size()!=5 ||
        call[0]!=Value(Symbol{"new"}) || !std::holds_alternative<Symbol>(call[1].data) ||
        call[1]==local || call[2]!=local || !std::holds_alternative<Nil>(call[4].data) ||
        !std::holds_alternative<Pair>(call[3].data) || !is_list(call[3]) ||
        parameter=="function?" || parameter=="new" || parameter=="error" ||
        !literal_error_branch(list(form[3])))
        return false;
    const auto state=list(call[3]);
    return state.size()==2 && state[0]==Value(Symbol{"quote"}) &&
           std::holds_alternative<Symbol>(state[1].data);
}
std::optional<native_pair::SharedRawFinally> native_pair::shared_raw_finally(const Value& form,const Value& local) {
    if (!is_list(form)) return {};
    const auto branch=list(form);
    if (!managed_if(branch) || !std::holds_alternative<Unit>(branch[3].data) ||
        !is_list(branch[1]) || !is_list(branch[2])) return {};
    const auto equality=list(branch[1]), write=list(branch[2]);
    if (equality.size()!=3 || equality[0]!=Value(Symbol{"eq?"}) || !is_list(equality[1]) ||
        write.size()!=4 || write[0]!=Value(Symbol{"raw-set-slot"}) || write[1]!=local)
        return {};
    const auto read=list(equality[1]);
    if (read.size()!=3 || read[0]!=Value(Symbol{"raw-slot"}) || read[1]!=local || read[2]!=write[2]) return {};
    const auto quoted_symbol=[](const Value& value)->std::optional<Value> {
        if (!is_list(value)) return {};
        const auto form=list(value);
        if (form.size()!=2 || form[0]!=Value(Symbol{"quote"}) ||
            !std::holds_alternative<Symbol>(form[1].data))
            return {};
        return form[1];
    };
    auto key=quoted_symbol(read[2]), match=quoted_symbol(equality[2]), replacement=quoted_symbol(write[3]);
    if (!key || !match || !replacement) return {};
    return SharedRawFinally{form,branch[1],equality[1],branch[2],
                            std::move(*key),std::move(*match),std::move(*replacement)};
}
bool native_pair::literal_shared_callback_finally(const Value& signature,const Value& body) {
    if (!is_list(signature) || !is_list(body)) return false;
    const auto params=list(signature), lexical=list(body);
    if ((params.size()!=2 && params.size()!=3) ||
        !std::all_of(params.begin(),params.end(),standalone_callable_name) ||
        params[0]==params[1] || (params.size()==3 && (params[0]==params[2] || params[1]==params[2])) ||
        (lexical.size()!=3 && lexical.size()!=4) || lexical[0]!=Value(Symbol{"let"}) ||
        !is_list(lexical[1]) || !is_list(lexical[2]))
        return false;
    const auto bindings=list(lexical[1]), region=list(lexical[2]);
    if (bindings.size()!=1 || !is_list(bindings[0]) || region.size()!=3 ||
        region[0]!=Value(Symbol{"try"}) || !is_list(region[2]))
        return false;
    const auto binding=list(bindings[0]), cleanup=list(region[2]);
    if (binding.size()!=2 || !standalone_callable_name(binding[0]) ||
        std::find(params.begin(),params.end(),binding[0])!=params.end() ||
        binding[1]!=params[0] || (lexical.size()==4 && lexical[3]!=binding[0]) ||
        cleanup.size()!=2 || cleanup[0]!=Value(Symbol{"finally"}))
        return false;
    const auto assignment=[&](const Value& form,const Value& caller) {
        if (!is_list(form)) return false;
        const auto parts=list(form);
        return parts.size()==3 && parts[0]==Value(Symbol{"set"}) && parts[1]==binding[0] &&
               parts[2]==Value(List{caller,binding[0]});
    };
    return assignment(region[1],params[1]) &&
           (params.size()==3 ? assignment(cleanup[1],params[2])
                             : bool(shared_raw_finally(cleanup[1],binding[0]))) &&
           !has_lexical_context(signature) && !has_lexical_context(body);
}
bool native_pair::literal_scoped_callback_finally(const Value& signature,const Value& body) {
    if (!is_list(signature) || !is_list(body)) return false;
    const auto params=list(signature), form=list(body);
    if (params.size()!=2 || params[0]==params[1] ||
        !std::all_of(params.begin(),params.end(),standalone_callable_name) ||
        form.size()!=3 || form[0]!=Value(Symbol{"try"}) || !is_list(form[1]) || !is_list(form[2]))
        return false;
    const auto body_call=list(form[1]), cleanup=list(form[2]);
    if (body_call.size()!=1 || body_call.front()!=params[0] ||
        cleanup.size()!=2 || cleanup[0]!=Value(Symbol{"finally"}) || !is_list(cleanup[1]))
        return false;
    const auto cleanup_call=list(cleanup[1]);
    return cleanup_call.size()==1 && cleanup_call[0]==params[1] &&
           !has_lexical_context(signature) && !has_lexical_context(body);
}
bool native_pair::literal_named_live_class_test(std::string_view parameter,const Value& body) {
    if (has_lexical_context(body) || !std::holds_alternative<Pair>(body.data) || !is_list(body))
        return false;
    const auto form=list(body);
    if (!managed_if(form) || form[3]!=Value(false) ||
        !std::holds_alternative<Pair>(form[1].data) || !is_list(form[1]) ||
        !std::holds_alternative<Pair>(form[2].data) || !is_list(form[2]))
        return false;
    const auto test=list(form[1]), equality=list(form[2]);
    if (test.size()!=2 || test[0]!=Value(Symbol{"object?"}) ||
        !std::holds_alternative<Symbol>(test[1].data) || symbol(test[1])!=parameter ||
        equality.size()!=3 || equality[0]!=Value(Symbol{"eq?"}) ||
        !std::holds_alternative<Pair>(equality[1].data) || !is_list(equality[1]) ||
        !std::holds_alternative<Symbol>(equality[2].data))
        return false;
    const auto source=list(equality[1]);
    return parameter!="object?" && parameter!="class-of" && parameter!="eq?" &&
           symbol(equality[2])!=parameter &&
           source.size()==2 && source[0]==Value(Symbol{"class-of"}) && source[1]==test[1];
}
bool native_pair::literal_type_of_form(const Value& body) {
    return std::holds_alternative<Pair>(body.data) && standalone_type_of(list(body)).has_value();
}
namespace native_pair {
bool literal_named_self_tail(std::string_view name,const Value& body) {
    return self_tail_sites(name,body)==1;
}
bool literal_named_single_lexical_tail(std::string_view name,const Value& body) {
    return single_tail_let(name,body) && !verified_terminal_sites(name,body).count;
}
std::vector<VerifiedImportSite> literal_named_lazy_take_imports(const Value& signature,
        std::string_view self,const Value& body) {
    std::vector<VerifiedImportSite> imports;
    if (self=="lazy-take-step") (void)named_nested_tail_plan(signature,self,body,&imports);
    return imports;
}
bool literal_named_nested_tail(const Value& signature,std::string_view self,const Value& body) {
    return named_nested_tail_plan(signature,self,body).has_value();
}
bool literal_named_lexical_tail(std::string_view name,const Value& body) {
    return (two_tail_let(name,body) || single_tail_let(name,body)) && !verified_terminal_sites(name,body).count;
}
std::vector<VerifiedImportSite> private_lexical_tail_sites(const Value& signature,std::string_view name,const Value& body) {
    if (auto plan=private_lexical_tail_plan(signature,name,body)) return std::move(plan->sites);
    return {};
}
bool literal_named_two_site_tail(std::string_view name,const Value& body) {
    return self_tail_sites(name,body)==2 && !verified_terminal_sites(name,body).count;
}
std::optional<CapturedCallFactorySource> literal_named_captured_call_factory(
    const Value& signature,const Value& source) {
    if (has_lexical_context(signature) || has_lexical_context(source) ||
        !is_list(signature) || !std::holds_alternative<Pair>(source.data) || !is_list(source))
        return std::nullopt;
    const auto outer=list(signature), lambda=list(source);
    if (outer.size()>2 || lambda.size()!=3 || lambda[0]!=Value(Symbol{"fn"}) ||
        !std::holds_alternative<Pair>(lambda[1].data) || !is_list(lambda[1]) ||
        !std::holds_alternative<Pair>(lambda[2].data) || !is_list(lambda[2]))
        return std::nullopt;
    const auto args=list(lambda[1]);
    if (args.empty() || args.size()>2) return std::nullopt;
    const auto ordinary=[](const Value& symbol_value) {
        return standalone_callable_name(symbol_value) && !symbol(symbol_value).starts_with("&");
    };
    if (!std::all_of(outer.begin(),outer.end(),ordinary) || !std::all_of(args.begin(),args.end(),ordinary) ||
        (outer.size()==2 && outer.front()==outer.back()) ||
        (args.size()==2 && args.front()==args.back()) ||
        std::any_of(args.begin(),args.end(),[&](const auto& arg){
            return std::find(outer.begin(),outer.end(),arg)!=outer.end();
        })) return std::nullopt;
    if (outer.size()<=1 && args.size()==1) {
        const auto operator_value=outer.empty() ? Value(Symbol{"+"}) : outer.front();
        if (operator_value==args[0]) return std::nullopt;
        const auto child=list(lambda[2]);
        if (child.size()!=3 || child[0]!=Value(Symbol{"fn"}) ||
            !std::holds_alternative<Pair>(child[1].data) || !is_list(child[1]))
            return std::nullopt;
        const auto inner_args=list(child[1]);
        if (inner_args.size()==1 && ordinary(inner_args[0]) &&
            inner_args[0]!=args[0] && inner_args[0]!=operator_value &&
            child[2]==Value(List{operator_value,args[0],inner_args[0]}))
            return CapturedCallFactorySource{source,{symbol(operator_value),symbol(args[0])},
                outer.empty() ? CapturedCallShape::CurryLiveAdd : CapturedCallShape::CurryBinary};
        return std::nullopt;
    }
    if (outer.size()==1 && args.size()==2 &&
        lambda[2]==Value(List{List{outer[0],args[0]},args[1]}))
        return CapturedCallFactorySource{source,{symbol(outer[0]),{}},CapturedCallShape::UncurryBinary};
    if (outer.size()==1 && args.size()==2 && lambda[2]==Value(List{outer[0],args[1],args[0]}))
        return CapturedCallFactorySource{source,{symbol(outer[0]),{}},CapturedCallShape::ReverseBinary};
    if (outer.size()==2 && args.size()==1 && lambda[2]==Value(List{outer[0],List{outer[1],args[0]}}))
        return CapturedCallFactorySource{source,{symbol(outer[0]),symbol(outer[1])},CapturedCallShape::ComposeUnary};
    return std::nullopt;
}
bool guarded_semaphore_region(const Value& signature,const Value& body) {
    if (has_lexical_context(signature) || has_lexical_context(body) || !is_list(signature)) return false;
    const auto parameters=list(signature);
    if (parameters.size()!=3 || !std::all_of(parameters.begin(),parameters.end(),[](const auto& parameter) {
            return standalone_callable_name(parameter) && !symbol(parameter).starts_with("&") &&
                   parameter!=Value(Symbol{"semaphore-acquire!"}) && parameter!=Value(Symbol{"semaphore-release!"});
        })) return false;
    const auto& sem=parameters[0];
    const auto& timeout=parameters[1];
    const auto& action=parameters[2];
    if (sem==timeout || sem==action || timeout==action) return false;
    return body==Value(List{Symbol{"if"},List{Symbol{"semaphore-acquire!"},sem,timeout},
        List{Symbol{"try"},List{action},List{Symbol{"finally"},List{Symbol{"semaphore-release!"},sem}}},
        List{Symbol{"error"},Text{"semaphore acquisition timed out"}}});
}
bool literal_owned_nullary_action(const Value& source) {
    if (!std::holds_alternative<Pair>(source.data) || !is_list(source) || has_lexical_context(source)) return false;
    const auto lambda=list(source);
    return lambda.size()==3 && lambda[0]==Value(Symbol{"fn"}) &&
        std::holds_alternative<Nil>(lambda[1].data) && std::holds_alternative<std::int64_t>(lambda[2].data);
}
bool bundled_force_expression(const Value& source) {
    const auto* pair=std::get_if<Pair>(&source.data);
    const auto* head=pair ? std::get_if<Symbol>(&(*pair)->head.data) : nullptr;
    if (!head || head->name()!="force" || !is_list(source) || has_lexical_context(source))
        return false;
    const auto force=list(source);
    if (force.size()!=2 || !is_list(force[1]))
        return false;
    const auto make=list(force[1]);
    return make.size()==2 && make.front()==Value(Symbol{"make-promise"}) &&
           literal_owned_nullary_action(make[1]);
}

std::optional<std::int64_t> literal_scoped_semaphore_capacity(const Value& source) {
    if (!std::holds_alternative<Pair>(source.data) || !is_list(source) || has_lexical_context(source)) return {};
    const auto form=list(source);
    if (form.size()!=4 || form[0]!=Value(Symbol{"with-semaphore"}) ||
        !std::holds_alternative<std::int64_t>(form[2].data) || !literal_owned_nullary_action(form[3]) ||
        !std::holds_alternative<Pair>(form[1].data) || !is_list(form[1])) return {};
    const auto constructor=list(form[1]);
    if (constructor.size()!=2 || constructor[0]!=Value(Symbol{"semaphore"}) ||
        !std::holds_alternative<std::int64_t>(constructor[1].data)) return {};
    return integer(constructor[1]);
}
bool literal_owned_native_predicate(const Value& source) {
    return !has_lexical_context(source) && (owned_native_predicate(source) || literal_owned_nullary_action(source));
}
std::optional<StandardExpressionCall> bundled_wiki_call(const Value& source) {
    if (!std::holds_alternative<Pair>(source.data) || !is_list(source)) return {};
    auto call=list(source);
    if (call.size()!=2) return {};
    auto expression=source;
    const auto text_predicate=call.front()==Value(Symbol{"string?"});
    if (text_predicate) {
        if (!std::holds_alternative<Pair>(call[1].data) || !is_list(call[1])) return {};
        expression=call[1];
        call=list(expression);
    }
    if (call.size()!=2 || (call.front()!=Value(Symbol{"wiki"}) &&
                         (text_predicate || call.front()!=Value(Symbol{"g-wiki"})))) return {};
    if (std::holds_alternative<Text>(call[1].data)) return StandardExpressionCall{expression,call[1],text_predicate};
    if (!std::holds_alternative<Pair>(call[1].data) || !is_list(call[1])) return {};
    const auto quote=list(call[1]);
    if (quote.size()!=2 || quote.front()!=Value(Symbol{"quote"})) return {};
    if (const auto* key=std::get_if<Symbol>(&quote[1].data); key && !key->lexical_context)
        return StandardExpressionCall{expression,quote[1],text_predicate};
    return {};
}
bool closed_literal_quote_call(const Value& source) {
    const auto* call=std::get_if<Pair>(&source.data);
    if (!call || !standalone_callable_name((*call)->head)) return false;
    const auto* argument=std::get_if<Pair>(&(*call)->tail.data);
    if (!argument || !std::holds_alternative<Nil>((*argument)->tail.data)) return false;
    const auto* quote=std::get_if<Pair>(&(*argument)->head.data);
    if (!quote || !std::holds_alternative<Symbol>((*quote)->head.data) ||
        symbol((*quote)->head)!="quote") return false;
    const auto* data=std::get_if<Pair>(&(*quote)->tail.data);
    if (!data || !std::holds_alternative<Nil>((*data)->tail.data) ||
        !std::holds_alternative<Pair>((*data)->head.data)) return false;
    unsigned budget=64;
    const auto pure=[&](auto&& self,const Value& value,unsigned depth)->bool {
        if (!budget || depth>8) return false;
        --budget;
        if (const auto* pair=std::get_if<Pair>(&value.data))
            return self(self,(*pair)->head,depth+1) && self(self,(*pair)->tail,depth);
        if (const auto* atom=std::get_if<Symbol>(&value.data)) return !atom->lexical_context;
        return std::holds_alternative<Nil>(value.data) || std::holds_alternative<bool>(value.data) ||
               std::holds_alternative<std::int64_t>(value.data);
    };
    return pure(pure,(*data)->head,0);
}
std::optional<Value> literal_owned_predicate_quote(const Value& source) {
    const auto* head=std::get_if<Pair>(&source.data);
    if (!head || (*head)->head!=Value(Symbol{"quote"})) return std::nullopt;
    const auto* arg=std::get_if<Pair>(&(*head)->tail.data);
    if (!arg || !std::holds_alternative<Nil>((*arg)->tail.data)) return std::nullopt;
    const Value* rest=&(*arg)->head;
    for (unsigned count=0; const auto* cell=std::get_if<Pair>(&rest->data); ++count) {
        if (count==64 || !std::holds_alternative<std::int64_t>((*cell)->head.data))
            return std::nullopt;
        rest=&(*cell)->tail;
    }
    if (!std::holds_alternative<Nil>(rest->data)) return std::nullopt;
    return (*arg)->head;
}
std::vector<VerifiedImportSite> literal_named_native_import_tree(
    std::string_view name,const Value& signature,const Value& body) {
    if (has_lexical_context(signature) || has_lexical_context(body)) return {};
    if (std::holds_alternative<Pair>(signature.data) && is_list(signature)) {
        const auto params=list(signature);
        if (params.size()==1 && std::holds_alternative<Symbol>(params[0].data))
            if (const auto operand=literal_named_nested_class_constructor(name,symbol(params[0]),body))
                return {{1,symbol(car(*operand)),1,*operand}};
    }
    try {
        if (auto plan=named_verified_import_tree(name,signature,body)) return std::move(plan->sites);
    } catch (const Error&) {}
    return {};
}
std::optional<std::pair<std::string,unsigned>> literal_named_native_initializer(std::string_view name,const Value& body) {
    if (!std::holds_alternative<Pair>(body.data) || !conditional_lexical_scope<false>(list(body))) return std::nullopt;
    auto sites=verified_lexical_initializer_sites(name,body);
    if (sites.count!=1) return std::nullopt;
    return std::pair{std::move(sites.name),sites.arity};
}
std::optional<std::pair<std::string,unsigned>> literal_named_native_arguments(std::string_view name,const Value& body) {
    if (literal_named_map_list_pair(body)) return std::nullopt;
    auto sites=verified_named_argument_sites(name,body);
    if (sites.count!=1) return std::nullopt;
    return std::pair{std::move(sites.name),sites.arity};
}
std::optional<Value> literal_named_local_predicate_tail(
    std::string_view self,const Value& signature,const Value& body) {
    if (has_lexical_context(signature) || has_lexical_context(body)) return std::nullopt;
    return local_predicate_tail(self,list(signature),body);
}
std::optional<std::string> literal_named_native_terminal(std::string_view name,const Value& body) {
    if (!literal_named_self_tail(name,body)) return std::nullopt;
    auto sites=verified_terminal_sites(name,body);
    if (sites.count!=1) return std::nullopt;
    return std::move(sites.name);
}
}
bool native_pair::literal_named_local_nullary_body(const Value& body,std::string_view local) {
    if (!std::holds_alternative<Pair>(body.data) || !is_list(body)) return false;
    const auto call=list(body);
    if (call.size()!=1 || !standalone_callable_name(call.front())) return false;
    const auto& op=std::get<Symbol>(call.front().data);
    return !op.lexical_context && op.name()==local;
}
bool native_pair::named_managed_cond_form(const Value& body) {
    return std::holds_alternative<Pair>(body.data) && is_list(body) && managed_cond(list(body));
}
bool native_pair::named_text_map_form(const Value& body) {
    return std::holds_alternative<Pair>(body.data) && is_list(body) &&
        !named_text_map(list(body)).empty();
}
bool native_pair::bounded_codepoint_callback(const Function& function) {
    // Limit this call site to verified scalar leaf bodies. In particular a
    // callback cannot introduce another imported call or a recursive edge.
    const auto safe=[&](auto&& visit,const Value& form,unsigned depth)->bool {
        if (depth>8) return false;
        if (const auto* local=std::get_if<Symbol>(&form.data))
            return !local->lexical_context && local->name()==function.params.front();
        if (std::holds_alternative<std::int64_t>(form.data) || std::holds_alternative<bool>(form.data))
            return true;
        if (!std::holds_alternative<Pair>(form.data) || !is_list(form)) return false;
        const auto items=list(form);
        if (items.empty() || !std::holds_alternative<Symbol>(items[0].data)) return false;
        const auto head=symbol(items[0]);
        const auto arity=head=="if" ? 3u : head=="not" ? 1u :
            (head=="+" || head=="<" || head==">") ? 2u : 0u;
        return arity && items.size()==arity+1 &&
            std::all_of(items.begin()+1,items.end(),[&](const auto& item){return visit(visit,item,depth+1);});
    };
    return function.params.size()==1 && function.body.size()==1 && safe(safe,function.body.front(),0);
}
bool native_pair::literal_named_map_dynamic(const List& params,const Value& body) {
    return params.size()==2 && params[0]!=params[1] &&
        standalone_callable_name(params[0]) && standalone_callable_name(params[1]) &&
        params[0]!=Value(Symbol{"map"}) && params[1]!=Value(Symbol{"map"}) &&
        is_list(body) && !has_lexical_context(body) &&
        list(body)==List{Symbol{"map"},params[0],params[1]};
}
bool native_pair::literal_named_map_car(std::string_view parameter,const Value& body) {
    return parameter!="car" && parameter!="map" && std::holds_alternative<Pair>(body.data) &&
        is_list(body) && !has_lexical_context(body) &&
        list(body)==List{Symbol{"map"},Symbol{"car"},Symbol{std::string(parameter)}};
}
bool native_pair::literal_named_force_slot(std::string_view parameter,const Value& body) {
    if (parameter=="force" || parameter=="raw-slot" || !std::holds_alternative<Pair>(body.data) ||
        !is_list(body) || has_lexical_context(body)) return false;
    const auto call=list(body);
    if (call.size()!=2 || call[0]!=Value(Symbol{"force"}) || !is_list(call[1])) return false;
    return list(call[1])==List{Symbol{"raw-slot"},Symbol{std::string(parameter)},
                              List{Symbol{"quote"},Symbol{"promise"}}};
}
bool native_pair::literal_named_lexical_car(std::string_view parameter,const Value& body) {
    if (parameter=="car" || parameter=="let" || !std::holds_alternative<Pair>(body.data) || !is_list(body) || has_lexical_context(body)) return false;
    const auto forms=managed_lexical_let(list(body));
    if (!forms || forms->names.size()!=1 || forms->initializers.size()!=1 ||
        forms->initializers.front()!=Value(Symbol{"car"}) || !is_list(forms->body)) return false;
    const auto& local=symbol(forms->names.front());
    return local!=parameter && local!="car" && local!="let" && standalone_callable_name(forms->names.front()) &&
        list(forms->body)==List{forms->names.front(), Symbol{std::string(parameter)}};
}
bool native_pair::literal_named_map_list_pair(const Value& body) {
    if (!std::holds_alternative<Pair>(body.data) || !is_list(body)) return false;
    const auto call=list(body);
    return call.size()==4 && call[0]==Value(Symbol{"map"}) && call[1]==Value(Symbol{"list"}) &&
        std::holds_alternative<Symbol>(call[2].data) && std::holds_alternative<Symbol>(call[3].data);
}
std::optional<native_pair::DictionaryFilterSource> native_pair::named_dictionary_filter_form(
        const Value& body,const List& params) {
    if (has_lexical_context(body)) return {};
    return dictionary_filter(body,params);
}
bool native_pair::named_dictionary_map_pairs_form(const Value& body,std::string_view parameter) {
    return !dictionary_map_pairs_binding(parameter) && dictionary_map_pairs(body,parameter);
}
std::optional<native_pair::WikiJoinSource> native_pair::wiki_join_source(const List& params,const Value& body) {
    const auto ordinary=[](const Value& name) {
        return standalone_callable_name(name) && name!=Value(Symbol{"text+"}) &&
            name!=Value(Symbol{"apply"}) && name!=Value(Symbol{"map"});
    };
    if (params.size()!=2 || params[0]==params[1] || !ordinary(params[0]) || !ordinary(params[1]) ||
        !std::holds_alternative<Pair>(body.data) || !is_list(body) || has_lexical_context(body))
        return {};
    const auto conditional=list(body);
    if (!managed_if(conditional) || conditional[1]!=Value(List{Symbol{"null?"},params[0]}) ||
        conditional[2]!=Value(Text{""}) || !is_list(conditional[3]))
        return {};
    const auto outer=list(conditional[3]);
    if (outer.size()!=3 || outer[0]!=Value(Symbol{"text+"}) ||
        outer[1]!=Value(List{Symbol{"car"},params[0]}) || !is_list(outer[2]))
        return {};
    const auto applied=list(outer[2]);
    if (applied.size()!=3 || applied[0]!=Value(Symbol{"apply"}) || applied[1]!=Value(Symbol{"text+"}) ||
        !is_list(applied[2]))
        return {};
    const auto mapped=list(applied[2]);
    if (mapped.size()!=3 || mapped[0]!=Value(Symbol{"map"}) ||
        mapped[2]!=Value(List{Symbol{"cdr"},params[0]}) || !is_list(mapped[1]))
        return {};
    const auto lambda=list(mapped[1]);
    if (lambda.size()!=3 || lambda[0]!=Value(Symbol{"fn"}) || !is_list(lambda[1])) return {};
    const auto arg=list(lambda[1]);
    if (arg.size()!=1 || !ordinary(arg[0]) || arg[0]==params[1] ||
        lambda[2]!=Value(List{Symbol{"text+"},params[1],arg[0]}))
        return {};
    return WikiJoinSource{mapped[1],symbol(params[1])};
}
bool native_pair::named_text_length_form(const Value& body) {
    return std::holds_alternative<Pair>(body.data) && is_list(body) && named_text_length_call(list(body));
}
bool native_pair::named_text_apply_form(const Value& body) {
    return std::holds_alternative<Pair>(body.data) && is_list(body) && named_text_apply_call(list(body));
}
bool native_pair::named_text_plus_form(const Value& body) {
    return std::holds_alternative<Pair>(body.data) && is_list(body) && named_text_plus_call(list(body));
}
bool native_pair::named_dictionary_from_pairs_form(const Value& body) {
    return std::holds_alternative<Pair>(body.data) && is_list(body) && named_dictionary_from_pairs_call(list(body));
}
bool native_pair::literal_named_dictionary_at_form(const Value& body) {
    return std::holds_alternative<Pair>(body.data) && is_list(body) && named_dictionary_at_call(list(body));
}
bool native_pair::literal_named_dictionary_lookup_form(const Value& body) {
    return std::holds_alternative<Pair>(body.data) && is_list(body) && named_dictionary_lookup_call(list(body));
}
bool native_pair::literal_named_sorted_set_form(const Value& body) {
    return std::holds_alternative<Pair>(body.data) && is_list(body) && named_sorted_set_call(list(body));
}
bool native_pair::literal_named_raw_slot_form(const Value& body) {
    return raw_slot_key(body) && list(body).front()==Value(Symbol{"raw-slot"}) && !has_lexical_context(body);
}
bool native_pair::literal_named_raw_set_slot_form(const Value& body) {
    return raw_slot_key(body) && list(body).front()==Value(Symbol{"raw-set-slot"}) && !has_lexical_context(body);
}
bool native_pair::literal_named_at_form(const Value& body) {
    return std::holds_alternative<Pair>(body.data) && is_list(body)
        && (literal_at_call(list(body)) || contains_managed_arithmetic_at(body));
}
std::optional<Primitive> native_pair::literal_quoted_tail(const Value& body) {
    if (!std::holds_alternative<Pair>(body.data)) return std::nullopt;
    const auto form=list(body);
    if (form.size()!=2 || !std::holds_alternative<Pair>(form[1].data)) return std::nullopt;
    const auto* entry=pair_operation(form[0]);
    if (!entry || entry->thunk!=PairThunk::Cdr) return std::nullopt;
    const auto quoted=list(form[1]);
    if (quoted.size()!=2 || quoted[0]!=Value(Symbol{"quote"})
        || !std::holds_alternative<Pair>(quoted[1].data)) return std::nullopt;
    return entry->binding;
}
std::optional<native_pair::IteratorCollectorSites>
native_pair::iterator_collector_sites(const Value& body,std::string_view self) {
    // All active forms here are verified from the original parsed source:
    // one exact two-value binding followed by a selected tail call or reverse.
    const auto parts=[](const Value& expr,std::size_t n) -> std::optional<List> {
        if (!is_list(expr)) return std::nullopt;
        auto items=list(expr);
        if (items.size()!=n) return std::nullopt;
        return items;
    };
    const auto named=[](const Value& value,std::string_view expected) {
        const auto* id=std::get_if<Symbol>(&value.data);
        return id && !id->lexical_context && id->name()==expected;
    };
    const auto lexical=parts(body,3);
    if (!lexical || !named(lexical->front(),"let-values")) return std::nullopt;
    const auto binders=parts((*lexical)[1],1);
    if (!binders) return std::nullopt;
    const auto binding=parts(binders->front(),2);
    if (!binding) return std::nullopt;
    const auto keys=parts(binding->front(),2);
    const auto call=parts((*binding)[1],1);
    if (!keys || !call || !named((*keys)[0],"has") || !named((*keys)[1],"v") || !named(call->front(),"it"))
        return std::nullopt;
    const auto branch=parts((*lexical)[2],4);
    if (!branch || !named(branch->front(),"if") || !named((*branch)[1],"has")) return std::nullopt;
    const auto tail=parts((*branch)[2],3), reverse=parts((*branch)[3],2);
    if (!tail || !reverse || !named(tail->front(),self) || !named((*tail)[1],"it") ||
        !named(reverse->front(),"reverse") || !named((*reverse)[1],"acc"))
        return std::nullopt;
    const auto cons=parts((*tail)[2],3);
    if (!cons || !named(cons->front(),"cons") || !named((*cons)[1],"v") || !named((*cons)[2],"acc"))
        return std::nullopt;
    return IteratorCollectorSites{body,(*binding)[1],(*branch)[2],(*tail)[2],(*branch)[3]};
}

namespace {
std::optional<laxis::native::PairProgram> iterator_collector_program(const List& definition) {
    if (definition.size()!=4 || definition[0]!=Value(Symbol{"defn"}) ||
        !standalone_callable_name(definition[1]) || definition[2]!=Value(List{Symbol{"it"},Symbol{"acc"}}) ||
        !native_pair::iterator_collector_sites(definition.back(),symbol(definition[1])))
        return std::nullopt;
    using namespace native_pair;
    using laxis::native::PairThunk;
    laxis::native::PairMachineSink sink;
    const auto target=[&](unsigned slot) {sink.frame();sink.argument(1,slot);};
    const auto unary=[&](PairThunk operation,unsigned out,unsigned input) {
        target(out);sink.argument(2,input);sink.call(operation);
    };
    const auto loop=sink.tail_entry();
    unary(PairThunk::InvokeVerified,CollectorValues,CollectorIterator);
    unary(PairThunk::CaptureVerifiedArgs,CollectorHas,CollectorValues); // private exact let-values destructuring thunk
    const auto finish=sink.false_branch(CollectorHas);
    target(CollectorTail);sink.call(PairThunk::TailGuard);
    target(CollectorCons);sink.argument(2,CollectorItem);sink.argument(3,CollectorAccumulator);sink.call(PairThunk::Cons);
    target(CollectorTail);
    sink.data(std::string{static_cast<char>(CollectorIterator),static_cast<char>(CollectorCons)});
    sink.argument(3,2);sink.call(PairThunk::TailRebind);
    sink.backedge(loop);
    sink.bind(finish);
    unary(PairThunk::Reverse,CollectorResult,CollectorAccumulator);
    return sink.finish(CollectorSlots,CollectorResult,0,2);
}
}

std::optional<native_pair::LexicalPairLoop> native_pair::lexical_pair_loop(
        const Value& signature,const Value& body) {
    const auto parts=[](const Value& expr,std::size_t n)->std::optional<List> {
        if (!is_list(expr)) return {};
        auto fields=list(expr);
        if (fields.size()!=n) return {};
        return fields;
    };
    const auto params=parts(signature,1);
    const auto lexical=parts(body,4);
    if (!params || !standalone_callable_name(params->front()) ||
        !lexical || lexical->front()!=Value(Symbol{"let"})) return {};
    const auto bindings=parts((*lexical)[1],1);
    const auto loop=parts((*lexical)[2],3);
    if (!bindings || !loop || loop->front()!=Value(Symbol{"loop"})) return {};
    const auto binder=parts(bindings->front(),2);
    const auto test=parts((*loop)[1],2);
    const auto assign=parts((*loop)[2],3);
    if (!binder || !test || !assign) return {};
    const auto& cursor=binder->front();
    if (!standalone_callable_name(cursor) || (*binder)[1]!=params->front() ||
        (*lexical)[3]!=cursor || assign->front()!=Value(Symbol{"set"}) ||
        (*assign)[1]!=cursor) return {};
    const auto advance=parts((*assign)[2],2);
    if (!advance || (*advance)[1]!=cursor) return {};
    const bool take_cdr=advance->front()==Value(Symbol{"cdr"});
    if (!take_cdr && advance->front()!=Value(Symbol{"car"})) return {};
    if (test->front()==Value(Symbol{"cons?"}) && (*test)[1]==cursor)
        return LexicalPairLoop{body,(*lexical)[2],(*loop)[1],(*loop)[1],(*loop)[2],(*assign)[2],true,take_cdr};
    const auto inner=parts((*test)[1],2);
    if (test->front()!=Value(Symbol{"not"}) || !inner ||
        inner->front()!=Value(Symbol{"null?"}) || (*inner)[1]!=cursor) return {};
    return LexicalPairLoop{body,(*lexical)[2],(*loop)[1],(*test)[1],(*loop)[2],(*assign)[2],false,take_cdr};
}

namespace {
laxis::native::PairProgram emit_lexical_pair_loop(const native_pair::LexicalPairLoop& plan) {
    using namespace native_pair;
    using laxis::native::PairThunk;
    laxis::native::PairMachineSink sink;
    const auto target=[&](unsigned slot) { sink.frame(); sink.argument(1,slot); };
    const auto unary=[&](PairThunk thunk,unsigned out,unsigned input) {
        target(out); sink.argument(2,input); sink.call(thunk);
    };
    const auto guard=[&](unsigned slot) { target(slot); sink.call(PairThunk::TailGuard); };
    unary(PairThunk::Copy,LoopCursor,LoopInput);
    guard(LoopSyntax);
    const auto repeat=sink.tail_entry();
    guard(LoopTestGuard);
    if (!plan.stop_at_non_pair) guard(LoopPredicateGuard);
    unary(plan.stop_at_non_pair ? PairThunk::IsCons : PairThunk::IsNull,LoopTest,LoopCursor);
    if (!plan.stop_at_non_pair) unary(PairThunk::LogicalNot,LoopContinue,LoopTest);
    const auto exit=sink.false_branch(plan.stop_at_non_pair ? LoopTest : LoopContinue);
    guard(LoopAdvanceGuard);
    unary(plan.take_cdr ? PairThunk::Cdr : PairThunk::Car,LoopNext,LoopCursor);
    unary(PairThunk::Copy,LoopCursor,LoopNext);
    sink.backedge(repeat);
    sink.bind(exit);
    sink.argument(0,0);
    return sink.finish(LoopSlots,LoopCursor,0,1);
}
}

std::optional<native_pair::PrivateDictionaryImport> native_pair::private_dictionary_import(
        std::string_view self,const Value& signature,const Value& source) {
    constexpr std::string_view member="%wiki-key-set";
    if (self==member || !is_list(signature) || !std::holds_alternative<Pair>(source.data) || !is_list(source) ||
        has_lexical_context(signature) || has_lexical_context(source))
        return {};
    const auto public_name=self.starts_with('%') ? self.substr(1) : self;
    if (!standalone_callable_name(Symbol{std::string(public_name)}) || self=="dictionary-get") return {};
    const auto params=list(signature);
    const auto form=list(source);
    if (params.size()!=2 || params[0]==params[1] ||
        !std::all_of(params.begin(),params.end(),standalone_callable_name) ||
        std::find(params.begin(),params.end(),Value(Symbol{"dictionary-get"}))!=params.end())
        return {};
    if (self!="%wiki-lower" && form.size()==4 && form[0]==Value(Symbol{"dictionary-get"}) &&
        (form[1]==params[0] || form[1]==params[1]) && std::holds_alternative<Nil>(form[3].data) &&
        std::holds_alternative<Pair>(form[2].data) && is_list(form[2])) {
        const auto key=list(form[2]);
        if (key.size()==2 && key[0]==Value(Symbol{"%wiki-lower"}) &&
            (key[1]==params[0] || key[1]==params[1]) && key[1]!=form[1])
            return PrivateDictionaryImport{source,form[2],PrivateDictionaryOrder::NormalizeThenLookup};
    }
    if (form.size()!=2 || form[0]!=Value(Symbol{std::string(member)}) ||
        !std::holds_alternative<Pair>(form[1].data) || !is_list(form[1]))
        return {};
    const auto lookup=list(form[1]);
    if (lookup.size()!=4 || !named_dictionary_get_call(lookup) ||
        !std::holds_alternative<Nil>(lookup[3].data) || !managed_dictionary_key_accessor(lookup[2]) ||
        car(lookup[2])!=Value(Symbol{"car"}) || params[0]==Value(Symbol{"dictionary-get"}) ||
        params[1]==Value(Symbol{"dictionary-get"}))
        return {};
    const auto key=list(lookup[2])[1];
    if (!((lookup[1]==params[0] && key==params[1]) || (lookup[1]==params[1] && key==params[0])))
        return {};
    return PrivateDictionaryImport{source,form[1]};
}
std::optional<native_pair::PrivateScannerImport> native_pair::private_scanner_import(
    std::string_view self,const Value& signature,const Value& source) {
    if (!self.starts_with('%') || !standalone_callable_name(Value(Symbol{std::string(self.substr(1))})) ||
        !std::holds_alternative<Pair>(source.data) || !is_list(source) || !is_list(signature)) return {};
    const auto args=list(signature),call=list(source);
    if (args.size()!=1 || !standalone_callable_name(args.front()) || call.size()!=4 ||
        !std::holds_alternative<Nil>(call[2].data) || !std::holds_alternative<Nil>(call[3].data) ||
        !std::holds_alternative<Pair>(call[1].data) || !is_list(call[1])) return {};
    const auto* name=std::get_if<Symbol>(&call.front().data);
    const auto decoded=list(call[1]);
    if (!name || name->lexical_context || name->name()==self || !name->name().starts_with('%') ||
        !standalone_callable_name(Value(Symbol{name->name().substr(1)})) || decoded.size()!=2 ||
        decoded[0]!=Value(Symbol{"text->codepoints"}) || decoded[1]!=args.front() ||
        args.front()==decoded[0]) return {};
    return PrivateScannerImport{name->name(),source,call[1]};
}
std::optional<native_pair::PrivateForwardImport> native_pair::private_forward_import(
        const Value& signature,const Value& source) {
    const auto* form=std::get_if<Pair>(&source.data);
    if (!form) return {};
    if (!is_list(signature) || !is_list(source)) return {};
    const auto params=list(signature), outer=list(source);
    if (params.size()!=1 || !standalone_callable_name(params.front()) || outer.size()<2 || !is_list(outer[1]))
        return {};
    const auto inner=list(outer[1]);
    if (inner.size()!=2 || inner[1]!=params.front()) return {};
    const auto* name=std::get_if<Symbol>(&inner.front().data);
    if (!name || name->lexical_context || !name->name().starts_with('%') ||
        !standalone_callable_name(Value(Symbol{name->name().substr(1)}))) return {};
    if (outer.size()==2 && outer.front()==inner.front())
        return PrivateForwardImport{name->name(),source,outer[1],{}};
    const auto branch=[&](const Value& value) {
        return value==params.front() || std::holds_alternative<Nil>(value.data) ||
            std::holds_alternative<bool>(value.data) || std::holds_alternative<std::int64_t>(value.data);
    };
    if (managed_if(outer) && branch(outer[2]) && branch(outer[3]))
        return PrivateForwardImport{name->name(),source,outer[1],std::pair{outer[2],outer[3]}};
    return {};
}

namespace {
laxis::native::PairProgram emit_private_forward_import() {
    using namespace native_pair;
    using laxis::native::PairThunk;
    laxis::native::PairMachineSink sink;
    const auto capture=[&](unsigned target) {
        sink.frame(); sink.argument(1,target); sink.argument(2,1);
        sink.call(PairThunk::CaptureVerifiedArgs);
    };
    const auto invoke=[&](unsigned target,unsigned source) {
        sink.frame(); sink.argument(1,target);
        sink.data(std::string{static_cast<char>(source)});
        sink.argument(3,1); sink.call(PairThunk::InvokeVerifiedArgs);
    };
    capture(PrivateForwardOuter);
    capture(PrivateForwardInner);
    invoke(PrivateForwardInner,PrivateForwardArgument);
    invoke(PrivateForwardOuter,PrivateForwardInner);
    return sink.finish(PrivateForwardSlots,PrivateForwardOuter,0,1);
}
}

namespace {
using ControlSite=native_pair::LexicalControlSite;
using ControlPlan=native_pair::LexicalControlPlan;
using ControlPrimitive=native_pair::Primitive;
bool generated_lexical_name(std::string_view name) {
    constexpr std::string_view prefix="%generated-";
    if (!name.starts_with(prefix)) return false;
    name.remove_prefix(prefix.size());
    return !name.empty() && std::all_of(name.begin(),name.end(),[](char c) {
        return c>='0' && c<='9';
    });
}
bool scoped_native_private_name(std::string_view name) {
#ifdef LAXIS_PORT_AOT
    if (name=="%g-wiki-open?" || name=="%g-wiki-open-resolved" || name=="%g-wiki-close" || name=="%g-wiki-back" ||
        name=="%adaptive-set-dimensions" || name=="%g-wiki-topic" || name=="%g-wiki-dispatch" ||
        name=="%g-wiki-topic-strip" || name=="%g-wiki-view") return true;
#endif
    if (name=="%lazy-array-promises?") return true;
    constexpr std::string_view helpers[]{"%matrix-cache-ref","%matrix-cache-store","%matrix-list-entry",
        "%matrix-check-index","%matrix-calculate-entry"};
    return std::find(std::begin(helpers),std::end(helpers),name)!=std::end(helpers);
}
// Calling a verified private helper must not change its defining ABI.
bool scoped_private_call_name(std::string_view name) {
#ifdef LAXIS_PORT_AOT
    if (name=="%g-wiki-field" || name=="%wiki-result" || name=="%g-wiki-markup-text") return true;
#endif
    return scoped_native_private_name(name);
}
bool ordinary_lexical_value_name(const Value& value) {
    const auto* name=std::get_if<Symbol>(&value.data);
    return name && !name->lexical_context && !name->name().starts_with('&') &&
        (standalone_callable_name(value) || pair_operation(value) || generated_lexical_name(name->name())
#ifdef LAXIS_PORT_AOT
         || name->name()=="%g-wiki-current" || name->name()=="%g-wiki-history" || name->name()=="%g-wiki-show-markup"
#endif
        );
}
enum class ForwardShape { Fixed, Owned, Mapped, SyntaxMap, CheckedPredicates };

#ifdef LAXIS_PORT_AOT
const List& original_assistant_journal_state_definition() {
    static const auto declaration=list(read_one(R"LAXIS((defn agent-state ()
    (list 5 agent-history agent-input-total agent-output-total agent-total agent-unknown agent-pending agent-receipts agent-inflight agent-steering-seen (agent-context-state) (agent-goal-state) agent-git-tracking)))LAXIS"));
    return declaration;
}
const List& original_studio_properties_command() {
    static const auto declaration=list(read_one(R"LAXIS((defn ps-properties-command (event arg)
  (if (eq? event "project-properties") (ps-properties (ps-root)) unit)
  (if (eq? event "module-properties") (ps-properties selected-module) unit)
  (if (eq? event "property-source") (open-file property-owner) unit)
  (if (eq? event "property-version-dialog") (let ((r (ps-read property-owner))) (if (car r) (prompt-action "Module / project version" "MAJOR.MINOR.PATCH" "property-version" (ps-field (at r 1) 'version "")) unit)) unit)
  (if (eq? event "property-version") (ps-set-field property-owner 'version arg) unit)
  (if (member? event '("property-debug" "property-release"))
    (do (set property-key (if (eq? event "property-debug") 'Debug 'Release)) (choose-action "Execution mode" "property-profile-mode" '(("Mixed bytecode + interpreted" "mixed") ("Interpreted only" "interpreted")))) unit)
  (if (eq? event "property-profile-mode") (ps-profile-set arg) unit)
  (if (eq? event "property-entry")
    (choose-action "Select project entry" "property-entry-set" (map (fn (p) (list (host-relative p (ps-owner-prefix property-owner)) p)) (filter (fn (p) (text-prefix? p (ps-owner-prefix property-owner))) (project-files)))) unit)
  (if (eq? event "property-entry-set")
    (if (if (member? arg (host-files)) (text-prefix? arg (ps-owner-prefix property-owner)) false) (ps-set-field property-owner 'entry (host-relative arg (ps-owner-prefix property-owner))) unit) unit)
  (if (eq? event "property-refresh") (ps-property-deps "property-refresh-pin") unit)
  (if (eq? event "property-remove") (ps-property-deps "property-remove-pin") unit)
  (if (eq? event "property-refresh-pin") (ps-update-pin arg false) unit)
  (if (eq? event "property-remove-pin") (ps-update-pin arg true) unit)
  (if (eq? event "choose-startup") (choose-action "Startup project" "set-startup" (cons '("No startup project" "") (map (fn (p) (let ((name (host-project-from-manifest p))) (list name name))) (ps-solution-projects)))) unit)
  (if (eq? event "set-startup") (ps-startup-set arg) unit)))LAXIS"));
    return declaration;
}
const List& original_studio_chat_observe() {
    static const auto declaration=list(read_one(R"LAXIS((defn chat-observe (event arg)
    (if (eq? event "chat-attachment-result") (set chat-attachment-label arg) unit)
    (if (eq? event "chat-usage") (set chat-usage arg) unit)
    (if (eq? event "chat-memory-result")
        (let ((parsed (host-layout-read arg)))
            (if (car parsed)
                (let ((data (at parsed 1)))
                    (if (if (eq? (car data) project) (eq? (at data 1) chat-shell) false)
                        (do (set chat-history (at data 2)) (set chat-draft "") (set chat-usage (at data 3))) unit)) unit)) unit)
    (if (eq? event "chat-restored")
        (let ((parsed (host-layout-read arg)))
            (if (car parsed) (do (set chat-history (at parsed 1)) (set chat-draft "")) unit)) unit)
    (if (eq? event "chat-delta") (set chat-draft (text+ chat-draft arg)) unit)
    (if (eq? event "chat-progress") (chat-add "activity" arg) unit)
    (if (eq? event "chat-steer-accepted") (chat-add "user" (text+ "Steering: " arg)) unit)
    (if (eq? event "chat-steer-rejected") (set chat-state arg) unit)
    (if (eq? event "chat-retry") (do (chat-flush "") (chat-add "activity" arg)) unit)
    (if (eq? event "chat-diff") (do (chat-add "diff" arg) (set changes-output (text+ changes-output "\n" arg)) (if (> (text-length changes-output) 64000) (set changes-output (text-slice changes-output (- (text-length changes-output) 64000) (text-length changes-output))) unit)) unit)
    (if (eq? event "chat-segment") (chat-flush arg) unit)
    (if (eq? event "chat-answer") (do (chat-flush arg) (set chat-answer arg) (set chat-working false) (set chat-state (if (text-prefix? arg "Task paused:") "Task paused. Review the saved checkpoint." "Response completed. Review any file changes."))) unit)
    (if (eq? event "chat-error") (do (chat-flush "") (chat-add "error" arg) (set chat-working false) (set chat-state arg)) unit)))LAXIS"));
    return declaration;
}
const List& original_studio_agent_command() {
    static const auto declaration=list(read_one(R"LAXIS((defn chat-agent-command (event arg)
    (if (eq? event "chat-command-proposal") (chat-agent-propose arg) unit)
    (if (not chat-working)
        (do
            (if (eq? event "chat-agent-select") (chat-agent-selector) unit)
            (if (eq? event "chat-agent-selected")
                (if (eq? arg "!create") (prompt-action "Create agent" "Unique name (e.g. builder)" "chat-agent-new-id" "")
                    (if (eq? arg "!flow") (chat-agent-flow)
                        (if (null? (ag-profile chat-agents arg)) unit (chat-agent-select-id arg)))) unit)
            (if (eq? event "chat-agent-new-id")
                (if (if (ag-id? arg) (null? (ag-profile chat-agents arg)) false)
                    (do (set chat-agent-new arg) (prompt-action (text+ "Role for @" arg) "Reusable role and instructions" "chat-agent-new-role" ""))
                    (set chat-state "Invalid or duplicate agent name")) unit)
            (if (eq? event "chat-agent-new-role")
                (let ((n (length (ag-profiles chat-agents))))
                    (if (chat-agent-save (ag-with-profile chat-agents (list chat-agent-new arg "inherit" "inherit" (+ 20 (* 174 (% n 2))) (+ 20 (* 100 (/ n 2))) nil)))
                        (do (chat-agent-select-id chat-agent-new) (set chat-agent-edit chat-agent-new) (chat-agent-menu)) unit)) unit)
            (if (eq? event "chat-agent-flow") (chat-agent-flow) unit)
            (if (eq? event "chat-agent-edit") (if (null? (ag-profile chat-agents arg)) unit (do (set chat-agent-edit arg) (chat-agent-menu))) unit)
            (if (eq? event "chat-agent-option")
                (do
                    (if (eq? arg "role") (prompt-action "Agent role" "Reusable instructions" "chat-agent-role" (at (ag-profile chat-agents chat-agent-edit) 1)) unit)
                    (if (eq? arg "model") (choose-action "Agent model" "chat-agent-model" (cons '("Inherit caller / selected model" "inherit") chat-models)) unit)
                    (if (eq? arg "access") (choose-action "Agent permissions (cannot exceed chat/caller)" "chat-agent-access" '(("Read only" "read") ("Inherit authorized permissions" "inherit"))) unit)
                    (if (eq? arg "commands") (chat-agent-command-menu) unit)
                    (if (eq? arg "connect") (choose-action "May call this agent" "chat-agent-connect" (map (fn (p) (list (text+ "@" (car p)) (car p))) (filter (fn (p) (not (eq? (car p) chat-agent-edit))) (ag-profiles chat-agents)))) unit)
                    (if (eq? arg "disconnect") (choose-action "Remove delegation edge" "chat-agent-disconnect" (map (fn (id) (list (text+ "@" id) id)) (ag-targets chat-agents chat-agent-edit))) unit)
                    (if (eq? arg "select") (chat-agent-select-id chat-agent-edit) unit)
                    (if (eq? arg "delete") (choose-action (text+ "Delete @" chat-agent-edit " and its commands and edges?") "chat-agent-delete" '(("Delete" "yes") ("Cancel" "no"))) unit)
                    (if (eq? arg "flow") (chat-agent-flow) unit)) unit)
            (if (eq? event "chat-agent-role") (if (chat-agent-update-field 1 arg) (chat-agent-menu) unit) unit)
            (if (eq? event "chat-agent-model") (if (chat-agent-update-field 2 arg) (chat-agent-menu) unit) unit)
            (if (eq? event "chat-agent-access") (if (chat-agent-update-field 3 arg) (chat-agent-menu) unit) unit)
            (if (eq? event "chat-agent-delete") (if (eq? arg "yes") (do (chat-agent-save (ag-without-profile chat-agents chat-agent-edit)) (chat-agent-flow)) unit) unit)
            (if (eq? event "chat-agent-connect") (if (chat-agent-save (ag-with-edge chat-agents chat-agent-edit arg)) (chat-agent-flow) unit) unit)
            (if (eq? event "chat-agent-disconnect") (if (chat-agent-save (ag-without-edge chat-agents chat-agent-edit arg)) (chat-agent-flow) unit) unit)
            (if (member? event '("chat-agent-move" "chat-agent-edge"))
                (let ((r (host-layout-read arg)))
                    (if (car r) (let ((data (at r 1)))
                        (if (if (list? data) (= (length data) (if (eq? event "chat-agent-move") 3 2)) false)
                            (if (chat-agent-save (if (eq? event "chat-agent-move") (ag-move chat-agents (car data) (at data 1) (at data 2)) (ag-with-edge chat-agents (car data) (at data 1)))) (chat-agent-flow) unit) unit)) unit)) unit)
            (if (eq? event "chat-agent-command-selected")
                (if (eq? arg "!new") (prompt-action "New #command" "Name without #" "chat-agent-command-name" "")
                    (if (eq? arg "!back") (chat-agent-menu)
                        (do (set chat-agent-command-name arg) (choose-action (text+ "#" arg) "chat-agent-command-option" '(("Edit instructions" "edit") ("Delete command" "delete")))))) unit)
            (if (eq? event "chat-agent-command-name")
                (if (ag-command-name? arg) (do (set chat-agent-command-name arg) (prompt-action (text+ "Instructions for #" arg) "What should this command do?" "chat-agent-command-value" "")) (set chat-state "Invalid or reserved command name")) unit)
            (if (eq? event "chat-agent-command-option")
                (if (eq? arg "edit") (prompt-action (text+ "Instructions for #" chat-agent-command-name) "Reusable instructions" "chat-agent-command-value" (at (ag-command (ag-profile chat-agents chat-agent-edit) chat-agent-command-name) 1))
                    (if (eq? arg "delete") (do (chat-agent-save (ag-without-command chat-agents chat-agent-edit chat-agent-command-name)) (chat-agent-command-menu)) unit)) unit)
            (if (eq? event "chat-agent-command-value")
                (if (ag-command? (list chat-agent-command-name arg)) (if (chat-agent-save (ag-with-command chat-agents chat-agent-edit chat-agent-command-name arg)) (chat-agent-command-menu) unit) (set chat-state "Invalid command instructions")) unit)
            (if (eq? event "chat-agent-review")
                (if (null? chat-agent-proposal) unit (choose-action (text+ "Save @" (car chat-agent-proposal) " #" (at chat-agent-proposal 1) "?\n" (at chat-agent-proposal 2)) "chat-agent-review-result" '(("Approve" "yes") ("Discard" "no")))) unit)
            (if (eq? event "chat-agent-review-result")
                (if (null? chat-agent-proposal) unit (do (if (eq? arg "yes") (chat-agent-save-report (ag-with-command chat-agents (car chat-agent-proposal) (at chat-agent-proposal 1) (at chat-agent-proposal 2)) "Approved command saved") unit) (set chat-agent-proposal nil))) unit)) unit)))LAXIS"));
    return declaration;
}
const List& original_studio_project_command() {
    static const auto declaration=list(read_one(R"LAXIS((defn ps-command (event arg)
  (if (eq? event "tree-toggle") (ps-toggle-folder arg) unit)
  (if (eq? event "project-menu") (ps-menu) unit)
  (if (eq? event "project-setup") (open-file (ps-root)) unit)
  (if (eq? event "solution-setup")
    (let ((r (ps-workspace-read)))
      (if (car r) (open-file (at r 2)) (set status (at r 1)))) unit)
  (if (eq? event "choose-profile") (choose-action "Build configuration" "set-profile" '(("Debug" "Debug") ("Release" "Release"))) unit)
  (if (eq? event "set-profile")
    (if (member? arg '("Debug" "Release"))
      (do (set profile (if (eq? arg "Release") 'Release 'Debug))
        (host-write ps-build-profile-path (text+ (list 'lxd '(kind build-profile) '(name "build-profile") (list 'payload profile))))
        (set status (text+ "Profile: " profile))) unit) unit)
  (if (eq? event "build-solution") (ps-build-solution) unit)
  (if (eq? event "rebuild-project") (let ((result (agent-task project "rebuild" "" (text+ profile)))) (set output (at result 1))) unit)
  (if (eq? event "clean-project") (let ((result (agent-task project "clean" "" (text+ profile)))) (set output (at result 1)) (set panel "Output")) unit)
  (if (eq? event "module-menu") (choose-action "Choose module" "module-select" (map (fn (p) (list p p)) (ps-modules project-prefix))) unit)
  (if (eq? event "module-select") (if (member? arg (ps-modules project-prefix)) (ps-module-menu arg) unit) unit)
  (if (eq? event "module-setup") (if (member? selected-module (ps-modules project-prefix)) (open-file selected-module) unit) unit)
  (if (eq? event "module-build") (ps-build selected-module false) unit)
  (if (eq? event "module-rebuild") (ps-build selected-module true) unit)
  (if (eq? event "module-clean") (ps-clean selected-module) unit)
  (if (eq? event "project-dependency") (ps-choose-dependency (ps-root) "project-dependency-add") unit)
  (if (eq? event "module-dependency") (ps-choose-dependency selected-module "module-dependency-add") unit)
  (if (eq? event "project-dependency-add") (ps-add-dependency (ps-root) arg) unit)
  (if (eq? event "module-dependency-add") (ps-add-dependency selected-module arg) unit)
  (if (eq? event "run-project-plan") (ps-run-plan) unit)
  (if (eq? event "project-tests") (ps-test-plan (ps-root)) unit)
  (if (eq? event "module-tests") (ps-test-plan selected-module) unit)
  (if (eq? event "project-apk") (ps-project-apk) unit)))LAXIS"));
    return declaration;
}
const List& original_studio_terminal_command() {
    static const auto declaration=list(read_one(R"LAXIS((defn terminal-command (event arg)
  (if (eq? event "show-terminal") (do (set panel "Terminal") (set bottom-visible true) (set build-action (list "terminal-manage" project "display"))) unit)
  (if (if (eq? event "panel") (eq? arg "Terminal") false) (set build-action (list "terminal-manage" project "display")) unit)
  (if (eq? event "switch-project") (set terminal-output "Select Terminal to view this project's shell.") unit)
  (if (eq? event "terminal-menu") (choose-action "Terminal session" "terminal-action" '(("Refresh" "display") ("Reset shell" "reset") ("Close session" "close") ("Clear output" "clear"))) unit)
  (if (member? event '("terminal-new" "terminal-next" "terminal-history" "terminal-stop" "terminal-clear"))
      (set build-action (list "terminal-manage" project (text-slice event 9 (text-length event)))) unit)
  (if (eq? event "terminal-action") (if (member? arg '("display" "reset" "close" "clear")) (set build-action (list "terminal-manage" project arg)) unit) unit)
  (if (eq? event "terminal-run") (if (eq? arg "") unit (do (set panel "Terminal") (set bottom-visible true) (set build-action (list "terminal-run" project arg)))) unit)
  (if (eq? event "terminal-result") (set terminal-output (text+ terminal-output "\n" arg)) unit)
  (if (eq? event "terminal-replace")
      (let ((sep (text-find arg "\n")))
          (if (< sep 0) unit (if (eq? (text-slice arg 0 sep) project) (set terminal-output (text-slice arg (+ sep 1) (text-length arg))) unit))) unit)))LAXIS"));
    return declaration;
}
bool original_studio_chat_body(const Value& signature,std::span<const Value> body) {
    static const auto declaration=list(laxis::native::artifact::original_studio_chat_command());
    return body.size()==declaration.size()-3 && signature==declaration[2] &&
        std::equal(body.begin(),body.end(),declaration.begin()+3);
}
const List& studio_outer_view_definition() {
    static const auto original=list(read_one(R"LAXIS((defn view () (list dark (col 1 (list (ide-version-row) (if (%g-wiki-open?) (%g-wiki-view) (if git-conflict-active (col 1 (list (row -38 (list (button -72 "panel" "Back" "git-conflict-close" "") (label 1 "heading" "Conflict resolver"))) (git-conflict-view 1))) (if git-diff-focused (git-diff-workspace) (if chat-focused (col 1 (list (row -40 (list (button -72 "panel" "Back" "chat-focus" "") (label 1 "heading" "ChatGPT"))) (layout-render-section 'chat -80) (chat-body 1))) (if (adaptive-enabled?) (layout-render-section (adaptive-variant) 1) (layout-render-section 'root 1)))))))) build-action buffer chat-working active (if (adaptive-enabled?) (text+ (adaptive-variant)) "legacy") layout-message (layout-style-model layout-current) (layout-palette layout-current dark) layout-accessory-enabled)))LAXIS"));
    return original;
}
const List& studio_project_fields_definition() {
    static const auto original=list(read_one(R"LAXIS((defn ps-valid-fields? (doc)
  (let ((name (ps-field doc 'name nil)) (entry (ps-field doc 'entry nil)) (sources (ps-field doc 'sources nil)) (deps (ps-field doc 'dependencies nil)) (modules (ps-field doc 'modules nil)) (profiles (ps-field doc 'profiles nil)) (tests (ps-field doc 'tests nil)) (exports (ps-field doc 'exports nil)))
    (sequence-all? (fn (x) x)
      (list (if (host-text? name) (host-project-name? name) false)
        (ps-valid-version? (ps-field doc 'version nil))
        (if (host-text? entry) (if (eq? entry "") true (ps-source-name? entry)) false)
        (if (eq? sources 'auto) (eq? (car doc) 'project)
          (if (ps-all? ps-source-name? sources) (if (eq? entry "") true (member? entry sources)) false))
        (if (eq? (car doc) 'project)
          (if (ps-all? (fn (name) (if (host-text? name) (host-project-name? name) false)) modules) (= (length modules) (length (ps-unique modules))) false) true)
        (if (ps-all? ps-valid-dep? deps)
          (if (eq? (car doc) 'project)
            (sequence-all? (fn (dep)
              (let ((path (car dep)))
                (if (text-prefix? path "modules/") false
                  (not (text-prefix? path (text+ "projects/" name "/modules/")))))) deps) true) false)
        (if (ps-all? ps-profile? profiles) (if (= (length profiles) 2) (if (member? 'Debug (map car profiles)) (member? 'Release (map car profiles)) false) false) false)
        (ps-all? host-text? tests) (ps-all? symbol? exports))))))LAXIS"));
    return original;
}
#endif
class LexicalControl {
    laxis::native::PairMachineSink* sink_;
    ControlPlan plan_;
    native_pair::LexicalControlSections* sections_;
    unsigned private_sites_=0;
    std::optional<Value> pending_local_;
    bool inside_try_=false;
    unsigned owned_closure_depth_=0;
    bool inside_parallel_branch_=false;
    bool sequence_part_=false;
    bool compiling_sequence_closure_=false;
    bool collection_expression_=false;
#ifdef LAXIS_PORT_AOT
    bool exact_partial_residual_=false;
    bool exact_control_perform_=false;
    bool exact_control_compile_=false;
    bool exact_studio_sync_project_=false;
    bool exact_effect_error(const List& form) const {
        static const auto effect_error=list(read_one("(error (text+ \"Unhandled control effect: \" name))"));
        static const auto syntax_error=list(read_one("(error (text+ \"Unsupported control syntax: \" head))"));
        static const auto project_error=list(read_one("(error (at r 1))"));
        return (exact_control_perform_ && form==effect_error) ||
            (exact_control_compile_ && form==syntax_error) ||
            (exact_studio_sync_project_ && form==project_error);
    }
    void enable_residual_selector(const Value& signature,const Value& source) {
        static const auto original=list(read_one(R"LAXIS((defn partial-residual (expression constants depth)
    (if (< depth 1) (error "Partial residualization limit")
        (if (symbol? expression) (meta-get constants expression expression)
            (if (cons? expression)
                (if (meta-headed? expression 'quote) expression
                (if (meta-headed? expression 'let) (partial-residual-let expression constants depth)
                (if (meta-headed? expression 'if)
                    (let ((condition (partial-residual (at expression 1) constants (- depth 1))))
                        (if (eq? condition true) (partial-residual (at expression 2) constants (- depth 1))
                            (if (eq? condition false) (partial-residual (at expression 3) constants (- depth 1))
                                (list 'if condition (partial-residual (at expression 2) constants (- depth 1)) (partial-residual (at expression 3) constants (- depth 1))))))
                (if (if (meta-integer-op? (car expression)) (= (length expression) 3) false)
                    (let ((a (partial-residual (at expression 1) constants (- depth 1))) (b (partial-residual (at expression 2) constants (- depth 1))))
                        (if (if (integer? a) (integer? b) false) (funcall (eval (car expression)) a b) (list (car expression) a b)))
                    expression))))
                expression)))))LAXIS"));
        static const auto partial=list(read_one(R"LAXIS((defn meta-partial (expression constants depth)
    (if (= depth 0) (error "Partial evaluation nesting limit")
        (if (symbol? expression) (meta-get constants expression expression)
            (if (cons? expression)
                (if (meta-headed? expression 'if)
                    (if (= (length expression) 4)
                        (let ((condition (meta-partial (at expression 1) constants (- depth 1))))
                            (if (eq? condition true) (meta-partial (at expression 2) constants (- depth 1))
                                (if (eq? condition false) (meta-partial (at expression 3) constants (- depth 1))
                                    (list 'if condition (meta-partial (at expression 2) constants (- depth 1)) (meta-partial (at expression 3) constants (- depth 1))))))
                        (error "Invalid conditional"))
                    (if (if (meta-integer-op? (car expression)) (= (length expression) 3) false)
                        (let ((a (meta-partial (at expression 1) constants (- depth 1))) (b (meta-partial (at expression 2) constants (- depth 1))))
                            (if (if (integer? a) (integer? b) false)
                                (funcall (eval (car expression)) a b) (list (car expression) a b)))
                        (error "Partial evaluator supports pure binary integer operations and if only")))
                (if (integer? expression) expression (if (if (eq? expression true) true (eq? expression false)) expression (error "Unsupported partial evaluation value"))))))))LAXIS"));
        exact_partial_residual_=(signature==original[2] && source==original[3]) ||
            (signature==partial[2] && source==partial[3]);
        static const auto effect=list(read_one(R"LAXIS((defn control-perform (handlers name payload continuation)
    (let ((handler (meta-assoc name handlers)))
        (if (null? handler) (error (text+ "Unhandled control effect: " name))
            (funcall (at handler 1) payload continuation)))))LAXIS"));
        exact_control_perform_=signature==effect[2] && source==effect[3];
        static const auto control=list(read_one(R"LAXIS((defn control-compile (expression continuation handlers)
    (if (cons? expression)
        (let ((head (car expression)))
            (if (eq? head 'quote) `(funcall ,continuation ,expression)
            (if (eq? head 'if)
                (control-bind (at expression 1) handlers
                    (fn (condition) `(if ,condition
                        ,(control-compile (at expression 2) continuation handlers)
                        ,(control-compile (at expression 3) continuation handlers))))
            (if (eq? head 'do) (control-sequence (cdr expression) continuation handlers)
            (if (eq? head 'fn) (control-lambda expression continuation)
            (if (eq? head 'let) (control-let expression continuation handlers)
            (if (eq? head 'set) (control-set expression continuation handlers)
            (if (eq? head 'loop) (control-loop expression continuation handlers)
            (if (eq? head 'call/cc) (control-callcc expression continuation handlers)
            (if (eq? head 'perform) (control-effect expression continuation handlers)
            (if (eq? head 'funcall) (control-application (cdr expression) continuation handlers)
            (if (control-unsupported? head) (error (text+ "Unsupported control syntax: " head))
                (control-application expression continuation handlers)))))))))))))
        `(funcall ,continuation ,expression))))LAXIS"));
        exact_control_compile_=signature==control[2] && source==control[3];
        static const auto sync_project=list(read_one(R"LAXIS((defn ps-sync-project-list (name)
  (let ((r (ps-workspace-read)))
    (if (car r)
      (let ((doc (at r 1)) (path (text+ "projects/" name "/" name ".lxp")))
        (let ((members (ps-field doc 'projects nil)))
          (if (member? path members) unit
            (let ((descriptor (at r 2)))
              (host-write descriptor
                (text+ (cons 'workspace
                  (map (fn (field) (if (eq? (car field) 'projects) (list 'projects (append members (list path))) field)) (cdr doc)))))))))
      (if (eq? (at r 1) "Workspace descriptor missing") unit (error (at r 1)))))))LAXIS"));
        exact_studio_sync_project_=signature==sync_project[2] && source==sync_project[3];
    }
#endif
    bool text_expression_=false;
    bool branching_number_test_=false;
    bool scoped_order_test_=false;
    bool scoped_identity_test_=false;
    bool predicate_expression_=false;
    bool reader_expression_=false;
    std::optional<unsigned> self_loop_;
    unsigned self_returns_=0, self_backedges_=0, named_calls_=0;
    bool studio_test_items_=false;
#ifdef LAXIS_PORT_AOT
    bool assistant_gateway_tail_=false;
    bool assistant_trim_tail_=false;
#endif
    std::vector<std::string> locals_;
    std::vector<unsigned> local_slots_;
    static constexpr unsigned wide_operand_base=3, wide_operand_count=8, wide_site_limit=384;
    static constexpr unsigned renderer_site_limit=512;
    static constexpr unsigned agent_menu_site_limit=1024;
    static constexpr unsigned chat_command_site_limit=1536;
    std::bitset<chat_command_site_limit> cell_slots_;
    bool original_chat_command_=false;
    unsigned wide_operand_capacity_=wide_operand_count;
    bool original_agent_menu_=false;
    bool original_legacy_renderer_=false;
    bool wide_layout_frame_=false;
    unsigned wide_operand_base_=wide_operand_base;
    bool studio_project_fields_=false;
    bool studio_outer_view_=false;
    bool assistant_journal_state_=false;

    void reserve_studio_project_fields(const Value& signature,const Value& source) {
#ifdef LAXIS_PORT_AOT

        const auto& state=original_assistant_journal_state_definition();
        assistant_journal_state_=signature==state[2] && source==state[3];
        const auto& view=studio_outer_view_definition();
        studio_outer_view_=signature==view[2] && source==view[3];
        const auto& original=studio_project_fields_definition();
        if (signature==original[2] && source==original[3]) {
            studio_project_fields_=true;
            (void)slot(); // Keep the native compiler's exact-plan marker site.
        }
#endif
    }

    void reserve_wide_layout_operands(const Value& signature,const Value& source) {
#ifdef LAXIS_PORT_AOT
        static const auto original=list(read_one(R"LAXIS((defn layout-node? (n scope depth)
  (if (> depth 20) false (if (not (list? n)) false (if (< (length n) 2) false
  (let ((kind (car n)) (size (at n 1)) (args (cdr (cdr n))))
    (if (eq? kind 'when)
      (if (eq? scope 'root) (if (= (length n) 3) (if (member? size '(sidebar bottom dock-sidebar dock-right dock-bottom dock-chat)) (layout-node? (at n 2) 'conditional (+ depth 1)) false) false) false)
      (if (layout-size? size) (if (member? kind '(row col scroll hscroll))
    (if (null? args) false (sequence-all? (fn (x) (layout-node? x scope (+ depth 1))) args))
    (if (eq? kind 'file-tabs)
    (if (= (length args) 2) (if (member? (car args) '(horizontal vertical)) (if (layout-size? (at args 1)) (< (at args 1) 0) false) false) false)
    (if (eq? kind 'part)
    (if (= (length args) 1) (layout-part? (car args) scope) false)
    (if (member? kind '(nav tab destination))
    (if (= (length args) 1) (if (eq? kind 'destination) (if (member? scope '(navigation rail)) (member? (car args) '("Files" "Editor" "Console" "ChatGPT" "Tools")) false) (member? (car args) (if (eq? kind 'nav) layout-navs layout-panels))) false)
    (if (eq? kind 'label)
    (if (= (length args) 2) (if (member? (car args) layout-roles) (host-text? (at args 1)) false) false)
    (if (eq? kind 'field)
    (if (= (length args) 2) (if (host-text? (car args)) (member? (at args 1) '("eval" "debug-break" "debug-watch" "search")) false) false)
    (if (eq? kind 'button)
    (if (= (length args) 4) (if (sequence-all? host-text? args) (if (member? (car args) layout-roles) (member? (at args 2) layout-events) false) false) false)
    false))))))) false))))))))LAXIS"));
        const auto& renderer=native_pair::studio_legacy_renderer_definition();
        original_legacy_renderer_=signature==renderer[2] && source==renderer[3];
        if ((signature==original[2] && source==original[3]) || original_legacy_renderer_) {
            wide_layout_frame_=true;
            // Keep the existing eight scratch registers at slots 3..10.
            if (original_legacy_renderer_) (void)slot();
            for (unsigned n=0;n<wide_operand_count;++n) (void)slot();
        }
#endif
    }
    // Search only code positions. A nested parameter or let binder shadows
    // this name, but nested let initializers still run in the outer scope.
    static bool assigns_local(const Value& expression,const Value& name,unsigned depth=0) {
        if (depth>=24 || !std::holds_alternative<Pair>(expression.data) || !is_list(expression)) return false;
        const auto form=list(expression);
        if (form.empty() || form[0]==Value(Symbol{"quote"})) return false;
        auto body=form.begin()+1;
        if (form[0]==Value(Symbol{"set"}) && form.size()==3 && form[1]==name) return true;
        if (form.size()>=3 && form[0]==Value(Symbol{"fn"}) && is_list(form[1])) {
            const auto params=list(form[1]);
            if (std::find(params.begin(),params.end(),name)!=params.end()) return false;
            body=form.begin()+2;
        }
        if (form.size()>=3 && form[0]==Value(Symbol{"let"}) && is_list(form[1])) {
            bool shadowed=false;
            for (const auto& entry:list(form[1])) {
                if (!is_list(entry)) continue;
                const auto binding=list(entry);
                if (binding.size()!=2) continue;
                if (assigns_local(binding[1],name,depth+1)) return true;
                shadowed |= binding[0]==name;
            }
            if (shadowed) return false;
            body=form.begin()+2;
        }
        return std::any_of(body,form.end(),[&](const auto& part) {return assigns_local(part,name,depth+1);});
    }
    using Path=std::vector<Value>;
    using Thunk=laxis::native::PairThunk;

    static Path append_path(Path path,const Value& form) {
        path.push_back(form);
        return path;
    }
    static void same_scope(Path& path,const Value& form) { path.back()=form; }
    unsigned slot(ControlSite site={}) {
        // Site IDs here are full immediate operands, not compact indexed
        // operands or BigInt bit masks. Keep a distinct bounded plan budget.
        // Indexed operands use one byte. Recursive bodies and owned closure
        // groups can use the full space; the other plans keep their bound.
        const auto limit=original_chat_command_ ? chat_command_site_limit :
            original_agent_menu_ ? agent_menu_site_limit :
            original_legacy_renderer_ ? renderer_site_limit :
            wide_layout_frame_ ? wide_site_limit :
            (plan_.scoped_recursion || plan_.owned_closures) ? 256u : 192u;
        if (plan_.sites.size()>=limit)
            throw Error("managed lexical loop source has too many sites");
        const auto result=static_cast<unsigned>(plan_.sites.size());
        plan_.sites.push_back(std::move(site));
        return result;
    }
    void emit(Thunk op,unsigned out,std::initializer_list<std::uint64_t> args={}) {
        if (!sink_) return;
        sink_->frame();
        sink_->argument(1,out);
        unsigned reg=2;
        for (auto arg:args) sink_->argument(reg++,arg);
        sink_->call(op);
    }
    void guard(ControlSite site) { emit(Thunk::TailGuard,slot(std::move(site))); }
    unsigned reserve_local(const Value& name) {
        if (!standalone_callable_name(name) && !(plan_.ordered_body && ordinary_lexical_value_name(name)))
            throw Error("invalid managed lexical loop name");
        const auto& key=symbol(name);
        if (key.starts_with('&')) throw Error("invalid managed lexical loop name");
        if (std::find(locals_.begin(),locals_.end(),key)!=locals_.end())
            throw Error("managed lexical loop does not admit shadowing");
        const auto index=slot();
        locals_.push_back(key);
        local_slots_.push_back(index);
        return index;
    }
    struct IndexedOperands {
#ifdef LAXIS_PORT_AOT
        // Text joins may use every byte-indexed operand. Layout spill
        // scratch still has its own smaller, unchanged prologue budget.
        std::array<unsigned,native_pair::assistant_diagnostic_text_operands> values{};
#else
        std::array<unsigned,wide_operand_count+1> values{};
#endif
        std::size_t count=0;
        IndexedOperands()=default;
        IndexedOperands(std::initializer_list<unsigned> initial) {
            for (const auto slot:initial) push_back(slot);
        }
        void push_back(unsigned slot) {
            if (count==values.size()) throw Error("managed indexed operand arity limit");
            values[count++]=slot;
        }
        std::size_t size() const { return count; }
        unsigned operator[](std::size_t n) const { return values[n]; }
    };
    unsigned wiki_indexed(Thunk thunk,unsigned out,const IndexedOperands& inputs,unsigned site=0) {
        if (sink_) {
            std::string packed;
            packed.reserve(inputs.size());
            for (std::size_t n=0;n<inputs.size();++n) {
                auto source=inputs[n];
                if (source>255) {
                    if (!wide_layout_frame_ || n>=wide_operand_capacity_)
                        throw Error("native indexed argument exceeds the compact operand range");
                    // Byte-indexed thunks keep the old ABI. A wide function
                    // snapshots a large site into its reserved low scratch.
                    const auto scratch=wide_operand_base_+static_cast<unsigned>(n);
                    emit(Thunk::Copy,scratch,{source});
                    source=scratch;
                }
                packed.push_back(static_cast<char>(source));
            }
            sink_->frame();
            sink_->argument(1,out);
            sink_->data(packed);
            sink_->argument(3,inputs.size());
            if (thunk==Thunk::InvokeVerifiedArgs) sink_->argument(4,site);
            sink_->call(thunk);
        }
        return out;
    }
    std::optional<unsigned> lexical_body_value(const List& items,Path path,unsigned depth,bool tail) {
        using Kind=ControlSite::Kind;
        const auto* op=std::get_if<Symbol>(&items.front().data);
        if (!op || op->lexical_context) return {};
        const auto name=op->name();
        const auto child=[&](std::size_t n) { return value(items[n],append_path(path,items[n]),depth+1); };
        if (name=="do" && items.size()>=2) {
            guard({Kind::Syntax,{},name,0,path});
            for (std::size_t n=1;n+1<items.size();++n) (void)child(n);
            same_scope(path,items.back());
            return value(items.back(),std::move(path),depth+1,tail);
        }
        if (name=="let-values" && items.size()>=3 && is_list(items[1])) {
            guard({Kind::Syntax,{},name,0,path});
            const auto prior=locals_.size();
            std::vector<std::string> names;
            std::vector<unsigned> positions;
            for (const auto& entry:list(items[1])) {
                const auto binding=list(entry);
                if (binding.size()!=2 || !is_list(binding[0]))
                    throw Error("invalid native multiple-value binding");
                const auto input=value(binding[1],append_path(path,binding[1]),depth+1);
                const auto first=static_cast<unsigned>(plan_.sites.size());
                for (const auto& name:list(binding[0])) {
                    if (!standalone_callable_name(name) ||
                        std::find(locals_.begin(),locals_.end(),symbol(name))!=locals_.end() ||
                        std::find(names.begin(),names.end(),symbol(name))!=names.end())
                        throw Error("invalid or shadowing native multiple-value name");
                    names.push_back(symbol(name));
                    positions.push_back(slot());
                }
                const auto count=static_cast<unsigned>(plan_.sites.size())-first;
                const auto binding_site=slot({Kind::BindValues,{},name,first,path,count});
                emit(Thunk::TailRebind,binding_site,{input});
            }
            locals_.insert(locals_.end(),names.begin(),names.end());
            local_slots_.insert(local_slots_.end(),positions.begin(),positions.end());
            for (std::size_t n=2;n+1<items.size();++n) (void)child(n);
            same_scope(path,items.back());
            const auto out=value(items.back(),std::move(path),depth+1,tail);
            locals_.resize(prior); local_slots_.resize(prior);
            return out;
        }
        if (name=="let" && items.size()>=3)
          if (const auto lexical=managed_lexical_let(List{items[0],items[1],items.back()},plan_.ordered_body)) {
            guard({Kind::Syntax,{},name,0,path});
            const auto prior=locals_.size();
            std::vector<std::string> names;
            if (plan_.ordered_body) {
                for (const auto& candidate:lexical->names) {
                    if (!ordinary_lexical_value_name(candidate) ||
                        std::find(names.begin(),names.end(),symbol(candidate))!=names.end())
                        throw Error("invalid or duplicate managed lexical name");
                    names.push_back(symbol(candidate));
                }
            } else {
                names=managed_params(Value(lexical->names));
                if (std::any_of(names.begin(),names.end(),[&](const auto& n) {
                    return std::find(locals_.begin(),locals_.end(),n)!=locals_.end();
                })) throw Error("shadowing managed Wiki local");
            }
            std::vector<unsigned> input;
            for (const auto& init:lexical->initializers)
                input.push_back(value(init,append_path(path,init),depth+1));
            if (plan_.owned_closures)
                for (std::size_t n=0;n<names.size();++n) {
                    const auto& binding=lexical->names[n];
                    if (!std::any_of(items.begin()+2,items.end(),[&](const auto& part) {
                            return assigns_local(part,binding);
                        })) continue;
                    const auto cell=slot({Kind::BindLexicalCell,{},names[n],0,path});
                    cell_slots_.set(cell);
                    emit(Thunk::TailRebind,cell,{input[n]});
                    input[n]=cell;
                }
            locals_.insert(locals_.end(),names.begin(),names.end());
            local_slots_.insert(local_slots_.end(),input.begin(),input.end());
            for (std::size_t n=2;n+1<items.size();++n) (void)child(n);
            same_scope(path,lexical->body);
            const auto out=value(lexical->body,std::move(path),depth+1,tail);
            locals_.resize(prior); local_slots_.resize(prior);
            return out;
        }
        return {};
    }
    unsigned parallel_group(const List& items,Path path,unsigned depth) {
        using Kind=ControlSite::Kind;
        if (inside_parallel_branch_ || items.size()!=3 || plan_.callbacks.size()>6)
            throw Error("unsupported native parallel branch group");
        guard({Kind::Syntax,{},"parallel",0,path});
        const auto group=static_cast<unsigned>(plan_.parallel_groups.size());
        plan_.parallel_groups.push_back({static_cast<unsigned>(plan_.callbacks.size()),local_slots_});
        inside_parallel_branch_=true;
        auto* outer=sink_;
        for (std::size_t n=1;n<items.size();++n) {
            laxis::native::PairMachineSink branch;
            if (outer) sink_=&branch;
            const auto result=value(items[n],{items[n]},depth+1);
            if (outer) {
                sink_->argument(0,0);
                sections_->callbacks.push_back(sink_->finish(static_cast<unsigned>(plan_.sites.size()),result,0,0).words);
                sink_=outer;
            }
            plan_.callbacks.push_back({items[n],{},result});
        }
        inside_parallel_branch_=false;
        const auto out=slot({Kind::ParallelInvoke,{},"parallel",group,std::move(path)});
        emit(Thunk::TailRebind,out,{0});
        return out;
    }

    unsigned wiki_inline_callback(const Value& source,Path path,unsigned depth) {
        const auto form=list(source);
        if (form.size()!=3 || form[0]!=Value(Symbol{"fn"}) || !is_list(form[1]) ||
            plan_.callbacks.size()>=8) throw Error("unsupported native Wiki inline callback");
        const auto prior=locals_.size();
        const auto params=list(form[1]);
        if (params.empty() || params.size()>2 ||
            (collection_expression_ && (params.size()!=1 ||
                std::find(locals_.begin(),locals_.end(),"fn")!=locals_.end())))
            throw Error("invalid native collection callback parameters or binding");
        guard({ControlSite::Kind::Syntax,{},"fn",0,append_path(path,form[0])});
        std::vector<unsigned> parameters;
        for (const auto& parameter:params) parameters.push_back(reserve_local(parameter));
        auto* outer=sink_;
        laxis::native::PairMachineSink child;
        if (outer) sink_=&child;
        const auto result=value(form[2],{form[2]},depth+1);
        if (outer) {
            sink_->argument(0,0);
            sections_->callbacks.push_back(sink_->finish(static_cast<unsigned>(plan_.sites.size()),result,0,0).words);
            sink_=outer;
        }
        locals_.resize(prior); local_slots_.resize(prior);
        const auto index=static_cast<unsigned>(plan_.callbacks.size());
        plan_.callbacks.push_back({source,std::move(parameters),result});
        return index;
    }

    unsigned scoped_comprehension(const List& items,Path path,unsigned depth) {
        using Kind=ControlSite::Kind;
        if (items.size()<3 || !is_list(items[1]) || plan_.callbacks.size()>=15 ||
            std::find(locals_.begin(),locals_.end(),"for/list")!=locals_.end())
            throw Error("invalid native comprehension");
        const auto clauses=list(items[1]);
        if (clauses.size()!=2 || !is_list(clauses[0]) || !is_list(clauses[1]))
            throw Error("native comprehension needs a generator and where");
        const auto binding=list(clauses[0]), predicate=list(clauses[1]);
        if (binding.size()!=2 || !ordinary_lexical_value_name(binding[0]) ||
            binding[0]==Value(Symbol{"where"}) || predicate.size()!=2 || predicate[0]!=Value(Symbol{"where"}))
            throw Error("invalid native comprehension clauses");
        guard({Kind::WikiBuiltinGuard,{},"for/list",0,append_path(path,items[0])});
        const auto source=value(binding[1],append_path(path,binding[1]),depth+1);
        const auto index=static_cast<unsigned>(plan_.callbacks.size());
        const auto locals=locals_.size();
        const auto parameter=slot();
        locals_.push_back(symbol(binding[0]));
        local_slots_.push_back(parameter);
        plan_.callbacks.push_back({predicate[1],{parameter},0});
        plan_.callbacks.push_back({items.back(),{parameter},0});
        if (sink_) { sections_->callbacks.emplace_back(); sections_->callbacks.emplace_back(); }
        const auto compile_section=[&](unsigned section,std::span<const Value> body) {
            auto* outer=sink_;
            laxis::native::PairMachineSink child;
            if (outer) sink_=&child;
            unsigned result=0;
            for (const auto& form:body) result=value(form,{form},depth+1);
            plan_.callbacks[section].result=result;
            if (outer) {
                sink_->argument(0,0);
                sections_->callbacks[section]=sink_->finish(static_cast<unsigned>(plan_.sites.size()),result,0,0).words;
                sink_=outer;
            }
        };
        compile_section(index,std::span(predicate).subspan(1));
        compile_section(index+1,std::span(items).subspan(2));
        locals_.resize(locals); local_slots_.resize(locals);
        const auto out=slot({Kind::WikiBuiltinInvoke,{},"for/list",index,std::move(path)});
        return wiki_indexed(Thunk::InvokeVerifiedArgs,out,{source},out);
    }

    std::optional<unsigned> wiki_value(const List& items,Path path,unsigned depth) {
        using Kind=ControlSite::Kind;
        const auto* op=std::get_if<Symbol>(&items.front().data);
        if (!op || op->lexical_context) return {};
        const auto name=op->name();
        const auto child=[&](std::size_t n) { return value(items[n],append_path(path,items[n]),depth+1); };
        if (std::find(locals_.begin(),locals_.end(),name)!=locals_.end())
            throw Error("shadowing managed Wiki operation");
        if (plan_.wiki_loader && name=="set" && items.size()==3 &&
            items[1]==Value(Symbol{"%wiki-tables"})) {
            if (!plan_.wiki_publish ||
                std::find(locals_.begin(),locals_.end(),"%wiki-tables")!=locals_.end())
                throw Error("only the Wiki loader may publish a native table snapshot");
            guard({Kind::Syntax,{},name,0,path});
            plan_.reads_wiki_tables=true;
            const auto snapshot=child(2);
            const auto out=slot({Kind::WikiPublish,{},"%wiki-tables",0,std::move(path)});
            emit(Thunk::TailRebind,out,{snapshot});
            return out;
        }
        if (plan_.wiki_loader &&
            (((name=="map" || name=="filter") && items.size()==3) || (name=="reduce" && items.size()==4) ||
             (name=="apply" && items.size()==3 && items[1]==Value(Symbol{"append"})) ||
             (name=="sorted-set" && items.size()==1) ||
             (name=="dictionary-from-pairs" && items.size()==2) ||
             (name=="text->codepoints" && items.size()==2) ||
             (name=="text+" && items.size()>=2 && items.size()<=4))) {
            guard({Kind::WikiBuiltinGuard,{},name,0,append_path(path,items.front())});
            IndexedOperands args;
            unsigned callback=~0u;
            std::size_t next=1;
            if (name=="apply") {
                if (std::find(locals_.begin(),locals_.end(),"append")!=locals_.end())
                    throw Error("shadowing managed Wiki append");
                guard({Kind::Primitive,ControlPrimitive::Append,"append",0,append_path(path,items[1])});
                const auto fn=slot({Kind::GlobalRead,{},"append",0,append_path(path,items[1])});
                emit(Thunk::TailRebind,fn,{0});
                args.push_back(fn);
                next=2;
            } else if (name=="map" || name=="reduce" || name=="filter") {
                if (std::holds_alternative<Pair>(items[1].data)) {
                    callback=wiki_inline_callback(items[1],append_path(path,items[1]),depth);
                    args.push_back(slot()); // filled by the scoped invocation
                } else {
                    if (name!="map" || items[1]!=Value(Symbol{"%wiki-check-entry"}))
                        throw Error("unsupported native Wiki named callback");
                    const auto member=slot({Kind::PrivateCapture,{},"%wiki-check-entry",1,append_path(path,items[1])});
                    emit(Thunk::CaptureVerifiedArgs,member,{1});
                    args.push_back(member);
                }
                next=2;
            }
            for (;next<items.size();++next) args.push_back(child(next));
            const auto out=slot({Kind::WikiBuiltinInvoke,{},name,callback,std::move(path)});
            return wiki_indexed(Thunk::InvokeVerifiedArgs,out,args,out);
        }
        for (const auto& [member,count]:native_pair::wiki_root_members)
            if (name==member && items.size()==count+1) {
                const auto target=slot({Kind::PrivateCapture,{},name,count,append_path(path,items.front())});
                emit(Thunk::CaptureVerifiedArgs,target,{count});
                IndexedOperands args;
                for (std::size_t i=1;i<items.size();++i) args.push_back(child(i));
                const auto site=slot({Kind::PrivateInvoke,{},name,target,std::move(path)});
                return wiki_indexed(Thunk::InvokeVerifiedArgs,target,args,site);
            }
        if ((name=="dictionary-contains?" && items.size()==3) ||
            (name=="dictionary-get" && (items.size()==3 || items.size()==4))) {
            guard({Kind::WikiDictionaryGuard,{},name,0,append_path(path,items.front())});
            const auto map=child(1);
            const auto key=child(2);
            const auto fallback=name=="dictionary-contains?" ? laxis::native::dictionary_contains_mode :
                items.size()==4 ? child(3) : laxis::native::no_dictionary_fallback;
            const auto out=slot({Kind::Invoke,{},name,0,std::move(path)});
            emit(Thunk::GuardedNamedDictionaryGet,out,{map,key,fallback});
            return out;
        }
        if (name=="text-length" && items.size()==2) {
            guard({Kind::WikiTextLengthGuard,{},name,0,append_path(path,items.front())});
            const auto input=child(1);
            const auto out=slot({Kind::Invoke,{},name,0,std::move(path)});
            emit(Thunk::GuardedNamedTextLength,out,{input});
            return out;
        }
        if (name=="list" && (items.size()==2 || (plan_.wiki_loader && items.size()<=8))) {
            guard({Kind::Primitive,ControlPrimitive::List,name,0,append_path(path,items.front())});
            IndexedOperands inputs;
            for (std::size_t i=1;i<items.size();++i) inputs.push_back(child(i));
            const auto out=slot({Kind::Invoke,ControlPrimitive::List,name,0,std::move(path)});
            return wiki_indexed(Thunk::List,out,inputs);
        }
        if (const auto* op=pair_operation(items.front()); op && op->accepts(items.size()-1) &&
            (name=="string?" || name=="symbol?" || name==">" ||
             (plan_.wiki_payload && (name=="list?" || name=="length" || name=="=")) ||
             (plan_.wiki_loader && (name=="<" || name=="cons")))) {
            guard({Kind::Primitive,op->binding,name,0,append_path(path,items.front())});
            const auto first=child(1);
            const auto second=items.size()==3 ? child(2) : 0;
            const auto out=slot({Kind::Invoke,op->binding,name,0,std::move(path)});
            if (items.size()==3) emit(op->thunk,out,{first,second});
            else emit(op->thunk,out,{first});
            return out;
        }
        return {};
    }
    unsigned quoted_template(const Value& fragment,const Path& path,unsigned depth,unsigned expression_depth,
                             unsigned level=1) {
        using Kind=ControlSite::Kind;
        if (depth>=48) throw Error("compiled quasiquote nesting limit");
        if (!std::holds_alternative<Pair>(fragment.data)) {
            const auto out=slot();
            plan_.literals.emplace_back(out,fragment);
            return out;
        }
        const auto first=car(fragment), rest=cdr(fragment);
        const bool quote=first==Value(Symbol{"quasiquote"}) || first==Value(Symbol{"syntax-quote"});
        const bool unquote=first==Value(Symbol{"unquote"});
        const bool splice=first==Value(Symbol{"unquote-splicing"});
        if (quote || unquote || splice) {
            const auto form=list(fragment);
            if (form.size()!=2) throw Error("incorrect quasiquote form arity");
            if (level==1 && unquote)
                return value(form[1],append_path(path,form[1]),expression_depth+1);
            if (level==1 && splice) throw Error("splice requires a list element");
            const auto inner=quoted_template(form[1],path,depth+1,expression_depth,quote ? level+1 : level-1);
            const auto out=slot({Kind::TemplateForm,{}, {},0,{first}});
            emit(Thunk::TailRebind,out,{inner});
            return out;
        }
        if (level==1 && std::holds_alternative<Pair>(first.data) &&
            car(first)==Value(Symbol{"unquote-splicing"})) {
            const auto hole=list(first);
            if (hole.size()!=2) throw Error("incorrect splice arity");
            const auto head=value(hole[1],append_path(path,hole[1]),expression_depth+1);
            // Validate before lowering/evaluating the tail, as the interpreter does.
            const auto checked=slot({Kind::TemplateSpliceHead,{}, {},0,path});
            emit(Thunk::TailRebind,checked,{head});
            const auto tail=quoted_template(rest,path,depth+1,expression_depth,level);
            const auto out=slot({Kind::TemplateSplice,{}, {},tail,path});
            emit(Thunk::TailRebind,out,{checked});
            return out;
        }
        // Literal atoms need no slots. Dynamic holes stay in source order.
        const bool literal_head=!std::holds_alternative<Pair>(first.data);
        const bool literal_tail=!std::holds_alternative<Pair>(rest.data);
        const auto head=literal_head ? 0u : quoted_template(first,path,depth+1,expression_depth,level);
        const auto tail=literal_tail ? 0u : quoted_template(rest,path,depth+1,expression_depth,level);
        const unsigned literals=(literal_head?1u:0u)|(literal_tail?2u:0u);
        const auto out=slot({Kind::TemplatePair,{}, {},tail,{fragment},literals});
        emit(Thunk::TailRebind,out,{head});
        return out;
    }
    unsigned forwarded_callable(const Value& source,Path path,unsigned depth) {
        if (std::holds_alternative<Pair>(source.data) && is_list(source)) {
            const auto form=list(source);
            if (form.size()==2 && form.front()==Value(Symbol{"eval"}))
                return scoped_builtin(form,std::move(path),depth,true);
        }
        return value(source,std::move(path),depth);
    }
    unsigned forwarded_call(const List& form,Path path,unsigned depth) {
        using Kind=ControlSite::Kind;
        const auto name=symbol(form.front());
        if (form.size()<(name=="apply" ? 3u : 2u) || form.size()>10 ||
            std::find(locals_.begin(),locals_.end(),name)!=locals_.end())
            throw Error("invalid or shadowed native forwarding operator");
        guard({Kind::WikiBuiltinGuard,{},name,0,append_path(path,form.front())});
#ifdef LAXIS_PORT_AOT
        // The original residualizer calls only a canonical integer operator
        // selected by meta-integer-op?. Use the scoped numeric ABI instead of
        // sending that fixed selector through the evaluator.
        static const auto residual_selector=list(read_one("(funcall (eval (car expression)) a b)"));
        if (exact_partial_residual_ && form==residual_selector) {
            if (std::find(locals_.begin(),locals_.end(),"eval")!=locals_.end() ||
                std::any_of(native_pair::symbolic_integer_operators.begin(),native_pair::symbolic_integer_operators.end(),
                    [&](const auto& operation) {
                        return std::find(locals_.begin(),locals_.end(),operation.first)!=locals_.end();
                    }))
                throw Error("shadowing managed arithmetic selector");
            const auto selector=list(form[1]);
            const auto operator_path=append_path(path,form[1]);
            guard({Kind::WikiBuiltinGuard,{},"eval",0,append_path(operator_path,selector.front())});
            const auto operation=value(selector[1],append_path(operator_path,selector[1]),depth+2);
            const auto callable=slot({Kind::ScopedNumericLookup,{},"eval",0,operator_path});
            emit(Thunk::TailRebind,callable,{operation});
            IndexedOperands args;
            for (std::size_t n=2;n<form.size();++n)
                args.push_back(value(form[n],append_path(path,form[n]),depth+1));
            const auto site=slot({Kind::ScopedNumericForwardInvoke,{},"funcall",callable,std::move(path)});
            return wiki_indexed(Thunk::InvokeVerifiedArgs,site,args,site);
        }
#endif
        const auto callable=forwarded_callable(form[1],append_path(path,form[1]),depth+1);
        IndexedOperands args;
        for (std::size_t n=2;n<form.size();++n)
            args.push_back(value(form[n],append_path(path,form[n]),depth+1));
        const auto out=slot({name=="apply" ? Kind::ScopedApplyInvoke : Kind::ScopedForwardInvoke,
                             {},name,callable,std::move(path)});
        return wiki_indexed(Thunk::InvokeVerifiedArgs,out,args,out);
    }
    unsigned scoped_builtin(const List& items,Path path,unsigned depth,bool needs_scope) {
        using Kind=ControlSite::Kind;
        const auto& name=symbol(items.front());
        if (std::find(locals_.begin(),locals_.end(),name)!=locals_.end())
            throw Error("shadowing managed builtin operation");
        const auto binding=slot({Kind::ScopedBuiltinCapture,{},name,0,append_path(path,items.front())});
        emit(Thunk::TailGuard,binding);
        IndexedOperands args;
        for (std::size_t n=1;n<items.size();++n)
            args.push_back(value(items[n],append_path(path,items[n]),depth+1));
        auto scope=~0u;
        if (needs_scope) {
            scope=static_cast<unsigned>(plan_.syntax_scopes.size());
            auto& bindings=plan_.syntax_scopes.emplace_back();
            for (std::size_t n=0;n<locals_.size();++n)
                bindings.emplace_back(locals_[n],local_slots_[n]);
        }
        const auto site=slot({Kind::ScopedBuiltinInvoke,{},name,binding,std::move(path),scope});
        return wiki_indexed(Thunk::InvokeVerifiedArgs,binding,args,site);
    }
    unsigned owned_closure(const Value& source,const List& form,Path path,unsigned depth) {
        using Kind=ControlSite::Kind;
        // CPS-generated expressions can contain more than eight distinct
        // continuations. Slot addressing still enforces the independent 256-site bound.
        constexpr std::size_t max_owned_closures=16;
        if (form.size()<3 || form.size()>34 || !is_list(form[1]) || plan_.callbacks.size()>=max_owned_closures ||
            std::find(locals_.begin(),locals_.end(),"fn")!=locals_.end())
            throw Error("invalid native closure");
        guard({Kind::Syntax,{},"fn",0,path});
        const auto outer_count=locals_.size();
        const auto params=list(form[1]);
        if (params.size()>8) throw Error("too many native closure parameters");
        std::vector<unsigned> parameters;
        for (const auto& param:params) {
            if (!ordinary_lexical_value_name(param) || symbol(param).starts_with('&') ||
                std::find(locals_.begin()+outer_count,locals_.end(),symbol(param))!=locals_.end())
                throw Error("invalid or duplicate native closure parameter");
            parameters.push_back(slot());
            locals_.push_back(symbol(param));
            local_slots_.push_back(parameters.back());
        }
        // Reserve the section before lowering: its body can create another closure.
        const auto index=static_cast<unsigned>(plan_.callbacks.size());
        plan_.callbacks.push_back({source,std::move(parameters),0});
        if (sink_) sections_->callbacks.emplace_back();
        auto* outer=sink_;
        laxis::native::PairMachineSink child;
        if (outer) sink_=&child;
        const auto first_site=plan_.sites.size();
        unsigned result=0;
        ++owned_closure_depth_;
        for (std::size_t n=2;n<form.size();++n) result=value(form[n],{form[n]},depth+1);
        --owned_closure_depth_;
        auto& closure=plan_.callbacks[index];
        closure.result=result;
        closure.body_count=static_cast<unsigned>(form.size()-2);
        // A nested closure's free local reads count as uses by its enclosing closure, too.
        for (std::size_t i=0;i<outer_count;++i) {
            const auto local=local_slots_[i];
            if (std::any_of(plan_.sites.begin()+first_site,plan_.sites.end(),[&](const auto& site) {
                    return site.slot==local && (site.kind==Kind::LocalRead ||
                        site.kind==Kind::ReadLexicalCell || site.kind==Kind::WriteLexicalCell);
                })) {
                if (cell_slots_.test(local)) closure.cell_captures.push_back(local);
                else closure.captures.emplace_back(locals_[i],local);
            }
        }
        if (outer) {
            sink_->argument(0,0);
            sections_->callbacks[index]=sink_->finish(static_cast<unsigned>(plan_.sites.size()),result,0,0).words;
            sink_=outer;
        }
        locals_.resize(outer_count);
        local_slots_.resize(outer_count);
        const auto out=slot({Kind::OwnedClosure,{},"fn",index,std::move(path)});
        emit(Thunk::TailRebind,out,{0});
        return out;
    }
    unsigned value(const Value& source,Path path,unsigned depth=0,bool tail=false) {
        using Kind=ControlSite::Kind;
        const bool recursive=!plan_.recursive_name.empty();
        const bool rich_body=plan_.wiki_root || plan_.ordered_body || recursive;
        if (depth>=(original_legacy_renderer_ ? 40u : rich_body ? 24u : 12u)) throw Error("managed lexical source nesting exceeds limit");
        if (rich_body && (std::holds_alternative<std::int64_t>(source.data) || std::holds_alternative<double>(source.data) ||
                          std::holds_alternative<Text>(source.data) || std::holds_alternative<BigInt>(source.data))) {
            const auto out=slot();
            plan_.literals.emplace_back(out,source);
            return out;
        }
        if (const auto* yes=std::get_if<bool>(&source.data)) {
            const auto result=slot();
            emit(Thunk::Scalar,result,{2,*yes});
            return result;
        }
        if (std::holds_alternative<Nil>(source.data) || std::holds_alternative<Unit>(source.data)) {
            const auto out=slot();
            emit(Thunk::Scalar,out,{std::holds_alternative<Nil>(source.data)?0u:3u,0});
            return out;
        }
        if (const auto* id=std::get_if<Symbol>(&source.data)) {
            const auto it=std::find(locals_.rbegin(),locals_.rend(),id->name());
            if (!id->lexical_context && it==locals_.rend() &&
                ((id->name()=="%promise-class" && (pending_local_ || plan_.public_force ||
                    plan_.recursive_name=="%lazy-array-promises?")) ||
                 (id->name()=="%lazy-builder-class" && plan_.public_force) ||
                 ((id->name()=="%lazy-matrix-class" || id->name()=="%lazy-array-class") &&
                    (plan_.owned_closures || plan_.scoped_recursion)))) {
                const auto out=slot({Kind::GlobalRead,{},id->name(),0,std::move(path)});
                emit(Thunk::TailRebind,out,{0});
                return out;
            }
            if ((plan_.ordered_body || plan_.wiki_loader) && !id->lexical_context &&
                it==locals_.rend() && id->name()=="%wiki-tables") {
                plan_.reads_wiki_tables=true;
                const auto out=slot({Kind::GlobalRead,{},id->name(),0,std::move(path)});
                emit(Thunk::TailRebind,out,{0});
                return out;
            }
            if (it==locals_.rend() && plan_.ordered_body && !inside_parallel_branch_ &&
                ordinary_lexical_value_name(source) && !generated_lexical_name(id->name())) {
                const auto out=slot({Kind::GlobalRead,{},id->name(),0,std::move(path)});
                emit(Thunk::TailRebind,out,{0});
                return out;
            }
            if (id->lexical_context || it==locals_.rend()) throw Error("invalid managed lexical loop local");
            const auto index=local_slots_[static_cast<std::size_t>(locals_.rend()-it-1)];
            if (cell_slots_.test(index)) {
                const auto out=slot({Kind::ReadLexicalCell,{},id->name(),index,std::move(path)});
                emit(Thunk::TailRebind,out,{0});
                return out;
            }
            guard({Kind::LocalRead,{},id->name(),index,std::move(path)});
            return index;
        }
        const auto items=list(source);
        if (managed_if(items)) {
            if (recursive || sequence_part_ || plan_.sequence_entry || inside_parallel_branch_ ||
                text_expression_ || plan_.owned_closures || predicate_expression_)
                guard({Kind::Syntax,{},"if",0,path});
            const auto condition=value(items[1],append_path(path,items[1]),depth+1);
            const auto otherwise=sink_ ? sink_->false_branch(condition) : 0;
            const auto out=slot();
            auto yes=path;
            same_scope(yes,items[2]);
            emit(Thunk::Copy,out,{value(items[2],std::move(yes),depth+1,tail)});
            const auto done=sink_ ? sink_->jump() : 0;
            if (sink_) sink_->bind(otherwise);
            same_scope(path,items[3]);
            emit(Thunk::Copy,out,{value(items[3],std::move(path),depth+1,tail)});
            if (sink_) sink_->bind(done);
            return out;
        }
        if (items.empty()) throw Error("invalid managed lexical loop expression");
        if (plan_.ordered_body && !inside_parallel_branch_ && path.size()==1 &&
            items.size()==2 && items.front()==Value(Symbol{"print"})) {
            plan_.scoped_forward=true;
            return scoped_builtin(items,std::move(path),depth,false);
        }
        if (plan_.owned_closures && items.front()==Value(Symbol{"for/list"}))
            return scoped_comprehension(items,std::move(path),depth);
        if (plan_.owned_closures
#ifdef LAXIS_PORT_AOT
            || (assistant_gateway_tail_ && items.size()==3 && items.front()==Value(Symbol{"gateway"}))
#endif
            ) {
            if (std::holds_alternative<Pair>(items.front().data) && items.size()<=9) {
                const auto callable=value(items.front(),append_path(path,items.front()),depth+1);
                IndexedOperands args;
                for (std::size_t n=1;n<items.size();++n)
                    args.push_back(value(items[n],append_path(path,items[n]),depth+1));
                const auto out=slot({Kind::ScopedForwardInvoke,{},"call",callable,std::move(path)});
                return wiki_indexed(Thunk::InvokeVerifiedArgs,out,args,out);
            }
            const auto* op=std::get_if<Symbol>(&items.front().data);
            if (!op || op->lexical_context) throw Error("unsupported native closure operator");
            const auto& name=op->name();
            if (name=="fn") return owned_closure(source,items,std::move(path),depth);
            if (name=="loop" && items.size()>=3) {
                if (std::find(locals_.begin(),locals_.end(),name)!=locals_.end())
                    throw Error("shadowing native loop syntax");
                guard({Kind::Syntax,{},name,0,path});
                const auto result=slot();
                emit(Thunk::Scalar,result,{3,0});
                const auto header=sink_ ? sink_->tail_entry() : 0;
                const auto condition=value(items[1],append_path(path,items[1]),depth+1);
                const auto exit=sink_ ? sink_->false_branch(condition) : 0;
                for (std::size_t n=2;n+1<items.size();++n)
                    (void)value(items[n],append_path(path,items[n]),depth+1);
                emit(Thunk::Copy,result,{value(items.back(),append_path(path,items.back()),depth+1)});
                if (sink_) { sink_->backedge(header); sink_->bind(exit); }
                return result;
            }
            if (standalone_literal_eval_add(items) &&
                std::find(locals_.begin(),locals_.end(),"eval")==locals_.end()) {
                const auto captured=slot({Kind::ScopedBuiltinCapture,{},"eval",0,append_path(path,items[0])});
                emit(Thunk::TailGuard,captured);
                guard({Kind::Syntax,{},"quote",0,append_path(path,items[1])});
                const auto expression=list(items[1])[1];
                return value(expression,append_path(path,expression),depth+1,tail);
            }
            if (name=="cond") {
                if (std::find(locals_.begin(),locals_.end(),name)!=locals_.end())
                    throw Error("shadowing native cond syntax");
                for (std::size_t n=1;n<items.size();++n) {
                    const auto clause=list(items[n]);
                    if (clause.size()<2 || (clause.front()==Value(Symbol{"else"}) && n+1!=items.size()))
                        throw Error("invalid native cond clause");
                }
                guard({Kind::Syntax,{},name,0,path});
                const auto result=slot();
                emit(Thunk::Scalar,result,{0,0});
                std::vector<unsigned> joins;
                for (std::size_t n=1;n<items.size();++n) {
                    const auto clause=list(items[n]);
                    const bool final_default=clause.front()==Value(Symbol{"else"});
                    unsigned next=0;
                    if (!final_default) {
                        auto condition=value(clause.front(),append_path(path,clause.front()),depth+1);
                        if (sink_) next=sink_->false_branch(condition);
                    }
                    for (std::size_t j=1;j+1<clause.size();++j)
                        (void)value(clause[j],append_path(path,clause[j]),depth+1);
                    auto tail_path=path;
                    same_scope(tail_path,clause.back());
                    emit(Thunk::Copy,result,{value(clause.back(),std::move(tail_path),depth+1,tail)});
                    if (sink_ && !final_default) {
                        joins.push_back(sink_->jump());
                        sink_->bind(next);
                    }
                }
                if (sink_) for (auto join:joins) sink_->bind(join);
                return result;
            }
            if (name=="unwind-protect") {
                if (inside_try_ || owned_closure_depth_ || items.size()<3 || items.size()>9 ||
                    plan_.protected_sites.size()>=2 ||
                    std::find(locals_.begin(),locals_.end(),name)!=locals_.end())
                    throw Error("unsupported native unwind-protect region");
                const auto out=slot({Kind::Protected,{},name,0,path});
                const auto region=plan_.protected_sites.size();
                plan_.protected_sites.push_back(out);
                guard({Kind::Syntax,{},name,0,path});
                emit(Thunk::TailRebind,out,{0});
                auto* parent=sink_;
                laxis::native::PairMachineSink body,cleanup;
                inside_try_=true;
                if (parent) sink_=&body;
                const auto saved=value(items[1],append_path(path,items[1]),depth+1);
                emit(Thunk::Copy,out,{saved});
                if (parent) {
                    body.argument(0,0);
                    sections_->bodies[region]=body.finish(static_cast<unsigned>(plan_.sites.size()),out,0,0).words;
                    sink_=&cleanup;
                }
                for (std::size_t n=2;n<items.size();++n)
                    (void)value(items[n],append_path(path,items[n]),depth+1);
                if (parent) {
                    cleanup.argument(0,0);
                    sections_->cleanups[region]=cleanup.finish(static_cast<unsigned>(plan_.sites.size()),out,0,0).words;
                    sink_=parent;
                }
                inside_try_=false;
                return out;
            }
            if (name=="quasiquote" && items.size()==2) {
                guard({Kind::Syntax,{},name,0,path});
                return quoted_template(items[1],path,0,depth);
            }
            if (name=="let" || name=="let-values" || name=="do" || name=="set") {
                if (std::find(locals_.begin(),locals_.end(),name)!=locals_.end())
                    throw Error("shadowing native lexical syntax");
                if (name=="set" && items.size()==3 && ordinary_lexical_value_name(items[1])) {
                    const auto found=std::find(locals_.rbegin(),locals_.rend(),symbol(items[1]));
                    if (found!=locals_.rend()) {
                        const auto cell=local_slots_[static_cast<std::size_t>(locals_.rend()-found-1)];
                        if (cell_slots_.test(cell)) {
                            guard({Kind::Syntax,{},name,0,path});
                            const auto input=value(items[2],append_path(path,items[2]),depth+1);
                            const auto out=slot({Kind::WriteLexicalCell,{},name,cell,std::move(path)});
                            emit(Thunk::TailRebind,out,{input});
                            return out;
                        }
                    }
                    const auto& binding=symbol(items[1]);
                    if (found==locals_.rend() && !generated_lexical_name(binding)) {
                        guard({Kind::GlobalAssignmentGuard,{},binding,0,path});
                        const auto input=value(items[2],append_path(path,items[2]),depth+1);
                        const auto out=slot({Kind::GlobalAssignment,{},binding,0,std::move(path)});
                        emit(Thunk::TailRebind,out,{input});
                        return out;
                    }
                    throw Error("native set requires a lexical cell or an ordinary global binding");
                }
                if (const auto out=lexical_body_value(items,path,depth,tail)) return *out;
                throw Error("invalid native lexical expression");
            }
            if (name=="apply" || name=="funcall") return forwarded_call(items,std::move(path),depth);
            if (ordinary_lexical_value_name(items.front()) &&
                std::find(locals_.begin(),locals_.end(),name)!=locals_.end()) {
                if (items.size()>9) throw Error("compiled lexical call arity limit");
                const auto callable=value(items.front(),append_path(path,items.front()),depth+1);
                IndexedOperands args;
                for (std::size_t n=1;n<items.size();++n)
                    args.push_back(value(items[n],append_path(path,items[n]),depth+1));
                const auto out=slot({Kind::ScopedForwardInvoke,{},name,callable,std::move(path)});
                return wiki_indexed(Thunk::InvokeVerifiedArgs,out,args,out);
            }
            const bool intrinsic=name=="try" || name=="parallel" || name=="list" || name=="cons" || name=="car" || name=="cdr" || name=="cons?" ||
                name=="+" || name=="-" || name=="*" || name=="/" || name=="not" || name=="%" ||
                name=="at" || name=="with-at" || name=="slot" || name=="null?" || name=="length" || name=="=" ||
                name==">" || name=="<" || name=="eq?" || name=="integer?" || name=="symbol?" || name=="append" ||
                name=="number?" || name=="string?" || name=="list?" || name=="reverse" ||
                name=="sqrt" || name=="vector?" || name=="vector->list" || name=="vector-ref" ||
                name=="sorted-dictionary" || name=="sorted-dictionary-get" || name=="sorted-dictionary-set" ||
                scoped_private_call_name(name) || name=="%make-forward-promise" ||
                (name=="quote" && items.size()==2) ||
                native_pair::checked_host_call(name,items.size()-1) ||
                native_pair::checked_closed_core(name,items.size()-1) ||
#ifdef LAXIS_PORT_AOT
                exact_effect_error(items) ||
                (depth==0 && name=="text+" &&
                 native_pair::checked_assistant_diagnostic_text(source,items.size()-1)) ||
#endif
                literal_error_branch(items) ||
                ((name=="syntax-context" || name=="gensym") && items.size()==1);
            if (!intrinsic && (items.size()>9 || !standalone_callable_name(items.front()))
#ifdef LAXIS_PORT_AOT
                && (depth || !native_pair::literal_wiki_startup_call(source))
#endif
            ) throw Error("unsupported native closure expression");
        }
        if (plan_.scoped_forward && !plan_.owned_closures &&
            (items.front()==Value(Symbol{"apply"}) || items.front()==Value(Symbol{"funcall"})))
            return forwarded_call(items,std::move(path),depth);
        const bool read=(reader_expression_ || plan_.owned_closures) &&
            items.front()==Value(Symbol{"read"}) && items.size()==2;
        const bool text=(reader_expression_ || plan_.owned_closures || plan_.indirect_collection || studio_test_items_ ||
            (plan_.scoped_recursion && plan_.recursive_name=="layout-backup-slot")
#ifdef LAXIS_PORT_AOT
            || (plan_.scoped_recursion && (plan_.recursive_name=="%g-wiki-topic" ||
                                           assistant_trim_tail_ ||
                                           plan_.segmented_tail_trace || assistant_gateway_tail_))
#endif
            ) && items.front()==Value(Symbol{"text+"}) && items.size()<=9;
        const bool eval=plan_.owned_closures && items.size()==2 && items.front()==Value(Symbol{"eval"});
        const bool prefix=plan_.owned_closures && items.size()==3 &&
            items.front()==Value(Symbol{"text-prefix?"});
        const bool text_access=(plan_.owned_closures || plan_.scoped_recursion) &&
            ((items.size()==2 && items.front()==Value(Symbol{"text-length"})) ||
             (items.size()==3 && (items.front()==Value(Symbol{"text-find"}) ||
                                  items.front()==Value(Symbol{"text-contains?"}))) ||
             (items.size()==4 && items.front()==Value(Symbol{"text-slice"})));
        const bool at=items.size()==3 && items.front()==Value(Symbol{"at"}) &&
            (plan_.owned_closures || plan_.scoped_catch || predicate_expression_ || (plan_.scoped_recursion &&
                !std::holds_alternative<std::int64_t>(items[2].data)));
        const bool scoped_data=plan_.owned_closures || plan_.scoped_recursion;
        const bool with_at=scoped_data && items.front()==Value(Symbol{"with-at"}) && items.size()==4;
        const bool indexed_data=scoped_data &&
            ((items.size()==1 && items.front()==Value(Symbol{"sorted-dictionary"})) ||
             (items.size()==2 && (items.front()==Value(Symbol{"vector?"}) ||
                                  items.front()==Value(Symbol{"vector->list"}) ||
                                  items.front()==Value(Symbol{"sqrt"}) ||
                                  items.front()==Value(Symbol{"lazy-vector"}) ||
                                  items.front()==Value(Symbol{"lazy-tuple"}))) ||
             ((items.size()==3 || items.size()==4) && items.front()==Value(Symbol{"sorted-dictionary-get"})) ||
             (items.size()==3 && (items.front()==Value(Symbol{"vector-ref"}) ||
                                  items.front()==Value(Symbol{"array-ref"}) ||
                                  items.front()==Value(Symbol{"tuple-ref"}) ||
                                  items.front()==Value(Symbol{"%"}))) ||
             (items.size()==4 && items.front()==Value(Symbol{"sorted-dictionary-set"})));
        const bool compiled_fold=(plan_.owned_closures || plan_.scoped_recursion) &&
            items.front()==Value(Symbol{"reduce"}) && (items.size()==4
#ifdef LAXIS_PORT_AOT
                || items.size()==3
#endif
            );
        const bool instance=scoped_data && items.size()==3 &&
            items.front()==Value(Symbol{"instance?"});
        const bool object_new=scoped_data && items.size()>=2 && items.size()<=9 &&
            items.front()==Value(Symbol{"new"});
        const bool object_slot=scoped_data &&
            ((items.size()==3 && items.front()==Value(Symbol{"slot"})) ||
             (items.size()==4 && items.front()==Value(Symbol{"set-slot"})));
        const bool range=scoped_data && items.size()==2 && items.front()==Value(Symbol{"range"});
        const bool gensym=plan_.owned_closures && items.size()==1 && items.front()==Value(Symbol{"gensym"});
        const bool syntax_context=plan_.owned_closures &&
            items.front()==Value(Symbol{"syntax-context"}) && items.size()==1;
        const bool promise_call=plan_.owned_closures && items.size()==2 &&
            (items.front()==Value(Symbol{"force"}) || items.front()==Value(Symbol{"make-promise"}) ||
             items.front()==Value(Symbol{"%make-forward-promise"}));
        if (plan_.owned_closures && !owned_closure_depth_ && items.size()==3 &&
            items.front()==Value(Symbol{"try"}) && is_list(items[2])) {
            const auto cleanup=list(items[2]);
            if (inside_try_ || plan_.protected_sites.size()>=2 || cleanup.size()!=2 ||
                cleanup.front()!=Value(Symbol{"finally"}))
                throw Error("compiled try expression requires one bounded finally body");
            const auto result=slot({Kind::Protected,{},"try",0,path});
            const auto region=plan_.protected_sites.size();
            plan_.protected_sites.push_back(result);
            inside_try_=true;
            guard({Kind::Syntax,{},"try",0,path});
            emit(Thunk::TailRebind,result,{0});
            auto* outer=sink_;
            laxis::native::PairMachineSink body_code,cleanup_code;
            if (outer) sink_=&body_code;
            const auto body=value(items[1],append_path(path,items[1]),depth+1);
            emit(Thunk::Copy,result,{body});
            if (outer) {
                sink_->argument(0,0);
                sections_->bodies[region]=sink_->finish(static_cast<unsigned>(plan_.sites.size()),result,0,0).words;
                sink_=&cleanup_code;
            }
            (void)value(cleanup[1],append_path(path,cleanup[1]),depth+1);
            if (outer) {
                sink_->argument(0,0);
                sections_->cleanups[region]=sink_->finish(static_cast<unsigned>(plan_.sites.size()),result,0,0).words;
                sink_=outer;
            }
            inside_try_=false;
            return result;
        }
        const auto* head=std::get_if<Symbol>(&items.front().data);
        const bool host_io=(plan_.owned_closures || plan_.scoped_recursion) && head &&
            (native_pair::checked_host_call(head->name(),items.size()-1) ||
             native_pair::checked_closed_bundle(head->name()) ||
             native_pair::checked_closed_core(head->name(),items.size()-1) ||
#ifdef LAXIS_PORT_AOT
             (depth==0 && head->name()=="text+" &&
              native_pair::checked_assistant_diagnostic_text(source,items.size()-1)) ||
#endif
             ((head->name()=="semaphore" || head->name()=="semaphore-release!") && items.size()==2) ||
             ((head->name()=="semaphore-acquire!" || head->name()=="force-with-budget" ||
               head->name()=="values") && items.size()==3) ||
             (head->name()=="canvas" && (items.size()==3 || items.size()==4)) ||
             (head->name()=="add-method" && items.size()==4) ||
             ((head->name()=="mapcar" || head->name()=="remove-if-not") && items.size()==3) ||
             (items.size()==2 && (head->name()=="socket?" || head->name()=="window?" ||
                                 head->name()=="unit?")));
        const bool compiler_stage=plan_.owned_closures && items.size()==2 &&
            (items.front()==Value(Symbol{"macroexpand-all"}) || items.front()==Value(Symbol{"macroexpand"}) ||
             items.front()==Value(Symbol{"syntax->datum"}) || items.front()==Value(Symbol{"native-ir"}) ||
             items.front()==Value(Symbol{"native-emit-ir"}));
        const bool syntax_query=plan_.scoped_recursion && items.size()==2 &&
            (items.front()==Value(Symbol{"macro?"}) || items.front()==Value(Symbol{"macroexpand-1"}));
        if (syntax_query || (plan_.scoped_recursion &&
                (text_access || object_new || object_slot || instance || range || with_at || indexed_data || host_io)))
            ++named_calls_; // Checked primitive entry also establishes the dependency.
        if (read || text || eval || prefix || text_access || at || with_at || indexed_data || compiled_fold || instance ||
            object_new || object_slot || range || gensym || syntax_context || syntax_query || compiler_stage ||
            promise_call || host_io)
            return scoped_builtin(items,std::move(path),depth,read || eval || syntax_query ||
                (compiler_stage && (items.front()==Value(Symbol{"macroexpand-all"}) ||
                                    items.front()==Value(Symbol{"macroexpand"}))));
        if ((reader_expression_ || plan_.owned_closures || predicate_expression_) && items.size()==2 &&
            items.front()==Value(Symbol{"quote"})) {
            guard({Kind::Syntax,{},"quote",0,path});
            const auto out=slot();
            plan_.literals.emplace_back(out,items[1]);
            return out;
        }
        if (sequence_part_ && inside_parallel_branch_ && items.size()==3 &&
            (items.front()==Value(Symbol{"take"}) || items.front()==Value(Symbol{"drop"}))) {
            const auto operation=symbol(items.front());
            const auto target=slot({Kind::SequencePartitionCapture,{},operation,0,
                append_path(path,items.front())});
            emit(Thunk::TailGuard,target);
            IndexedOperands args;
            for (std::size_t n=1;n<items.size();++n)
                args.push_back(value(items[n],append_path(path,items[n]),depth+1));
            const auto site=slot({Kind::SequencePartitionInvoke,{},operation,target,std::move(path)});
            return wiki_indexed(Thunk::InvokeVerifiedArgs,target,args,site);
        }
        if (sequence_part_ && inside_parallel_branch_ && items.size()==5 &&
            items.front()==Value(Symbol{"parallel-map-part"})) {
            const auto target=slot({Kind::SequenceSelfCapture,{},"parallel-map-part",0,
                append_path(path,items.front())});
            emit(Thunk::TailGuard,target);
            IndexedOperands args;
            for (std::size_t n=1;n<items.size();++n)
                args.push_back(value(items[n],append_path(path,items[n]),depth+1));
            const auto site=slot({Kind::SequenceSelfInvoke,{},"parallel-map-part",target,std::move(path)});
            return wiki_indexed(Thunk::InvokeVerifiedArgs,target,args,site);
        }
        if (compiling_sequence_closure_ && items.size()==2 && items.front()==Value(Symbol{"predicate"})) {
            const auto callable=value(items.front(),append_path(path,items.front()),depth+1);
            const auto operand=value(items[1],append_path(path,items[1]),depth+1);
            const auto out=slot({Kind::SequenceCallbackInvoke,{},"predicate",callable,std::move(path)});
            return wiki_indexed(Thunk::InvokeVerifiedArgs,out,IndexedOperands{operand},out);
        }
        const bool recursive_append=plan_.scoped_recursion && items.front()==Value(Symbol{"append"});
        const bool owned_append=plan_.owned_closures && items.front()==Value(Symbol{"append"}) &&
            items.size()>=3 && items.size()<=9;
        if ((recursive_append || owned_append || sequence_part_ || compiling_sequence_closure_) &&
            !inside_parallel_branch_ && (items.size()==3 || owned_append) &&
            (items.front()==Value(Symbol{"append"}) || items.front()==Value(Symbol{"list"}))) {
            const bool append=items.front()==Value(Symbol{"append"});
            const auto operation=append ? ControlPrimitive::Append : ControlPrimitive::List;
            const auto name=append ? "append" : "list";
            if ((recursive_append || owned_append) && std::find(locals_.begin(),locals_.end(),name)!=locals_.end())
                throw Error("shadowing managed append");
            guard({recursive_append || owned_append ? Kind::ScopedPrimitive : Kind::Primitive,
                operation,name,0,append_path(path,items.front())});
            IndexedOperands inputs;
            for (std::size_t n=1;n<items.size();++n)
                inputs.push_back(value(items[n],append_path(path,items[n]),depth+1));
            const auto out=slot({Kind::Invoke,operation,name,0,std::move(path)});
            return wiki_indexed(append ? Thunk::Append : Thunk::List,out,inputs);
        }
        if (plan_.sequence_entry && items.size()==5 &&
            items.front()==Value(Symbol{"parallel-map-part"})) {
            const auto target=slot({Kind::SequenceEntryCapture,{},"parallel-map-part",4,
                append_path(path,items.front())});
            emit(Thunk::TailGuard,target);
            IndexedOperands args;
            for (std::size_t n=1;n<items.size();++n)
                args.push_back(value(items[n],append_path(path,items[n]),depth+1));
            const auto site=slot({Kind::SequenceEntryInvoke,{},"parallel-map-part",target,std::move(path)});
            return wiki_indexed(Thunk::InvokeVerifiedArgs,target,args,site);
        }
        if (plan_.sequence_filter && items.size()==3 && items.front()==Value(Symbol{"parallel-map"}) &&
            std::holds_alternative<Pair>(items[1].data) && car(items[1])==Value(Symbol{"fn"})) {
            const auto target=slot({Kind::SequenceEntryCapture,{},"parallel-map",2,
                append_path(path,items.front())});
            emit(Thunk::TailGuard,target);
            const auto predicate=value(Symbol{"predicate"},append_path(path,items[1]),depth+1);
            compiling_sequence_closure_=true;
            const auto callback=wiki_inline_callback(items[1],append_path(path,items[1]),depth);
            compiling_sequence_closure_=false;
            const auto closure=slot({Kind::SequenceClosure,{},"predicate",callback,append_path(path,items[1])});
            emit(Thunk::TailRebind,closure,{predicate});
            const auto input=value(items[2],append_path(path,items[2]),depth+1);
            const auto site=slot({Kind::SequenceEntryInvoke,{},"parallel-map",target,std::move(path)});
            return wiki_indexed(Thunk::InvokeVerifiedArgs,target,IndexedOperands{closure,input},site);
        }
        if (plan_.sequence_entry && items.size()==1 && items.front()==Value(Symbol{"parallel-limit"})) {
            guard({Kind::WikiBuiltinGuard,{},"parallel-limit",0,append_path(path,items.front())});
            const auto out=slot({Kind::WikiBuiltinInvoke,{},"parallel-limit",~0u,std::move(path)});
            return wiki_indexed(Thunk::InvokeVerifiedArgs,out,{},out);
        }
        if (inside_parallel_branch_) {
            const auto* op=std::get_if<Symbol>(&items.front().data);
            if (!op || op->lexical_context ||
                (op->name()!="let" && op->name()!="let-values" && op->name()!="do" &&
                 op->name()!="+" && op->name()!="-" && op->name()!="*" && op->name()!="/"))
                throw Error("native parallel branch requires a supported lexical expression: "+repr(source));
        }
        if (plan_.scoped_catch) {
            const auto* op=std::get_if<Symbol>(&items.front().data);
            if (op) {
                const auto& name=op->name();
                const bool unary=items.size()==2 && (name=="macroexpand-all" || name=="native-ir" ||
                      name=="native-emit-ir" || name=="ex-message");
                if (unary || (items.size()==3 && name=="text+")) {
                    if (std::find(locals_.begin(),locals_.end(),name)!=locals_.end())
                        throw Error("shadowing managed compiler operation");
                    guard({Kind::WikiBuiltinGuard,{},name,0,append_path(path,items.front())});
                    const auto first=value(items[1],append_path(path,items[1]),depth+1);
                    const auto second=unary ? 0u : value(items[2],append_path(path,items[2]),depth+1);
                    const auto out=slot({Kind::ScopedStageInvoke,{},name,second,std::move(path),unary ? 1u : 2u});
                    emit(Thunk::TailRebind,out,{first});
                    return out;
                }
            }
        }
        if ((text_expression_ || predicate_expression_) &&
            ((items.size()==2 && items.front()==Value(Symbol{"text+"})) ||
                                 (items.size()==3 && items.front()==Value(Symbol{"text-prefix?"})))) {
            const auto& name=symbol(items.front());
            if (std::find(locals_.begin(),locals_.end(),name)!=locals_.end())
                throw Error("shadowing managed native text operation");
            guard({Kind::WikiBuiltinGuard,{},name,0,append_path(path,items.front())});
            const auto left=value(items[1],append_path(path,items[1]),depth+1);
            const auto right=items.size()==3 ? value(items[2],append_path(path,items[2]),depth+1) : 0;
            const auto out=slot({Kind::ScopedTextInvoke,{},name,right,std::move(path)});
            emit(Thunk::TailRebind,out,{left});
            return out;
        }
        if (collection_expression_ && !inside_parallel_branch_ &&
            (items.front()==Value(Symbol{"cons"}) || items.front()==Value(Symbol{"list"}))) {
            const bool cons=items.front()==Value(Symbol{"cons"});
            const auto operation=cons ? ControlPrimitive::Cons : ControlPrimitive::List;
            const auto& name=symbol(items.front());
            const auto list_limit=original_chat_command_ && items.size()==12 && items[1]==Value(std::string("chat-send")) ? 12u :
                assistant_journal_state_ && depth==0 ? 14u :
                studio_outer_view_ && depth==0 ? 12u : studio_project_fields_ ? 10u : 9u;
            if ((cons && items.size()!=3) || (!cons && items.size()>list_limit) ||
                std::find(locals_.begin(),locals_.end(),name)!=locals_.end())
                throw Error("invalid or shadowed native collection constructor");
            guard({Kind::ScopedPrimitive,operation,name,0,append_path(path,items.front())});
            IndexedOperands arguments;
            for (std::size_t n=1;n<items.size();++n)
                arguments.push_back(value(items[n],append_path(path,items[n]),depth+1));
            const auto out=slot({Kind::Invoke,operation,name,0,std::move(path)});
            if (cons) emit(Thunk::Cons,out,{arguments[0],arguments[1]});
            else wiki_indexed(Thunk::List,out,arguments);
            return out;
        }
        if (plan_.ordered_body && !inside_parallel_branch_ &&
            ((items.size()==3 && (items.front()==Value(Symbol{"map"}) || items.front()==Value(Symbol{"filter"}))) ||
             (plan_.owned_closures && items.size()==4 && items.front()==Value(Symbol{"map"})))) {
            const auto operation=items.front()==Value(Symbol{"map"}) ? "sequence-map" : "sequence-filter";
            if (std::find(locals_.begin(),locals_.end(),symbol(items.front()))!=locals_.end())
                throw Error("compiled collection operator is lexically shadowed");
            plan_.indirect_collection=true;
            guard({Kind::WikiBuiltinGuard,{},operation,0,append_path(path,items.front())});
            IndexedOperands args;
            unsigned callback=~0u;
            if ((items.front()==Value(Symbol{"filter"}) || plan_.scoped_recursion ||
                 (plan_.scoped_forward && !plan_.owned_closures)) &&
                std::holds_alternative<Pair>(items[1].data) &&
                car(items[1])==Value(Symbol{"fn"})) {
                callback=wiki_inline_callback(items[1],append_path(path,items[1]),depth);
                args.push_back(slot()); // filled by the scoped invocation
            } else args.push_back(value(items[1],append_path(path,items[1]),depth+1));
            for (std::size_t n=2;n<items.size();++n)
                args.push_back(value(items[n],append_path(path,items[n]),depth+1));
            const auto out=slot({Kind::WikiBuiltinInvoke,{},operation,callback,std::move(path)});
            return wiki_indexed(Thunk::InvokeVerifiedArgs,out,args,out);
        }
        if (plan_.ordered_body && !inside_parallel_branch_ && items.front()==Value(Symbol{"parallel"}))
            return parallel_group(items,std::move(path),depth);

        if (rich_body)
            if (const auto result=lexical_body_value(items,path,depth,tail)) return *result;
        if (plan_.wiki_root)
            if (const auto result=wiki_value(items,path,depth)) return *result;
        if (plan_.ordered_body || plan_.wiki_payload || recursive) {
            if (items.size()==2 && (items[0]==Value(Symbol{"read-text-file"}) ||
                                  items[0]==Value(Symbol{"%wiki-read-data"}))) {
                const auto& name=symbol(items[0]);
                if (std::find(locals_.begin(),locals_.end(),name)!=locals_.end())
                    throw Error("shadowing managed Wiki input");
                if (name=="read-text-file") {
                    const auto* file=std::get_if<Text>(&items[1].data);
                    if (!file || (*file->storage!="lib/wiki-entries.lxd" && *file->storage!="lib/wiki-terms.lxd"))
                        throw Error("managed Wiki read requires an original relative data filename");
                }
                guard({Kind::WikiInputGuard,{},name,0,append_path(path,items.front())});
                const auto input=value(items[1],append_path(path,items[1]),depth+1);
                const auto out=slot({Kind::WikiInputInvoke,{},name,0,std::move(path)});
                emit(Thunk::TailRebind,out,{input});
                return out;
            }
            if (plan_.scoped_recursion && items.size()==3 && items.front()==Value(Symbol{"at"}) &&
                std::holds_alternative<std::int64_t>(items[2].data)) {
                if (std::find(locals_.begin(),locals_.end(),"at")!=locals_.end())
                    throw Error("shadowing managed native indexed lookup");
                guard({Kind::WikiTableAtGuard,{},"at",0,append_path(path,items.front())});
                const auto input=value(items[1],append_path(path,items[1]),depth+1);
                const auto out=slot({Kind::Invoke,{},"at",0,std::move(path)});
                emit(Thunk::GuardedAtConstant,out,{input,static_cast<std::uint64_t>(integer(items[2]))});
                return out;
            }
            if (items.size()==3 && items[0]==Value(Symbol{"at"}) &&
                (recursive || plan_.wiki_payload || plan_.indirect_collection || items[1]==Value(Symbol{"%wiki-tables"}))) {
                if (std::find(locals_.begin(),locals_.end(),"at")!=locals_.end() ||
                    (!recursive && !plan_.wiki_payload && !plan_.indirect_collection &&
                     std::find(locals_.begin(),locals_.end(),"%wiki-tables")!=locals_.end()))
                    throw Error("shadowing managed Wiki table lookup");
                const auto* index=std::get_if<std::int64_t>(&items[2].data);
                if (!index || *index<0 || *index>(plan_.wiki_payload?3:2)) throw Error("expected a Wiki table index");
                guard({Kind::WikiTableAtGuard,{},"at",0,append_path(path,items.front())});
                const auto input=value(items[1],append_path(path,items[1]),depth+1);
                const auto out=slot({Kind::Invoke,{},"at",0,std::move(path)});
                emit(Thunk::GuardedAtConstant,out,{input,static_cast<unsigned>(*index)});
                return out;
            }
            if (recursive && items.front()==Value(Symbol{"list"}) && items.size()<=8) {
                guard({Kind::Primitive,ControlPrimitive::List,"list",0,append_path(path,items.front())});
                IndexedOperands args;
                for (std::size_t n=1;n<items.size();++n)
                    args.push_back(value(items[n],append_path(path,items[n]),depth+1));
                const auto out=slot({Kind::Invoke,ControlPrimitive::List,"list",0,std::move(path)});
                return wiki_indexed(Thunk::List,out,args);
            }
            if (plan_.scoped_recursion && items.front()==Value(Symbol{plan_.recursive_name})) {
                if (items.size()!=plan_.arity+1 ||
                    std::find(locals_.begin(),locals_.end(),plan_.recursive_name)!=locals_.end())
                    throw Error("invalid or shadowed scoped recursion");
                const auto target=slot({Kind::SelfCapture,{},plan_.recursive_name,plan_.arity,append_path(path,items.front())});
                emit(Thunk::CaptureVerifiedArgs,target,{plan_.arity});
                IndexedOperands args;
                for (std::size_t n=1;n<items.size();++n)
                    args.push_back(value(items[n],append_path(path,items[n]),depth+1));
                const auto call=slot({tail ? Kind::ScopedTailInvoke : Kind::ScopedSelfInvoke,
                    {},plan_.recursive_name,target,std::move(path)});
                wiki_indexed(Thunk::InvokeVerifiedArgs,target,args,call);
                if (tail) {
                    ++self_backedges_;
                    if (sink_) sink_->backedge(*self_loop_);
                } else ++self_returns_;
                return target;
            }
            if (recursive && items.size()==plan_.arity+1 &&
                items.front()==Value(Symbol{plan_.recursive_name})) {
                const auto target=slot({Kind::SelfCapture,{},plan_.recursive_name,plan_.arity,
                    append_path(path,items.front())});
                emit(Thunk::CaptureVerifiedArgs,target,{plan_.arity});
                const auto first=value(items[1],append_path(path,items[1]),depth+1);
                const auto second=plan_.arity==2 ? value(items[2],append_path(path,items[2]),depth+1) : 0;
                if (tail && self_loop_) {
                    ++self_backedges_;
                    const auto call=slot({Kind::SelfTailInvoke,{},plan_.recursive_name,target,std::move(path)});
                    emit(Thunk::InvokeVerified,target,{first,call,second});
                    if (sink_) sink_->backedge(*self_loop_);
                    return target; // The following branch join is unreachable.
                }
                ++self_returns_;
                const auto call=slot({Kind::PrivateInvoke,{},plan_.recursive_name,target,std::move(path)});
                emit(Thunk::InvokeVerified,target,{first,call,second});
                return target;
            }
            const auto* op=pair_operation(items.front());
            if ((recursive || plan_.sequence_entry) && op && op->accepts(items.size()-1) &&
                (op->binding==ControlPrimitive::Length || op->binding==ControlPrimitive::IsList ||
                 op->binding==ControlPrimitive::NumericEqual || op->binding==ControlPrimitive::Less ||
                 op->binding==ControlPrimitive::Cons ||
                 (plan_.scoped_recursion && op->binding==ControlPrimitive::Greater))) {
                const bool scoped_order=plan_.scoped_recursion &&
                    (op->binding==ControlPrimitive::Less || op->binding==ControlPrimitive::Greater);
                if (scoped_order && std::find(locals_.begin(),locals_.end(),op->name)!=locals_.end())
                    throw Error("shadowing managed native order operation");
                scoped_order_test_|=scoped_order;
                guard({scoped_order ? Kind::ScopedPrimitive : Kind::Primitive,
                       op->binding,std::string(op->name),0,append_path(path,items.front())});
                const auto first=value(items[1],append_path(path,items[1]),depth+1);
                const auto second=items.size()==3 ? value(items[2],append_path(path,items[2]),depth+1) : 0;
                const auto out=slot({Kind::Invoke,op->binding,std::string(op->name),0,std::move(path)});
                if (items.size()==3) emit(op->thunk,out,{first,second});
                else emit(op->thunk,out,{first});
                return out;
            }
            if ((plan_.scoped_recursion || plan_.owned_closures) && op && items.size()==2 &&
                op->binding==ControlPrimitive::Reverse) {
                if (std::find(locals_.begin(),locals_.end(),op->name)!=locals_.end())
                    throw Error("shadowing managed native reverse");
                guard({Kind::ScopedPrimitive,op->binding,std::string(op->name),0,append_path(path,items.front())});
                const auto input=value(items[1],append_path(path,items[1]),depth+1);
                const auto out=slot({Kind::Invoke,op->binding,std::string(op->name),0,std::move(path)});
                emit(op->thunk,out,{input});
                return out;
            }
            if ((predicate_expression_ || plan_.owned_closures) && op &&
                ((items.size()==2 && op->binding==ControlPrimitive::Length) ||
                 (items.size()==3 && (op->binding==ControlPrimitive::NumericEqual ||
                     (plan_.owned_closures && (op->binding==ControlPrimitive::Greater ||
                                               op->binding==ControlPrimitive::Less)))))) {
                if (std::find(locals_.begin(),locals_.end(),op->name)!=locals_.end())
                    throw Error("shadowing managed predicate operation");
                guard({Kind::ScopedPrimitive,op->binding,std::string(op->name),0,append_path(path,items.front())});
                const auto first=value(items[1],append_path(path,items[1]),depth+1);
                const auto second=items.size()==3 ? value(items[2],append_path(path,items[2]),depth+1) : 0;
                const auto out=slot({Kind::Invoke,op->binding,std::string(op->name),0,std::move(path)});
                if (items.size()==3) emit(op->thunk,out,{first,second});
                else emit(op->thunk,out,{first});
                return out;
            }
            if (op && items.size()==3 && (op->binding==ControlPrimitive::Add ||
                op->binding==ControlPrimitive::Subtract || op->binding==ControlPrimitive::Multiply ||
                op->binding==ControlPrimitive::Divide || (sequence_part_ && op->binding==ControlPrimitive::Less))) {
                if (std::find(locals_.begin(),locals_.end(),op->name)!=locals_.end())
                    throw Error("shadowing managed ordered arithmetic operation");
                guard({plan_.owned_closures ? Kind::ScopedPrimitive : Kind::Primitive,op->binding,std::string(op->name),0,append_path(path,items.front())});
                const auto first=value(items[1],append_path(path,items[1]),depth+1);
                const auto second=value(items[2],append_path(path,items[2]),depth+1);
                const auto out=slot({Kind::Invoke,op->binding,std::string(op->name),0,std::move(path)});
                emit(op->thunk,out,{first,second});
                return out;
            }
        }
        if (items.size()==2 && items.front()==Value(Symbol{"quote"}) &&
            std::holds_alternative<Symbol>(items[1].data)) {
            if (recursive || predicate_expression_ || plan_.owned_closures)
                guard({Kind::Syntax,{},"quote",0,path});
            const auto out=slot();
            plan_.literals.emplace_back(out,items[1]);
            return out;
        }
        if (pending_local_ && items.size()==1)
            if (const auto* key=raw_slot_key(items.front()); key && *key==Value(Symbol{"thunk"})) {
                const auto read=list(items.front());
                if (read[0]==Value(Symbol{"raw-slot"}) && read[1]==*pending_local_) {
                    const auto action=value(items.front(),append_path(path,items.front()),depth+1);
                    const auto out=slot({Kind::NullaryAction,{},{},0,std::move(path)});
                    emit(Thunk::TailRebind,out,{action});
                    return out;
                }
            }
#ifdef LAXIS_PORT_AOT
        if (exact_effect_error(items)) {
            if (std::find(locals_.begin(),locals_.end(),"error")!=locals_.end())
                throw Error("shadowing managed effect error binding");
            guard({Kind::ErrorGuard,{},"error",0,append_path(path,items.front())});
            const auto payload=value(items[1],append_path(path,items[1]),depth+1);
            const auto out=slot({Kind::ErrorInvoke,{},"error",0,std::move(path)});
            emit(Thunk::RaiseLiteralError,out,{payload});
            return out;
        }
#endif
        if (literal_error_branch(items)) {
            if (std::find(locals_.begin(),locals_.end(),"error")!=locals_.end())
                throw Error("shadowing managed lexical loop error binding");
            guard({Kind::ErrorGuard,{},"error",0,append_path(path,items.front())});
            const auto payload=slot();
            plan_.literals.emplace_back(payload,items[1]);
            const auto out=slot({Kind::ErrorInvoke,{},"error",0,std::move(path)});
            emit(Thunk::RaiseLiteralError,out,{payload});
            return out;
        }
        if (plan_.public_force && items.size()==2 && items.front()==Value(Symbol{"%shared-lazy-array?"})) {
            guard({Kind::SharedLazyGuard,{},"%shared-lazy-array?",0,append_path(path,items.front())});
            const auto arg=value(items[1],append_path(path,items[1]),depth+1);
            const auto out=slot({Kind::SharedLazyInvoke,{},"%shared-lazy-array?",0,std::move(path)});
            emit(Thunk::TailRebind,out,{arg});
            return out;
        }
        if ((pending_local_ || plan_.public_force || plan_.recursive_name=="%lazy-array-promises?") && items.size()==2 &&
            (items.front()==Value(Symbol{"object?"}) || items.front()==Value(Symbol{"class-of"}))) {
            const auto& name=symbol(items.front());
            if (std::find(locals_.begin(),locals_.end(),name)!=locals_.end())
                throw Error("shadowing managed lexical loop "+name+" binding");
            guard({Kind::ObjectGuard,{},name,0,append_path(path,items.front())});
            const auto arg=value(items[1],append_path(path,items[1]),depth+1);
            const auto out=slot({Kind::ObjectInvoke,{},name,0,std::move(path)});
            emit(Thunk::TailRebind,out,{arg});
            return out;
        }
        const bool raw_read=items.size()==3 && items.front()==Value(Symbol{"raw-slot"});
        const bool raw_write=items.size()==4 && items.front()==Value(Symbol{"raw-set-slot"});
        if ((raw_read || raw_write) && raw_slot_key(source)) {
            const auto& name=symbol(items.front());
            if (std::find(locals_.begin(),locals_.end(),name)!=locals_.end())
                throw Error("shadowing managed lexical loop "+name+" binding");
            guard({raw_read ? Kind::RawReadGuard : Kind::RawWriteGuard,{},name,0,
                   append_path(path,items.front())});
            const auto arg=value(items[1],append_path(path,items[1]),depth+1);
            const auto key=value(items[2],append_path(path,items[2]),depth+1);
            const auto assigned=raw_write ? value(items[3],append_path(path,items[3]),depth+1) : 0;
            const auto out=slot({raw_read ? Kind::RawReadInvoke : Kind::RawWriteInvoke,{},
                                name,0,std::move(path)});
            if (raw_read) emit(Thunk::GuardedRawSlot,out,{arg,key});
            else emit(Thunk::GuardedRawSetSlot,out,{arg,key,assigned});
            return out;
        }
        if (const auto* head=std::get_if<Symbol>(&items.front().data);
            head && !head->lexical_context && head->name().starts_with('%') &&
            !scoped_private_call_name(head->name()) &&
            ((items.size()==2 && head->name()!="%forward-cycle?" &&
              (head->name()!="%force-promise" || plan_.public_force)) ||
             (items.size()==3 && head->name()=="%forward-cycle?" && pending_local_)) &&
            standalone_callable_name(Value(Symbol{head->name().substr(1)}))) {
            if (++private_sites_>3 || (!plan_.private_member.empty() && plan_.private_member!=head->name()))
                throw Error("managed lexical loop requires one verified private leaf");
            plan_.private_member=head->name();
            const auto count=static_cast<unsigned>(items.size()-1);
            const auto target=slot({Kind::PrivateCapture,{},head->name(),count,append_path(path,items.front())});
            emit(Thunk::CaptureVerifiedArgs,target,{count});
            const auto input=value(items[1],append_path(path,items[1]),depth+1);
            const auto second=count==2 ? value(items[2],append_path(path,items[2]),depth+1) : 0;
            const auto site=slot({Kind::PrivateInvoke,{},head->name(),target,std::move(path)});
            emit(Thunk::InvokeVerified,target,{input,site,second});
            return target;
        }
        struct Op { const char* name; ControlPrimitive binding; Thunk thunk; unsigned operands; };
        static constexpr Op ops[]{
            {"car",ControlPrimitive::Car,Thunk::Car,1},
            {"cdr",ControlPrimitive::Cdr,Thunk::Cdr,1},
            {"not",ControlPrimitive::LogicalNot,Thunk::LogicalNot,1},
            {"null?",ControlPrimitive::IsNull,Thunk::IsNull,1},
            {"cons?",ControlPrimitive::IsCons,Thunk::IsCons,1},
            {"eq?",ControlPrimitive::IdentityEqual,Thunk::IdentityEqual,2},
            {"symbol?",ControlPrimitive::IsSymbol,Thunk::IsSymbol,1},
            {"integer?",ControlPrimitive::IsInteger,Thunk::IsInteger,1},
            {"list?",ControlPrimitive::IsList,Thunk::IsList,1},
            {"string?",ControlPrimitive::IsString,Thunk::IsString,1},
            {"number?",ControlPrimitive::IsNumber,Thunk::IsNumber,1}
        };
        for (const auto& op:ops) {
            if (items.front()!=Value(Symbol{op.name}) || items.size()!=op.operands+1 ||
                ((op.binding==ControlPrimitive::IsSymbol || op.binding==ControlPrimitive::IsInteger) &&
                    !text_expression_ && !plan_.scoped_recursion && !predicate_expression_ && !plan_.owned_closures) ||
                ((op.binding==ControlPrimitive::IsList || op.binding==ControlPrimitive::IsString) &&
                    !predicate_expression_ && !plan_.owned_closures)) continue;
            if (op.binding==ControlPrimitive::IsNumber) {
                if (!plan_.scoped_recursion && !plan_.owned_closures) continue;
                branching_number_test_|=plan_.scoped_recursion;
            }
            scoped_identity_test_|=plan_.scoped_recursion && op.binding==ControlPrimitive::IdentityEqual;
            if ((collection_expression_ || text_expression_) && std::find(locals_.begin(),locals_.end(),op.name)!=locals_.end())
                throw Error("shadowing managed native callback primitive");
            guard({collection_expression_ || text_expression_ ? Kind::ScopedPrimitive : Kind::Primitive,
                   op.binding,op.name,0,append_path(path,items.front())});
            const auto first=value(items[1],append_path(path,items[1]),depth+1);
            if (op.operands==2) {
                const auto second=value(items[2],append_path(path,items[2]),depth+1);
                const auto out=slot({Kind::Invoke,op.binding,op.name,0,std::move(path)});
                emit(op.thunk,out,{first,second});
                return out;
            }
            const auto out=slot({Kind::Invoke,op.binding,op.name,0,std::move(path)});
            emit(op.thunk,out,{first});
            return out;
        }
        if (plan_.scoped_recursion && items.size()>=3 && items.size()<=10 &&
            items.front()==Value(Symbol{"funcall"})) {
            if (std::find(locals_.begin(),locals_.end(),"funcall")!=locals_.end())
                throw Error("shadowing managed native funcall");
            guard({Kind::WikiBuiltinGuard,{},"funcall",0,append_path(path,items.front())});
            const auto selector=std::holds_alternative<Pair>(items[1].data) && is_list(items[1])
                ? list(items[1]) : List{};
            const bool integer_dispatch=items.size()==4 && selector.size()==2 &&
                selector.front()==Value(Symbol{"eval"}) &&
                std::holds_alternative<Pair>(selector[1].data) && is_list(selector[1]) &&
                list(selector[1]).size()==2 && car(selector[1])==Value(Symbol{"car"});
            const auto operator_path=append_path(path,items[1]);
            const auto callable=[&] {
                if (!integer_dispatch) return forwarded_callable(items[1],operator_path,depth+1);
                if (std::find(locals_.begin(),locals_.end(),"eval")!=locals_.end() ||
                    std::any_of(native_pair::symbolic_integer_operators.begin(),native_pair::symbolic_integer_operators.end(),
                        [&](const auto& operation) {
                            return std::find(locals_.begin(),locals_.end(),operation.first)!=locals_.end();
                        }))
                    throw Error("shadowing managed arithmetic selector");
                guard({Kind::WikiBuiltinGuard,{},"eval",0,append_path(operator_path,selector.front())});
                const auto operation=value(selector[1],append_path(operator_path,selector[1]),depth+2);
                const auto out=slot({Kind::ScopedNumericLookup,{},"eval",0,operator_path});
                emit(Thunk::TailRebind,out,{operation});
                return out;
            }();
            IndexedOperands args;
            for (std::size_t n=2;n<items.size();++n)
                args.push_back(value(items[n],append_path(path,items[n]),depth+1));
            const auto out=slot({integer_dispatch ? Kind::ScopedNumericForwardInvoke : Kind::ScopedForwardInvoke,
                {},"funcall",callable,std::move(path)});
            ++named_calls_; // A checked forwarded target is also a native dependency.
            return wiki_indexed(Thunk::InvokeVerifiedArgs,out,args,out);
        }
        if ((plan_.scoped_recursion || plan_.owned_closures || plan_.scoped_catch ||
             (predicate_expression_ && (items.front()==Value(Symbol{"meta-variable?"}) ||
              items.front()==Value(Symbol{"meta-headed?"}) || items.front()==Value(Symbol{"meta-schema-accessors"}) ||
              items.front()==Value(Symbol{"meta-equal?"}) || items.front()==Value(Symbol{"meta-get"}) ||
              items.front()==Value(Symbol{"meta-control-marker?"})))) &&
            (plan_.owned_closures || items.size()>=2 ||
             (studio_test_items_ && items.front()==Value(Symbol{"project-files"}))) &&
            items.size()<=9 && std::holds_alternative<Symbol>(items.front().data) &&
            (standalone_callable_name(items.front()) || scoped_private_call_name(symbol(items.front()))
#ifdef LAXIS_PORT_AOT
             || (plan_.owned_closures && !depth && native_pair::literal_wiki_startup_call(source))
             || (plan_.owned_closures && items.size()==3 &&
                 items[0]==Value(Symbol{"member?"}) &&
                 std::holds_alternative<Text>(items[1].data) &&
                 std::get<Text>(items[1].data).storage->starts_with("src/lib/") &&
                 checked_native_module_path(*std::get<Text>(items[1].data).storage) &&
                 items[2]==Value(List{Symbol{"host-files"}}))
#endif
            )) {
            const auto& name=symbol(items.front());
            if (std::find(locals_.begin(),locals_.end(),name)!=locals_.end())
                throw Error("scoped native named call cannot use a local operator");
            const auto count=static_cast<unsigned>(items.size()-1);
            const auto target=slot({Kind::ScopedNamedCapture,{},name,count,append_path(path,items.front())});
            emit(Thunk::TailGuard,target);
            IndexedOperands args;
            for (std::size_t n=1;n<items.size();++n)
                args.push_back(value(items[n],append_path(path,items[n]),depth+1));
            const auto call=slot({Kind::ScopedNamedInvoke,{},name,target,std::move(path)});
            ++named_calls_;
            return wiki_indexed(Thunk::InvokeVerifiedArgs,target,args,call);
        }
        throw Error("unsupported managed lexical loop expression: "+repr(source));
    }
    std::optional<Value> pending_source(const List& clause) const {
        if (clause.size()!=3 || clause.front()!=Value(Symbol{"else"}) ||
            !is_list(clause[1]) || !is_list(clause[2])) return {};
        const auto setup=list(clause[1]), region=list(clause[2]);
        if (setup.size()!=4 || region.size()!=3 || !is_list(region[1])) return {};
        const auto body=list(region[1]);
        if (body.size()!=7 || !is_list(body[5]) || !is_list(body[6])) return {};
        const auto result=list(body[5]), done=list(body[6]);
        if (result.size()!=3 || done.size()!=3) return {};
        const auto fixture=Value(List{Symbol{"let"},
            List{List{result[1],Unit{}},List{done[1],false}},
            clause[1],clause[2],List{Symbol{"list"},result[1],done[1]}});
        if (!native_pair::protected_pending_region(Value(List{setup[1]}),fixture)) return {};
        return setup[1];
    }
    static bool is_forward_pending_scope(const Value& name,const List& items) {
        if (items.size()!=4 || !is_list(items[2]) || !is_list(items[3])) return false;
        const auto setup=list(items[2]), region=list(items[3]);
        if (setup!=List{Symbol{"raw-set-slot"},name,List{Symbol{"quote"},Symbol{"state"}},
                        List{Symbol{"quote"},Symbol{"forcing"}}} ||
            region.size()!=3 || region[0]!=Value(Symbol{"try"}) || !is_list(region[1])) return false;
        const auto body=list(region[1]);
        if (body.size()<3 || body.front()!=Value(Symbol{"let"}) || !is_list(body[1])) return false;
        const auto bindings=list(body[1]);
        if (bindings.size()!=1 || !is_list(bindings.front())) return false;
        const auto binding=list(bindings.front());
        if (binding.size()!=2 || !is_list(binding[1])) return false;
        return list(binding[1])==List{Value(List{Symbol{"raw-slot"},name,List{Symbol{"quote"},Symbol{"thunk"}}})};
    }
    void statement(const Value& source,Path path,unsigned depth=0) {
        using Kind=ControlSite::Kind;
        if (depth>=12) throw Error("managed lexical loop source nesting exceeds limit");
        if (std::holds_alternative<Unit>(source.data)) return;
        const auto items=list(source);
        if (managed_if(items)) {
            const auto condition=value(items[1],append_path(path,items[1]));
            const auto otherwise=sink_ ? sink_->false_branch(condition) : 0;
            auto yes=path;
            same_scope(yes,items[2]);
            statement(items[2],std::move(yes),depth+1);
            const auto done=sink_ ? sink_->jump() : 0;
            if (sink_) sink_->bind(otherwise);
            same_scope(path,items[3]);
            statement(items[3],std::move(path),depth+1);
            if (sink_) sink_->bind(done);
        } else if (items.size()>=3 && items.front()==Value(Symbol{"let"}) && is_list(items[1])) {
            const auto bindings=list(items[1]);
            if (bindings.size()!=1) throw Error("managed nested loop let requires one binding");
            const auto binding=list(bindings.front());
            if (binding.size()!=2) throw Error("invalid managed nested loop binding");
            guard({Kind::Syntax,{},"let",0,path});
            const auto initial=value(binding[1],append_path(path,binding[1]));
            const auto local=reserve_local(binding.front());
            emit(Thunk::Copy,local,{initial});
            const auto previous_pending=pending_local_;
            if (is_forward_pending_scope(binding.front(),items)) {
                pending_local_=binding.front();
                guard({Kind::PendingGuard,{},symbol(binding.front()),local,append_path(path,items[2])});
            }
            for (std::size_t n=2;n+1<items.size();++n)
                statement(items[n],append_path(path,items[n]),depth+1);
            same_scope(path,items.back());
            statement(items.back(),std::move(path),depth+1);
            pending_local_=previous_pending;
            locals_.pop_back();
            local_slots_.pop_back();
        } else if (items.size()>1 && items.front()==Value(Symbol{"cond"})) {
            guard({Kind::Syntax,{},"cond",0,path});
            std::vector<std::size_t> joins;
            for (std::size_t i=1;i<items.size();++i) {
                const auto clause=list(items[i]);
                if (clause.size()<2) throw Error("invalid managed loop cond clause");
                const bool final_default=clause.front()==Value(Symbol{"else"});
                if (final_default && i+1!=items.size()) throw Error("managed loop cond else must be final");
                std::size_t next=0;
                if (!final_default) {
                    const auto test=value(clause.front(),append_path(path,clause.front()));
                    if (sink_) next=sink_->false_branch(test);
                }
                if (const auto current=pending_source(clause)) {
                    const auto name=symbol(*current);
                    const auto local=std::find(locals_.begin(),locals_.end(),name);
                    if (local==locals_.end()) throw Error("missing managed pending lexical local");
                    guard({Kind::PendingGuard,{},name,local_slots_[local-locals_.begin()],
                           append_path(path,clause[1])});
                    pending_local_=current;
                }
                for (std::size_t n=1;n+1<clause.size();++n)
                    statement(clause[n],append_path(path,clause[n]),depth+1);
                auto selected=path;
                same_scope(selected,clause.back());
                statement(clause.back(),std::move(selected),depth+1);
                if (final_default) pending_local_.reset();
                if (sink_ && !final_default) {
                    if (i+1<items.size()) joins.push_back(sink_->jump());
                    sink_->bind(next);
                }
            }
            if (sink_) for (auto join:joins) sink_->bind(join);
        } else if (items.size()==3 && items.front()==Value(Symbol{"try"}) && is_list(items[2])) {
            const auto cleanup=list(items[2]);
            if (inside_try_ || plan_.protected_sites.size()>=2 || cleanup.size()!=2 ||
                cleanup.front()!=Value(Symbol{"finally"}))
                throw Error("managed lexical loop permits up to two separate try/finally regions");
            const auto location=slot({Kind::Protected,{},"try",0,path});
            const auto region=plan_.protected_sites.size();
            plan_.protected_sites.push_back(location);
            inside_try_=true;
            guard({Kind::Syntax,{},"try",0,path});
            emit(Thunk::TailRebind,location,{0});
            auto* outer=sink_;
            laxis::native::PairMachineSink body_code,cleanup_code;
            if (outer) sink_=&body_code;
            statement(items[1],append_path(path,items[1]),depth+1);
            if (outer) {
                sink_->argument(0,0);
                sections_->bodies[region]=sink_->finish(static_cast<unsigned>(plan_.sites.size()),location,0,0).words;
                sink_=&cleanup_code;
            }
            statement(cleanup[1],append_path(path,cleanup[1]),depth+1);
            if (outer) {
                sink_->argument(0,0);
                sections_->cleanups[region]=sink_->finish(static_cast<unsigned>(plan_.sites.size()),location,0,0).words;
                sink_=outer;
            }
            inside_try_=false;
        } else if (items.size()==3 && items.front()==Value(Symbol{"set"})) {
            const auto* id=std::get_if<Symbol>(&items[1].data);
            if (!id || id->lexical_context) throw Error("expected ordinary lexical assignment");
            const auto it=std::find(locals_.begin()+plan_.arity,locals_.end(),id->name());
            if (it==locals_.end()) throw Error("unknown managed lexical loop assignment");
            const auto out=local_slots_[it-locals_.begin()];
            emit(Thunk::Copy,out,{value(items[2],append_path(path,items[2]))});
        } else if (items.size()>=2 && items.front()==Value(Symbol{"do"})) {
            guard({Kind::Syntax,{},"do",0,path});
            for (std::size_t n=1;n+1<items.size();++n)
                statement(items[n],append_path(path,items[n]),depth+1);
            same_scope(path,items.back());
            statement(items.back(),std::move(path),depth+1);
        } else (void)value(source,std::move(path));
    }
public:
    explicit LexicalControl(laxis::native::PairMachineSink* sink,native_pair::LexicalControlSections* sections)
        :sink_(sink),sections_(sections) {}
    ControlPlan cond_expander(const Value& signature,const Value& body) {
        (void)reserve_local(list(signature).front());
        plan_.arity=1;
        plan_.recursive_name="laxis-cond-expand";
        plan_.result=value(body,{body});
        if (!plan_.private_member.empty())
            throw Error("cond expansion requires the original recursive binding");
        if (sink_) sink_->argument(0,0);
        return std::move(plan_);
    }
    ControlPlan scoped_recursion(std::string_view name,const Value& signature,std::span<const Value> body) {
        plan_.scoped_recursion=true;
        plan_.ordered_body=true;
        collection_expression_=true;
        for (const auto& parameter:list(signature)) (void)reserve_local(parameter);
        plan_.arity=static_cast<unsigned>(locals_.size());
        plan_.recursive_name=name;
        self_loop_=sink_ ? sink_->tail_entry() : 0;
        unsigned max_backedges=2;
        bool verified_layout_tail=false;
#ifdef LAXIS_PORT_AOT
        const auto expected=native_pair::assistant_tail_sites(name,signature,body);
        studio_test_items_=name=="agent-test-items" && expected==1;
        verified_layout_tail=expected==1 &&
            (name=="ld-effective-size" || name=="ld-node-at" || name=="ld-prefix?" || name=="ld-collect-row-children");
        if ((name=="debug-continue" && expected==1) || verified_layout_tail) plan_.owned_closures=true;
        if (name=="ps-build-records" && expected==1) {
            plan_.owned_closures=true;
            wide_layout_frame_=true;
            wide_operand_base_=plan_.arity;
            for (unsigned n=0;n<wide_operand_count;++n) (void)slot();
        }
        plan_.segmented_tail_trace=expected==4;
        assistant_gateway_tail_=expected==1 && (name=="assistant-tools-run" || name=="assistant-round");
        assistant_trim_tail_=expected==1 && name=="agent-trim";
        if (plan_.segmented_tail_trace) max_backedges=expected;
#endif
        for (const auto& prelude:body.first(body.size()-1))
            (void)value(prelude,{prelude});
        plan_.result=value(body.back(),{body.back()},0,true);
#ifdef LAXIS_PORT_AOT
        if (expected && self_backedges_!=expected)
            throw Error("unexpected scoped tail edge count in original declaration");
#endif
        if ((!self_returns_ && !self_backedges_ && plan_.callbacks.empty()) || self_backedges_>max_backedges ||
            (!named_calls_ && !verified_layout_tail && !branching_number_test_ && !scoped_native_private_name(name) &&
             !(plan_.arity==2 && (scoped_order_test_ || scoped_identity_test_) &&
               self_returns_==1 && !self_backedges_ && plan_.callbacks.empty())) ||
            !plan_.private_member.empty())
            throw Error("expected a scoped recursive or callback plan with nontrivial operations");
        if (sink_) sink_->argument(0,0);
        return std::move(plan_);
    }
    ControlPlan mixed_self(std::string_view name,const Value& signature,const Value& body) {
        for (const auto& parameter:list(signature)) (void)reserve_local(parameter);
        plan_.arity=2;
        plan_.recursive_name=name;
        self_loop_=sink_ ? sink_->tail_entry() : 0;
        plan_.result=value(body,{body},0,true);
        if (!self_returns_ || !self_backedges_)
            throw Error("expected both returning and tail recursive calls");
        if (sink_) sink_->argument(0,0);
        return std::move(plan_);
    }
    ControlPlan sequence_part(const Value& signature,std::span<const Value> body) {
        sequence_part_=true;
        plan_.sequence_part=true;
        return ordered_body(signature,body);
    }
    ControlPlan sequence_entry(const Value& signature,std::span<const Value> body) {
        plan_.sequence_entry=true;
        return ordered_body(signature,body);
    }
    ControlPlan sequence_filter(const Value& signature,std::span<const Value> body) {
        plan_.sequence_filter=true;
        return ordered_body(signature,body);
    }
    ControlPlan scoped_forward(const Value& signature,const Value& source,ForwardShape shape=ForwardShape::Fixed) {
        plan_.ordered_body=true;
        plan_.scoped_forward=true;
        plan_.owned_closures=shape==ForwardShape::Owned;
        collection_expression_=shape!=ForwardShape::Fixed;
        reader_expression_=shape==ForwardShape::SyntaxMap;
        predicate_expression_=shape==ForwardShape::CheckedPredicates;
#ifdef LAXIS_PORT_AOT
        if (plan_.owned_closures) enable_residual_selector(signature,source);
#endif
        for (const auto& parameter:list(signature)) (void)reserve_local(parameter);
        plan_.arity=static_cast<unsigned>(locals_.size());
        if (plan_.owned_closures) {
            reserve_wide_layout_operands(signature,source);
            reserve_studio_project_fields(signature,source);
        }
        plan_.result=shape==ForwardShape::Fixed ? forwarded_call(list(source),{source},0) : value(source,{source});
        if (sink_) sink_->argument(0,0);
        return std::move(plan_);
    }
    ControlPlan ordinary_lexical(const Value& signature,std::span<const Value> body) {
#ifdef LAXIS_PORT_AOT
        if (body.size()==1) enable_residual_selector(signature,body.front());
#endif
        plan_.ordered_body=true;
        plan_.scoped_forward=true;
        plan_.owned_closures=true;
        collection_expression_=true;
        for (const auto& parameter:list(signature)) (void)reserve_local(parameter);
        plan_.arity=static_cast<unsigned>(locals_.size());
        if (body.size()==1) {
            reserve_wide_layout_operands(signature,body.front());
            reserve_studio_project_fields(signature,body.front());
        }
#ifdef LAXIS_PORT_AOT
        const auto exact_dispatch=[&](const List& declaration) {
            return signature==declaration[2] &&
                std::equal(body.begin(),body.end(),declaration.begin()+3,declaration.end());
        };
        original_agent_menu_=exact_dispatch(original_studio_agent_command());
        original_chat_command_=original_studio_chat_body(signature,body);
        if (original_chat_command_ || original_agent_menu_ || exact_dispatch(original_studio_project_command()) ||
            exact_dispatch(original_studio_properties_command()) ||
            exact_dispatch(original_studio_chat_observe()) ||
            exact_dispatch(original_studio_terminal_command())) {
            wide_layout_frame_=true;
            (void)slot(); // Align the operand scratch bank at slot 3.
            if (original_chat_command_) wide_operand_capacity_=16;
            for (unsigned n=0;n<wide_operand_capacity_;++n) (void)slot();
            // The original dispatcher reassigns both parameters. Promote only
            // this authenticated body's incoming values, in parameter order.
            if (original_chat_command_)
                for (std::size_t n=0;n<locals_.size();++n) {
                    const auto cell=slot({ControlSite::Kind::BindLexicalCell,{},locals_[n],0,{}});
                    cell_slots_.set(cell);
                    emit(Thunk::TailRebind,cell,{local_slots_[n]});
                    local_slots_[n]=cell;
                }
        }
#endif
        for (const auto& expression:body) plan_.result=value(expression,{expression});
        if (sink_) sink_->argument(0,0);
        return std::move(plan_);
    }
    ControlPlan scoped_catch(const Value& signature,const Value& source) {
        using Kind=ControlSite::Kind;
        plan_.ordered_body=true;
        plan_.scoped_catch=true;
        collection_expression_=true;
        for (const auto& parameter:list(signature)) (void)reserve_local(parameter);
        plan_.arity=static_cast<unsigned>(locals_.size());
        const auto form=list(source);
        const auto clause=list(form[2]);
        guard({Kind::Syntax,{},"try",0,{source}});
        const auto outline=[&](const Value& body) {
            auto* outer=sink_;
            laxis::native::PairMachineSink child;
            if (outer) sink_=&child;
            const auto result=value(body,{body});
            if (outer) {
                sink_->argument(0,0);
                sections_->callbacks.push_back(sink_->finish(static_cast<unsigned>(plan_.sites.size()),result,0,0).words);
                sink_=outer;
            }
            const auto index=static_cast<unsigned>(plan_.callbacks.size());
            plan_.callbacks.push_back({body,{},result});
            return index;
        };
        const auto region=outline(form[1]);
        const auto binding=reserve_local(clause[2]);
        (void)outline(clause[3]);
        locals_.pop_back(); local_slots_.pop_back();
        plan_.result=slot({Kind::ScopedCatchInvoke,{},symbol(clause[1]),region,{source},binding});
        emit(Thunk::TailRebind,plan_.result,{0});
        if (sink_) sink_->argument(0,0);
        return std::move(plan_);
    }
    ControlPlan ordered_body(const Value& signature,std::span<const Value> body,bool collection_expression=false,
                             bool text_expression=false,bool scoped_eval=false) {
        const auto params=list(signature);
        collection_expression_=collection_expression;
        text_expression_=text_expression;
        plan_.scoped_text=text_expression;
        plan_.ordered_body=true;
        for (const auto& parameter:params) (void)reserve_local(parameter);
        plan_.arity=static_cast<unsigned>(params.size());
        plan_.scoped_eval=scoped_eval;
        if (scoped_eval) {
            using Kind=ControlSite::Kind;
            const auto expr=list(body.front());
            guard({Kind::WikiBuiltinGuard,{},"eval",0,{body.front(),expr.front()}});
            const auto operand=value(expr[1],{body.front(),expr[1]});
            plan_.result=slot({Kind::ScopedEvalInvoke,{},"eval",0,{body.front()}});
            emit(Thunk::TailRebind,plan_.result,{operand});
        } else for (const auto& expression:body) plan_.result=value(expression,{expression});
        if (!plan_.private_member.empty())
            throw Error("private call requires a verified module in a native function body");
        if (sink_) sink_->argument(0,0);
        return std::move(plan_);
    }
    ControlPlan wiki_loader(std::string_view name,const Value& signature,std::span<const Value> body) {
        const auto params=list(signature);
        for (const auto& parameter:params) (void)reserve_local(parameter);
        plan_.arity=static_cast<unsigned>(params.size());
        plan_.wiki_root=true;
        plan_.wiki_payload=true;
        plan_.wiki_loader=true;
        plan_.wiki_publish=name=="%wiki-load!";
        for (const auto& expression:body) plan_.result=value(expression,{expression});
        if (!plan_.private_member.empty())
            throw Error("unexpected private call in managed Wiki loader");
        if (sink_) sink_->argument(0,0);
        return std::move(plan_);
    }
    ControlPlan wiki_entry(const Value& signature,std::span<const Value> body) {
        const auto params=list(signature);
        for (const auto& parameter:params) (void)reserve_local(parameter);
        plan_.arity=static_cast<unsigned>(params.size());
        plan_.wiki_root=true;
        plan_.wiki_payload=true;
        for (const auto& expression:body) plan_.result=value(expression,{expression});
        if (!plan_.private_member.empty())
            throw Error("unexpected private call in managed Wiki entry verifier");
        if (sink_) sink_->argument(0,0);
        return std::move(plan_);
    }
    ControlPlan wiki_root(const Value& signature,const Value& source,bool payload=false) {
        const auto params=list(signature);
        for (const auto& parameter:params) (void)reserve_local(parameter);
        plan_.arity=static_cast<unsigned>(params.size());
        plan_.wiki_root=true;
        plan_.wiki_payload=payload;
        plan_.result=value(source,{source});
        if (!plan_.private_member.empty())
            throw Error("unexpected private call in managed Wiki root");
        if (sink_) sink_->argument(0,0);
        return std::move(plan_);
    }
    ControlPlan selector(const Value& signature,const Value& source) {
        const auto params=list(signature);
        (void)reserve_local(params.front());
        plan_.arity=1;
        plan_.public_force=true;
        plan_.result=value(source,{source});
        if (plan_.private_member!="%force-promise")
            throw Error("managed force selector requires original private force member");
        if (sink_) sink_->argument(0,0);
        return std::move(plan_);
    }
    ControlPlan lower(const Value& signature,const Value& source,const List& form,const List& bindings,const List& loop) {
        using Kind=ControlSite::Kind;
        const auto params=list(signature);
        for (const auto& param:params) (void)reserve_local(param);
        plan_.arity=static_cast<unsigned>(params.size());
        std::vector<List> definitions;
        for (const auto& pair:bindings) {
            auto entry=list(pair);
            if (entry.size()!=2) throw Error("invalid managed lexical loop initializer");
            definitions.push_back(std::move(entry));
        }
        // Reserve storage for locals before temporarily applying parallel-let visibility.
        for (const auto& entry:definitions) (void)reserve_local(entry.front());
        auto frame_names=std::move(locals_);
        auto frame_slots=std::move(local_slots_);
        locals_.assign(frame_names.begin(),frame_names.begin()+plan_.arity);
        local_slots_.assign(frame_slots.begin(),frame_slots.begin()+plan_.arity);
        guard({Kind::Syntax,{},"let",0,{source}});
        for (unsigned i=0;i<definitions.size();++i)
            emit(Thunk::Copy,plan_.arity+i,{value(definitions[i][1],{source,definitions[i][1]})});
        locals_=std::move(frame_names);
        local_slots_=std::move(frame_slots);
        guard({Kind::Syntax,{},"loop",0,{source,form[2]}});
        const auto header=sink_ ? sink_->tail_entry() : 0;
        const auto condition=value(loop[1],{source,form[2],loop[1]});
        const auto done=sink_ ? sink_->false_branch(condition) : 0;
        for (std::size_t n=2;n<loop.size();++n) statement(loop[n],{source,form[2],loop[n]});
        if (sink_) { sink_->backedge(header); sink_->bind(done); }
        plan_.result=value(form[3],{form[3]});
        if (sink_) sink_->argument(0,0);
        return std::move(plan_);
    }
};
}
const Value& native_pair::original_cond_expander() {
    static const Value declaration=[] {
        Reader reader(stdlib_bootstrap,"lib/collections.lxs");
        while (auto form=reader.next()) {
            if (std::holds_alternative<Pair>(form->data) && is_list(*form)) {
                const auto fields=list(*form);
                if (fields.size()==4 && fields[0]==Value(Symbol{"defn"}) &&
                    fields[1]==Value(Symbol{"laxis-cond-expand"})) return *form;
            }
        }
        throw Error("missing original cond expansion definition");
    }();
    return declaration;
}
std::optional<native_pair::LexicalControlPlan> native_pair::cond_expander_control_plan(
        std::string_view name,const Value& signature,std::span<const Value> body,
        laxis::native::PairMachineSink* sink) {
    if (name!="laxis-cond-expand" || body.size()!=1 || !is_list(signature) ||
        has_lexical_context(signature) || has_lexical_context(body.front())) return {};
    const auto definition=list(original_cond_expander());
    if (definition[2]!=signature || definition[3]!=body.front()) return {};
    try { return LexicalControl(sink,nullptr).cond_expander(signature,body.front()); }
    catch (const Error&) { return {}; }
}
#ifdef LAXIS_PORT_AOT
bool native_pair::original_meta_equal_frame(std::string_view name,const Value& signature,
                                           std::span<const Value> body) {
    if (name!="meta-equal?" || body.size()!=1) return false;
    static const auto declaration=list(read_one(R"LAXIS((defn meta-equal? (a b)
    (if (cons? a)
        (if (cons? b) (if (meta-equal? (car a) (car b)) (meta-equal? (cdr a) (cdr b)) false) false)
        (if (cons? b) false (eq? a b)))))LAXIS"));
    return signature==declaration[2] && body.front()==declaration[3];
}
unsigned native_pair::assistant_tail_sites(std::string_view name,const Value& signature,std::span<const Value> body) {
    if (name=="ld-effective-size" || name=="ld-node-at" || name=="ld-prefix?" || name=="ld-collect-row-children") {
        static const auto definitions=std::array{
            list(read_one(R"LAXIS((defn ld-effective-size (n) (if (eq? (car n) 'when) (ld-effective-size (at n 2)) (at n 1))))LAXIS")),
            list(read_one(R"LAXIS((defn ld-node-at (n path) (if (null? path) n (let ((i (- (car path) 2)) (kids (ld-children n))) (if (< i (length kids)) (ld-node-at (at kids i) (cdr path)) nil)))))LAXIS")),
            list(read_one(R"LAXIS((defn ld-prefix? (a b) (if (null? a) true (if (null? b) false (if (eq? (car a) (car b)) (ld-prefix? (cdr a) (cdr b)) false)))))LAXIS")),
            list(read_one(R"LAXIS((defn ld-collect-row-children (children path depth movable index rows)
  (if (null? children) unit
    (do (ld-collect-rows (car children) (append path (list (+ index 2))) (+ depth 1) movable rows)
      (ld-collect-row-children (cdr children) path depth movable (+ index 1) rows)))))LAXIS")),
        };
        const auto it=std::find_if(definitions.begin(),definitions.end(),[&](const auto& form) {
            return symbol(form[1])==name && body.size()==1 && signature==form[2] && body.front()==form[3];
        });
        return it!=definitions.end() ? 1 : 0;
    }
    if (name=="debug-continue") {
        static const auto declaration=list(read_one(R"LAXIS((defn debug-continue (skip-current-break)
    (if debug-active
        (if (if skip-current-break false (member? (+ debug-index 1) debug-breaks))
            (do (set debug-paused true) (set debug-log (text+ debug-log "\nPaused before form #" (+ debug-index 1))))
            (do (debug-step) (debug-continue false))) unit)))LAXIS"));
        return body.size()==1 && signature==declaration[2] && body.front()==declaration[3] ? 1 : 0;
    }
    if (name=="agent-test-items") {
        static const auto declaration=list(read_one(R"LAXIS((defn agent-test-items (paths prelude done total results)
    (if (null? paths) (reverse results)
        (let ((path (car paths)))
            (host-progress (kit-line "LIVE PHASE" (text+ "TEST " path)))
            (let ((result (if (member? path (project-files)) (host-test (append prelude (ps-named-sources (list path)))) (list false "Missing test file" 0))))
                (host-progress (text+ (kit-line (if (car result) "PASS" "FAIL") path) (kit-progress (+ done 1) total)))
                (agent-test-items (cdr paths) prelude (+ done 1) total (cons result results)))))))LAXIS"));
        return body.size()==1 && signature==declaration[2] && body.front()==declaration[3] ? 1 : 0;
    }
    if (name=="ps-build-records") {
        static const auto declaration=list(read_one(R"LAXIS((defn ps-build-records (records stamps force log total count)
  (if (null? records) (list true log total count)
    (let ((r (car records)))
      (host-progress (kit-line "LIVE PHASE" (text+ "MODULE " (car r))))
      (let ((deps (map (fn (d) (at (car (filter (fn (s) (eq? (car s) (car d))) stamps)) 1)) (at r 3))))
        (host-progress (kit-line "LIVE PHASE" (text+ "FINGERPRINT " (car r))))
        (let ((key (ps-fingerprint r deps)))
          (host-progress (kit-line "LIVE PHASE" (text+ "BUILD SOURCES " (car r))))
          (let ((results (ps-build-sources (at r 2) key force (ps-mode (at r 1)) (ps-build-prelude r stamps))))
            (host-progress (kit-line "LIVE PHASE" (text+ "REPORT " (car r))))
            (let ((next-log (text+ log (kit-line "PHASE" (text+ "MODULE " (car r) " [" profile "/" (ps-mode (at r 1)) "]")) (reduce (fn (a x) (text+ a (at x 1))) results "") (kit-record-result r results) (kit-progress (+ 1 (length stamps)) (+ (length stamps) (length records))))))
              (host-progress (text+ (kit-record-result r results) (kit-progress (+ 1 (length stamps)) (+ (length stamps) (length records)))))
              (if (sequence-all? car results)
                (ps-build-records (cdr records) (append stamps (list (list (car r) key (ps-unique (append (ps-build-prelude r stamps) (at r 2)))))) force next-log (+ total (length results)) (+ count (reduce + (map (fn (x) (at x 2)) results) 0)))
                (list false next-log (+ total (length results)) (+ count (reduce + (map (fn (x) (at x 2)) results) 0))))))))))))LAXIS"));
        return signature==declaration[2] && body.size()==1 && body.front()==declaration[3] ? 1 : 0;
    }
    if (name=="ps-order-deps-in") {
        static const auto declaration=list(read_one(R"LAXIS((defn ps-order-deps-in (deps trail done files)
  (if (null? deps) (list true done)
    (let ((d (car deps)))
      (let ((r (ps-visit-in (car d) (at d 1) trail done files)))
        (if (car r) (ps-order-deps-in (cdr deps) trail (at r 1) files) r))))))LAXIS"));
        return signature==declaration[2] && body.size()==1 && body.front()==declaration[3] ? 1 : 0;
    }
    if (name=="assistant-round") {
        static const auto declaration=list(read_one(R"LAXIS((defn assistant-round (gateway model tools input history user round used)
    (gateway "check" "")
    (if (> round 60) (error "Tool round limit reached; narrow your request") unit)
    (let ((rows (gateway "response" (assistant-request gateway model input tools))))
        (let ((next (append input (map car rows))) (calls (filter (fn (row) (eq? (at row 1) "function_call")) rows)) (answer (reduce text+ (cons "" (map (fn (row) (at row 2)) rows)))))
            (if (null? calls)
                (do (gateway "check" "")
                    (let ((text (if (eq? answer "") "Completed without text output." answer)))
                        (assistant-emit gateway "chat-answer" text)
                        (assistant-trim-history (append history (list user (assistant-message gateway "assistant" text))))))
                (do (assistant-emit gateway "chat-segment" answer)
                    (let ((out (assistant-tools-run gateway calls next used)))
                        (if (> (text-length (assistant-array (car out))) 4194304) (error "Project context limit reached; narrow your request") unit)
                        (assistant-round gateway model tools (car out) history user (+ round 1) (at out 1)))))))))LAXIS"));
        return signature==declaration[2] && std::ranges::equal(body,std::span(declaration).subspan(3)) ? 1 : 0;
    }
    if (body.size()!=1) return 0;
    if (name=="ag-find-mentions") {
        static const auto declaration=list(read_one(R"LAXIS((defn ag-find-mentions (g text offset chosen pieces kept)
    (if (= offset (text-length text))
        (list true chosen (text+ (reduce text+ (cons "" pieces)) (text-slice text kept offset)))
        (let ((tail (text-slice text offset (text-length text))) (size (text-length text)))
            (let ((next (text-find tail "@")))
                (if (< next 0) (ag-find-mentions g text size chosen pieces kept)
                    (let ((at-sign (+ offset next)))
                        (if (if (= at-sign 0) true (ag-whitespace? text (- at-sign 1)))
                            (let ((end (ag-next-token text (+ at-sign 1))))
                                (let ((id (text-slice text (+ at-sign 1) end)))
                                    (if (not (ag-id? id)) (ag-find-mentions g text end chosen pieces kept)
                                        (if (null? (ag-profile g id)) (list false (text+ "Unknown agent @" id) text)
                                            (if (if (eq? chosen "") false (not (eq? chosen id)))
                                                (list false "Specify only one agent per message." text)
                                                (ag-find-mentions g text end id (append pieces (list (text-slice text kept at-sign))) end))))))
                            (ag-find-mentions g text (+ at-sign 1) chosen pieces kept)))))))))LAXIS"));
        return signature==declaration[2] && body.front()==declaration[3] ? 4 : 0;
    }
    if (name=="assistant-tools-run") {
        static const auto declaration=list(read_one(R"LAXIS((defn assistant-tools-run (gateway calls input used)
    (if (null? calls) (list input used)
        (do
            (gateway "check" "")
            (if (> used 59) (error "Tool call limit reached") unit)
            (let ((call (car calls)) (number (+ used 1)))
                (let ((name (at call 3)) (args (at call 4)) (id (at call 5)))
                    (assistant-emit gateway "chat-progress" (text+ "Tool " number " started: " name "\n" (assistant-prefix args 1000 "…")))
                    (let ((result (gateway "tool" (list name args))))
                        (gateway "check" "")
                        (assistant-emit gateway "chat-progress" (text+ "Tool " number " finished: " name (assistant-result-status name result)))
                        (assistant-report-tool gateway name result)
                        (assistant-tools-run gateway (cdr calls) (append input (list (assistant-tool-output gateway id result))) number))))))))LAXIS"));
        return signature==declaration[2] && body.front()==declaration[3] ? 1 : 0;
    }
    if (name=="agent-trim") {
        static const auto declaration=list(read_one(R"LAXIS((defn agent-trim (items limit bytes)
    (if (if (> (length items) limit) true (if (> (length items) 2) (> (text-length (text+ items)) bytes) false))
        (agent-trim (cdr (cdr items)) limit bytes) items)))LAXIS"));
        return signature==declaration[2] && body.front()==declaration[3] ? 1 : 0;
    }
    if (name=="assistant-trim-history") {
        static const auto declaration=list(read_one(R"LAXIS((defn assistant-trim-history (history)
    (if (if (> (length history) 20) true (if (> (length history) 2) (> (text-length (assistant-array history)) 131072) false))
        (assistant-trim-history (cdr (cdr history))) history)))LAXIS"));
        return signature==declaration[2] && body.front()==declaration[3] ? 1 : 0;
    }
    if (name!="ag-skip-space") return 0;
    static const auto declaration=list(read_one(R"LAXIS((defn ag-skip-space (text i)
    (if (< i (text-length text)) (if (text-contains? " \t\r\n" (text-slice text i (+ i 1))) (ag-skip-space text (+ i 1)) i) i)))LAXIS"));
    return signature==declaration[2] && body.front()==declaration[3] ? 1 : 0;
}
#endif
std::optional<native_pair::LexicalControlPlan> native_pair::scoped_recursive_control_plan(
        std::string_view name,const Value& signature,std::span<const Value> body,
        laxis::native::PairMachineSink* sink,LexicalControlSections* sections) {
    bool exact_round=false,exact_records=false,exact_test_items=false,exact_debug_continue=false,exact_layout_tail=false;
#ifdef LAXIS_PORT_AOT
    exact_round=name=="assistant-round" && assistant_tail_sites(name,signature,body)==1;
    exact_records=name=="ps-build-records" && assistant_tail_sites(name,signature,body)==1;
    exact_test_items=name=="agent-test-items" && assistant_tail_sites(name,signature,body)==1;
    exact_debug_continue=name=="debug-continue" && assistant_tail_sites(name,signature,body)==1;
    exact_layout_tail=(name=="ld-effective-size" || name=="ld-node-at" || name=="ld-prefix?" || name=="ld-collect-row-children") &&
        assistant_tail_sites(name,signature,body)==1;
#endif
    if ((sink && !sections) || (!exact_round && body.size()!=1) || !is_list(signature) || has_lexical_context(signature) ||
        has_lexical_context(body.front()) ||
        (!standalone_callable_name(Symbol{std::string(name)}) && !scoped_native_private_name(name))) return {};
    const auto params=list(signature);
    if (params.empty() || params.size()>8 || !std::holds_alternative<Pair>(body.front().data)) return {};
    if (!std::all_of(params.begin(),params.end(),ordinary_lexical_value_name)) return {};
    // A small expression grammar permits lexical slots, constructors and calls,
    // but no escaping lambdas, mutations, or evaluator fallback.
    const auto supported=[&](auto&& visit,const Value& source,unsigned depth) -> bool {
        if (depth>=24) return false;
        if (!std::holds_alternative<Pair>(source.data)) return true;
        if (!is_list(source)) return false;
        const auto call=list(source);
        if (call.empty()) return false;
        if (call.front()==Value(Symbol{"let"}) && call.size()>=3) {
            const auto lexical=managed_lexical_let(List{call.front(),call[1],call.back()});
            return lexical &&
                std::all_of(lexical->initializers.begin(),lexical->initializers.end(),[&](const auto& init) {
                    return visit(visit,init,depth+1);
                }) && std::all_of(call.begin()+2,call.end(),[&](const auto& expr) {
                    return visit(visit,expr,depth+1);
                });
        }
        if (call.size()==2 && call.front()==Value(Symbol{"quote"}))
            return std::holds_alternative<Symbol>(call[1].data);
        if (call.size()==3 && (call.front()==Value(Symbol{"map"}) || call.front()==Value(Symbol{"filter"})) &&
            std::holds_alternative<Pair>(call[1].data) && is_list(call[1])) {
            const auto fn=list(call[1]);
            return fn.size()==3 && fn.front()==Value(Symbol{"fn"}) && is_list(fn[1]) &&
                list(fn[1]).size()==1 && visit(visit,fn[2],depth+1) && visit(visit,call[2],depth+1);
        }
        if (!managed_if(call) && !(call.size()>1 && call.front()==Value(Symbol{"do"})) &&
            !pair_operation(call.front()) && !literal_at_call(call) &&
            !standalone_callable_name(call.front()) &&
            !(std::holds_alternative<Symbol>(call.front().data) &&
              scoped_private_call_name(symbol(call.front())))) return false;
        return std::all_of(call.begin()+1,call.end(),[&](const auto& arg) {
            return visit(visit,arg,depth+1);
        });
    };
    if (!exact_records && !exact_test_items && !exact_debug_continue && !exact_layout_tail && !std::all_of(body.begin(),body.end(),[&](const auto& expr) {return supported(supported,expr,0);})) return {};
    try { return LexicalControl(sink,sections).scoped_recursion(name,signature,body); }
    catch (const Error&) { if (exact_test_items || exact_debug_continue || exact_layout_tail) throw; return {}; }
}
std::optional<native_pair::LexicalControlPlan> native_pair::mixed_self_control_plan(
        std::string_view name,const Value& signature,std::span<const Value> body,
        laxis::native::PairMachineSink* sink) {
    if (body.size()!=1 || !is_list(signature) || has_lexical_context(signature) ||
        !standalone_callable_name(Symbol{std::string(name)})) return {};
    const auto params=list(signature);
    const auto local=[&](const Value& form) {
        return std::find(params.begin(),params.end(),form)!=params.end();
    };
    if (params.size()!=2 || local(Symbol{std::string(name)}) ||
        !std::holds_alternative<Pair>(body.front().data)) return {};
    // This first mixed-recursion path shares the fixed two-argument call ABI.
    // Admit the branch/primitive subset only; no shadowed or transformed operators.
    const auto supported=[&](auto&& visit,const Value& form,unsigned depth) -> bool {
        if (depth>=24) return false;
        if (!std::holds_alternative<Pair>(form.data))
            return local(form) || std::holds_alternative<Nil>(form.data) ||
                std::holds_alternative<bool>(form.data) || std::holds_alternative<std::int64_t>(form.data);
        if (!is_list(form)) return false;
        const auto call=list(form);
        if (call.empty() || local(call.front())) return false;
        const auto* op=std::get_if<Symbol>(&call.front().data);
        if (!op || op->lexical_context) return false;
        if (!managed_if(call) && !(op->name()==name && call.size()==3)) {
            const auto* primitive=pair_operation(call.front());
            if (!primitive || !primitive->accepts(call.size()-1)) return false;
        }
        return std::all_of(call.begin()+1,call.end(),[&](const auto& part) {return visit(visit,part,depth+1);});
    };
    if (!supported(supported,body.front(),0)) return {};
    try { return LexicalControl(sink,nullptr).mixed_self(name,signature,body.front()); }
    catch (const Error&) { return {}; }
}
std::optional<native_pair::LexicalControlPlan> native_pair::sequence_part_control_plan(
        std::string_view name,const Value& signature,std::span<const Value> body,
        laxis::native::PairMachineSink* sink,LexicalControlSections* sections) {
    if (body.size()!=1 || !is_list(signature) || (sink && !sections)) return {};
    const auto parameters=list(signature);
    if (name=="parallel-map-part" &&
        parameters==List{Symbol{"f"},Symbol{"xs"},Symbol{"count"},Symbol{"workers"}})
        return LexicalControl(sink,sections).sequence_part(signature,body);
    if (name=="parallel-map" && parameters==List{Symbol{"f"},Symbol{"xs"}})
        return LexicalControl(sink,sections).sequence_entry(signature,body);
    if (name=="parallel-filter" && parameters==List{Symbol{"predicate"},Symbol{"xs"}})
        return LexicalControl(sink,sections).sequence_filter(signature,body);
    return {};
}
namespace {
// Admit an inline unary filter and ordinary value constructors around it,
// without diverting existing plain cons/list bodies to a different backend.
bool scoped_filter_expression(const Value& source,unsigned depth=0) {
    if (depth>=12 || !std::holds_alternative<Pair>(source.data) || !is_list(source)) return false;
    const auto call=list(source);
    if (call.empty()) return false;
    if (call.size()==3 && call.front()==Value(Symbol{"filter"}) &&
        std::holds_alternative<Pair>(call[1].data) && is_list(call[1])) {
        const auto callback=list(call[1]);
        return callback.size()==3 && callback.front()==Value(Symbol{"fn"}) &&
            is_list(callback[1]) && list(callback[1]).size()==1;
    }
    if (call.front()!=Value(Symbol{"cons"}) && call.front()!=Value(Symbol{"list"}) &&
        call.front()!=Value(Symbol{"do"})) return false;
    return std::any_of(call.begin()+1,call.end(),[&](const auto& child) {
        return scoped_filter_expression(child,depth+1);
    });
}
bool scoped_text_expression(const Value& source,bool& uses_text,unsigned depth=0) {
    if (depth>=12) return false;
    if (!std::holds_alternative<Pair>(source.data))
        return std::holds_alternative<Symbol>(source.data) || std::holds_alternative<Text>(source.data) ||
            std::holds_alternative<bool>(source.data) || std::holds_alternative<Nil>(source.data) ||
            std::holds_alternative<std::int64_t>(source.data);
    if (!is_list(source)) return false;
    const auto call=list(source);
    if (call.empty()) return false;
    const bool text=(call.size()==2 && call.front()==Value(Symbol{"text+"})) ||
        (call.size()==3 && call.front()==Value(Symbol{"text-prefix?"}));
    if (!text && !managed_if(call) && !(call.size()==2 && call.front()==Value(Symbol{"symbol?"})))
        return false;
    uses_text|=text;
    return std::all_of(call.begin()+1,call.end(),[&](const auto& child) {
        return scoped_text_expression(child,uses_text,depth+1);
    });
}

}
std::optional<native_pair::LexicalControlPlan> native_pair::typed_observation_control_plan(
        const Value& signature,std::span<const Value> body,laxis::native::PairMachineSink* sink,
        LexicalControlSections* sections) {
    // The managed ABI is needed only for these effects. Keep ordinary
    // effect-free typed functions on their existing register-only path.
    if (!is_list(signature) || body.size()<2 || body.size()>8) return {};
    List names;
    for (const auto& parameter:list(signature)) {
        if (!is_list(parameter)) return {};
        const auto typed=list(parameter);
        if (typed.size()!=2 || typed[1]!=Value(Symbol{":i64"}) || !ordinary_lexical_value_name(typed[0]))
            return {};
        names.push_back(typed.front());
    }
    for (const auto& effect:body.first(body.size()-1))
        if (!std::holds_alternative<Pair>(effect.data) || !is_list(effect) ||
            list(effect).size()!=2 || car(effect)!=Value(Symbol{"print"})) return {};
    const auto scalar=[&](auto& walk,const Value& expression,unsigned depth) -> bool {
        if (depth>=12) return false;
        if (std::holds_alternative<std::int64_t>(expression.data) ||
            std::find(names.begin(),names.end(),expression)!=names.end()) return true;
        if (!std::holds_alternative<Pair>(expression.data) || !is_list(expression)) return false;
        const auto form=list(expression);
        if (form.size()!=3) return false;
        const auto* primitive=pair_operation(form[0]);
        return primitive && (primitive->binding==ControlPrimitive::Add ||
            primitive->binding==ControlPrimitive::Subtract || primitive->binding==ControlPrimitive::Multiply ||
            primitive->binding==ControlPrimitive::Divide) &&
            walk(walk,form[1],depth+1) && walk(walk,form[2],depth+1);
    };
    if (!scalar(scalar,body.back(),0)) return {};
    return ordered_body_control_plan(Value(std::move(names)),body,sink,sections);
}
std::optional<native_pair::LexicalControlPlan> native_pair::ordinary_lexical_control_plan(
        const Value& signature,std::span<const Value> body,laxis::native::PairMachineSink* sink,
        LexicalControlSections* sections) {
    bool oversized=body.size()>32;
#ifdef LAXIS_PORT_AOT
    if (oversized && original_studio_chat_body(signature,body)) oversized=false;
#endif
    if ((sink && !sections) || body.empty() || oversized || !is_list(signature) ||
        has_lexical_context(signature) ||
        std::any_of(body.begin(),body.end(),[](const auto& expression){return has_lexical_context(expression);}))
        return {};
    const auto params=list(signature);
    if (params.size()>ordinary_entry_parameter_limit || !std::all_of(params.begin(),params.end(),ordinary_lexical_value_name))
        return {};
    try { return LexicalControl(sink,sections).ordinary_lexical(signature,body); }
    catch (const Error&) { return {}; }
}
bool native_pair::closed_local_call_form(const Value& source) {
    if (!std::holds_alternative<Pair>(source.data) || !is_list(source) || has_lexical_context(source)) return false;
    const auto outer=list(source);
    if (outer.size()!=3 || outer.front()!=Value(Symbol{"let"}) || !is_list(outer[1])) return false;
    const auto block=managed_lexical_let(outer);
    if (!block || block->names.size()!=1 || !ordinary_lexical_value_name(block->names.front()) ||
        !std::holds_alternative<Pair>(block->body.data) || !is_list(block->body)) return false;
    const auto call=list(block->body);
    return !call.empty() && call.size()<=9 && call.front()==block->names.front();
}
std::optional<native_pair::LexicalControlPlan> native_pair::ordered_body_control_plan(
        const Value& signature,std::span<const Value> body,laxis::native::PairMachineSink* sink,
        LexicalControlSections* sections) {
    if ((sink && !sections) || body.empty() || body.size()>32 || !is_list(signature) || has_lexical_context(signature)) return {};
    const auto params=list(signature);
    if (params.size()>8 || !std::all_of(params.begin(),params.end(),ordinary_lexical_value_name)) return {};
    if (!params.empty() && body.size()==1 &&
        (std::holds_alternative<Nil>(body.front().data) ||
         std::find(params.begin(),params.end(),body.front())!=params.end())) {
        try { return LexicalControl(sink,sections).scoped_forward(signature,body.front(),ForwardShape::Owned); }
        catch (const Error&) { return {}; }
    }
    if (body.size()==1 && std::holds_alternative<Pair>(body.front().data) && is_list(body.front()) &&
        !has_lexical_context(body.front())) {
        const auto form=list(body.front());
        if (form.size()>=2 && form.size()<=10 &&
            (form[0]==Value(Symbol{"funcall"}) || (form[0]==Value(Symbol{"apply"}) && form.size()>=3)) &&
            std::find(params.begin(),params.end(),form[0])==params.end() &&
            std::all_of(form.begin()+1,form.end(),[&](const auto& arg) {
                return std::find(params.begin(),params.end(),arg)!=params.end();
            })) {
            try { return LexicalControl(sink,sections).scoped_forward(signature,body.front()); }
            catch (const Error&) { return {}; }
        }
        // A generated getter reads the real runtime object using the same
        // checked lexical slot primitive as an owned closure, not a raw field.
        if (form.size()==3 && form[0]==Value(Symbol{"slot"}) &&
            std::find(params.begin(),params.end(),form[1])!=params.end() &&
            std::find(params.begin(),params.end(),form[0])==params.end() &&
            std::holds_alternative<Pair>(form[2].data) && is_list(form[2])) {
            const auto key=list(form[2]);
            if (key.size()==2 && key[0]==Value(Symbol{"quote"}) && std::holds_alternative<Symbol>(key[1].data)) {
                try { return LexicalControl(sink,sections).scoped_forward(signature,body.front(),ForwardShape::Owned); }
                catch (const Error&) { return {}; }
            }
        }
        const auto needs_closure_or_forwarding=[&](auto& self,const Value& expression,unsigned depth) -> bool {
            if (depth>=24 || !std::holds_alternative<Pair>(expression.data) || !is_list(expression)) return false;
            const auto call=list(expression);
            if (call.empty()) return false;
            if ((depth && call.size()==1 && std::find(params.begin(),params.end(),call[0])!=params.end()) ||
                call[0]==Value(Symbol{"fn"}) || call[0]==Value(Symbol{"funcall"}) ||
                call[0]==Value(Symbol{"apply"}) || call[0]==Value(Symbol{"quasiquote"}) ||
                call[0]==Value(Symbol{"unwind-protect"}) ||
                (call[0]==Value(Symbol{"native-emit-ir"}) && call.size()==2) ||
                (call[0]==Value(Symbol{"meta-language"}) && call.size()==3) ||
                ((call[0]==Value(Symbol{"with-at"}) || call[0]==Value(Symbol{"set-slot"})) &&
                 call.size()==4) ||
                (call[0]==Value(Symbol{"append"}) && call.size()>3) ||
                (call[0]==Value(Symbol{"syntax-context"}) && call.size()==1)) return true;
            if (call[0]==Value(Symbol{"let"}) && call.size()>=3 && is_list(call[1])) {
                for (const auto& entry:list(call[1])) {
                    if (!is_list(entry)) continue;
                    const auto binding=list(entry);
                    if (binding.size()==2 && self(self,binding[1],depth+1)) return true;
                }
                return std::any_of(call.begin()+2,call.end(),[&](const auto& part) {
                    return self(self,part,depth+1);
                });
            }
            if (call[0]!=Value(Symbol{"do"}) && call[0]!=Value(Symbol{"list"}) && !managed_if(call) &&
                !standalone_callable_name(call[0]) && !pair_operation(call[0]))
                return false;
            if (call[0]==Value(Symbol{"quote"}) || call[0]==Value(Symbol{"map"}) ||
                call[0]==Value(Symbol{"filter"})) return false;
            return std::any_of(call.begin()+1,call.end(),[&](const auto& part) {return self(self,part,depth+1);});
        };
        const auto lexical_eval=[](Value expression) {
            for (unsigned depth=0;depth<16;++depth) {
                if (!std::holds_alternative<Pair>(expression.data) || !is_list(expression)) return false;
                const auto items=list(expression);
                if (depth && items.size()==2 && items.front()==Value(Symbol{"eval"})) return true;
                const auto lexical=managed_lexical_let(items);
                if (!lexical) return false;
                expression=lexical->body;
            }
            return false;
        };
        const auto guarded_lexical_branch=[](const Value& expr) {
            return std::holds_alternative<Pair>(expr.data) && is_list(expr) &&
                car(expr)==Value(Symbol{"let"});
        };
        const auto text_bound=[](auto& self,const Value& expression,unsigned depth) -> bool {
            if (depth>=12 || !std::holds_alternative<Pair>(expression.data) || !is_list(expression)) return false;
            const auto part=list(expression);
            if (part.size()==2 && part.front()==Value(Symbol{"text-length"})) return true;
            if (part.empty() || part.front()==Value(Symbol{"quote"})) return false;
            return std::any_of(part.begin()+1,part.end(),[&](const auto& arg){return self(self,arg,depth+1);});
        };
        const bool guarded_text=managed_if(form) && text_bound(text_bound,form[1],0);
        const auto quoted_local=[](const Value& expr) {
            if (!std::holds_alternative<Pair>(expr.data) || !is_list(expr)) return false;
            const auto part=list(expr);
            if (part.size()!=3 || part.front()!=Value(Symbol{"let"})) return false;
            const auto scoped=managed_lexical_let(part);
            if (!scoped || scoped->names.size()!=1 ||
                !std::holds_alternative<Pair>(scoped->initializers.front().data) ||
                !is_list(scoped->initializers.front()) ||
                !std::holds_alternative<Pair>(scoped->body.data) || !is_list(scoped->body)) return false;
            const auto quoted=list(scoped->initializers.front()), call=list(scoped->body);
            return quoted.size()==2 && quoted.front()==Value(Symbol{"quote"}) && call.size()>=2 &&
                standalone_callable_name(call.front()) &&
                std::find(call.begin()+1,call.end(),scoped->names.front())!=call.end();
        };
        const bool closed_guarded_body=params.empty() && managed_if(form) &&
            ((guarded_lexical_branch(form[2]) && has_literal_error_branch(form[3])) ||
             (guarded_lexical_branch(form[3]) && has_literal_error_branch(form[2])));
        if (closed_local_call_form(body.front()) || lexical_eval(body.front()) || closed_guarded_body ||
            guarded_text || (params.empty() && quoted_local(body.front())) ||
            needs_closure_or_forwarding(needs_closure_or_forwarding,body.front(),0)) {
            try { return LexicalControl(sink,sections).scoped_forward(signature,body.front(),ForwardShape::Owned); }
            catch (const Error&) { return {}; }
        }
        if (form.size()==3 && form[0]==Value(Symbol{"map"}) && std::holds_alternative<Pair>(form[1].data) && is_list(form[1])) {
            const auto callback=list(form[1]);
            if (callback.size()==3 && callback[0]==Value(Symbol{"fn"})) {
                if (needs_closure_or_forwarding(needs_closure_or_forwarding,callback[2],0)) {
                    try { return LexicalControl(sink,sections).scoped_forward(signature,body.front(),ForwardShape::Mapped); }
                    catch (const Error&) { return {}; }
                }
                const auto syntax_data=[](auto& self,const Value& expression,bool& uses_reader,unsigned depth) -> bool {
                    if (depth>=24) return false;
                    if (!std::holds_alternative<Pair>(expression.data)) return true;
                    if (!is_list(expression)) return false;
                    const auto form=list(expression);
                    if (form.size()==2 && form[0]==Value(Symbol{"quote"})) return true;
                    if (form.size()==2 && form[0]==Value(Symbol{"read"})) uses_reader=true;
                    else if (form[0]!=Value(Symbol{"text+"}) && form[0]!=Value(Symbol{"list"})) return false;
                    return std::all_of(form.begin()+1,form.end(),[&](const auto& part) {
                        return self(self,part,uses_reader,depth+1);
                    });
                };
                bool uses_reader=false;
                if (syntax_data(syntax_data,callback[2],uses_reader,0) && uses_reader &&
                    std::find(params.begin(),params.end(),form[2])!=params.end()) {
                    try { return LexicalControl(sink,sections).scoped_forward(signature,body.front(),ForwardShape::SyntaxMap); }
                    catch (const Error&) { return {}; }
                }
            }
        }
        if (managed_if(form)) {
            bool needs_checked_operation=false;
            const auto eligible=[&](auto& walk,const Value& expr,unsigned depth) -> bool {
                if (depth>=24) return false;
                if (!std::holds_alternative<Pair>(expr.data))
                    return std::holds_alternative<bool>(expr.data) || std::holds_alternative<Nil>(expr.data) ||
                        std::holds_alternative<std::int64_t>(expr.data) || std::holds_alternative<Text>(expr.data) ||
                        std::find(params.begin(),params.end(),expr)!=params.end();
                if (!is_list(expr)) return false;
                const auto call=list(expr);
                if (call.empty() || std::find(params.begin(),params.end(),call[0])!=params.end()) return false;
                if (call.size()==2 && call[0]==Value(Symbol{"quote"}))
                    return std::holds_alternative<Symbol>(call[1].data) || is_list(call[1]);
                if (literal_error_branch(call)) return true;
                const auto name=std::get_if<Symbol>(&call[0].data);
                if (!name || name->lexical_context) return false;
                constexpr std::array<std::string_view,11> unary{
                    "car","cdr","cons?","list?","null?","integer?","symbol?","string?",
                    "length","text+","meta-variable?"
                };
                const bool checked_helper=(call.size()==3 && (name->name()=="meta-headed?" ||
                    name->name()=="meta-schema-accessors" || name->name()=="meta-equal?" ||
                    name->name()=="meta-control-marker?")) ||
                    (call.size()==4 && name->name()=="meta-get");
                if (name->name()=="at" || name->name()=="string?" || name->name()=="list?" || checked_helper)
                    needs_checked_operation=true;
                if (!managed_if(call) && !checked_helper &&
                    !(call.size()==3 && (name->name()=="eq?" || name->name()=="at" || name->name()=="cons" ||
                                          name->name()=="=" || name->name()=="text-prefix?")) &&
                    !(call.size()==2 && std::find(unary.begin(),unary.end(),name->name())!=unary.end()))
                    return false;
                return std::all_of(call.begin()+1,call.end(),[&](const auto& part) {
                    return walk(walk,part,depth+1);
                });
            };
            if (eligible(eligible,body.front(),0) && needs_checked_operation) {
                try { return LexicalControl(sink,sections).scoped_forward(signature,body.front(),ForwardShape::CheckedPredicates); }
                catch (const Error&) { return {}; }
            }
        }
        if (form.size()==3 && form[0]==Value(Symbol{"try"}) && is_list(form[2]) &&
            std::find(params.begin(),params.end(),form[0])==params.end()) {
            const auto clause=list(form[2]);
            if (clause.size()==4 && clause[0]==Value(Symbol{"catch"}) &&
                std::holds_alternative<Symbol>(clause[1].data) && ordinary_lexical_value_name(clause[2])) {
                try { return LexicalControl(sink,sections).scoped_catch(signature,body.front()); }
                catch (const Error&) { return {}; }
            }
        }
    }
    const bool collection_expression=std::any_of(body.begin(),body.end(),[](const auto& expression) {
        return scoped_filter_expression(expression);
    });
    bool uses_text=false;
    const bool text_expression=body.size()==1 && scoped_text_expression(body.front(),uses_text) && uses_text;
    const auto explicit_eval=[&] {
        if (body.size()!=1 || !std::holds_alternative<Pair>(body.front().data) || !is_list(body.front())) return false;
        const auto call=list(body.front());
        return call.size()==2 && call.front()==Value(Symbol{"eval"}) &&
            std::find(params.begin(),params.end(),call[1])!=params.end() &&
            std::find(params.begin(),params.end(),call.front())==params.end();
    }();
    if (!collection_expression && !text_expression && !explicit_eval && body.size()==1 && body[0]!=Value(Symbol{"%wiki-tables"})) {
        if (!std::holds_alternative<Pair>(body[0].data) || !is_list(body[0])) return {};
        const auto form=list(body[0]);
        if (form.front()!=Value(Symbol{"do"}) && form.front()!=Value(Symbol{"let-values"}) && form.front()!=Value(Symbol{"parallel"}) &&
            !(form.size()==2 && (form[0]==Value(Symbol{"read-text-file"}) || form[0]==Value(Symbol{"%wiki-read-data"}))) &&
            !(form.size()==3 && form[0]==Value(Symbol{"at"}) && form[1]==Value(Symbol{"%wiki-tables"}))) return {};
    }
    if (std::any_of(body.begin(),body.end(),[](const auto& form) { return has_lexical_context(form); })) return {};
    try { return LexicalControl(sink,sections).ordered_body(signature,body,collection_expression,text_expression,explicit_eval); }
    catch (const Error&) { return {}; }
}
std::optional<native_pair::LexicalControlPlan> native_pair::wiki_loader_control_plan(
        std::string_view name,const Value& signature,std::span<const Value> body,
        laxis::native::PairMachineSink* sink,LexicalControlSections* sections) {
    if (!is_list(signature) || has_lexical_context(signature) || body.empty() || (sink && !sections)) return {};
    const auto params=list(signature);
    const auto count=name=="%wiki-check-keys" ? 4u :
        name=="%wiki-check-term" || name=="%wiki-load!" ? 2u :
        name=="%wiki-result" || name=="wiki" ? 1u : 0u;
    if (params.size()!=count || !std::all_of(params.begin(),params.end(),standalone_callable_name)) return {};
    if (name=="%wiki-result" && body.size()!=2) return {};
    if (name=="wiki" && (body.size()!=1 || body.front()!=Value(List{
            Symbol{"cdr"},List{Symbol{"car"},List{Symbol{"%wiki-result"},params.front()}}}))) return {};
    if (!count || name=="%wiki-result") {
        // The cold path is an ordinary guarded call; do not broaden general module writes.
        if ((!count && body.size()!=1) || !is_list(body.front())) return {};
        const auto guarded=list(body.front());
        if (!managed_if(guarded) || guarded[1]!=Value(List{Symbol{"null?"},Symbol{"%wiki-tables"}}) ||
            !is_list(guarded[2]) || list(guarded[2]).size()!=3 ||
            car(guarded[2])!=Value(Symbol{"%wiki-load!"}) || !std::holds_alternative<Unit>(guarded[3].data))
            return {};
    }
    if (std::any_of(body.begin(),body.end(),[](const auto& form) { return has_lexical_context(form); })) return {};
    try { return LexicalControl(sink,sections).wiki_loader(name,signature,body); }
    catch (const Error&) { return {}; }
}
std::optional<native_pair::LexicalControlPlan> native_pair::wiki_entry_control_plan(
        const Value& signature,std::span<const Value> body,laxis::native::PairMachineSink* sink) {
    if (!is_list(signature) || has_lexical_context(signature) || body.size()!=2) return {};
    const auto params=list(signature);
    if (params.size()!=1 || !standalone_callable_name(params.front()) ||
        std::any_of(body.begin(),body.end(),[](const auto& form) { return has_lexical_context(form); })) return {};
    try { return LexicalControl(sink,nullptr).wiki_entry(signature,body); }
    catch (const Error&) { return {}; }
}
std::optional<native_pair::LexicalControlPlan> native_pair::wiki_payload_control_plan(
        const Value& signature,const Value& source,laxis::native::PairMachineSink* sink) {
    if (!is_list(signature) || !is_list(source) || has_lexical_context(signature) || has_lexical_context(source)) return {};
    const auto params=list(signature), body=list(source);
    if (params.size()!=3 || !std::all_of(params.begin(),params.end(),standalone_callable_name) ||
        body.empty() || body[0]!=Value(Symbol{"let"})) return {};
    try { return LexicalControl(sink,nullptr).wiki_root(signature,source,true); }
    catch (const Error&) { return {}; }
}
std::optional<native_pair::LexicalControlPlan> native_pair::wiki_root_control_plan(
        const Value& signature,const Value& source,laxis::native::PairMachineSink* sink) {
    if (!is_list(signature) || !is_list(source) || has_lexical_context(signature) || has_lexical_context(source)) return {};
    const auto params=list(signature), body=list(source);
    if (params.size()!=4 || !std::all_of(params.begin(),params.end(),standalone_callable_name) ||
        !managed_if(body) || body[1]!=Value(List{Symbol{"symbol?"},params[0]})) return {};
    try { return LexicalControl(sink,nullptr).wiki_root(signature,source); }
    catch (const Error&) { return {}; }
}
std::optional<native_pair::LexicalControlPlan> native_pair::lexical_control_plan(
        const Value& signature,const Value& source,laxis::native::PairMachineSink* sink,
        LexicalControlSections* sections) {
    if (sink && !sections) return {};
    if (!is_list(signature) || !is_list(source)) return {};
    const auto form=list(source), params=list(signature);
    if (params.size()==1 && managed_if(form) && is_list(form[1]) &&
        list(form[1])==List{Symbol{"%shared-lazy-array?"},params.front()} && form[2]==params.front()) {
        try { return LexicalControl(sink,sections).selector(signature,source); }
        catch (const Error&) { return {}; }
    }
    if (params.empty() || params.size()>2 || form.size()!=4 || form.front()!=Value(Symbol{"let"}) ||
        !is_list(form[1]) || !is_list(form[2])) return {};
    const auto bindings=list(form[1]), loop=list(form[2]);
    if ((bindings.size()!=3 && bindings.size()!=4) || loop.size()<3 || loop.front()!=Value(Symbol{"loop"})) return {};
    try { return LexicalControl(sink,sections).lower(signature,source,form,bindings,loop); }
    catch (const Error&) { return {}; }
}

std::optional<native_pair::LocalAssignment> native_pair::local_assignment_form(const Value& source) {
    if (!is_list(source)) return std::nullopt;
    const auto body=list(source);
    if (body.size()!=4 || body[0]!=Value(Symbol{"let"}) || !is_list(body[1]) || !is_list(body[2]))
        return std::nullopt;
    const auto bindings=list(body[1]), assignment=list(body[2]);
    if (bindings.size()!=1 || assignment.size()!=3 || assignment[0]!=Value(Symbol{"set"}) ||
        !is_list(bindings.front()))
        return std::nullopt;
    const auto binding=list(bindings.front());
    if (binding.size()!=2 || binding[0]!=assignment[1]) return std::nullopt;
    const auto* local=std::get_if<Symbol>(&binding[0].data);
    if (!local || local->lexical_context || !standalone_callable_name(binding[0]))
        return std::nullopt;
    return LocalAssignment{source,*local,binding[1],body[2],assignment[2],body[3]};
}

namespace {
std::optional<laxis::native::PairProgram> local_assignment_program(const List& definition) {
    if (definition.size()!=4 || definition[0]!=Value(Symbol{"defn"}) ||
        !std::holds_alternative<Symbol>(definition[1].data)) return std::nullopt;
    const auto source=native_pair::local_assignment_form(definition[3]);
    if (!source) return std::nullopt;
    auto scope=managed_params(definition[2]);
    if (std::find(scope.begin(),scope.end(),"let")!=scope.end() ||
        std::find(scope.begin(),scope.end(),"set")!=scope.end() ||
        std::find(scope.begin(),scope.end(),source->local.name())!=scope.end())
        throw Error("invalid or shadowing managed native local assignment");
    const auto arity=static_cast<unsigned>(scope.size());
    const auto* self=pair_operation(definition[1]);
    const auto* shadowed=managed_self_guard(self) ? self : nullptr;
    auto emit_slots=arity, verified_slots=arity;
    const auto lower=[&](const Value& form) {
        auto ir=lower_managed_expression(form,emit_slots,scope);
        validate_managed_expression(ir,verified_slots,scope,shadowed);
        return ir;
    };
    auto initializer=lower(source->initializer);
    if (++emit_slots>managed_slot_limit || ++verified_slots>managed_slot_limit)
        throw Error("managed native slot limit exceeded");
    scope.push_back(source->local.name());
    auto rhs=lower(source->rhs);
    auto result=lower(source->result);
    return HostedPairs<laxis::native::PairMachineSink>().emit_local_assignment(initializer,rhs,result,arity);
}
}

std::optional<Value> native_pair::literal_named_raw_thunk_call(const Value& body,std::string_view parameter) {
    if (!is_list(body)) return std::nullopt;
    const auto call=list(body);
    if (call.size()!=1 || !is_list(call.front())) return std::nullopt;
    const auto read=list(call.front());
    if (read.size()!=3 || read[0]!=Value(Symbol{"raw-slot"}) ||
        read[2]!=Value(List{Symbol{"quote"},Symbol{"thunk"}}))
        return std::nullopt;
    const auto* object=std::get_if<Symbol>(&read[1].data);
    if (!object || object->lexical_context || object->name()!=parameter || parameter=="raw-slot")
        return std::nullopt;
    return call.front();
}

namespace {
bool named_raw_thunk_call(const List& definition) {
    if (definition.size()!=4 || definition[0]!=Value(Symbol{"defn"}) ||
        !std::holds_alternative<Symbol>(definition[1].data) ||
        symbol(definition[1])=="raw-slot")
        return false;
    const auto signature=list(definition[2]);
    if (signature.size()!=1 || !std::holds_alternative<Symbol>(signature.front().data))
        return false;
    const auto scope=managed_params(definition[2]);
    return native_pair::literal_named_raw_thunk_call(definition.back(),scope.front()).has_value();
}
}

laxis::native::PairProgram emit_raw_finally_region(unsigned slots,unsigned arity) {
    using namespace native_pair;
    using namespace laxis::native;
    PairMachineSink section;
    section.frame();
    section.argument(1,FinallyRawRead);
    section.argument(2,FinallyLocal);
    section.argument(3,FinallyRawKey);
    section.call(PairThunk::GuardedRawSlot);
    section.frame();
    section.argument(1,FinallyRawEqual);
    section.argument(2,FinallyRawRead);
    section.argument(3,FinallyRawMatch);
    section.call(PairThunk::IdentityEqual);
    const auto otherwise=section.false_branch(FinallyRawEqual);
    section.frame();
    section.argument(1,FinallyRawWrite);
    section.argument(2,FinallyLocal);
    section.argument(3,FinallyRawKey);
    section.argument(4,FinallyRawReplacement);
    section.call(PairThunk::GuardedRawSetSlot);
    section.bind(otherwise);
    // The non-selected branch is unit, and the cleanup value is ignored.
    section.argument(0,0);
    return section.finish(slots,FinallyRawWrite,0,arity);
}

laxis::native::PairProgram emit_guarded_semaphore_region() {
    using namespace native_pair;
    using namespace laxis::native;
    PairMachineSink entry;
    auto region=[&](PairThunk thunk) {
        entry.frame();
        entry.argument(1,SemaphoreResult);
        entry.call(thunk);
    };
    region(PairThunk::TailGuard); // Acquire through its existing canonical native entry.
    const auto timed_out=entry.false_branch(SemaphoreResult);
    region(PairThunk::InvokeVerified); // Existing protected region coordinates callback and release.
    const auto done=entry.jump();
    entry.bind(timed_out);
    region(PairThunk::RaiseLiteralError);
    entry.bind(done);
    entry.argument(0,0);
    return entry.finish(SemaphoreSlots,SemaphoreResult,0,3);
}

laxis::native::PairProgram emit_shared_callback_finally(bool return_local,bool raw_cleanup) {
    using namespace native_pair;
    using namespace laxis::native;
    PairMachineSink entry;
    entry.frame();
    entry.argument(1,FinallyResult);
    entry.call(PairThunk::InvokeVerified);
    const auto slots=raw_cleanup ? unsigned(FinallyRawSlots) : unsigned(FinallySlots);
    const auto arity=raw_cleanup ? 2u : 3u;
    auto program=entry.finish(slots,return_local ? FinallyLocal : FinallyResult,0,arity);
    const auto append=[&](unsigned callback,unsigned result) {
        PairMachineSink section;
        section.frame();
        section.argument(1,result);
        section.argument(2,callback);
        section.call(PairThunk::InvokeVerified);
        section.frame();
        section.argument(1,FinallyLocal);
        section.argument(2,result);
        section.call(PairThunk::Copy);
        section.argument(0,0);
        auto part=section.finish(slots,result,0,arity);
        const auto offset=static_cast<unsigned>(program.words.size());
        program.words.insert(program.words.end(),part.words.begin(),part.words.end());
        return offset;
    };
    const auto body=append(FinallyAction,FinallyResult);
    const auto cleanup=raw_cleanup ? [&] {
        auto part=emit_raw_finally_region(slots,arity);
        const auto offset=static_cast<unsigned>(program.words.size());
        program.words.insert(program.words.end(),part.words.begin(),part.words.end());
        return offset;
    }() : append(FinallyCleanup,FinallyIgnored);
    program.shared_finally=SharedFinallyCode{body,cleanup};
    return program;
}

laxis::native::PairProgram emit_protected_pending_region() {
    using namespace native_pair;
    using namespace laxis::native;
    const auto write=[](PairMachineSink& sink,unsigned result,unsigned key,unsigned value) {
        sink.frame();
        sink.argument(1,result);
        sink.argument(2,FinallyLocal);
        sink.argument(3,key);
        sink.argument(4,value);
        sink.call(PairThunk::GuardedRawSetSlot);
    };
    const auto copy=[](PairMachineSink& sink,unsigned target,unsigned source) {
        sink.frame();
        sink.argument(1,target);
        sink.argument(2,source);
        sink.call(PairThunk::Copy);
    };
    PairMachineSink root;
    write(root,PendingSetupOut,PendingSetupKey,PendingSetupData);
    root.frame();
    root.argument(1,FinallyResult);
    root.call(PairThunk::InvokeVerified);
    root.frame();
    root.argument(1,PendingReturn);
    root.call(PairThunk::TailGuard);
    root.frame();
    root.argument(1,PendingReturn);
    root.data(std::string{static_cast<char>(PendingResult),static_cast<char>(PendingDone)});
    root.argument(3,2);
    root.call(PairThunk::List);
    auto program=root.finish(PendingSlots,PendingReturn,0,1);

    PairMachineSink body;
    body.frame();
    body.argument(1,PendingThunk);
    body.argument(2,FinallyLocal);
    body.argument(3,PendingThunkKey);
    body.call(PairThunk::GuardedRawSlot);
    body.frame();
    body.argument(1,PendingValue);
    body.argument(2,PendingThunk);
    body.call(PairThunk::InvokeVerified);
    write(body,PendingWrite1,PendingKey1,PendingValue);
    write(body,PendingWrite2,PendingKey2,PendingNil);
    write(body,PendingWrite3,PendingKey3,PendingData3);
    copy(body,PendingResult,PendingValue);
    copy(body,PendingDone,PendingTrue);
    auto child=body.finish(PendingSlots,PendingDone,0,1);
    auto cleanup=emit_raw_finally_region(PendingSlots,1);
    const auto body_offset=static_cast<unsigned>(program.words.size());
    program.words.insert(program.words.end(),child.words.begin(),child.words.end());
    const auto cleanup_offset=static_cast<unsigned>(program.words.size());
    program.words.insert(program.words.end(),cleanup.words.begin(),cleanup.words.end());
    program.shared_finally=SharedFinallyCode{body_offset,cleanup_offset};
    return program;
}

laxis::native::PairProgram emit_forward_guard() {
    using namespace native_pair;
    using namespace laxis::native;
    PairMachineSink emit;
    const auto check_class=[&](unsigned target,unsigned compare) {
        emit.frame();
        emit.argument(1,target);
        emit.argument(2,ForwardArgument);
        emit.argument(3,compare);
        emit.call(PairThunk::LiveClassTest);
        return emit.false_branch(target);
    };
    const auto read=[&](unsigned target,unsigned key) {
        emit.frame();
        emit.argument(1,target);
        emit.argument(2,ForwardArgument);
        emit.argument(3,key);
        emit.call(PairThunk::GuardedRawSlot);
    };
    const auto nonobject=check_class(ForwardObjectTest,0);
    const auto wrong_class=check_class(ForwardClassTest,1);
    emit.frame();
    emit.argument(1,ForwardCompare);
    emit.call(PairThunk::TailGuard);
    read(ForwardState,ForwardStateKey);
    emit.frame();
    emit.argument(1,ForwardCompare);
    emit.argument(2,ForwardState);
    emit.argument(3,ForwardStateMatch);
    emit.call(PairThunk::IdentityEqual);
    const auto other_state=emit.false_branch(ForwardCompare);
    read(ForwardResult,ForwardValueKey);
    const auto done=emit.jump();
    emit.bind(nonobject);
    emit.bind(wrong_class);
    emit.bind(other_state);
    emit.frame();
    emit.argument(1,ForwardResult);
    emit.argument(2,ForwardNil);
    emit.call(PairThunk::Copy);
    emit.bind(done);
    emit.argument(0,0);
    return emit.finish(ForwardSlots,ForwardResult,0,1);
}

laxis::native::PairProgram finish_outlined_control(laxis::native::PairMachineSink& sink,
        const native_pair::LexicalControlPlan& plan,const native_pair::LexicalControlSections& sections) {
    auto result=sink.finish(static_cast<unsigned>(plan.sites.size()),plan.result,0,plan.arity);
    const auto append=[&](const std::vector<std::uint32_t>& section) {
        const auto offset=static_cast<unsigned>(result.words.size());
        result.words.insert(result.words.end(),section.begin(),section.end());
        return offset;
    };
    for (const auto& outlined:sections.callbacks)
        result.outlined_offsets.push_back(append(outlined));
    if (!plan.protected_sites.empty()) {
        laxis::native::SharedFinallyCode code{append(sections.bodies[0]),append(sections.cleanups[0])};
        if (plan.protected_sites.size()==2) {
            code.second_body_offset=append(sections.bodies[1]);
            code.second_cleanup_offset=append(sections.cleanups[1]);
        }
        result.shared_finally=code;
    }
    return result;
}

laxis::native::PairProgram compile_specialized_managed_pair_program(const Value& source,const List& forms) {
    if (forms.size()>=4 && forms[0]==Value(Symbol{"defn"}) && std::holds_alternative<Symbol>(forms[1].data)) {
        laxis::native::PairMachineSink sink;
        if (symbol(forms[1])=="parallel-map-part" || symbol(forms[1])=="parallel-map" ||
            symbol(forms[1])=="parallel-filter") {
            native_pair::LexicalControlSections sections;
            if (const auto plan=native_pair::sequence_part_control_plan(symbol(forms[1]),forms[2],std::span(forms).subspan(3),&sink,&sections))
                return finish_outlined_control(sink,*plan,sections);
        }
        if (const auto plan=native_pair::cond_expander_control_plan(symbol(forms[1]),forms[2],
                                                                 std::span(forms).subspan(3),&sink))
            return sink.finish(static_cast<unsigned>(plan->sites.size()),plan->result,0,plan->arity);
        native_pair::LexicalControlSections sections;
        if (const auto plan=native_pair::wiki_loader_control_plan(symbol(forms[1]),forms[2],
                                                                 std::span(forms).subspan(3),&sink,&sections))
            return finish_outlined_control(sink,*plan,sections);
    }
    if (forms.size()>=6 && forms[0]==Value(Symbol{"defn"}) &&
        std::holds_alternative<Symbol>(forms[1].data) && forms[3]==Value(Symbol{":i64"})) {
        laxis::native::PairMachineSink sink;
        native_pair::LexicalControlSections sections;
        if (const auto plan=native_pair::typed_observation_control_plan(forms[2],std::span(forms).subspan(4),&sink,&sections))
            return finish_outlined_control(sink,*plan,sections);
    }
    if (forms.size()==4 && forms[0]==Value(Symbol{"defn"}) && forms[1]==Value(Symbol{"%wiki-join"}) &&
        is_list(forms[2]))
        if (const auto plan=native_pair::wiki_join_source(list(forms[2]),forms[3]))
            return HostedPairs<laxis::native::PairMachineSink>().emit_wiki_join(*plan);

    if (forms.size()==4 && forms.front()==Value(Symbol{"defn"}) && standalone_callable_name(forms[1]))
        if (const auto capture=native_pair::literal_named_captured_call_factory(forms[2],forms[3]))
            return HostedPairs<laxis::native::PairMachineSink>().emit_owned_captured_call_factory(*capture);
    if (forms.size()>=4 && forms[0]==Value(Symbol{"defn"}) && std::holds_alternative<Symbol>(forms[1].data) &&
        !managed_scalar_type(forms[3])
#ifdef LAXIS_PORT_AOT
        && !native_pair::assistant_tail_sites(symbol(forms[1]),forms[2],std::span(forms).subspan(3))
        // Preserve the original structural comparison's CDR tail loop.
        && !native_pair::original_meta_equal_frame(symbol(forms[1]),forms[2],std::span(forms).subspan(3))
#endif
        ) {
        laxis::native::PairMachineSink sink;
        native_pair::LexicalControlSections sections;
        if (const auto plan=native_pair::ordered_body_control_plan(forms[2],std::span(forms).subspan(3),&sink,&sections))
            return finish_outlined_control(sink,*plan,sections);
    }
    if (forms.size()==5 && forms[0]==Value(Symbol{"defn"}) && forms[1]==Value(Symbol{"%wiki-check-entry"})) {
        laxis::native::PairMachineSink sink;
        if (const auto plan=native_pair::wiki_entry_control_plan(forms[2],std::span(forms).subspan(3),&sink))
            return sink.finish(static_cast<unsigned>(plan->sites.size()),plan->result,0,plan->arity);
        throw Error("unsupported native Wiki entry validation shape");
    }
    if (forms.size()==4 && forms[0]==Value(Symbol{"defn"}) && forms[1]==Value(Symbol{"%wiki-payload"})) {
        laxis::native::PairMachineSink sink;
        if (const auto plan=native_pair::wiki_payload_control_plan(forms[2],forms[3],&sink))
            return sink.finish(static_cast<unsigned>(plan->sites.size()),plan->result,0,plan->arity);
        throw Error("unsupported native Wiki payload shape");
    }
    if (forms.size()==4 && forms[0]==Value(Symbol{"defn"}) && forms[1]==Value(Symbol{"%wiki-root-keys"})) {
        laxis::native::PairMachineSink sink;
        if (const auto plan=native_pair::wiki_root_control_plan(forms[2],forms[3],&sink))
            return sink.finish(static_cast<unsigned>(plan->sites.size()),plan->result,0,plan->arity);
        throw Error("unsupported native Wiki root shape");
    }
    if (forms.size()==4 && forms[0]==Value(Symbol{"defn"}) && std::holds_alternative<Symbol>(forms[1].data))
        if (const auto plan=native_pair::private_dictionary_import(symbol(forms[1]),forms[2],forms[3]))
            return HostedPairs<laxis::native::PairMachineSink>().emit_private_dictionary_import(*plan,forms[2]);
    if (forms.size()==4 && forms[0]==Value(Symbol{"defn"}) && std::holds_alternative<Symbol>(forms[1].data) &&
        native_pair::private_scanner_import(symbol(forms[1]),forms[2],forms[3]))
        return HostedPairs<laxis::native::PairMachineSink>().emit_private_scanner();
    if (forms.size()==4 && forms[0]==Value(Symbol{"defn"}) && std::holds_alternative<Symbol>(forms[1].data) &&
        (native_pair::literal_named_sorted_set_form(forms[3]) ||
         native_pair::literal_named_dictionary_lookup_form(forms[3]) ||
         native_pair::named_text_length_form(forms[3]) ||
         native_pair::named_text_apply_form(forms[3]) ||
         native_pair::named_text_plus_form(forms[3]) ||
         native_pair::named_dictionary_from_pairs_form(forms[3]) ||
         native_pair::literal_named_dictionary_at_form(forms[3]))) {
        const auto ir=list(managed_pair_ir(forms[3],forms[1],forms[2]));
        return HostedPairs<laxis::native::PairMachineSink>().emit(ir[4],validate_managed_pair_ir(ir));
    }
    if (forms.size()==4 && forms[0]==Value(Symbol{"defn"}) && std::holds_alternative<Symbol>(forms[1].data) &&
        !dictionary_filter_binding(symbol(forms[1])) && is_list(forms[2]))
        if (const auto plan=native_pair::named_dictionary_filter_form(forms[3],list(forms[2])))
            return HostedPairs<laxis::native::PairMachineSink>().emit_dictionary_filter(*plan);
    if (forms.size()==4 && forms[0]==Value(Symbol{"defn"}) && std::holds_alternative<Symbol>(forms[1].data) &&
        !dictionary_map_pairs_binding(symbol(forms[1])) && is_list(forms[2])) {
        const auto params=list(forms[2]);
        if (params.size()==1 && standalone_callable_name(params.front()) &&
            native_pair::named_dictionary_map_pairs_form(forms[3],symbol(params.front())))
            return HostedPairs<laxis::native::PairMachineSink>().emit_dictionary_map_pairs(forms[3]);
    }
    if (named_raw_thunk_call(forms))
        return HostedPairs<laxis::native::PairMachineSink>().emit_named_raw_thunk_call();
    if (forms.size()==4 && forms[0]==Value(Symbol{"defn"}) && standalone_callable_name(forms[1]))
        if (const auto plan=native_pair::lexical_pair_loop(forms[2],forms[3]))
            return emit_lexical_pair_loop(*plan);
    if (forms.size()==4 && forms[0]==Value(Symbol{"defn"}) && standalone_callable_name(forms[1]))
        if (const auto plan=native_pair::private_forward_import(forms[2],forms[3])) {
            if (plan->predicate_branches)
                return HostedPairs<laxis::native::PairMachineSink>().emit_private_predicate(*plan);
            return emit_private_forward_import();
        }
    if (forms.size()==4 && forms[0]==Value(Symbol{"defn"})) {
        const auto* name=std::get_if<Symbol>(&forms[1].data);
        const bool ordinary=standalone_callable_name(forms[1]);
        const bool internal=name && name->name().starts_with('%') &&
            standalone_callable_name(Value(Symbol{name->name().substr(1)}));
        if (ordinary || internal) {
            laxis::native::PairMachineSink sink;
            native_pair::LexicalControlSections sections;
            if (const auto plan=native_pair::lexical_control_plan(forms[2],forms[3],&sink,&sections);
                plan && ((!plan->public_force && (ordinary || (!plan->private_member.empty() &&
                         plan->private_member!=name->name()))) || (plan->public_force && name && name->name()=="force"))) {
                return finish_outlined_control(sink,*plan,sections);
            }
        }
    }
    if (auto assignment=local_assignment_program(forms)) return std::move(*assignment);
    if (forms.size()==4 && forms[0]==Value(Symbol{"defn"}) &&
        native_pair::native_forward_guard(forms[2],forms[3])) {
        const auto* name=std::get_if<Symbol>(&forms[1].data);
        // Private declaration names are permitted for this verified read-only
        // shape, without making them available to general native import lowering.
        if (standalone_callable_name(forms[1]) ||
            (name && name->name().starts_with('%') &&
             standalone_callable_name(Value(Symbol{name->name().substr(1)}))))
            return emit_forward_guard();
    }
    if (forms.size()==4 && forms[0]==Value(Symbol{"defn"}) &&
        standalone_callable_name(forms[1]) && native_pair::protected_pending_region(forms[2],forms[3]))
        return emit_protected_pending_region();
    if (forms.size()==4 && forms[0]==Value(Symbol{"defn"}) &&
        standalone_callable_name(forms[1]) && native_pair::literal_shared_callback_finally(forms[2],forms[3]))
        return emit_shared_callback_finally(list(forms[3]).size()==4,list(forms[2]).size()==2);
    if (forms.size()==4 && forms[0]==Value(Symbol{"defn"}) && standalone_callable_name(forms[1]) &&
        native_pair::guarded_semaphore_region(forms[2],forms[3]))
        return emit_guarded_semaphore_region();
    if (forms.size()==4 && forms[0]==Value(Symbol{"defn"}) &&
        standalone_callable_name(forms[1]) && native_pair::literal_scoped_callback_finally(forms[2],forms[3]))
        return HostedPairs<laxis::native::PairMachineSink>().emit_scoped_callback_finally();
    if (auto collector=iterator_collector_program(forms)) return std::move(*collector);
    if (const auto plan=named_literal_type_of(forms))
        return HostedPairs<laxis::native::PairMachineSink>().emit_type_of<false>(plan->type_name,plan->arity);
    if (forms.size()==4 && forms[0]==Value(Symbol{"defn"}) && std::holds_alternative<Symbol>(forms[1].data))
        if (const auto plan=private_lexical_tail_plan(forms[2],symbol(forms[1]),forms[3]))
            return HostedPairs<laxis::native::PairMachineSink>().emit_named_managed_tail(plan->program);
    if (forms.size()==4 && forms[0]==Value(Symbol{"defn"}) && standalone_callable_name(forms[1]))
        if (const auto plan=named_nested_tail_plan(forms[2],symbol(forms[1]),forms[3]))
            return HostedPairs<laxis::native::PairMachineSink>().emit_named_managed_tail(*plan);
    if (forms.size()==4 && forms[0]==Value(Symbol{"defn"}) && std::holds_alternative<Symbol>(forms[1].data)) {
        laxis::native::PairMachineSink sink;
        if (const auto plan=native_pair::mixed_self_control_plan(symbol(forms[1]),forms[2],
                                                                std::span(forms).subspan(3),&sink))
            return sink.finish(static_cast<unsigned>(plan->sites.size()),plan->result,0,plan->arity);
    }
    if (forms.size()>=4 && forms[0]==Value(Symbol{"defn"}) && std::holds_alternative<Symbol>(forms[1].data)) {
        laxis::native::PairMachineSink sink;
        native_pair::LexicalControlSections sections;
        if (const auto plan=native_pair::scoped_recursive_control_plan(symbol(forms[1]),forms[2],
                                                                std::span(forms).subspan(3),&sink,&sections))
            return finish_outlined_control(sink,*plan,sections);
    }
    if (const auto plan=named_managed_self_tail(forms))
        return HostedPairs<laxis::native::PairMachineSink>().emit_named_managed_tail(*plan);
    if (named_local_nullary_call(forms))
        return HostedPairs<laxis::native::PairMachineSink>().emit_named_local_nullary();
    if (forms.size()==4 && forms[0]==Value(Symbol{"defn"}) && standalone_callable_name(forms[1]) &&
        forms[1]!=Value(Symbol{"car"}) && is_list(forms[2])) {
        const auto signature=list(forms[2]);
        if (signature.size()==1 && standalone_callable_name(signature.front()) &&
            native_pair::literal_named_lexical_car(symbol(signature.front()),forms[3]))
            return HostedPairs<laxis::native::PairMachineSink>().emit_named_lexical_car();
    }
    if (forms.size()==4 && forms[0]==Value(Symbol{"defn"}) && standalone_callable_name(forms[1]) &&
        forms[1]!=Value(Symbol{"map"}) && is_list(forms[2])) {
        const auto signature=list(forms[2]);
        if (signature.size()==1 && standalone_callable_name(signature.front()) &&
            native_pair::literal_named_map_car(symbol(signature.front()),forms[3]))
            return HostedPairs<laxis::native::PairMachineSink>().emit_named_map_car();
    }
    if (forms.size()==4 && forms[0]==Value(Symbol{"defn"}) && standalone_callable_name(forms[1]) &&
        forms[1]!=Value(Symbol{"force"}) && forms[1]!=Value(Symbol{"raw-slot"}) && is_list(forms[2])) {
        const auto signature=list(forms[2]);
        if (signature.size()==1 && standalone_callable_name(signature.front()) &&
            native_pair::literal_named_force_slot(symbol(signature.front()),forms[3]))
            return HostedPairs<laxis::native::PairMachineSink>().emit_named_force_slot();
    }
    if (forms.size()==4 && forms[0]==Value(Symbol{"defn"}) && standalone_callable_name(forms[1]) &&
        forms[1]!=Value(Symbol{"map"}) && is_list(forms[2]) &&
        native_pair::literal_named_map_dynamic(list(forms[2]),forms[3]))
        return HostedPairs<laxis::native::PairMachineSink>().emit_named_map_dynamic();
    if (named_map_list_pair(forms))
        return HostedPairs<laxis::native::PairMachineSink>().emit_named_map_list_pair();
    if (forms.size()==4 && forms.front()==Value(Symbol{"defn"}) && standalone_callable_name(forms[1]))
        if (const auto plan=named_verified_import_tree(symbol(forms[1]),forms[2],forms[3]))
            return HostedPairs<laxis::native::PairMachineSink>().emit(plan->body,plan->arity);
    if (forms.size()==4 && forms.front()==Value(Symbol{"defn"}) &&
        std::holds_alternative<Symbol>(forms[1].data) && !pair_operation(forms[1])) {
        const auto params=list(forms[2]);
        if (params.size()==1 && std::holds_alternative<Symbol>(params[0].data) &&
            native_pair::literal_named_live_class_constructor(symbol(params[0]),forms[3]))
            return HostedPairs<laxis::native::PairMachineSink>().emit_named_live_class_constructor(
                list(list(forms[3])[3])[1]);
    }
    if (forms.size()==4 && forms.front()==Value(Symbol{"defn"}) && standalone_callable_name(forms[1])) {
        const auto params=list(forms[2]);
        if (params.size()==1 && std::holds_alternative<Symbol>(params[0].data) &&
            native_pair::literal_named_nested_class_constructor(symbol(forms[1]),symbol(params[0]),forms[3]))
            return HostedPairs<laxis::native::PairMachineSink>().emit_named_nested_class_constructor();
    }
    if (const auto plan=named_verified_arguments(forms))
        return HostedPairs<laxis::native::PairMachineSink>().emit(plan->body,plan->arity);
    if (forms.size()==4 && forms.front()==Value(Symbol{"defn"}) && standalone_callable_name(forms[1])) {
        if (const auto iterator=native_pair::inspect_iterator_factory(forms[2],forms[3])) {
            const auto body=list(forms[3]);
            unsigned slots=2; // The one parameter and conditional result.
            const auto params=managed_params(forms[2]);
            auto test=lower_managed_expression(body[1],slots,params);
            ++slots; // The source fn is one value site; its body lives in the owned child.
            auto failure=lower_named_error_branches(body[3],slots,params);
            const Value lowered=List{body.front(),std::move(test),
                List{Symbol{"managed-owned-iterator"},iterator->source},std::move(failure)};
            return HostedPairs<laxis::native::PairMachineSink>().emit(lowered,1);
        }
    }
    if (const auto plan=named_lexical_error_guard(forms))
        return HostedPairs<laxis::native::PairMachineSink>().emit(plan->body,plan->arity);
    if (const auto plan=named_literal_error_branches(forms))
        return HostedPairs<laxis::native::PairMachineSink>().emit(plan->body,plan->arity);
    if (const auto plan=named_literal_raw_set_slot(forms))
        return HostedPairs<laxis::native::PairMachineSink>().emit_named_literal_raw_set_slot(*plan);
    if (const auto key=named_literal_raw_slot(forms))
        return HostedPairs<laxis::native::PairMachineSink>().emit_named_literal_raw_slot(*key);
    if (const auto plan=named_literal_at(forms))
        return HostedPairs<laxis::native::PairMachineSink>().emit_named_literal_at<false>(*plan);
    if (forms.size()==4 && forms[0]==Value(Symbol{"defn"}) && standalone_callable_name(forms[1])) {
        const auto params=list(forms[2]);
        if (params.size()==1 && std::holds_alternative<Symbol>(params[0].data) &&
            native_pair::literal_named_live_class_test(symbol(params[0]),forms[3]))
            return HostedPairs<laxis::native::PairMachineSink>().emit_named_live_class_test();
    }
    if (const auto plan=named_quoted_tail(forms))
        return HostedPairs<laxis::native::PairMachineSink>().emit_named_quoted_tail(*plan);
    const auto* body=managed_pair_defn_body(forms);
    const bool retain_bigints=body && forms.size()==4;
    const auto ir=body ? managed_pair_ir(*body,forms[1],forms[2],
                              forms.size()==5 ? forms[3] : Value(Symbol{":value"}),retain_bigints)
                       : managed_pair_root(forms) ? managed_pair_ir(source) : Value(Nil{});
    if (std::holds_alternative<Nil>(ir.data)) throw Error("source is outside the managed native subset");
    const auto fields=list(ir);
    const auto arity=validate_managed_pair_ir(fields,retain_bigints);
    return HostedPairs<laxis::native::PairMachineSink>().emit(fields[4],arity);
}

laxis::native::PairProgram compile_managed_pair_program(const Value& source) {
    if (!std::holds_alternative<Pair>(source.data) || has_lexical_context(source))
        throw Error("source is outside the managed native subset");
    const auto forms=list(source);
    try { return compile_specialized_managed_pair_program(source,forms); }
    catch (const Error&) {
        // This is a second native encoding of ordinary lexical expressions.
        // Leave the established specialized encodings ahead of it. Missing
        // operations still fail verification; there is no evaluator fallback.
        if (forms.size()>=4 && forms[0]==Value(Symbol{"defn"}) &&
            (standalone_callable_name(forms[1]) || forms[1]==Value(Symbol{"%native-source-load"}) ||
#ifdef LAXIS_PORT_AOT
             forms[1]==Value(Symbol{"%wiki-load!"}) ||
#endif
             (std::holds_alternative<Symbol>(forms[1].data) && scoped_native_private_name(symbol(forms[1]))))) {
            laxis::native::PairMachineSink sink;
            native_pair::LexicalControlSections sections;
            List names;
            for (const auto& name:managed_params(forms[2])) names.emplace_back(Symbol{name});
            const auto body_start=managed_scalar_type(forms[3]) ? 4u : 3u;
            if (const auto plan=native_pair::ordinary_lexical_control_plan(Value(names),
                    std::span(forms).subspan(body_start),&sink,&sections)) {
                auto program=finish_outlined_control(sink,*plan,sections);
                program.ordinary_lexical_entry=true;
                return program;
            }
        }
        throw;
    }
}

void emit_arm64_ir(const Value& ir,std::ostream& output) {
    auto fields=list(ir);
    if (!fields.empty() && symbol(fields[0])==bundled_force_preview_ir) {
        if (fields.size()!=5 || !std::holds_alternative<Nil>(fields[1].data)
            || !std::holds_alternative<Nil>(fields[2].data) || fields[3]!=Value(Symbol{":value"})
            || has_lexical_context(ir)) throw Error("invalid bundled Force preview IR");
        emit_bundled_force_preview(fields[4],output);
        return;
    }
    if (!fields.empty() && symbol(fields[0])=="native-unit-predicate-ir-v1") {
        if (fields.size()!=5 || !std::holds_alternative<Nil>(fields[1].data)
            || !std::holds_alternative<Nil>(fields[2].data) || fields[3]!=Value(Symbol{":value"})
            || has_lexical_context(ir)) throw Error("invalid standalone native unit? IR");
        const auto result=standalone_literal_unit_predicate(list(fields[4]));
        if (!result) throw Error("invalid standalone native unit? IR");
        output << HostedPairs<PairAssemblySink>().emit_unit_predicate(*result);
        return;
    }
    if (!fields.empty() && symbol(fields[0])=="native-virtual-clock-ir-v1") {
        if (fields.size()!=5 || !std::holds_alternative<Nil>(fields[1].data)
            || !std::holds_alternative<Nil>(fields[2].data) || fields[3]!=Value(Symbol{":value"})
            || has_lexical_context(ir)) throw Error("invalid standalone native virtual clock IR");
        const auto plan=standalone_virtual_clock(list(fields[4]));
        if (!plan) throw Error("invalid standalone native virtual clock IR");
        output << HostedPairs<PairAssemblySink>().emit_virtual_clock(*plan);
        return;
    }
    if (!fields.empty() && symbol(fields[0])=="native-scoped-loop-ir-v1") {
        if (fields.size()!=5 || !std::holds_alternative<Nil>(fields[1].data)
            || !std::holds_alternative<Nil>(fields[2].data) || fields[3]!=Value(Symbol{":value"})
            || has_lexical_context(ir)) throw Error("invalid standalone native loop IR");
        const auto plan=standalone_loop(list(fields[4]));
        if (!plan) throw Error("invalid standalone native loop IR");
        output << HostedPairs<PairAssemblySink>().emit_scoped_loop(*plan);
        return;
    }
    if (!fields.empty() && symbol(fields[0])=="native-named-raw-set-slot-ir-v1") {
        if (fields.size()!=5 || !std::holds_alternative<Nil>(fields[1].data)
            || !std::holds_alternative<Nil>(fields[2].data) || fields[3]!=Value(Symbol{":value"})
            || has_lexical_context(ir)) throw Error("invalid named native raw-set-slot IR");
        const auto plan=named_literal_raw_set_slot(list(fields[4]));
        if (!plan) throw Error("invalid named native raw-set-slot IR");
        output << HostedPairs<PairAssemblySink>().emit_named_literal_raw_set_slot(*plan);
        return;
    }
    if (!fields.empty() && symbol(fields[0])=="native-named-raw-slot-ir-v1") {
        if (fields.size()!=5 || !std::holds_alternative<Nil>(fields[1].data) ||
            !std::holds_alternative<Nil>(fields[2].data) || fields[3]!=Value(Symbol{":value"})
            || has_lexical_context(ir)) throw Error("invalid named native raw-slot IR");
        const auto key=named_literal_raw_slot(list(fields[4]));
        if (!key) throw Error("invalid named native raw-slot IR");
        output << HostedPairs<PairAssemblySink>().emit_named_literal_raw_slot(*key);
        return;
    }
    if (!fields.empty() && symbol(fields[0])=="native-named-at-ir-v1") {
        if (fields.size()!=5 || !std::holds_alternative<Nil>(fields[1].data)
            || !std::holds_alternative<Nil>(fields[2].data) || fields[3]!=Value(Symbol{":value"})
            || has_lexical_context(ir)) throw Error("invalid named native at IR");
        const auto plan=named_literal_at(list(fields[4]));
        if (!plan) throw Error("invalid named native at IR");
        output << HostedPairs<PairAssemblySink>().emit_named_literal_at<true>(*plan);
        return;
    }
    if (!fields.empty() && symbol(fields[0])=="native-named-type-of-ir-v1") {
        if (fields.size()!=5 || !std::holds_alternative<Nil>(fields[1].data)
            || !std::holds_alternative<Nil>(fields[2].data) || fields[3]!=Value(Symbol{":value"})
            || has_lexical_context(ir)) throw Error("invalid named native type-of IR");
        const auto plan=named_literal_type_of(list(fields[4]));
        if (!plan) throw Error("invalid named native type-of IR");
        output << HostedPairs<PairAssemblySink>().emit_type_of(plan->type_name,plan->arity);
        return;
    }
    if (!fields.empty() && symbol(fields[0])=="native-type-of-ir-v1") {
        if (fields.size()!=5 || !std::holds_alternative<Nil>(fields[1].data)
            || !std::holds_alternative<Nil>(fields[2].data) || fields[3]!=Value(Symbol{":value"})
            || has_lexical_context(ir)) throw Error("invalid standalone native type-of IR");
        const auto type_name=standalone_type_of(list(fields[4]));
        if (!type_name) throw Error("invalid standalone native type-of IR");
        output << HostedPairs<PairAssemblySink>().emit_type_of(*type_name);
        return;
    }
    if (!fields.empty() && symbol(fields[0])=="native-text-length-ir-v1") {
        if (fields.size()!=5 || !std::holds_alternative<Nil>(fields[1].data)
            || !std::holds_alternative<Nil>(fields[2].data) || fields[3]!=Value(Symbol{":value"})
            || has_lexical_context(ir)) throw Error("invalid standalone native text-length IR");
        const auto count=standalone_text_length(list(fields[4]));
        if (!count) throw Error("invalid standalone native text-length IR");
        output << HostedPairs<PairAssemblySink>().emit_text_length(*count);
        return;
    }
    if (!fields.empty() && symbol(fields[0])=="native-quoted-at-ir-v1") {
        if (fields.size()!=5 || !std::holds_alternative<Nil>(fields[1].data)
            || !std::holds_alternative<Nil>(fields[2].data) || fields[3]!=Value(Symbol{":value"})
            || has_lexical_context(ir)) throw Error("invalid standalone native quoted at IR");
        const auto value=standalone_quoted_at(list(fields[4]));
        if (!value) throw Error("invalid standalone native quoted at IR");
        output << HostedPairs<PairAssemblySink>().emit_quoted_at(*value);
        return;
    }
    if (!fields.empty() && symbol(fields[0])=="native-text-codepoint-length-ir-v1") {
        if (fields.size()!=5 || !std::holds_alternative<Nil>(fields[1].data)
            || !std::holds_alternative<Nil>(fields[2].data) || fields[3]!=Value(Symbol{":value"})
            || has_lexical_context(ir)) throw Error("invalid standalone native text-codepoint-length IR");
        const auto count=standalone_text_codepoint_length(list(fields[4]));
        if (!count) throw Error("invalid standalone native text-codepoint-length IR");
        output << HostedPairs<PairAssemblySink>().emit_text_codepoint_length(*count);
        return;
    }
    if (!fields.empty() && symbol(fields[0])=="native-unicode-conversion-ir-v1") {
        if (fields.size()!=5 || !std::holds_alternative<Nil>(fields[1].data)
            || !std::holds_alternative<Nil>(fields[2].data) || fields[3]!=Value(Symbol{":value"})
            || has_lexical_context(ir)) throw Error("invalid standalone native Unicode conversion IR");
        const auto plan=standalone_unicode_conversion(list(fields[4]));
        if (!plan) throw Error("invalid standalone native Unicode conversion IR");
        output << HostedPairs<PairAssemblySink>().emit_unicode_conversion(*plan);
        return;
    }
    if (!fields.empty() && symbol(fields[0])=="native-text-slice-ir-v1") {
        if (fields.size()!=5 || !std::holds_alternative<Nil>(fields[1].data)
            || !std::holds_alternative<Nil>(fields[2].data) || fields[3]!=Value(Symbol{":value"})
            || has_lexical_context(ir)) throw Error("invalid standalone native text slice IR");
        const auto slice=standalone_text_slice(list(fields[4]));
        if (!slice) throw Error("invalid standalone native text slice IR");
        output << HostedPairs<PairAssemblySink>().emit_text_slice(*slice);
        return;
    }
    if (!fields.empty() && symbol(fields[0])=="native-unicode-literal-ir-v1") {
        if (fields.size()!=5 || !std::holds_alternative<Nil>(fields[1].data)
            || !std::holds_alternative<Nil>(fields[2].data) || fields[3]!=Value(Symbol{":value"})
            || has_lexical_context(ir)) throw Error("invalid standalone native Unicode literal IR");
        const auto plan=standalone_unicode_literal(list(fields[4]));
        if (!plan) throw Error("invalid standalone native Unicode literal IR");
        output << HostedPairs<PairAssemblySink>().emit_unicode_literal(*plan);
        return;
    }
    if (!fields.empty() && symbol(fields[0])=="native-text-plus-ir-v1") {
        if (fields.size()!=5 || !std::holds_alternative<Nil>(fields[1].data)
            || !std::holds_alternative<Nil>(fields[2].data) || fields[3]!=Value(Symbol{":value"})
            || has_lexical_context(ir)) throw Error("invalid standalone native text+ IR");
        const auto bytes=standalone_text_plus(list(fields[4]));
        if (!bytes) throw Error("invalid standalone native text+ IR");
        output << HostedPairs<PairAssemblySink>().emit_text_plus(*bytes);
        return;
    }
    if (!fields.empty() && symbol(fields[0])=="native-literal-array-size-ir-v1") {
        if (fields.size()!=5 || !std::holds_alternative<Nil>(fields[1].data)
            || !std::holds_alternative<Nil>(fields[2].data) || fields[3]!=Value(Symbol{":value"})
            || has_lexical_context(ir)) throw Error("invalid standalone native literal array-size IR");
        const auto value=standalone_literal_array_size(list(fields[4]));
        if (!value) throw Error("invalid standalone native literal array-size IR");
        output << HostedPairs<PairAssemblySink>().emit_literal_array_size(*value);
        return;
    }
    if (!fields.empty() && symbol(fields[0])=="native-sequence-projection-ir-v1") {
        if (fields.size()!=5 || !std::holds_alternative<Nil>(fields[1].data)
            || !std::holds_alternative<Nil>(fields[2].data) || fields[3]!=Value(Symbol{":value"})
            || has_lexical_context(ir)) throw Error("invalid standalone native sequence projection IR");
        const auto value=standalone_sequence_projection(list(fields[4]));
        if (!value) throw Error("invalid standalone native sequence projection IR");
        output << HostedPairs<PairAssemblySink>().emit_sequence_projection(*value);
        return;
    }
    if (!fields.empty() && symbol(fields[0])=="native-literal-circular-ir-v1") {
        if (fields.size()!=5 || !std::holds_alternative<Nil>(fields[1].data)
            || !std::holds_alternative<Nil>(fields[2].data) || fields[3]!=Value(Symbol{":value"})
            || has_lexical_context(ir)) throw Error("invalid standalone native circular-list IR");
        const auto plan=standalone_circular(list(fields[4]));
        if (!plan) throw Error("invalid standalone native circular-list IR");
        output << HostedPairs<PairAssemblySink>().emit_literal_circular(*plan);
        return;
    }
    if (!fields.empty() && symbol(fields[0])=="native-literal-tuple-ir-v1") {
        if (fields.size()!=5 || !std::holds_alternative<Nil>(fields[1].data)
            || !std::holds_alternative<Nil>(fields[2].data) || fields[3]!=Value(Symbol{":value"})
            || has_lexical_context(ir)) throw Error("invalid standalone native literal tuple IR");
        const auto plan=standalone_literal_tuple(list(fields[4]));
        if (!plan) throw Error("invalid standalone native literal tuple IR");
        output << HostedPairs<PairAssemblySink>().emit_literal_tuple(*plan);
        return;
    }
    if (!fields.empty() && symbol(fields[0])=="native-literal-deque-ir-v1") {
        if (fields.size()!=5 || !std::holds_alternative<Nil>(fields[1].data)
            || !std::holds_alternative<Nil>(fields[2].data) || fields[3]!=Value(Symbol{":value"})
            || has_lexical_context(ir)) throw Error("invalid standalone native literal deque IR");
        const auto plan=standalone_literal_deque(list(fields[4]));
        if (!plan) throw Error("invalid standalone native literal deque IR");
        output << HostedPairs<PairAssemblySink>().emit_literal_deque(*plan);
        return;
    }
    if (!fields.empty() && symbol(fields[0])=="native-literal-queue-ir-v1") {
        if (fields.size()!=5 || !std::holds_alternative<Nil>(fields[1].data)
            || !std::holds_alternative<Nil>(fields[2].data) || fields[3]!=Value(Symbol{":value"})
            || has_lexical_context(ir)) throw Error("invalid standalone native literal queue IR");
        const auto plan=standalone_literal_queue(list(fields[4]));
        if (!plan) throw Error("invalid standalone native literal queue IR");
        output << HostedPairs<PairAssemblySink>().emit_literal_queue(*plan);
        return;
    }
    if (!fields.empty() && symbol(fields[0])=="native-sorted-dictionary-ir-v1") {
        if (fields.size()!=5 || !std::holds_alternative<Nil>(fields[1].data)
            || !std::holds_alternative<Nil>(fields[2].data) || fields[3]!=Value(Symbol{":value"})
            || has_lexical_context(ir)) throw Error("invalid standalone native sorted-dictionary IR");
        const auto plan=standalone_sorted_dictionary(list(fields[4]));
        if (!plan) throw Error("invalid standalone native sorted-dictionary IR");
        output << HostedPairs<PairAssemblySink>().emit_sorted_dictionary(*plan);
        return;
    }
    if (!fields.empty() && symbol(fields[0])=="native-literal-graph-ir-v1") {
        if (fields.size()!=5 || !std::holds_alternative<Nil>(fields[1].data)
            || !std::holds_alternative<Nil>(fields[2].data) || fields[3]!=Value(Symbol{":value"})
            || has_lexical_context(ir)) throw Error("invalid standalone native literal graph IR");
        const auto plan=standalone_graph(list(fields[4]));
        if (!plan) throw Error("invalid standalone native literal graph IR");
        output << HostedPairs<PairAssemblySink>().emit_graph(*plan);
        return;
    }
    if (!fields.empty() && symbol(fields[0])=="native-literal-stack-ir-v1") {
        if (fields.size()!=5 || !std::holds_alternative<Nil>(fields[1].data)
            || !std::holds_alternative<Nil>(fields[2].data) || fields[3]!=Value(Symbol{":value"})
            || has_lexical_context(ir)) throw Error("invalid standalone native literal stack IR");
        const auto plan=standalone_literal_stack(list(fields[4]));
        if (!plan) throw Error("invalid standalone native literal stack IR");
        output << HostedPairs<PairAssemblySink>().emit_literal_stack(*plan);
        return;
    }
    if (!fields.empty() && symbol(fields[0])=="native-text-search-ir-v1") {
        if (fields.size()!=5 || !std::holds_alternative<Nil>(fields[1].data)
            || !std::holds_alternative<Nil>(fields[2].data) || fields[3]!=Value(Symbol{":value"})
            || has_lexical_context(ir)) throw Error("invalid standalone native text search IR");
        const auto plan=standalone_text_search(list(fields[4]));
        if (!plan) throw Error("invalid standalone native text search IR");
        output << HostedPairs<PairAssemblySink>().emit_text_search(*plan);
        return;
    }
    if (!fields.empty() && symbol(fields[0])=="native-literal-array-ref-ir-v1") {
        if (fields.size()!=5 || !std::holds_alternative<Nil>(fields[1].data)
            || !std::holds_alternative<Nil>(fields[2].data) || fields[3]!=Value(Symbol{":value"})
            || has_lexical_context(ir)) throw Error("invalid standalone native literal array-ref IR");
        const auto value=standalone_literal_array_ref(list(fields[4]));
        if (!value) throw Error("invalid standalone native literal array-ref IR");
        output << HostedPairs<PairAssemblySink>().emit_literal_array_ref(*value);
        return;
    }
    if (!fields.empty() && symbol(fields[0])=="native-literal-array-empty-ir-v1") {
        if (fields.size()!=5 || !std::holds_alternative<Nil>(fields[1].data)
            || !std::holds_alternative<Nil>(fields[2].data) || fields[3]!=Value(Symbol{":value"})
            || has_lexical_context(ir)) throw Error("invalid standalone native literal array-empty? IR");
        const auto value=standalone_literal_array_empty(list(fields[4]));
        if (!value) throw Error("invalid standalone native literal array-empty? IR");
        output << HostedPairs<PairAssemblySink>().emit_literal_array_empty(*value);
        return;
    }
    if (!fields.empty() && symbol(fields[0])=="native-sequence-empty-ir-v1") {
        if (fields.size()!=5 || !std::holds_alternative<Nil>(fields[1].data)
            || !std::holds_alternative<Nil>(fields[2].data) || fields[3]!=Value(Symbol{":value"})
            || has_lexical_context(ir)) throw Error("invalid standalone native sequence-empty IR");
        const auto plan=standalone_sequence_empty(list(fields[4]));
        if (!plan) throw Error("invalid standalone native sequence-empty IR");
        output << HostedPairs<PairAssemblySink>().emit_sequence_empty(*plan);
        return;
    }
    if (!fields.empty() && symbol(fields[0])=="native-indexed-literal-ir-v1") {
        if (fields.size()!=5 || !std::holds_alternative<Nil>(fields[1].data)
            || !std::holds_alternative<Nil>(fields[2].data) || fields[3]!=Value(Symbol{":value"})
            || has_lexical_context(ir)) throw Error("invalid standalone native indexed literal IR");
        const auto plan=standalone_indexed_literal(list(fields[4]));
        if (!plan) throw Error("invalid standalone native indexed literal IR");
        output << HostedPairs<PairAssemblySink>().emit_indexed_literal(*plan);
        return;
    }
    if (!fields.empty() && symbol(fields[0])=="native-linear-ir-v1") {
        if (fields.size()!=5 || !std::holds_alternative<Nil>(fields[1].data)
            || !std::holds_alternative<Nil>(fields[2].data) || fields[3]!=Value(Symbol{":value"})
            || has_lexical_context(ir)) throw Error("invalid standalone native sequence IR");
        const auto plan=standalone_linear(list(fields[4]));
        if (!plan) throw Error("invalid standalone native sequence IR");
        output << HostedPairs<PairAssemblySink>().emit_linear(*plan);
        return;
    }
    if (!fields.empty() && symbol(fields[0])=="native-literal-dictionary-ir-v1") {
        if (fields.size()!=5 || !std::holds_alternative<Nil>(fields[1].data)
            || !std::holds_alternative<Nil>(fields[2].data) || fields[3]!=Value(Symbol{":value"})
            || has_lexical_context(ir)) throw Error("invalid standalone native literal dictionary IR");
        const auto plan=standalone_literal_dictionary(list(fields[4]));
        if (!plan) throw Error("invalid standalone native literal dictionary IR");
        output << HostedPairs<PairAssemblySink>().emit_literal_dictionary(*plan);
        return;
    }
    if (!fields.empty() && symbol(fields[0])=="native-literal-doubly-list-ir-v1") {
        if (fields.size()!=5 || !std::holds_alternative<Nil>(fields[1].data)
            || !std::holds_alternative<Nil>(fields[2].data) || fields[3]!=Value(Symbol{":value"})
            || has_lexical_context(ir)) throw Error("invalid standalone native doubly-linked-list IR");
        const auto plan=standalone_literal_doubly_list(list(fields[4]));
        if (!plan) throw Error("invalid standalone native doubly-linked-list IR");
        output << HostedPairs<PairAssemblySink>().emit_literal_doubly_list(*plan);
        return;
    }
    if (!fields.empty() && symbol(fields[0])=="native-sorted-set-ir-v1") {
        if (fields.size()!=5 || !std::holds_alternative<Nil>(fields[1].data)
            || !std::holds_alternative<Nil>(fields[2].data) || fields[3]!=Value(Symbol{":value"})
            || has_lexical_context(ir)) throw Error("invalid standalone native sorted-set IR");
        const auto plan=standalone_sorted_set(list(fields[4]));
        if (!plan) throw Error("invalid standalone native sorted-set IR");
        output << HostedPairs<PairAssemblySink>().emit_sorted_set(*plan);
        return;
    }
    if (!fields.empty() && symbol(fields[0])=="native-literal-heap-ir-v1") {
        if (fields.size()!=5 || !std::holds_alternative<Nil>(fields[1].data)
            || !std::holds_alternative<Nil>(fields[2].data) || fields[3]!=Value(Symbol{":value"})
            || has_lexical_context(ir)) throw Error("invalid standalone native literal heap IR");
        const auto plan=standalone_literal_heap(list(fields[4]));
        if (!plan) throw Error("invalid standalone native literal heap IR");
        output << HostedPairs<PairAssemblySink>().emit_literal_heap(*plan);
        return;
    }
    if (!fields.empty() && symbol(fields[0])=="native-literal-trie-ir-v1") {
        if (fields.size()!=5 || !std::holds_alternative<Nil>(fields[1].data)
            || !std::holds_alternative<Nil>(fields[2].data) || fields[3]!=Value(Symbol{":value"})
            || has_lexical_context(ir)) throw Error("invalid standalone native literal trie IR");
        const auto plan=standalone_literal_trie(list(fields[4]));
        if (!plan) throw Error("invalid standalone native literal trie IR");
        output << HostedPairs<PairAssemblySink>().emit_literal_trie(*plan);
        return;
    }
    if (!fields.empty() && symbol(fields[0])=="native-text-line-ir-v1") {
        if (fields.size()!=5 || !std::holds_alternative<Nil>(fields[1].data)
            || !std::holds_alternative<Nil>(fields[2].data) || fields[3]!=Value(Symbol{":value"})
            || has_lexical_context(ir)) throw Error("invalid standalone native text line IR");
        const auto plan=standalone_text_line(list(fields[4]));
        if (!plan) throw Error("invalid standalone native text line IR");
        output << HostedPairs<PairAssemblySink>().emit_text_line(*plan);
        return;
    }
    if (!fields.empty() && symbol(fields[0])=="native-layout-scalar-ir-v1") {
        if (fields.size()!=5 || !std::holds_alternative<Nil>(fields[1].data)
            || !std::holds_alternative<Nil>(fields[2].data) || fields[3]!=Value(Symbol{":value"})
            || has_lexical_context(ir)) throw Error("invalid standalone native layout scalar IR");
        const auto plan=standalone_layout_scalar(list(fields[4]));
        if (!plan) throw Error("invalid standalone native layout scalar IR");
        output << HostedPairs<PairAssemblySink>().emit_layout_scalar(*plan);
        return;
    }
    if (!fields.empty() && symbol(fields[0])=="native-ordinary-set-ir-v1") {
        if (fields.size()!=5 || !std::holds_alternative<Nil>(fields[1].data)
            || !std::holds_alternative<Nil>(fields[2].data) || fields[3]!=Value(Symbol{":value"})
            || has_lexical_context(ir)) throw Error("invalid standalone native set IR");
        const auto plan=standalone_ordinary_set(list(fields[4]));
        if (!plan) throw Error("invalid standalone native set IR");
        output << HostedPairs<PairAssemblySink>().emit_ordinary_set(*plan);
        return;
    }
    if (!fields.empty() && symbol(fields[0])=="native-literal-array-list-ir-v1") {
        if (fields.size()!=5 || !std::holds_alternative<Nil>(fields[1].data)
            || !std::holds_alternative<Nil>(fields[2].data) || fields[3]!=Value(Symbol{":value"})
            || has_lexical_context(ir)) throw Error("invalid standalone native literal array-list IR");
        const auto plan=standalone_literal_array_list(list(fields[4]));
        if (!plan) throw Error("invalid standalone native literal array-list IR");
        output << HostedPairs<PairAssemblySink>().emit_literal_array_list(*plan);
        return;
    }
    if (!fields.empty() && symbol(fields[0])=="native-scoped-array-list-ir-v1") {
        if (fields.size()!=5 || !std::holds_alternative<Nil>(fields[1].data)
            || !std::holds_alternative<Nil>(fields[2].data) || fields[3]!=Value(Symbol{":value"})
            || has_lexical_context(ir)) throw Error("invalid standalone native scoped array-list IR");
        const auto plan=standalone_scoped_array_list(list(fields[4]));
        if (!plan) throw Error("invalid standalone native scoped array-list IR");
        output << HostedPairs<PairAssemblySink>().emit_scoped_array_list(*plan);
        return;
    }
    if (!fields.empty() && symbol(fields[0])=="native-literal-sequence-ir-v1") {
        if (fields.size()!=5 || !std::holds_alternative<Nil>(fields[1].data)
            || !std::holds_alternative<Nil>(fields[2].data) || fields[3]!=Value(Symbol{":value"})
            || has_lexical_context(ir)) throw Error("invalid standalone native literal sequence IR");
        const auto plan=standalone_literal_sequence(list(fields[4]));
        if (!plan) throw Error("invalid standalone native literal sequence IR");
        output << HostedPairs<PairAssemblySink>().emit_literal_sequence(*plan);
        return;
    }
    if (!fields.empty() && symbol(fields[0])=="native-headless-canvas-ir-v1") {
        if (fields.size()!=5 || !std::holds_alternative<Nil>(fields[1].data)
            || !std::holds_alternative<Nil>(fields[2].data) || fields[3]!=Value(Symbol{":value"})
            || has_lexical_context(ir)) throw Error("invalid standalone native headless canvas IR");
        const auto plan=standalone_headless_canvas(list(fields[4]));
        if (!plan) throw Error("invalid standalone native headless canvas IR");
        output << HostedPairs<PairAssemblySink>().emit_headless_canvas(*plan);
        return;
    }
    if (!fields.empty() && symbol(fields[0])=="native-condition-ir-v1") {
        if (fields.size()!=5 || !std::holds_alternative<Nil>(fields[1].data)
            || !std::holds_alternative<Nil>(fields[2].data) || fields[3]!=Value(Symbol{":value"})
            || has_lexical_context(ir)) throw Error("invalid standalone native condition IR");
        const auto plan=standalone_condition(list(fields[4]));
        if (!plan) throw Error("invalid standalone native condition IR");
        output << HostedPairs<PairAssemblySink>().emit_condition(*plan);
        return;
    }
    if (!fields.empty() && symbol(fields[0])=="native-shared-lazy-literal-ir-v1") {
        if (fields.size()!=5 || !std::holds_alternative<Nil>(fields[1].data)
            || !std::holds_alternative<Nil>(fields[2].data) || fields[3]!=Value(Symbol{":value"})
            || has_lexical_context(ir)) throw Error("invalid standalone native shared-lazy literal IR");
        const auto plan=standalone_literal_shared_lazy_read(list(fields[4]));
        if (!plan) throw Error("invalid standalone native shared-lazy literal IR");
        output << HostedPairs<PairAssemblySink>().emit_literal_shared_lazy_read(*plan);
        return;
    }
    if (!fields.empty() && symbol(fields[0])=="native-literal-meta-ir-v1") {
        if (fields.size()!=5 || !std::holds_alternative<Nil>(fields[1].data)
            || !std::holds_alternative<Nil>(fields[2].data) || fields[3]!=Value(Symbol{":value"})
            || has_lexical_context(ir)) throw Error("invalid standalone native syntax IR");
        const auto plan=standalone_literal_meta(list(fields[4]));
        if (!plan) throw Error("invalid standalone native syntax IR");
        output << HostedPairs<PairAssemblySink>().emit_literal_meta(*plan);
        return;
    }
    if (!fields.empty() && symbol(fields[0])=="native-literal-compile-time-ir-v1") {
        if (fields.size()!=5 || !std::holds_alternative<Nil>(fields[1].data)
            || !std::holds_alternative<Nil>(fields[2].data) || fields[3]!=Value(Symbol{":value"})
            || has_lexical_context(ir)) throw Error("invalid standalone native compile-time IR");
        const auto value=standalone_literal_compile_time(list(fields[4]));
        if (!value) throw Error("invalid standalone native compile-time IR");
        output << HostedPairs<PairAssemblySink>().emit_literal_compile_time(*value);
        return;
    }
    if (!fields.empty() && symbol(fields[0])=="native-object-slot-ir-v1") {
        if (fields.size()!=5 || !std::holds_alternative<Nil>(fields[1].data)
            || !std::holds_alternative<Nil>(fields[2].data) || fields[3]!=Value(Symbol{":value"})
            || has_lexical_context(ir)) throw Error("invalid standalone native slot IR");
        const auto plan=standalone_object_slot(list(fields[4]));
        if (!plan) throw Error("invalid standalone native slot IR");
        output << HostedPairs<PairAssemblySink>().emit_object_slot(*plan);
        return;
    }
    if (!fields.empty() && symbol(fields[0])=="native-object-class-ir-v1") {
        if (fields.size()!=5 || !std::holds_alternative<Nil>(fields[1].data)
            || !std::holds_alternative<Nil>(fields[2].data) || fields[3]!=Value(Symbol{":value"})
            || has_lexical_context(ir)) throw Error("invalid standalone native object IR");
        const auto plan=standalone_class(list(fields[4]));
        if (!plan) throw Error("invalid standalone native object IR");
        output << HostedPairs<PairAssemblySink>().emit_class(*plan);
        return;
    }
    if (!fields.empty() && symbol(fields[0])=="native-fresh-sync-ir-v1") {
        if (fields.size()!=5 || !std::holds_alternative<Nil>(fields[1].data)
            || !std::holds_alternative<Nil>(fields[2].data) || fields[3]!=Value(Symbol{":value"})
            || has_lexical_context(ir)) throw Error("invalid standalone native fresh synchronization IR");
        const auto plan=standalone_fresh_sync(list(fields[4]));
        if (!plan) throw Error("invalid standalone native fresh synchronization IR");
        output << HostedPairs<PairAssemblySink>().emit_fresh_sync(*plan);
        return;
    }
    if (!fields.empty() && symbol(fields[0])=="native-protected-scope-ir-v1") {
        if (fields.size()!=5 || !std::holds_alternative<Nil>(fields[1].data)
            || !std::holds_alternative<Nil>(fields[2].data) || fields[3]!=Value(Symbol{":value"})
            || has_lexical_context(ir)) throw Error("invalid standalone native protected IR");
        const auto plan=standalone_protected(list(fields[4]));
        if (!plan) throw Error("invalid standalone native protected IR");
        output << HostedPairs<PairAssemblySink>().emit_protected(*plan);
        return;
    }
    if (!fields.empty() && symbol(fields[0])=="native-keep-original-ir-v1") {
        if (fields.size()!=5 || !std::holds_alternative<Nil>(fields[1].data)
            || !std::holds_alternative<Nil>(fields[2].data) || fields[3]!=Value(Symbol{":value"})
            || has_lexical_context(ir) || list(fields[4])!=List{Symbol{"keep-original"}})
            throw Error("invalid standalone native keep-original IR");
        output << HostedPairs<PairAssemblySink>().emit_keep_original();
        return;
    }
    if (!fields.empty() && symbol(fields[0])=="native-parallel-arithmetic-ir-v1") {
        if (fields.size()!=5 || !std::holds_alternative<Nil>(fields[1].data) ||
            !std::holds_alternative<Nil>(fields[2].data) || fields[3]!=Value(Symbol{":value"}) ||
            has_lexical_context(ir)) throw Error("invalid native parallel arithmetic IR");
        const auto plan=standalone_parallel_arithmetic(list(fields[4]));
        if (!plan) throw Error("invalid native parallel arithmetic form");
        output << HostedPairs<PairAssemblySink>().emit_parallel_arithmetic(*plan);
        return;
    }
    if (!fields.empty() && symbol(fields[0])=="native-runtime-observation-ir-v1") {
        if (fields.size()!=5 || !std::holds_alternative<Nil>(fields[1].data)
            || !std::holds_alternative<Nil>(fields[2].data) || fields[3]!=Value(Symbol{":value"})
            || has_lexical_context(ir)) throw Error("invalid standalone native runtime observation IR");
        const auto plan=standalone_runtime_observation(list(fields[4]));
        if (!plan) throw Error("invalid standalone native runtime observation IR");
        output << HostedPairs<PairAssemblySink>().emit_runtime_observation(*plan);
        return;
    }
    if (!fields.empty() && symbol(fields[0])=="native-context-observation-ir-v1") {
        if (fields.size()!=5 || !std::holds_alternative<Nil>(fields[1].data)
            || !std::holds_alternative<Nil>(fields[2].data) || fields[3]!=Value(Symbol{":value"})
            || has_lexical_context(ir)) throw Error("invalid native context observation IR");
        const auto plan=standalone_context_observation(list(fields[4]));
        if (!plan) throw Error("invalid native context observation IR");
        output << HostedPairs<PairAssemblySink>().emit_context_observation(*plan);
        return;
    }
    if (!fields.empty() && symbol(fields[0])=="native-scoped-random-ir-v1") {
        if (fields.size()!=5 || !std::holds_alternative<Nil>(fields[1].data)
            || !std::holds_alternative<Nil>(fields[2].data) || fields[3]!=Value(Symbol{":value"})
            || has_lexical_context(ir)) throw Error("invalid standalone native random IR");
        const auto plan=standalone_scoped_random(list(fields[4]));
        if (!plan) throw Error("invalid standalone native random IR");
        output << HostedPairs<PairAssemblySink>().emit_scoped_random(*plan);
        return;
    }
    if (!fields.empty() && symbol(fields[0])=="native-checked-module-wrapper-ir-v1") {
        if (fields.size()!=5 || !std::holds_alternative<Nil>(fields[1].data)
            || !std::holds_alternative<Nil>(fields[2].data) || fields[3]!=Value(Symbol{":value"})
            || !checked_native_module_request(fields[4]))
            throw Error("invalid checked native module IR");
        output << HostedPairs<PairAssemblySink>().emit_native_module_call(fields[4]);
        return;
    }
    if (!fields.empty() && symbol(fields[0])=="native-load-source-ir-v1") {
        if (fields.size()!=5 || !std::holds_alternative<Nil>(fields[1].data)
            || !std::holds_alternative<Nil>(fields[2].data) || fields[3]!=Value(Symbol{":value"})
            || has_lexical_context(ir)) throw Error("invalid native source load IR");
        const auto form=list(fields[4]);
        const auto* name=standalone_source_load(form);
        if (!name) throw Error("invalid native source load IR");
        output << HostedPairs<PairAssemblySink>().emit_load_source(*name);
        return;
    }
    if (!fields.empty() && symbol(fields[0])=="native-ir-projection-ir-v1") {
        if (fields.size()!=5 || !std::holds_alternative<Nil>(fields[1].data)
            || !std::holds_alternative<Nil>(fields[2].data) || fields[3]!=Value(Symbol{":value"})
            || has_lexical_context(ir)) throw Error("invalid standalone native IR projection");
        const auto plan=standalone_native_ir_projection(list(fields[4]));
        if (!plan) throw Error("invalid standalone native IR projection");
        output << HostedPairs<PairAssemblySink>().emit_native_ir_projection(*plan);
        return;
    }
    if (!fields.empty() && symbol(fields[0])=="native-runtime-metadata-ir-v1") {
        if (fields.size()!=5 || !std::holds_alternative<Nil>(fields[1].data)
            || !std::holds_alternative<Nil>(fields[2].data) || fields[3]!=Value(Symbol{":value"})
            || has_lexical_context(ir)) throw Error("invalid native runtime metadata IR");
        const auto plan=standalone_runtime_metadata(list(fields[4]));
        if (!plan) throw Error("invalid native runtime metadata IR");
        output << HostedPairs<PairAssemblySink>().emit_runtime_metadata(*plan);
        return;
    }
    if (!fields.empty() && symbol(fields[0])=="native-function-inspection-ir-v1") {
        if (fields.size()!=5 || !std::holds_alternative<Nil>(fields[1].data)
            || !std::holds_alternative<Nil>(fields[2].data) || fields[3]!=Value(Symbol{":value"})
            || has_lexical_context(ir)) throw Error("invalid standalone native function-inspection IR");
        const auto plan=standalone_function_inspection(list(fields[4]));
        if (!plan) throw Error("invalid standalone native function-inspection IR");
        output << HostedPairs<PairAssemblySink>().emit_function_inspection(*plan);
        return;
    }
    if (!fields.empty() && symbol(fields[0])=="native-literal-eval-add-ir-v1") {
        if (fields.size()!=5 || !std::holds_alternative<Nil>(fields[1].data)
            || !std::holds_alternative<Nil>(fields[2].data) || fields[3]!=Value(Symbol{":value"})
            || has_lexical_context(ir)) throw Error("invalid standalone native literal eval IR");
        const auto plan=standalone_literal_eval_add(list(fields[4]));
        if (!plan) throw Error("invalid standalone native literal eval IR");
        output << HostedPairs<PairAssemblySink>().emit_literal_eval_add(*plan);
        return;
    }
    if (!fields.empty() && symbol(fields[0])=="native-local-event-ir-v1") {
        if (fields.size()!=5 || !std::holds_alternative<Nil>(fields[1].data)
            || !std::holds_alternative<Nil>(fields[2].data) || fields[3]!=Value(Symbol{":value"})
            || has_lexical_context(ir)) throw Error("invalid native local event IR");
        const auto plan=standalone_local_event(list(fields[4]));
        if (!plan) throw Error("invalid native local event IR");
        output << HostedPairs<PairAssemblySink>().emit_local_event(*plan);
        return;
    }
    if (!fields.empty() && symbol(fields[0])=="native-syntax-scope-ir-v1") {
        if (fields.size()!=5 || !std::holds_alternative<Nil>(fields[1].data)
            || !std::holds_alternative<Nil>(fields[2].data) || fields[3]!=Value(Symbol{":value"})
            || has_lexical_context(ir)) throw Error("invalid standalone native syntax scope IR");
        const auto plan=standalone_syntax_scope(list(fields[4]));
        if (!plan) throw Error("invalid standalone native syntax scope IR");
        output << HostedPairs<PairAssemblySink>().emit_syntax_scope(*plan);
        return;
    }
    if (!fields.empty() && symbol(fields[0])=="native-owned-literal-ir-v1") {
        if (fields.size()!=5 || !std::holds_alternative<Nil>(fields[1].data)
            || !std::holds_alternative<Nil>(fields[2].data) || fields[3]!=Value(Symbol{":value"})
            || has_lexical_context(ir)) throw Error("invalid standalone native owned literal IR");
        const auto plan=standalone_owned_literal(list(fields[4]));
        if (!plan) throw Error("invalid standalone native owned literal IR");
        output << HostedPairs<PairAssemblySink>().emit_owned_literal(*plan);
        return;
    }
    if (!fields.empty() && symbol(fields[0])=="native-virtual-timer-callback-ir-v1") {
        if (fields.size()!=5 || !std::holds_alternative<Nil>(fields[1].data)
            || !std::holds_alternative<Nil>(fields[2].data) || fields[3]!=Value(Symbol{":value"})
            || has_lexical_context(ir)) throw Error("invalid native virtual timer IR");
        const auto plan=standalone_virtual_timer_callback(list(fields[4]));
        if (!plan) throw Error("invalid native virtual timer IR");
        output << HostedPairs<PairAssemblySink>().emit_virtual_timer_callback(*plan);
        return;
    }
    if (native_pair::is_literal_lazy_builder_ir(ir)) {
        output << HostedPairs<PairAssemblySink>().emit_lazy_builder_origin(native_pair::literal_lazy_builder_ir_bytes(ir));
        return;
    }
    if (native_pair::is_literal_phase_module_ir(ir)) {
        output << HostedPairs<PairAssemblySink>().emit_phase_module_origin(native_pair::literal_phase_module_ir_bytes(ir));
        return;
    }
    if (native_pair::is_literal_defsymbol_ir(ir)) {
        output << HostedPairs<PairAssemblySink>().emit_defsymbol_origin(native_pair::literal_defsymbol_ir_bytes(ir));
        return;
    }
    if (native_pair::is_literal_compiler_macro_ir(ir)) {
        output << HostedPairs<PairAssemblySink>().emit_compiler_macro_origin(native_pair::literal_compiler_macro_ir_bytes(ir));
        return;
    }
    if (native_pair::is_literal_setter_ir(ir)) {
        output << HostedPairs<PairAssemblySink>().emit_setter_origin(native_pair::literal_setter_ir_bytes(ir));
        return;
    }
    if (native_pair::is_literal_operative_ir(ir)) {
        output << HostedPairs<PairAssemblySink>().emit_operative_origin(native_pair::literal_operative_ir_bytes(ir));
        return;
    }
    if (native_pair::is_literal_reader_dispatch_ir(ir)) {
        output << HostedPairs<PairAssemblySink>().emit_reader_dispatch_origin(native_pair::literal_reader_dispatch_ir_bytes(ir));
        return;
    }
    if (native_pair::is_literal_handler_restart_ir(ir)) {
        output << HostedPairs<PairAssemblySink>().emit_handler_restart_origin(native_pair::literal_handler_restart_ir_bytes(ir));
        return;
    }
    if (native_pair::is_literal_syntax_quote_ir(ir)) {
        output << HostedPairs<PairAssemblySink>().emit_syntax_quote_origin(native_pair::literal_syntax_quote_ir_bytes(ir));
        return;
    }
    if (native_pair::is_literal_macroexpand_ir(ir)) {
        output << HostedPairs<PairAssemblySink>().emit_macroexpand_origin(native_pair::literal_macroexpand_ir_bytes(ir));
        return;
    }
    if (!fields.empty() && symbol(fields[0])=="native-warning-signal-ir-v1") {
        if (fields.size()!=5 || !std::holds_alternative<Nil>(fields[1].data)
            || !std::holds_alternative<Nil>(fields[2].data) || fields[3]!=Value(Symbol{":value"})
            || has_lexical_context(ir)) throw Error("invalid native warning signal IR");
        const auto plan=standalone_warning_signal(list(fields[4]));
        if (!plan) throw Error("invalid native warning signal IR");
        output << HostedPairs<PairAssemblySink>().emit_warning_signal(*plan);
        return;
    }
    if (native_pair::is_literal_throw_catch_ir(ir)) {
        output << HostedPairs<PairAssemblySink>().emit_throw_catch_origin(native_pair::literal_throw_catch_ir_bytes(ir));
        return;
    }
    if (native_pair::is_literal_macro_inspect_ir(ir)) {
        output << HostedPairs<PairAssemblySink>().emit_macro_inspect_origin(native_pair::literal_macro_inspect_ir_bytes(ir));
        return;
    }
    if (native_pair::is_literal_active_macro_ir(ir)) {
        output << HostedPairs<PairAssemblySink>().emit_active_macro_origin(native_pair::literal_active_macro_ir_bytes(ir));
        return;
    }
    if (native_pair::is_literal_raw_macro_ir(ir)) {
        output << HostedPairs<PairAssemblySink>().emit_raw_macro_origin(native_pair::literal_raw_macro_ir_bytes(ir));
        return;
    }
    if (native_pair::is_literal_macro_add_ir(ir)) {
        output << HostedPairs<PairAssemblySink>().emit_macro_add_origin(native_pair::literal_macro_add_ir_bytes(ir));
        return;
    }
    if (native_pair::is_literal_variadic_macro_ir(ir)) {
        output << HostedPairs<PairAssemblySink>().emit_variadic_macro(native_pair::literal_variadic_macro_payload(ir));
        return;
    }
    if (native_pair::is_literal_restart_inspect_ir(ir)) {
        output << HostedPairs<PairAssemblySink>().emit_restart_inspect_origin(native_pair::literal_restart_inspect_ir_bytes(ir));
        return;
    }
    if (native_pair::is_literal_restart_transfer_ir(ir)) {
        output << HostedPairs<PairAssemblySink>().emit_restart_transfer_origin(native_pair::literal_restart_transfer_ir_bytes(ir));
        return;
    }
    if (!fields.empty() && symbol(fields[0])=="native-forwarded-add-ir-v1") {
        if (fields.size()!=5 || !std::holds_alternative<Nil>(fields[1].data)
            || !std::holds_alternative<Nil>(fields[2].data) || fields[3]!=Value(Symbol{":value"})
            || has_lexical_context(ir)) throw Error("invalid standalone native forwarded add IR");
        const auto plan=standalone_forwarded_add(list(fields[4]));
        if (!plan) throw Error("invalid standalone native forwarded add IR");
        output << HostedPairs<PairAssemblySink>().emit_forwarded_add(*plan);
        return;
    }
    if (!fields.empty() && symbol(fields[0])=="native-quoted-length-ir-v1") {
        if (fields.size()!=5 || !std::holds_alternative<Nil>(fields[1].data)
            || !std::holds_alternative<Nil>(fields[2].data) || fields[3]!=Value(Symbol{":value"})
            || has_lexical_context(ir)) throw Error("invalid standalone native quoted length IR");
        const auto plan=standalone_quoted_i64<true>(list(fields[4]));
        if (!plan) throw Error("invalid standalone native quoted length IR");
        output << HostedPairs<PairAssemblySink>().emit_quoted_i64(*plan);
        return;
    }
    if (!fields.empty() && symbol(fields[0])=="native-quoted-head-ir-v1") {
        if (fields.size()!=5 || !std::holds_alternative<Nil>(fields[1].data)
            || !std::holds_alternative<Nil>(fields[2].data) || fields[3]!=Value(Symbol{":value"})
            || has_lexical_context(ir)) throw Error("invalid standalone native quoted head IR");
        const auto plan=standalone_quoted_i64(list(fields[4]));
        if (!plan) throw Error("invalid standalone native quoted head IR");
        output << HostedPairs<PairAssemblySink>().emit_quoted_i64(*plan);
        return;
    }
    if (!fields.empty() && symbol(fields[0])=="native-let-values-ir-v1") {
        if (fields.size()!=5 || !std::holds_alternative<Nil>(fields[1].data)
            || !std::holds_alternative<Nil>(fields[2].data) || fields[3]!=Value(Symbol{":value"})
            || has_lexical_context(ir)) throw Error("invalid standalone native let-values IR");
        const auto plan=standalone_let_values(list(fields[4]));
        if (!plan) throw Error("invalid standalone native let-values IR");
        output << HostedPairs<PairAssemblySink>().emit_let_values(*plan);
        return;
    }
    if (!fields.empty() && symbol(fields[0])=="native-quoted-append-ir-v1") {
        if (fields.size()!=5 || !std::holds_alternative<Nil>(fields[1].data)
            || !std::holds_alternative<Nil>(fields[2].data) || fields[3]!=Value(Symbol{":value"})
            || has_lexical_context(ir)) throw Error("invalid standalone native quoted append IR");
        const auto values=standalone_quoted_append(list(fields[4]));
        if (!values) throw Error("invalid standalone native quoted append IR");
        output << HostedPairs<PairAssemblySink>().emit_literal_list(*values,quoted_append_dependencies);
        return;
    }
    if (!fields.empty() && symbol(fields[0])=="native-quoted-reverse-ir-v1") {
        if (fields.size()!=5 || !std::holds_alternative<Nil>(fields[1].data)
            || !std::holds_alternative<Nil>(fields[2].data) || fields[3]!=Value(Symbol{":value"})
            || has_lexical_context(ir)) throw Error("invalid standalone native quoted reverse IR");
        const auto values=standalone_quoted_reverse(list(fields[4]));
        if (!values) throw Error("invalid standalone native quoted reverse IR");
        output << HostedPairs<PairAssemblySink>().emit_literal_list(*values,quoted_reverse_dependencies);
        return;
    }
    if (!fields.empty() && symbol(fields[0])=="native-quasiquote-ir-v1") {
        if (fields.size()!=5 || !std::holds_alternative<Nil>(fields[1].data)
            || !std::holds_alternative<Nil>(fields[2].data) || fields[3]!=Value(Symbol{":value"})
            || has_lexical_context(ir)) throw Error("invalid standalone native quasiquote IR");
        const auto values=standalone_literal_quasiquote(list(fields[4]));
        if (!values) throw Error("invalid standalone native quasiquote IR");
        output << HostedPairs<PairAssemblySink>().emit_literal_list(*values);
        return;
    }
    const bool splicing=!fields.empty() && symbol(fields[0])=="native-unquote-splicing-ir-v1";
    if (splicing || (!fields.empty() && symbol(fields[0])=="native-unquote-ir-v1")) {
        if (fields.size()!=5 || !std::holds_alternative<Nil>(fields[1].data)
            || !std::holds_alternative<Nil>(fields[2].data) || fields[3]!=Value(Symbol{":value"})
            || has_lexical_context(ir)) throw Error("invalid standalone native unquote IR");
        const auto elements=standalone_unquote(list(fields[4]),splicing);
        if (!elements) throw Error("invalid standalone native unquote IR");
        if (splicing) output << HostedPairs<PairAssemblySink>().emit_splicing(*elements);
        else output << HostedPairs<PairAssemblySink>().emit_unquote(elements->elements);
        return;
    }
    if (!fields.empty() && symbol(fields[0])=="native-top-level-defn-ir-v1") {
        if (fields.size()!=5 || !std::holds_alternative<Nil>(fields[1].data) ||
            !std::holds_alternative<Nil>(fields[2].data) || fields[3]!=Value(Symbol{":value"}) ||
            has_lexical_context(ir)) throw Error("invalid standalone native function IR");
        const auto call=standalone_function_call(list(fields[4]));
        if (!call) throw Error("invalid standalone native function IR");
        output << HostedPairs<PairAssemblySink>().emit_named_call(*call);
        return;
    }
    if (!fields.empty() && symbol(fields[0])=="native-top-level-set-ir-v1") {
        if (fields.size()!=5 || !std::holds_alternative<Nil>(fields[1].data) ||
            !std::holds_alternative<Nil>(fields[2].data) || fields[3]!=Value(Symbol{":value"}) ||
            has_lexical_context(ir)) throw Error("invalid standalone native assignment IR");
        const auto assignment=standalone_assignment(list(fields[4]));
        if (!assignment) throw Error("invalid standalone native assignment IR");
        output << HostedPairs<PairAssemblySink>().emit_assignment(*assignment);
        return;
    }
    if (!fields.empty() && symbol(fields[0])=="native-top-level-def-ir-v1") {
        if (fields.size()!=5 || !std::holds_alternative<Nil>(fields[1].data) ||
            !std::holds_alternative<Nil>(fields[2].data) || fields[3]!=Value(Symbol{":value"}) ||
            has_lexical_context(ir)) throw Error("invalid standalone native definition IR");
        const auto definition=standalone_definition(list(fields[4]));
        if (!definition) throw Error("invalid standalone native definition IR");
        output << HostedPairs<PairAssemblySink>().emit_definition(*definition);
        return;
    }
    if (!fields.empty() && symbol(fields[0])=="native-managed-ir-v1") {
        emit_managed_pair_ir(fields,output);
        return;
    }
    if(fields.size()!=5 || symbol(fields[0])!="native-ir-v1")throw Error("invalid native IR header");
    auto params=list(fields[2]);auto expression=ir_expression(fields[4],params,fields[1],0);
    Value source=expression;
    if(!std::holds_alternative<Nil>(fields[1].data))source=List{Symbol{"defn"},fields[1],fields[2],fields[3],expression};
    else if(!params.empty())throw Error("native expression IR cannot have parameters");
    if (has_lexical_context(source)) throw Error("contextual syntax is not yet supported by native IR");
    Lowerer<> lowerer;
    bool function = !std::holds_alternative<Nil>(fields[1].data);
    auto node = function ? lowerer.function(list(source)) : lowerer.expression(source);
    Value validated = List{Symbol{"native-ir-v1"}, fields[1], fields[2], type_value(node.type), encode_node(node)};
    if (validated != ir)
        throw Error("native IR type or structure mismatch");
    emit_node(std::move(node), lowerer.arity(), output);
}
void emit_arm64(const Value& value, std::ostream& output) {
    if(has_lexical_context(value))throw Error("contextual syntax is not yet supported by native backend");
    if (native_pair::bundled_force_expression(value)) {
        emit_bundled_force_preview(value,output);
        return;
    }
    Lowerer<> lowerer;
    auto forms = std::holds_alternative<Pair>(value.data) ? list(value) : List{};
    if (const auto plan=standalone_owned_literal(forms)) {
        output << HostedPairs<PairAssemblySink>().emit_owned_literal(*plan);
        return;
    }
    if (const auto result=standalone_literal_unit_predicate(forms)) {
        output << HostedPairs<PairAssemblySink>().emit_unit_predicate(*result);
        return;
    }
    if (const auto plan=standalone_virtual_clock(forms)) {
        output << HostedPairs<PairAssemblySink>().emit_virtual_clock(*plan);
        return;
    }
    if (const auto plan=standalone_loop(forms)) {
        output << HostedPairs<PairAssemblySink>().emit_scoped_loop(*plan);
        return;
    }
    if (const auto plan=named_literal_raw_set_slot(forms)) {
        output << HostedPairs<PairAssemblySink>().emit_named_literal_raw_set_slot(*plan);
        return;
    }
    if (const auto key=named_literal_raw_slot(forms)) {
        output << HostedPairs<PairAssemblySink>().emit_named_literal_raw_slot(*key);
        return;
    }
    if (const auto plan=named_literal_at(forms)) {
        output << HostedPairs<PairAssemblySink>().emit_named_literal_at<true>(*plan);
        return;
    }
    if (const auto plan=named_literal_type_of(forms)) {
        output << HostedPairs<PairAssemblySink>().emit_type_of(plan->type_name,plan->arity);
        return;
    }
    if (const auto type_name=standalone_type_of(forms)) {
        output << HostedPairs<PairAssemblySink>().emit_type_of(*type_name);
        return;
    }
    if (const auto count=standalone_text_length(forms)) {
        output << HostedPairs<PairAssemblySink>().emit_text_length(*count);
        return;
    }
    if (const auto value=standalone_quoted_at(forms)) {
        output << HostedPairs<PairAssemblySink>().emit_quoted_at(*value);
        return;
    }
    if (const auto count=standalone_text_codepoint_length(forms)) {
        output << HostedPairs<PairAssemblySink>().emit_text_codepoint_length(*count);
        return;
    }
    if (const auto plan=standalone_unicode_conversion(forms)) {
        output << HostedPairs<PairAssemblySink>().emit_unicode_conversion(*plan);
        return;
    }
    if (const auto slice=standalone_text_slice(forms)) {
        output << HostedPairs<PairAssemblySink>().emit_text_slice(*slice);
        return;
    }
    if (const auto plan=standalone_unicode_literal(forms)) {
        output << HostedPairs<PairAssemblySink>().emit_unicode_literal(*plan);
        return;
    }
    if (const auto bytes=standalone_text_plus(forms)) {
        output << HostedPairs<PairAssemblySink>().emit_text_plus(*bytes);
        return;
    }
    if (const auto value=standalone_literal_array_size(forms)) {
        output << HostedPairs<PairAssemblySink>().emit_literal_array_size(*value);
        return;
    }
    if (const auto plan=standalone_sequence_projection(forms)) {
        output << HostedPairs<PairAssemblySink>().emit_sequence_projection(*plan);
        return;
    }
    if (const auto plan=standalone_circular(forms)) {
        output << HostedPairs<PairAssemblySink>().emit_literal_circular(*plan);
        return;
    }
    if (const auto plan=standalone_literal_tuple(forms)) {
        output << HostedPairs<PairAssemblySink>().emit_literal_tuple(*plan);
        return;
    }
    if (const auto plan=standalone_literal_deque(forms)) {
        output << HostedPairs<PairAssemblySink>().emit_literal_deque(*plan);
        return;
    }
    if (const auto plan=standalone_literal_queue(forms)) {
        output << HostedPairs<PairAssemblySink>().emit_literal_queue(*plan);
        return;
    }
    if (const auto plan=standalone_sorted_dictionary(forms)) {
        output << HostedPairs<PairAssemblySink>().emit_sorted_dictionary(*plan);
        return;
    }
    if (const auto plan=standalone_graph(forms)) {
        output << HostedPairs<PairAssemblySink>().emit_graph(*plan);
        return;
    }
    if (const auto plan=standalone_literal_stack(forms)) {
        output << HostedPairs<PairAssemblySink>().emit_literal_stack(*plan);
        return;
    }
    if (const auto plan=standalone_text_search(forms)) {
        output << HostedPairs<PairAssemblySink>().emit_text_search(*plan);
        return;
    }
    if (const auto value=standalone_literal_array_ref(forms)) {
        output << HostedPairs<PairAssemblySink>().emit_literal_array_ref(*value);
        return;
    }
    if (const auto value=standalone_literal_array_empty(forms)) {
        output << HostedPairs<PairAssemblySink>().emit_literal_array_empty(*value);
        return;
    }
    if (const auto plan=standalone_sequence_empty(forms)) {
        output << HostedPairs<PairAssemblySink>().emit_sequence_empty(*plan);
        return;
    }
    if (const auto plan=standalone_indexed_literal(forms)) {
        output << HostedPairs<PairAssemblySink>().emit_indexed_literal(*plan);
        return;
    }
    if (const auto plan=standalone_linear(forms)) {
        output << HostedPairs<PairAssemblySink>().emit_linear(*plan);
        return;
    }
    if (const auto plan=standalone_literal_dictionary(forms)) {
        output << HostedPairs<PairAssemblySink>().emit_literal_dictionary(*plan);
        return;
    }
    if (const auto plan=standalone_literal_doubly_list(forms)) {
        output << HostedPairs<PairAssemblySink>().emit_literal_doubly_list(*plan);
        return;
    }
    if (const auto plan=standalone_sorted_set(forms)) {
        output << HostedPairs<PairAssemblySink>().emit_sorted_set(*plan);
        return;
    }
    if (const auto plan=standalone_literal_heap(forms)) {
        output << HostedPairs<PairAssemblySink>().emit_literal_heap(*plan);
        return;
    }
    if (const auto plan=standalone_literal_trie(forms)) {
        output << HostedPairs<PairAssemblySink>().emit_literal_trie(*plan);
        return;
    }
    if (const auto plan=standalone_text_line(forms)) {
        output << HostedPairs<PairAssemblySink>().emit_text_line(*plan);
        return;
    }
    if (const auto plan=standalone_layout_scalar(forms)) {
        output << HostedPairs<PairAssemblySink>().emit_layout_scalar(*plan);
        return;
    }
    if (const auto plan=standalone_ordinary_set(forms)) {
        output << HostedPairs<PairAssemblySink>().emit_ordinary_set(*plan);
        return;
    }
    if (const auto plan=standalone_literal_array_list(forms)) {
        output << HostedPairs<PairAssemblySink>().emit_literal_array_list(*plan);
        return;
    }
    if (const auto plan=standalone_scoped_array_list(forms)) {
        output << HostedPairs<PairAssemblySink>().emit_scoped_array_list(*plan);
        return;
    }
    if (const auto plan=standalone_literal_sequence(forms)) {
        output << HostedPairs<PairAssemblySink>().emit_literal_sequence(*plan);
        return;
    }
    if (const auto plan=standalone_headless_canvas(forms)) {
        output << HostedPairs<PairAssemblySink>().emit_headless_canvas(*plan);
        return;
    }
    if (const auto plan=standalone_condition(forms)) {
        output << HostedPairs<PairAssemblySink>().emit_condition(*plan);
        return;
    }
    if (const auto plan=standalone_literal_shared_lazy_read(forms)) {
        output << HostedPairs<PairAssemblySink>().emit_literal_shared_lazy_read(*plan);
        return;
    }
    if (const auto plan=standalone_literal_meta(forms)) {
        output << HostedPairs<PairAssemblySink>().emit_literal_meta(*plan);
        return;
    }
    if (const auto value=standalone_literal_compile_time(forms)) {
        output << HostedPairs<PairAssemblySink>().emit_literal_compile_time(*value);
        return;
    }
    if (const auto plan=standalone_object_slot(forms)) {
        output << HostedPairs<PairAssemblySink>().emit_object_slot(*plan);
        return;
    }
    if (const auto plan=standalone_class(forms)) {
        output << HostedPairs<PairAssemblySink>().emit_class(*plan);
        return;
    }
    if (const auto plan=standalone_fresh_sync(forms)) {
        output << HostedPairs<PairAssemblySink>().emit_fresh_sync(*plan);
        return;
    }
    if (const auto plan=standalone_protected(forms)) {
        output << HostedPairs<PairAssemblySink>().emit_protected(*plan);
        return;
    }
    if (forms.size()==1 && forms.front()==Value(Symbol{"keep-original"})) {
        output << HostedPairs<PairAssemblySink>().emit_keep_original();
        return;
    }
    if (const auto plan=standalone_parallel_arithmetic(forms)) {
        output << HostedPairs<PairAssemblySink>().emit_parallel_arithmetic(*plan);
        return;
    }
    if (const auto plan=standalone_runtime_observation(forms)) {
        output << HostedPairs<PairAssemblySink>().emit_runtime_observation(*plan);
        return;
    }
    if (const auto plan=standalone_context_observation(forms)) {
        output << HostedPairs<PairAssemblySink>().emit_context_observation(*plan);
        return;
    }
    if (const auto plan=standalone_scoped_random(forms)) {
        output << HostedPairs<PairAssemblySink>().emit_scoped_random(*plan);
        return;
    }
    if (checked_native_module_request(value)) {
        output << HostedPairs<PairAssemblySink>().emit_native_module_call(value);
        return;
    }
    if (const auto* name=standalone_source_load(forms);name && !has_lexical_context(value)) {
        output << HostedPairs<PairAssemblySink>().emit_load_source(*name);
        return;
    }
    if (const auto plan=standalone_native_ir_projection(forms)) {
        output << HostedPairs<PairAssemblySink>().emit_native_ir_projection(*plan);
        return;
    }
    if (const auto plan=standalone_runtime_metadata(forms)) {
        output << HostedPairs<PairAssemblySink>().emit_runtime_metadata(*plan);
        return;
    }
    if (const auto plan=standalone_function_inspection(forms)) {
        output << HostedPairs<PairAssemblySink>().emit_function_inspection(*plan);
        return;
    }
    if (const auto plan=standalone_literal_eval_add(forms)) {
        output << HostedPairs<PairAssemblySink>().emit_literal_eval_add(*plan);
        return;
    }
    if (const auto plan=standalone_local_event(forms)) {
        output << HostedPairs<PairAssemblySink>().emit_local_event(*plan);
        return;
    }
    if (const auto plan=standalone_syntax_scope(forms)) {
        output << HostedPairs<PairAssemblySink>().emit_syntax_scope(*plan);
        return;
    }
    if (const auto plan=standalone_virtual_timer_callback(forms)) {
        output << HostedPairs<PairAssemblySink>().emit_virtual_timer_callback(*plan);
        return;
    }
    if (const auto origin=native_pair::literal_lazy_builder_ir(value)) {
        output << HostedPairs<PairAssemblySink>().emit_lazy_builder_origin(native_pair::literal_lazy_builder_ir_bytes(*origin));
        return;
    }
    if (const auto origin=native_pair::literal_phase_module_ir(value)) {
        output << HostedPairs<PairAssemblySink>().emit_phase_module_origin(native_pair::literal_phase_module_ir_bytes(*origin));
        return;
    }
    if (const auto origin=native_pair::literal_defsymbol_ir(value)) {
        output << HostedPairs<PairAssemblySink>().emit_defsymbol_origin(native_pair::literal_defsymbol_ir_bytes(*origin));
        return;
    }
    if (const auto origin=native_pair::literal_compiler_macro_ir(value)) {
        output << HostedPairs<PairAssemblySink>().emit_compiler_macro_origin(native_pair::literal_compiler_macro_ir_bytes(*origin));
        return;
    }
    if (const auto origin=native_pair::literal_setter_ir(value)) {
        output << HostedPairs<PairAssemblySink>().emit_setter_origin(native_pair::literal_setter_ir_bytes(*origin));
        return;
    }
    if (const auto origin=native_pair::literal_operative_ir(value)) {
        output << HostedPairs<PairAssemblySink>().emit_operative_origin(native_pair::literal_operative_ir_bytes(*origin));
        return;
    }
    if (const auto origin=native_pair::literal_reader_dispatch_ir(value)) {
        output << HostedPairs<PairAssemblySink>().emit_reader_dispatch_origin(native_pair::literal_reader_dispatch_ir_bytes(*origin));
        return;
    }
    if (const auto origin=native_pair::literal_handler_restart_ir(value)) {
        output << HostedPairs<PairAssemblySink>().emit_handler_restart_origin(native_pair::literal_handler_restart_ir_bytes(*origin));
        return;
    }
    if (const auto origin=native_pair::literal_syntax_quote_ir(value)) {
        output << HostedPairs<PairAssemblySink>().emit_syntax_quote_origin(native_pair::literal_syntax_quote_ir_bytes(*origin));
        return;
    }
    if (const auto origin=native_pair::literal_macroexpand_ir(value)) {
        output << HostedPairs<PairAssemblySink>().emit_macroexpand_origin(native_pair::literal_macroexpand_ir_bytes(*origin));
        return;
    }
    if (const auto plan=standalone_warning_signal(forms)) {
        output << HostedPairs<PairAssemblySink>().emit_warning_signal(*plan);
        return;
    }
    if (const auto origin=native_pair::literal_throw_catch_ir(value)) {
        output << HostedPairs<PairAssemblySink>().emit_throw_catch_origin(native_pair::literal_throw_catch_ir_bytes(*origin));
        return;
    }
    if (const auto origin=native_pair::literal_macro_inspect_ir(value)) {
        output << HostedPairs<PairAssemblySink>().emit_macro_inspect_origin(native_pair::literal_macro_inspect_ir_bytes(*origin));
        return;
    }
    if (const auto origin=native_pair::literal_active_macro_ir(value)) {
        output << HostedPairs<PairAssemblySink>().emit_active_macro_origin(native_pair::literal_active_macro_ir_bytes(*origin));
        return;
    }
    if (const auto origin=native_pair::literal_raw_macro_ir(value)) {
        output << HostedPairs<PairAssemblySink>().emit_raw_macro_origin(native_pair::literal_raw_macro_ir_bytes(*origin));
        return;
    }
    if (const auto origin=native_pair::literal_macro_add_ir(value)) {
        output << HostedPairs<PairAssemblySink>().emit_macro_add_origin(native_pair::literal_macro_add_ir_bytes(*origin));
        return;
    }
    if (const auto origin=native_pair::literal_variadic_macro_ir(value)) {
        output << HostedPairs<PairAssemblySink>().emit_variadic_macro(native_pair::literal_variadic_macro_payload(*origin));
        return;
    }
    if (const auto origin=native_pair::literal_restart_inspect_ir(value)) {
        output << HostedPairs<PairAssemblySink>().emit_restart_inspect_origin(native_pair::literal_restart_inspect_ir_bytes(*origin));
        return;
    }
    if (const auto origin=native_pair::literal_restart_transfer_ir(value)) {
        output << HostedPairs<PairAssemblySink>().emit_restart_transfer_origin(native_pair::literal_restart_transfer_ir_bytes(*origin));
        return;
    }
    if (const auto plan=standalone_forwarded_add(forms)) {
        output << HostedPairs<PairAssemblySink>().emit_forwarded_add(*plan);
        return;
    }
    if (const auto plan=standalone_quoted_i64<true>(forms)) {
        output << HostedPairs<PairAssemblySink>().emit_quoted_i64(*plan);
        return;
    }
    if (const auto plan=standalone_quoted_i64(forms)) {
        output << HostedPairs<PairAssemblySink>().emit_quoted_i64(*plan);
        return;
    }
    if (const auto plan=standalone_let_values(forms)) {
        output << HostedPairs<PairAssemblySink>().emit_let_values(*plan);
        return;
    }
    if (const auto call=standalone_function_call(forms)) {
        output << HostedPairs<PairAssemblySink>().emit_named_call(*call);
        return;
    }
    if (const auto definition=standalone_definition(forms)) {
        output << HostedPairs<PairAssemblySink>().emit_definition(*definition);
        return;
    }
    if (const auto assignment=standalone_assignment(forms)) {
        output << HostedPairs<PairAssemblySink>().emit_assignment(*assignment);
        return;
    }
    if (const auto values=standalone_quoted_append(forms)) {
        output << HostedPairs<PairAssemblySink>().emit_literal_list(*values,quoted_append_dependencies);
        return;
    }
    if (const auto values=standalone_quoted_reverse(forms)) {
        output << HostedPairs<PairAssemblySink>().emit_literal_list(*values,quoted_reverse_dependencies);
        return;
    }
    if (const auto values=standalone_literal_quasiquote(forms)) {
        output << HostedPairs<PairAssemblySink>().emit_literal_list(*values);
        return;
    }
    if (const auto elements=standalone_unquote(forms)) {
        output << HostedPairs<PairAssemblySink>().emit_unquote(elements->elements);
        return;
    }
    if (const auto elements=standalone_unquote(forms,true)) {
        output << HostedPairs<PairAssemblySink>().emit_splicing(*elements);
        return;
    }
    if (standalone_managed_atom(value) || standalone_hosted(forms)) {
        emit_managed_pair_ir(list(managed_pair_ir(value)),output);
        return;
    }
    if (const auto* body=hosted_assembly_body(forms)) {
        emit_managed_pair_ir(list(managed_pair_ir(*body,forms[1],forms[2],
                              forms.size()==5 ? forms[3] : Value(Symbol{":value"}))),output);
        return;
    }
    const auto* xs = &forms;
    const auto* head = xs && !xs->empty() ? std::get_if<Symbol>(&(*xs)[0].data) : nullptr;
    auto node = head && head->name() == "defn" ? lowerer.function(*xs) : lowerer.expression(value);
    emit_node(std::move(node), lowerer.arity(), output);
}
}

std::optional<lisp::List> lisp::checked_native_load_calls(const Value& source) {
    // Reuse the managed compiler's primitive classification. This admission
    // policy accepts only closed, i64, nonthrowing arithmetic trees. Actual
    // arithmetic lowering and execution stay in the normal native compiler.
    List calls;
    const auto inspect=[&](auto&& self,const Value& value,unsigned depth) -> bool {
        if (depth>24 || calls.size()>=128) return false;
        if (std::holds_alternative<std::int64_t>(value.data)) return true;
        if (!std::holds_alternative<Pair>(value.data) || !is_list(value)) return false;
        const auto form=list(value);
        if (!managed_arithmetic_call(form)) return false;
        const auto* op=pair_operation(form[0]);
        if (op->thunk==PairThunk::Divide || op->thunk==PairThunk::Remainder) return false;
        calls.push_back(value);
        return self(self,form[1],depth+1) && self(self,form[2],depth+1);
    };
    if (!inspect(inspect,source,0)) return std::nullopt;
    return calls;
}

namespace laxis::native {
PairProgram compile_owned_native_predicate(const lisp::Value& source) {
    if (!lisp::native_pair::literal_owned_native_predicate(source))
        throw lisp::Error("source is outside the owned native predicate subset");
    if (const auto nested=lisp::native_pair::literal_named_captured_call_factory(lisp::Nil{},source))
        return lisp::HostedPairs<PairMachineSink>::emit_owned_captured_callback(*nested);
    const auto lambda=lisp::list(source);
    if (lisp::native_pair::literal_owned_nullary_action(source))
        return lisp::HostedPairs<PairMachineSink>().emit(lisp::List{lisp::Symbol{"literal"},lambda[2]},0);
    return lisp::compile_managed_pair_program(lisp::List{
        lisp::Symbol{"defn"},lisp::Symbol{"%owned-predicate"},lambda[1],lambda[2]});
}
PairProgram compile_pair_program(const lisp::Value& source) {
#ifdef LAXIS_PORT_AOT
    using namespace lisp;
    // Keep the higher-order Studio predicate wrapper on the same guarded
    // owned lexical ABI as its verified sequence-all? dependency.
    static const Value project_all=read_one("(defn ps-all? (pred xs) (if (list? xs) (sequence-all? pred xs) false))");
    static const Value assembly_file=read_one("(defn assembly-file (path) (assembly-file-with-prelude path nil))");
    static const Value module_dependencies=read_one(R"LAXIS((defn ps-deps-in (path doc files)
  (let ((dependencies (ps-field doc 'dependencies nil)) (prefix (ps-owner-prefix path)))
    (append dependencies
      (if (eq? (car doc) 'project)
        (map (fn (name)
          (let ((path (text+ prefix (ps-module-relative-path name))))
            (let ((r (ps-read-in path files)))
              (list path (if (car r) (ps-field (at r 1) 'version "") "")))))
          (filter (fn (name) (not (member? (text+ prefix (ps-module-relative-path name)) (map car dependencies)))) (ps-field doc 'modules nil))) nil)))))LAXIS");
    static const Value project_plan=read_one(R"LAXIS((defn ps-plan (path)
  (let ((r (ps-visit-in path "" nil nil (host-files))))
    (if (car r)
      (let ((records (at r 1)))
        (let ((names (map (fn (x) (ps-field (at x 1) 'name "")) records)))
          (if (= (length names) (length (ps-unique names))) r (list false "Conflicting module/project names; choose one installed version per name")))) r))))LAXIS");
    static const Value build_prelude=read_one(R"LAXIS((defn ps-build-prelude (record stamps)
  (ps-unique (reduce append (map (fn (d) (at (car (filter (fn (s) (eq? (car s) (car d))) stamps)) 2)) (at record 3)) nil))))LAXIS");
    static const Value project_mode=read_one(R"LAXIS((defn ps-mode (doc) (let ((p (filter (fn (x) (eq? (car x) profile)) (ps-field doc 'profiles nil)))) (if (null? p) 'mixed (at (car p) 1)))))LAXIS");
    static const Value build_total=read_one("(defn kit-total (records) (length records))");
    static const Value named_sources=read_one("(defn ps-named-sources (paths) (map (fn (path) (list path (host-read path))) paths))");
    static const Value runtime_sources=read_one("(defn ps-runtime-sources (record) (filter (fn (p) (not (eq? p (ps-entry-path (car record) (at record 1))))) (at record 2)))");
    static const Value all_sources=read_one("(defn ps-all-sources (plan entry) (filter (fn (p) (not (eq? p entry))) (ps-unique (reduce append (map ps-runtime-sources plan) nil))))");
    static const Value test_prelude=read_one("(defn ps-test-prelude (plan) (ps-named-sources (ps-all-sources plan \"\")))");
    static const Value test_paths=read_one(R"LAXIS((defn ps-test-paths (manifest doc)
  (map (fn (p) (ps-test-path manifest p)) (ps-field doc 'tests nil))))LAXIS");
    static const Value test_result_lines=read_one(R"LAXIS((defn ps-test-result-lines (paths results)
  (apply text+ (map (fn (path result) (text+ (if (car result) "PASS " "FAIL ") path "\n" (at result 1) "\n")) paths results))))LAXIS");
    static const Value studio_build_project=read_one(R"LAXIS((defn build-project () (let ((result (agent-task project "build" "" (text+ profile)))) (set output (at result 1)) (car result))))LAXIS");
    static const Value studio_agent_manifest_task=read_one(R"LAXIS((defn agent-manifest-task (action target)
    (let ((root (if (eq? action "test-file") (ps-root) (if (eq? target "") (ps-root) (project-path target)))))
        (if (not (member? root (project-files))) (list false "FAIL Manifest not found in selected project")
            (if (member? action '("build" "rebuild"))
                (let ((ok (ps-build root (eq? action "rebuild")))) (list ok (text+ status "\n" output)))
                (let ((plan (ps-plan root)))
                    (if (car plan) (agent-test-record root (at plan 1) (if (eq? action "test-file") target "")) (list false (at plan 1)))))))))LAXIS");
    static const Value studio_agent_task_core=read_one(R"LAXIS((defn agent-task-core (name action target selected-profile)
    (if (not (member? selected-profile '("Debug" "Release"))) (list false "Invalid profile")
        (do (host-set-project name) (set project name) (set project-prefix (text+ "projects/" name "/"))
            (set profile (if (eq? selected-profile "Debug") 'Debug 'Release))
            (if (member? action '("build" "rebuild" "test" "test-file")) (agent-manifest-task action target)
                (if (member? action '("run" "run-mixed"))
                    (let ((path (project-path target)))
                        (if (member? path (project-files)) (let ((result (host-test (ps-named-sources (list path))))) (list (car result) (at result 1))) (list false "Source file not found")))
                    (list false "Unknown IDE task")))))))LAXIS");
    static const Value studio_agent_task=read_one(R"LAXIS((defn agent-task (name action target selected-profile)
  (if (not (host-project-name? name)) (list false "FAIL Select a named project")
  (if (not (member? selected-profile '("Debug" "Release"))) (list false "FAIL Invalid profile")
    (do (host-set-project name) (set project name) (set project-prefix (if (eq? name "") "" (text+ "projects/" name "/")))
      (set profile (read selected-profile))
      (if (eq? action "log")
        (if (member? (kit-report-path) (host-files)) (read (host-read (kit-report-path))) (list false "FAIL No previous task report"))
        (do (host-progress (kit-line "LIVE PHASE" (text+ action " [" selected-profile "]")))
        (let ((result (if (eq? action "clean") (kit-clean-task target)
                       (if (eq? action "build-file") (kit-file-task target)
                         (agent-task-core name action target selected-profile)))))
          (let ((report (list (car result) (text+ (kit-line "PHASE" (text+ action " [" selected-profile "]")) (at result 1) "\n" (kit-line (if (car result) "PASS" "FAIL") "TASK")))))
            (host-write (kit-report-path) (text+ report)) report)))))))))LAXIS");
    static const Value studio_wiki_entry=read_one(R"LAXIS((defn g-wiki (query)
    (%g-wiki-open-resolved query
        (if (eq? query "") '((text . "Search for a LAXIS symbol or feature."))
            (%wiki-result query)))))LAXIS");
    static const Value studio_wiki_resolved=read_one(R"LAXIS((defn %g-wiki-open-resolved (query result)
    (if (%g-wiki-open?)
            (if (eq? (car %g-wiki-current) query) unit
                (set %g-wiki-history (take 32 (cons %g-wiki-current %g-wiki-history))))
            unit)
        (set %g-wiki-current (list query result))
        (set %g-wiki-show-markup false)
    (%g-wiki-field result 'text)))LAXIS");
    static const Value studio_wiki_request=read_one(R"LAXIS((defn open-requested-wiki ()
    (let ((request (host-take-wiki-request)))
        (if (null? request) unit
            (if (= (length request) 3)
                (%g-wiki-open-resolved (car request) (read (at request 2)))
                (g-wiki (car request)))))))LAXIS");
    static const Value studio_run_one_test=read_one(R"LAXIS((defn run-one-test (path)
    (if (member? path (project-files))
        (let ((r (host-test (list (list path (host-read path))))))
            (set test-output (text+ (if (car r) "PASS " "FAIL ") path "\n" (at r 1))) (set panel "Tests") (set status (if (car r) "Test passed" "Test failed")))
        (set status "Test file not found"))))LAXIS");
    static const Value studio_export_files=read_one(R"LAXIS((defn export-files ()
    (if (text-prefix? build-entry "ide/studio") (map (fn (p) (list p (host-read p))) (filter (fn (p) (if (member? p '("ide/assistant-access.lisp" "ide/assistant-access.lxd")) false (not (text-prefix? p "build-cache/")))) (host-files)))
        (append (map (fn (p) (list p (host-read p))) (filter (fn (p) (text-prefix? p "src/lib/")) (host-files)))
            (map (fn (p) (list (host-relative p project-prefix) (host-read p))) (filter (fn (p) (text-prefix? p (project-path "src/"))) (project-files)))))))LAXIS");
    static const Value studio_request_build=read_one(R"LAXIS((defn request-build ()
    (if (not (host-package-id? package-suffix)) (set build-report "Invalid package suffix. Use six lowercase letters/digits, starting with a letter; not studio.")
        (if (not (member? build-entry (host-files))) (set build-report "Entry file not found.")
            (let ((source (host-read build-entry)))
                (let ((check (host-check-source source)))
                    (if (at check 0)
                        (do (set build-action (list "export-apk" package-suffix source (export-files))) (set build-report (text+ (at check 1) "; preparing signed APK")))
                        (set build-report (at check 1)))))))))LAXIS");
    static const Value studio_debug_break=read_one(R"LAXIS((defn debug-break (argument)
    (let ((n (host-debug-index argument)))
        (if (eq? n false) (set debug-log (text+ debug-log "\nInvalid breakpoint; enter a positive form number."))
            (if (member? n debug-breaks) (set debug-breaks (filter (fn (x) (not (= n x))) debug-breaks)) (set debug-breaks (append debug-breaks (list n))))))))LAXIS");
    static const Value studio_debug_watch=read_one(R"LAXIS((defn debug-watch (argument)
    (if (member? argument debug-watches) (set debug-watches (filter (fn (x) (not (eq? x argument))) debug-watches)) (set debug-watches (append debug-watches (list argument))))))LAXIS");
    static const Value studio_debug_report=read_one(R"LAXIS((defn debug-report ()
    (text+ "Top-level expression debugger\nNext: " (if debug-active (+ debug-index 1) "stopped") " / " (length debug-forms) "\nBreakpoints: " debug-breaks
        "\nWatches:\n" (reduce (fn (acc w) (text+ acc w " = " (at (host-debug-watch w) 1) "\n")) debug-watches "") "\n" debug-log)))LAXIS");
    static const Value studio_profile_report=read_one(R"LAXIS((defn profile-report ()
    (text+ "Elapsed evaluation time per top-level form (microseconds)\n" (reduce (fn (acc t) (text+ acc "#" (at t 0) ": " (at t 1) " us\n")) debug-timings "") "Total: " (reduce + (map (fn (t) (at t 1)) debug-timings) 0) " us")))LAXIS");
    static const Value studio_compile_buffer=read_one(R"LAXIS((defn bootstrap-compile-buffer (selection)
    (let ((parsed (host-compile-forms (if (eq? selection "") buffer selection))))
        (if (not (at parsed 0))
            (do (set panel "Problems") (set problems (at parsed 1)))
            (if (not (= (length (at parsed 1)) 1))
                (do (set panel "Problems") (set problems "Native compiler accepts exactly one expression or typed defn"))
                (let ((result (bootstrap-compile (read (car (at parsed 1))))))
                    (if (at result 0)
                        (do (set output (at result 2)) (set status "ARM64 assembly generated") (set panel "Output"))
                        (do (set problems (at result 1)) (set panel "Problems")))))))))LAXIS");
    static const auto studio_menu_handlers=std::array{
        read_one(R"LAXIS((defn file-button (p) (ui-selection-button -44 (file-name p) "open" p (eq? p active))))LAXIS"),
        read_one(R"LAXIS((defn command (title event arg) (button -100 "panel" title event arg)))LAXIS"),
        read_one(R"LAXIS((defn prompt-action (title hint event initial) (set build-action (ui-prompt title hint event initial))))LAXIS"),
        read_one(R"LAXIS((defn choose-action (title event choices) (set build-action (ui-choice title event choices))))LAXIS"),
        read_one(R"LAXIS((defn path-options (paths) (map (fn (p) (list (host-relative p project-prefix) p)) paths)))LAXIS"),
        read_one(R"LAXIS((defn choose-project ()
    (choose-action "Open workspace project" "switch-project" (map (fn (p) (let ((n (project-name-from-manifest p))) (list n n))) (project-manifests)))))LAXIS"),
        read_one(R"LAXIS((defn choose-file () (choose-action "Open workspace file" "open" (path-options (project-files)))))LAXIS"),
        read_one(R"LAXIS((defn choose-entry () (choose-action "Select APK entry file" "select-entry" (path-options (project-files)))))LAXIS"),
        read_one(R"LAXIS((defn choose-test () (choose-action "Select test file" "test-selected" (path-options (filter (fn (p) (text-prefix? p (project-path "tests/"))) (project-files))))))LAXIS"),
        read_one(R"LAXIS((defn choose-library () (choose-action "Select library to build" "build-selected" (path-options (filter (fn (p) (text-prefix? p (project-path "src/lib/"))) (project-files))))))LAXIS"),
    };
    static const auto studio_editor_actions=std::array{
        read_one(R"LAXIS((defn import-source (payload)
    (let ((sep (text-find payload "\n")))
        (if (< sep 1) (set status "Invalid import")
            (let ((name (text-slice payload 0 sep)) (source (text-slice payload (+ sep 1) (text-length payload))))
                (let ((path (project-path (text+ "src/" name))))
                    (if (not (eq? name (file-name name))) (set status "Invalid imported filename")
                        (if (member? path (host-files)) (set status (text+ "Import refused: file already exists: " path))
                            (do (host-write path source) (open-file path) (set status (text+ "Imported " path)))))))))))LAXIS"),
        read_one(R"LAXIS((defn run-selected-mode () (if (eq? execution-mode "Mixed") (run-mixed) (record-run buffer true))))LAXIS"),
        read_one(R"LAXIS((defn close-tab ()
    (if (> (length tabs) 1)
        (do (set tabs (filter (fn (p) (not (eq? p active))) tabs)) (open-file (car tabs)))
        (set status "Keep at least one editor tab open"))))LAXIS"),
    };
    static const Value studio_file_group=read_one(R"LAXIS((defn file-group (title prefix)
    (let ((paths (filter (fn (p) (text-prefix? p (project-path prefix))) (project-files))))
        (if (null? paths) nil (cons (label -28 "heading" title) (map file-button paths))))))LAXIS");
    static const Value studio_editor_record=read_one(R"LAXIS((defn editor-record (path before after)
    (if (not (eq? before after))
        (do (set editor-undo-list (editor-history-add editor-undo-list (list path before after)))
            (set editor-redo-list (filter (fn (r) (not (eq? (car r) path))) editor-redo-list))) unit)))LAXIS");
    static const auto studio_layout_tree_queries=std::array{
        read_one(R"LAXIS((defn ld-visual-sections (doc) (filter (fn (section) (not (eq? (car section) 'styles))) (cdr doc))))LAXIS"),
        read_one(R"LAXIS((defn ld-container? (n) (member? (car n) '(row col scroll hscroll))))LAXIS"),
        read_one(R"LAXIS((defn ld-children (n) (if (if (ld-container? n) true (eq? (car n) 'when)) (cdr (cdr n)) nil)))LAXIS"),
        read_one(R"LAXIS((defn ld-title (n path)
  (if (null? (cdr path)) (text+ (car path) " / " (car n))
    (if (eq? (car n) 'when) (text+ "when " (at n 1) " [" (ld-effective-size n) "]")
    (text+ (car n) " " (if (ld-container? n) "" (if (eq? (car n) 'button) (at n 3) (if (> (length n) 2) (text+ (at n 2)) ""))) " [" (at n 1) "]")))))LAXIS"),
        read_one(R"LAXIS((defn ld-find (doc p) (let ((matches (filter (fn (s) (eq? (car s) (car p))) (cdr doc)))) (if (null? matches) nil (ld-node-at (at (car matches) 1) (cdr p))))))LAXIS"),
        read_one(R"LAXIS((defn ld-parent (doc p) (if (null? (cdr p)) nil (ld-find doc (take (- (length p) 1) p)))))LAXIS"),
        read_one(R"LAXIS((defn ld-conditional-child? (doc p) (let ((parent (ld-parent doc p))) (if (null? parent) false (eq? (car parent) 'when)))))LAXIS"),
        read_one(R"LAXIS((defn ld-path? (p) (if (list? p) (if (null? p) false (if (member? (car p) (append (cons 'chat layout-keys) (append adaptive-keys layout-fragment-keys))) (sequence-all? (fn (i) (if (integer? i) (not (< i 2)) false)) (cdr p)) false)) false)))LAXIS"),
        read_one(R"LAXIS((defn ld-designer-controls (doc)
  (append '(("Appearance…" "layout-style-menu"))
    (if (null? (layout-variant-keys doc)) '(("Switch to adaptive default (back up both)" "layout-switch-adaptive")) nil))))LAXIS"),
        read_one(R"LAXIS((defn ld-collect-rows (n path depth movable rows)
  (array-list-add! rows (list (text+ path) (ld-title n path) depth (ld-container? n) movable (ld-effective-size n)))
  (ld-collect-row-children (ld-children n) path depth (not (eq? (car n) 'when)) 0 rows)))LAXIS"),
        read_one(R"LAXIS((defn ld-rows (n path depth movable)
  (let ((rows (array-list))) (ld-collect-rows n path depth movable rows) (array-list->list rows))))LAXIS"),
        read_one(R"LAXIS((defn ld-document-rows (doc)
  (let ((rows (array-list)))
    (map (fn (section) (ld-collect-rows (at section 1) (list (car section)) 0 false rows)) (ld-visual-sections doc))
    (array-list->list rows))))LAXIS"),
        read_one(R"LAXIS((defn ld-canvas (n path movable)
  (let ((children (ld-children n)))
    (list (text+ path) (ld-title n path) (text+ (car n)) (ld-effective-size n) (ld-container? n) movable
      (map (fn (child index) (ld-canvas child (append path (list (+ index 2))) (not (eq? (car n) 'when)))) children (range (length children)))))))LAXIS"),
        read_one(R"LAXIS((defn ld-designer ()
  (let ((r (layout-validate (host-read layout-path))))
    (if (car r) (let ((doc (at r 1)))
      (set build-action (list "layout-designer"
        (text+ (if (null? (layout-variant-keys doc)) (text+ layout-message " | Legacy draft: switch to adaptive default to edit its three variants") layout-message)
          " | Draft radii: " (layout-style-value doc 'button-radius) "/" (layout-style-value doc 'tab-radius) "/" (layout-style-value doc 'window-radius) " dp")
        (ld-document-rows doc) (map (fn (section) (ld-canvas (at section 1) (list (car section)) false)) (ld-visual-sections doc)) (ld-designer-controls doc))))
      (set layout-message (text+ "Designer cannot open invalid draft: " (at r 1)))))))LAXIS"),
        read_one(R"LAXIS((defn ld-indent (depth) (if (= depth 0) "" (text+ "  " (ld-indent (- depth 1))))))LAXIS"),
        read_one(R"LAXIS((defn ld-format-node (n depth)
  (if (null? (ld-children n)) (text+ n)
    (text+ "(" (car n) " " (at n 1) (apply text+ (cons "" (map (fn (child) (text+ "\n" (ld-indent (+ depth 1)) (ld-format-node child (+ depth 1)))) (ld-children n)))) ")"))))LAXIS"),
        read_one(R"LAXIS((defn ld-format (doc)
  (text+ "; Layout edited visually. Sizes: positive weights, negative dp.\n(lxd (kind layout) (name \"studio-layout\") (payload (layout" (apply text+ (cons "" (map (fn (s) (text+ "\n  (" (car s) "\n    " (if (eq? (car s) 'styles) (text+ (at s 1)) (ld-format-node (at s 1) 2)) ")")) (cdr doc)))) ")))\n")))LAXIS"),
        read_one(R"LAXIS((defn ld-store (doc)
  (let ((source (ld-format doc)))
    (let ((r (layout-validate source)))
      (if (car r) (do (host-write layout-path source) (if (eq? active layout-path) (set buffer source) unit) (layout-try false) true)
        (do (set layout-message (text+ "Move rejected: " (at r 1))) false))))))LAXIS"),
        read_one(R"LAXIS((defn ld-execute (edit doc)
  (let ((reason (ld-edit-error edit doc)))
    (if (null? reason) (ld-store (ld-transform-document edit doc)) (set layout-message reason)))))LAXIS"),
        read_one(R"LAXIS((defn ld-move (doc source target mode)
  (let ((element (if (ld-path? source) (ld-find doc source) nil)))
    (ld-execute (new LayoutMove source target mode element) doc))))LAXIS"),
        read_one(R"LAXIS((defn ld-resize (doc target size)
  (ld-execute (new LayoutResize target size) doc)))LAXIS"),
        read_one(R"LAXIS((defn ld-edit (event argument)
  (let ((draft (layout-validate (host-read layout-path))) (parsed (host-layout-read argument)))
    (if (if (car draft) (car parsed) false)
      (let ((args (at parsed 1)) (doc (at draft 1)))
        (if (list? args) (if (eq? event "layout-drag") (if (= (length args) 3) (ld-move doc (car args) (at args 1) (at args 2)) (set layout-message "Invalid drag request"))
          (if (= (length args) 2) (ld-resize doc (car args) (at args 1)) (set layout-message "Invalid resize request"))) (set layout-message "Invalid designer request")))
      (set layout-message "Invalid draft or designer request")))
  (ld-designer)))LAXIS"),
        read_one(R"LAXIS((defn layout-style-menu ()
  (let ((r (layout-validate (host-read layout-path))))
    (if (car r) (let ((doc (at r 1)))
      (choose-action "Appearance — edit layout draft" "layout-style-choice"
        (append (map (fn (entry) (list (text+ (car entry) ": " (layout-style-value doc (car entry))) (text+ (car entry)))) layout-style-default)
          '(("Modern preset" "modern") ("Classic preset" "classic") ("Soft preset" "soft") ("Apply draft" "apply") ("Back to designer" "designer")))))
      (set layout-message "Appearance unavailable: invalid draft")))))LAXIS"),
        read_one(R"LAXIS((defn layout-style-write (entries)
  (let ((r (layout-validate (host-read layout-path))))
    (if (if (car r) (layout-styles-valid? entries) false)
      (let ((doc (at r 1)))
        (ld-store (cons 'layout (cons (list 'styles entries) (ld-visual-sections doc)))))
      (set layout-message "Appearance rejected: invalid draft or value")))))LAXIS"),
        read_one(R"LAXIS((defn layout-style-current-entries ()
  (let ((r (layout-validate (host-read layout-path))))
    (if (car r) (map (fn (entry) (list (car entry) (layout-style-value (at r 1) (car entry)))) layout-style-default) nil))))LAXIS"),
        read_one(R"LAXIS((defn layout-style-choice (argument)
  (if (eq? argument "apply") (layout-try true)
    (if (eq? argument "designer") (ld-designer)
      (if (member? argument '("modern" "classic" "soft"))
        (do (layout-style-write (if (eq? argument "modern") layout-style-default
          (if (eq? argument "classic") '((button-radius 0) (tab-radius 0) (window-radius 0) (gap 0) (border 1) (accent 0) (underline 0))
            '((button-radius 20) (tab-radius 18) (window-radius 20) (gap 4) (border 0) (accent 0) (underline 1))))) (layout-style-menu))
        (let ((entry (car (filter (fn (x) (eq? (text+ (car x)) argument)) layout-style-limits))))
          (if (null? entry) unit (do (set layout-style-edit-key (car entry))
            (prompt-action (text+ (car entry)) (text+ "Integer 0–" (at entry 1)) "layout-style-value"
              (text+ (at (car (filter (fn (x) (eq? (car x) layout-style-edit-key)) (layout-style-current-entries))) 1)))))))))))LAXIS"),
        read_one(R"LAXIS((defn layout-style-change (argument)
  (let ((parsed (host-layout-read argument)))
    (if (car parsed)
      (let ((entry (list layout-style-edit-key (at parsed 1))))
        (if (layout-style-entry? entry)
          (do (layout-style-write (map (fn (x) (if (eq? (car x) layout-style-edit-key) entry x)) (layout-style-current-entries))) (layout-style-menu))
          (set layout-message "Appearance rejected: value outside allowed range")))
      (set layout-message "Appearance rejected: expected integer")))))LAXIS"),
    };
    static const auto studio_project_inventory=std::array{
        read_one(R"LAXIS((defn git-file-list ()
  (scroll -124 (if (null? (git-filtered-files))
    (list (label -36 "muted" "No changed files match this filter."))
    (map (fn (entry) (if (eq? (at entry 1) "")
      (label -36 "muted" (text+ (car entry) " · unsupported path"))
      (button -36 (if (eq? (at entry 1) git-file) "selected" "panel") (car entry) "git-file-selected" (at entry 1)))) (git-filtered-files))))))LAXIS"),
        read_one(R"LAXIS((defn git-mode-button (title mode)
  (button 1 (if (eq? git-diff-mode mode) "selected" "panel") title "git-diff-mode" mode)))LAXIS"),
        read_one(R"LAXIS((defn git-panel-body (size)
  (if git-conflict-active (git-conflict-view size)
  (if (not (eq? git-report-kind "")) (git-report-view size)
  (if (not git-change-view) (git-console size "diff" git-output)
    (col size (append
      (list (row -36 (list
        (button 1 "panel" (text+ "Files (" (length git-files) ") " (if git-files-visible "▾" "▸")) "git-files-toggle" "")
        (button 1 "panel" "Refresh" "git-diff-refresh" ""))))
      (append (if git-files-visible (append (if (eq? git-compare-kind "") (list (git-filter-controls)) nil) (list (git-file-list))) nil)
        (if (eq? git-file "") (list (git-console 1 "diff" git-output))
          (list (label -30 "heading" (git-file-diff-title))
            (if (eq? git-compare-kind "") (row -36 (list (git-mode-button "All" "combined") (git-mode-button "Staged" "staged") (git-mode-button "Unstaged" "unstaged"))) (label -36 "muted" (text+ git-compare-left " → " git-compare-right)))
            (row -36 (list
              (button 1 (if (eq? git-diff-style "unified") "selected" "panel") "Unified" "git-diff-style" "unified")
              (button 1 (if (eq? git-diff-style "split") "selected" "panel") "Side by side" "git-diff-style" "split")))
            (git-diff-view)))))))))))LAXIS"),
        read_one(R"LAXIS((defn git-entry-status (entry)
  (if (< (text-length (car entry)) 2) "" (text-slice (car entry) 0 2))))LAXIS"),
        read_one(R"LAXIS((defn git-conflict-status? (status)
  (member? status '("DD" "AU" "UD" "UA" "DU" "AA" "UU"))))LAXIS"),
        read_one(R"LAXIS((defn git-entry-matches-filter? (entry)
  (let ((status (git-entry-status entry)))
    (if (eq? git-file-filter "all") true
      (if (eq? git-file-filter "conflicted") (git-conflict-status? status)
        (if (eq? git-file-filter "untracked") (eq? status "??")
          (if (if (eq? status "??") true (git-conflict-status? status)) false
            (if (eq? git-file-filter "staged") (not (text-prefix? status " "))
              (if (eq? git-file-filter "unstaged") (not (text-suffix? status " ")) false)))))))))LAXIS"),
        read_one(R"LAXIS((defn git-filtered-files ()
  (if (eq? git-compare-kind "") (filter git-entry-matches-filter? git-files) git-files)))LAXIS"),
        read_one(R"LAXIS((defn git-filter-controls ()
  (hscroll -36 (map (fn (entry)
    (button -94 (if (eq? (at entry 1) git-file-filter) "selected" "panel") (car entry) "git-file-filter" (at entry 1)))
    '(("All" "all") ("Staged" "staged") ("Unstaged" "unstaged") ("Untracked" "untracked") ("Conflicted" "conflicted"))))))LAXIS"),
        read_one(R"LAXIS((defn git-join-lines (lines)
  (apply text+ (cons "" (map (fn (line) (text+ line "\n")) lines)))))LAXIS"),
        read_one(R"LAXIS((defn git-diff-palette (dark?)
  (if dark?
    "#86EFAC,#143322,#FCA5A5,#402025"
    "#166534,#DCFCE7,#991B1B,#FEE2E2")))LAXIS"),
        read_one(R"LAXIS((defn git-console (size role value)
  (node "console" size role value "" (git-diff-palette dark) nil)))LAXIS"),
        read_one(R"LAXIS((defn git-diff-console (size value)
  (git-console size "diff-content" value)))LAXIS"),
        read_one(R"LAXIS((defn git-split-view (lines)
  (let ((aligned (git-align-lines lines nil nil nil)))
    (node "row" 1 "paired-code" "" "" "" (list
      (col 1 (list (label -28 "heading" (if (eq? git-compare-kind "") (if (eq? git-diff-mode "unstaged") "Before · index" "Before · HEAD") (text+ "Before · " git-compare-left)))
        (git-diff-console 1 (git-join-lines (map car aligned)))))
      (col 1 (list (label -28 "heading" (if (eq? git-compare-kind "") (if (eq? git-diff-mode "staged") "After · index" "After · working tree") (text+ "After · " git-compare-right)))
        (git-diff-console 1 (git-join-lines (map (fn (pair) (at pair 1)) aligned))))))))))LAXIS"),
        read_one(R"LAXIS((defn git-diff-view ()
  (let ((lines (git-patch-lines git-patch)))
    (if (null? lines) (git-console 1 "diff" git-output)
      (if (eq? git-diff-style "split") (git-split-view lines)
        (git-diff-console 1 (git-join-lines lines)))))))LAXIS"),
        read_one(R"LAXIS((defn git-file-diff-title ()
  (if (eq? git-patch "") git-file
    (let ((lines (git-patch-lines git-patch)))
      (text+ git-file "  +" (length (filter (fn (line) (text-prefix? line "+")) lines)) "  -" (length (filter (fn (line) (text-prefix? line "-")) lines)))))))LAXIS"),
        read_one(R"LAXIS((defn git-patch-lines-step (lines inside result)
  (if (null? lines) (reverse result)
    (let ((line (car lines)))
      (if (text-prefix? line "diff --git ")
        (git-patch-lines-step (cdr lines) false result)
        (if (text-prefix? line "@@ ")
          (git-patch-lines-step (cdr lines) true result)
          (if (if inside (if (eq? line "") false (member? (text-slice line 0 1) '(" " "+" "-" "\\"))) false)
            (git-patch-lines-step (cdr lines) inside (cons line result))
            (git-patch-lines-step (cdr lines) inside result))))))))LAXIS"),
        read_one(R"LAXIS((defn git-patch-lines (value)
  (git-patch-lines-step (git-result-lines value) false nil)))LAXIS"),
        read_one(R"LAXIS((defn git-line-sign? (line sign) (text-prefix? line sign)))LAXIS"),
        read_one(R"LAXIS((defn git-pair-lines (removed added result)
  (if (if (null? removed) (null? added) false) result
    (git-pair-lines (if (null? removed) nil (cdr removed)) (if (null? added) nil (cdr added))
      (cons (list (if (null? removed) "" (car removed)) (if (null? added) "" (car added))) result)))))LAXIS"),
        read_one(R"LAXIS((defn git-align-lines (lines removed added result)
  (if (null? lines) (reverse (git-pair-lines (reverse removed) (reverse added) result))
    (let ((line (car lines)))
      (if (git-line-sign? line "-") (git-align-lines (cdr lines) (cons line removed) added result)
        (if (git-line-sign? line "+") (git-align-lines (cdr lines) removed (cons line added) result)
          (if (git-line-sign? line "\\")
            (git-align-lines (cdr lines) removed added result)
            (git-align-lines (cdr lines) nil nil
              (cons (list line line) (git-pair-lines (reverse removed) (reverse added) result))))))))))LAXIS"),
        read_one(R"LAXIS((defn git-index-diff (path)
  (text+ "git --literal-pathspecs diff " (git-diff-flags) " --cached -- " (git-shell-quote path))))LAXIS"),
        read_one(R"LAXIS((defn git-working-diff (path)
  (text+ "git --literal-pathspecs diff " (git-diff-flags) " -- " (git-shell-quote path))))LAXIS"),
        read_one(R"LAXIS((defn git-combined-diff (path)
  (text+ "if git rev-parse --verify HEAD >/dev/null 2>&1; then git --literal-pathspecs diff " (git-diff-flags) " HEAD -- " (git-shell-quote path)
    "; else git --literal-pathspecs diff " (git-diff-flags) " \"$(git hash-object -t tree /dev/null)\" -- " (git-shell-quote path) "; fi")))LAXIS"),
        read_one(R"LAXIS((defn git-diff-command (path)
  (let ((q (git-shell-quote path)))
    (if (eq? git-diff-mode "staged") (git-index-diff path)
      (text+ "if [ -f " q " ] && [ ! -L " q " ] && [ -n \"$(git --literal-pathspecs ls-files --others --exclude-standard -- " q ")\" ]; then "
        "if git diff --no-index --no-ext-diff --no-textconv --no-color --unified=1000000 -- /dev/null " q "; then :; else code=$?; [ \"$code\" -eq 1 ]; fi; else "
        (if (eq? git-diff-mode "unstaged") (git-working-diff path) (git-combined-diff path)) "; fi")))))LAXIS"),
        read_one(R"LAXIS((defn git-file-diff (path)
  (if (not (eq? git-compare-kind "")) (git-compare-path path)
  (if (git-valid-file? path)
    (do (set git-file path) (set git-change-view true) (set git-patch "")
      (git-read "file-diff" (git-diff-command path)))
    (set git-output "Use a repository-relative file path.")))))LAXIS"),
        read_one(R"LAXIS((defn git-history (ref)
  (if (if (member? ref '("all" "HEAD")) true (git-branch-ref? ref))
    (git-read "display" (text+ "git -c color.ui=false log --graph --decorate --format='%h%d %ad %an | %s' --date=short -n 100 " (if (eq? ref "all") "--all" (git-shell-quote ref)) " --"))
    (set git-output "Invalid Git branch selection."))))LAXIS"),
        read_one(R"LAXIS((defn git-history-menu ()
  (git-read "history-refs" "git -c color.ui=false for-each-ref --format='%(refname)' refs/heads refs/remotes")))LAXIS"),
        read_one(R"LAXIS((defn git-changes-menu ()
  (set git-compare-kind "")
  (set git-change-view true)
  (set git-files-visible true)
  (git-read "changed-files" "git -c color.ui=false -c core.quotepath=false status --porcelain=v1 --untracked-files=all --no-renames")))LAXIS"),
        read_one(R"LAXIS((defn git-branch-ref? (value)
  (if (text-prefix? value "refs/heads/") true (if (text-prefix? value "refs/remotes/") (not (text-suffix? value "/HEAD")) false))))LAXIS"),
        read_one(R"LAXIS((defn git-history-choices (value)
  (append '(("All branches — graph" "all") ("Current HEAD" "HEAD"))
    (map (fn (ref) (list (if (text-prefix? ref "refs/heads/") (text+ (text-slice ref 11 (text-length ref)) " (local)") (text+ (text-slice ref 13 (text-length ref)) " (remote-tracking)")) ref))
      (filter git-branch-ref? (git-result-lines value))))))LAXIS"),
        read_one(R"LAXIS((defn git-valid-file? (path)
  (if (eq? path "") false
    (if (text-prefix? path "/") false
      (if (if (text-contains? path "\n") true (text-contains? path "\r")) false
        (not (member? ".." (host-path-parts path))))))))LAXIS"),
        read_one(R"LAXIS((defn git-decode-quoted-path (value offset end result)
  (if (= offset end) result
    (let ((character (text-slice value offset (+ offset 1))))
      (if (eq? character "\\")
        (if (< (+ offset 1) end)
          (let ((next (text-slice value (+ offset 1) (+ offset 2))))
            (if (member? next '("\\" "\"")) (git-decode-quoted-path value (+ offset 2) end (text+ result next)) nil)) nil)
        (git-decode-quoted-path value (+ offset 1) end (text+ result character)))))))LAXIS"),
        read_one(R"LAXIS((defn git-decode-path (value)
  (if (text-prefix? value "\"")
    (if (if (> (text-length value) 1) (text-suffix? value "\"") false)
      (git-decode-quoted-path value 1 (- (text-length value) 1) "") nil)
    value)))LAXIS"),
        read_one(R"LAXIS((defn git-change-entry (line)
  (if (> (text-length line) 3)
    (if (if (eq? (text-slice line 2 3) " ")
          (if (text-contains? " MTADRCU?!" (text-slice line 0 1)) (text-contains? " MTADRCU?!" (text-slice line 1 2)) false) false)
      (let ((path (git-decode-path (text-slice line 3 (text-length line)))))
        (list line (if (host-text? path) (if (git-valid-file? path) path "") ""))) nil) nil)))LAXIS"),
        read_one(R"LAXIS((defn git-change-choices (value)
  (filter (fn (entry) (not (null? entry))) (map git-change-entry (git-result-lines value)))))LAXIS"),
        read_one(R"LAXIS((defn git-accept-root (root)
  (if (if (eq? git-target "") false (not (eq? git-target root))) (do (git-editor-reset) (git-admin-reset)) unit)
  (if (if (eq? git-target "") false (not (eq? git-target root)))
    (if (if git-diff-focused (not (null? git-deferred)) false)
      (set git-diff-tabs (filter (fn (tab) (eq? (car tab) git-diff-tab)) git-diff-tabs))
      (git-tabs-clear)) unit)
  (set git-target root) (set git-ready true) (set git-files nil) (set git-patch "")
  (if (if (null? git-deferred) true (not (member? (car git-deferred) '("file-diff" "compare-diff")))) (set git-file "") unit)
  (host-write git-target-path root)
  (let ((next git-deferred))
    (set git-deferred nil)
    (if (null? next) (git-read "display" (git-status-command)) (git-read (car next) (at next 1))))))LAXIS"),
        read_one(R"LAXIS((defn git-repository-choices (roots)
  (append (map (fn (path) (list path path)) roots)
    '(("Enter exact repository path…" "manual") ("Use terminal working directory" "terminal")))))LAXIS"),
        read_one(R"LAXIS((defn git-repository-result (kind value)
  (let ((roots (if (git-shell-ok? value) (git-roots value) nil)))
    (if (if (member? kind '("auto-repository" "selected-repository")) (= (length roots) 1) false)
      (git-accept-root (car roots))
      (do
        (if (null? roots) (set git-output (text+ value "\nNo repository resolved. Select an accessible checkout or grant shared-storage access. Android cannot read another app's private directory.")) unit)
        (choose-action "Select Git repository" "git-repo-choice" (git-repository-choices roots)))))))LAXIS"),
        read_one(R"LAXIS((defn git-command-trim-end (command end)
  (if (= end 0) ""
    (if (text-contains? " \t\r\n" (text-slice command (- end 1) end))
      (git-command-trim-end command (- end 1))
      (text-slice command 0 end)))))LAXIS"),
        read_one(R"LAXIS((defn git-command-terminate (command)
  (let ((trimmed (git-command-trim-end command (text-length command))))
    (if (text-suffix? trimmed ";") trimmed (text+ trimmed ";")))))LAXIS"),
        read_one(R"LAXIS((defn git-at-root (command)
  (let ((root (git-shell-quote git-target)))
    (text+ "(cd " root " && resolved=$(git rev-parse --show-toplevel) && { [ \"$resolved\" = " root " ] || { printf '%s\\n' 'Repository root changed. Select the repository again.' >&2; exit 1; }; } && { " (git-command-terminate command) " })"))))LAXIS"),
        read_one(R"LAXIS((defn git-read (kind command)
  (if git-ready (git-shell-run kind (git-at-root command))
    (do (set git-deferred (list kind command)) (git-discover false)))))LAXIS"),
        read_one(R"LAXIS((defn git-write (command)
  (if git-ready (git-shell-run "display" (git-at-root (text+ command " && " (git-status-command))))
    (set git-output "Select and verify a repository before modifying it."))))LAXIS"),
        read_one(R"LAXIS((defn git-probe (target)
  (if (member? target '("" ".")) "git rev-parse --show-toplevel"
    (text+ "git -C " (if (text-prefix? target "/") (git-shell-quote target) (text+ "\"$NATIVE_LISP_WORKSPACE\"/" (git-shell-quote target))) " rev-parse --show-toplevel"))))LAXIS"),
        read_one(R"LAXIS((defn git-scan (full)
  (text+ "find \"$NATIVE_LISP_WORKSPACE\" " (if full "/storage/emulated/0 " "/storage/emulated/0/Download /storage/emulated/0/Documents ")
    "-maxdepth 7 -name .git -print -prune 2>/dev/null | while IFS= read -r metadata; do root=$(git -C \"${metadata%/.git}\" rev-parse --show-toplevel 2>/dev/null) && printf 'LAXIS-REPO:%s\\n' \"$root\"; done")))LAXIS"),
        read_one(R"LAXIS((defn git-discover (full)
  (git-shell-run (if full "repositories" "auto-repository")
    (text+ "(git --version >/dev/null && { "
      (if full (text+ "root=$(git rev-parse --show-toplevel 2>/dev/null) && printf 'LAXIS-REPO:%s\\n' \"$root\"; " (git-scan true))
        (text+ "root=$(" (git-probe git-target) " 2>/dev/null) || root=$(git rev-parse --show-toplevel 2>/dev/null) || root=$(git -C \"$NATIVE_LISP_WORKSPACE\" rev-parse --show-toplevel 2>/dev/null) || root=; if [ -n \"$root\" ]; then printf 'LAXIS-REPO:%s\\n' \"$root\"; else " (git-scan false) "; fi"))
      "; })"))))LAXIS"),
        read_one(R"LAXIS((defn git-select-target (target)
  (git-shell-run "selected-repository"
    (text+ "(root=$(" (git-probe target) ") && printf 'LAXIS-REPO:%s\\n' \"$root\")"))))LAXIS"),
        read_one(R"LAXIS((defn git-roots (value)
  (ps-unique (map (fn (line) (text-slice line 11 (text-length line)))
    (filter (fn (line) (text-prefix? line "LAXIS-REPO:/")) (git-result-lines value))))))LAXIS"),
        read_one(R"LAXIS((defn git-lines (value)
  (let ((index (text-line-index value)))
    (map (fn (i) (text-line-at index (+ i 1))) (range (text-line-count index))))))LAXIS"),
        read_one(R"LAXIS((defn git-result-lines (value)
  (filter (fn (line) (if (eq? line "") false (not (text-prefix? line "[exit ")))) (cdr (git-lines value)))))LAXIS"),
        read_one(R"LAXIS((defn git-capped? (value)
  (text-contains? value "\n[output capped]\n[")))LAXIS"),
        read_one(R"LAXIS((defn git-shell-ok? (value)
  (if (text-suffix? value "[exit 0]") (not (git-capped? value)) false)))LAXIS"),
        read_one(R"LAXIS((defn git-shell-quote (value)
  (text+ "'" (reduce (fn (acc i) (let ((c (text-slice value i (+ i 1)))) (text+ acc (if (eq? c "'") "'\\''" c)))) (range (text-length value)) "") "'")))LAXIS"),
        read_one(R"LAXIS((defn ps-solution-projects ()
  (let ((r (ps-workspace-read))) (if (car r) (ps-field (at r 1) 'projects nil) nil))))LAXIS"),
        read_one(R"LAXIS((defn ps-modules-in (prefix files)
  (filter (fn (p) (if (text-prefix? p (text+ prefix "modules/")) (if (ps-module-name p) true false) false)) files)))LAXIS"),
        read_one(R"LAXIS((defn ps-modules (prefix) (ps-modules-in prefix (host-files))))LAXIS"),
        read_one(R"LAXIS((defn ps-add-dependency (owner target)
  (let ((a (ps-read owner)) (b (ps-read target)))
    (if (if (car a) (car b) false)
      (let ((doc (at a 1)) (deps (ps-field (at a 1) 'dependencies nil)) (name (ps-module-name target)))
        (let ((owned (if (eq? (car doc) 'project) (if name (text-prefix? target (text+ (ps-owner-prefix owner) "modules/")) false) false)))
          (let ((key (if owned 'modules 'dependencies)) (items (if owned (ps-field doc 'modules nil) deps)) (item (if owned name (list target (ps-field (at b 1) 'version "")))))
            (if (if owned (member? name items) (member? target (map car items))) (set status "Dependency already exists")
              (let ((next (cons (car doc) (map (fn (field) (if (eq? (car field) key) (list key (append items (list item))) field)) (cdr doc)))))
                (if (not (ps-valid-doc? next)) (set status "Invalid project manifest")
                  (let ((old (host-read owner)))
                    (host-write owner (ps-manifest-text next))
                    (let ((check (ps-plan owner)))
                      (if (car check) (do (if (eq? active owner) (set buffer (host-read owner)) unit) (set status "Dependency added")) (do (host-write owner old) (set status (at check 1))))))))))))
      (set status "Invalid dependency manifest")))))LAXIS"),
        read_one(R"LAXIS((defn ps-listed-sources (path doc)
  (if (eq? (ps-field doc 'sources nil) 'auto)
    (ps-listed-sources-in path doc (host-files))
    (ps-listed-sources-in path doc nil))))LAXIS"),
        read_one(R"LAXIS((defn ps-source-paths (path doc) (ps-source-paths-in path doc (host-files))))LAXIS"),
        read_one(R"LAXIS((defn ps-deps (path doc) (ps-deps-in path doc (host-files))))LAXIS"),
        read_one(R"LAXIS((defn ps-record (path doc) (ps-record-in path doc (host-files))))LAXIS"),
        read_one(R"LAXIS((defn ps-order-deps (deps trail done) (ps-order-deps-in deps trail done (host-files))))LAXIS"),
        read_one(R"LAXIS((defn ps-visit (path expected trail done) (ps-visit-in path expected trail done (host-files))))LAXIS"),
        read_one(R"LAXIS((defn chat-model-entry? (x)
  (if (list? x) (if (= (length x) 2) (sequence-all? host-text? x) false) false)))LAXIS"),
        read_one(R"LAXIS((defn chat-budget-detail-lines (usage)
    (let ((newline (text-find usage "\n")) (separator (text-find usage " | ")))
        (if (if (< newline 0) (< separator 0) false) (list (label -38 "muted" usage))
            (let ((use-newline (if (< newline 0) false (if (< separator 0) true (< newline separator)))))
                (let ((end (if use-newline newline separator)) (skip (if use-newline 1 3)))
                    (cons (label -38 "muted" (text-slice usage 0 end))
                        (chat-budget-detail-lines (text-slice usage (+ end skip) (text-length usage))))))))))LAXIS"),
        read_one(R"LAXIS((defn chat-budget-details ()
    (col -236 (list
        (row -36 (list (label 1 "muted" (if (= chat-token-budget 0) "Next task: Unlimited" (text+ "Next task: " chat-token-budget " tokens")))
            (button -90 "panel" "Budget…" "chat-budget" "")))
        (button -36 "panel" (text+ "Optimization: " chat-optimization-profile) "chat-optimization" "")
        (button -36 "panel" "Manage ChatGPT usage" "chat-manage-usage" "")
        (row -36 (list (button 1 "panel" "Goal" "chat-goal-view" "") (button 1 "panel" "Fork chat" "chat-fork" "")))
        (row -36 (list (button 1 "panel" "Diagnostics" "chat-diagnostics-view" "") (button 1 "panel" "Export archive" "chat-archive-export" "")))
        (scroll 1 (chat-budget-detail-lines chat-usage))))))LAXIS"),
        read_one(R"LAXIS((defn chat-body (size)
    (col size (append
        (list (label -40 "muted" (chat-text)) (chat-budget-summary))
        (if chat-budget-expanded (list (chat-budget-details)) nil)
        (list
            (chat-navigation)
            (node "chat-log" 1 "panel" "" "" "" (map chat-message-node (if (eq? chat-draft "") chat-history (append chat-history (list (list "assistant" chat-draft))))))
            (if (eq? chat-attachment-label "") (label -1 "muted" "")
                (row -32 (list (label 4 "muted" chat-attachment-label) (button 1 "panel" "Clear" "chat-attachments-clear" ""))))
            (row -38 (list (button 3 "panel" (text+ "@" chat-agent " ▾") "chat-agent-select" "") (button 2 "panel" "Agents / flow" "chat-agent-flow" "")))
            (if (null? chat-agent-proposal) (label -1 "muted" "") (button -38 "selected" (text+ "Review proposed #" (at chat-agent-proposal 1)) "chat-agent-review" ""))
            (chat-composer-row))))))LAXIS"),
        read_one(R"LAXIS((defn chat-flush (message)
    (chat-add "assistant" (if (eq? message "") chat-draft message)) (set chat-draft "")))LAXIS"),
        Value(original_studio_chat_observe()),
        read_one(R"LAXIS((defn chat-agent-local-command (route)
    (let ((kind (car route)) (id (at route 1)) (name (at route 2)) (instructions (at route 3)))
        (if (eq? kind "error") (chat-agent-config-result false name) unit)
        (if (eq? kind "define")
            (if (ag-command? (list name instructions))
                (chat-agent-save-report (ag-with-command chat-agents id name instructions) (text+ "Saved @" id " #" name))
                (chat-agent-config-result false "Use #define NAME instructions (name: ASCII letters/digits/_/-, instructions: up to 4000 bytes).")) unit)
        (if (eq? kind "remove")
            (if (null? (ag-command (ag-profile chat-agents id) name)) (chat-agent-config-result false "Command does not exist")
                (chat-agent-save-report (ag-without-command chat-agents id name) (text+ "Removed @" id " #" name))) unit)
        (if (eq? kind "commands")
            (chat-add "activity" (text+ "Commands for @" id ":\n" (reduce (fn (a c) (text+ a "\n#" (car c) " — " (at c 1))) (ag-commands (ag-profile chat-agents id)) "#define NAME instructions · #remove NAME"))) unit))))LAXIS"),
        read_one(R"LAXIS((defn chat-agent-update-field (index value)
    (let ((p (ag-profile chat-agents chat-agent-edit)))
        (if (null? p) false (chat-agent-save (ag-with-profile chat-agents
            (map (fn (i) (if (= i index) value (at p i))) (range (length p)))))))))LAXIS"),
        read_one(R"LAXIS((defn chat-agent-save-report (candidate message)
    (if (chat-agent-save candidate) (chat-agent-config-result true message) (chat-agent-config-result false chat-state))))LAXIS"),
        read_one(R"LAXIS((defn chat-add (role message)
    (if (eq? message "") unit
        (do (set chat-history (append chat-history (list (list role message))))
            (if (> (length chat-history) 120) (set chat-history (drop (- (length chat-history) 120) chat-history)) unit)))))LAXIS"),
        read_one(R"LAXIS((defn chat-access-document (projects)
    (list 'lxd (list 'kind 'assistant-access) (list 'name "assistant-access") (list 'payload projects))))LAXIS"),
        read_one(R"LAXIS((defn chat-save-access (mode)
    (let ((others (filter (fn (p) (not (eq? p project))) (chat-remembered))))
        (host-write chat-access-path (text+ (chat-access-document (if (eq? mode "remember") (cons project others) others))))
        (set chat-shell (not (eq? mode "read"))))))LAXIS"),
        read_one(R"LAXIS((defn ps-replace-field (doc key value)
  (cons (car doc) (map (fn (field) (if (eq? (car field) key) (list key value) field)) (cdr doc)))))LAXIS"),
        read_one(R"LAXIS((defn ps-set-field (owner key value)
  (let ((r (ps-read owner)))
    (if (car r)
      (let ((next (ps-replace-field (at r 1) key value)))
        (if (ps-valid-doc? next)
          (do (host-write owner (ps-manifest-text next)) (if (eq? active owner) (set buffer (host-read owner)) unit) (set status (text+ "Updated " key " in " owner)))
          (set status "Invalid property value"))) (set status (at r 1))))))LAXIS"),
        read_one(R"LAXIS((defn ps-profile-set (mode)
  (if (member? mode '("mixed" "interpreted"))
    (let ((r (ps-read property-owner)))
      (if (car r) (ps-set-field property-owner 'profiles
        (map (fn (p) (if (eq? (car p) property-key) (list property-key (read mode)) p)) (ps-field (at r 1) 'profiles nil))) unit)) unit)))LAXIS"),
        read_one(R"LAXIS((defn ps-update-pin (path remove)
  (let ((r (ps-read property-owner)))
    (if (car r)
      (let ((deps (ps-field (at r 1) 'dependencies nil)))
        (if (member? path (map car deps))
          (if remove (ps-set-field property-owner 'dependencies (filter (fn (d) (not (eq? (car d) path))) deps))
            (let ((target (ps-read path)))
              (if (car target) (ps-set-field property-owner 'dependencies (map (fn (d) (if (eq? (car d) path) (list path (ps-field (at target 1) 'version "")) d)) deps)) (set status (at target 1))))) unit)) unit))))LAXIS"),
        Value(original_studio_project_command()),
        Value(original_studio_agent_command()),
        laxis::native::artifact::original_studio_chat_command(),
        Value(original_studio_properties_command()),
        read_one(R"LAXIS((defn ps-build-solution ()
  (let ((r (ps-workspace-read)))
    (if (car r)
      (if (null? (ps-field (at r 1) 'projects nil))
        (set status "Workspace has no projects")
      (let ((plans (map ps-plan (ps-field (at r 1) 'projects nil))))
        (if (sequence-all? car plans)
          (let ((records (reduce (fn (acc p) (append acc (filter (fn (x) (not (member? (car x) (map car acc)))) (at p 1)))) plans nil)))
            (let ((result (ps-build-records records nil false (text+ (kit-line "PHASE" "WORKSPACE BUILD") (kit-progress 0 (length records))) 0 0)))
              (set output (text+ (at result 1) (kit-line (if (car result) "PASS" "FAIL") "WORKSPACE BUILD"))) (set status (if (car result) (text+ "Workspace built; processed " (at result 2) " sources; rebuilt " (at result 3)) "Workspace build failed")) (set panel "Output") (set bottom-visible true)))
          (set status (at (car (filter (fn (x) (not (car x))) plans)) 1))))) (set status (at r 1))))))LAXIS"),
        read_one(R"LAXIS((defn ps-project-apk ()
  (let ((r (ps-plan (ps-root))))
    (if (car r) (let ((entry (project-path (ps-field (at (car (reverse (at r 1))) 1) 'entry ""))))
      (if (member? entry (host-files)) (if (ps-build (ps-root) false) (do (set build-entry entry) (set panel "Build") (ps-export-app (at r 1) entry)) unit) (set status "Project entry missing"))) (set status (at r 1))))))LAXIS"),
        read_one(R"LAXIS((defn ps-test-plan (root)
  (let ((r (ps-plan root)))
    (if (car r)
      (let ((record (car (reverse (at r 1)))))
        (let ((paths (ps-test-paths root (at record 1))) (prelude (ps-test-prelude (at r 1))))
          (let ((results (map (fn (p) (if (member? p (host-files)) (host-test (append prelude (ps-named-sources (list p)))) (list false "Missing test" 0))) paths)))
            (set test-output (ps-test-result-lines paths results))
            (set status (text+ (length (filter car results)) "/" (length results) " configured tests passed")) (set panel "Tests") (set bottom-visible true))))
      (set status (at r 1))))))LAXIS"),
        read_one(R"LAXIS((defn ps-source-bundle (paths) (apply text+ (cons "" (map (fn (p) (text+ (host-read p) "\n")) paths)))))LAXIS"),
        read_one(R"LAXIS((defn ps-all-manifests () (append (ps-project-paths) (filter (fn (p) (if (ps-module-name p) true false)) (host-files)))))LAXIS"),
        read_one(R"LAXIS((defn ps-choose-dependency (owner event)
  (choose-action "Choose dependency (exact installed version)" event (map (fn (p) (list p p)) (filter (fn (p) (not (eq? p owner))) (ps-all-manifests))))))LAXIS"),
        read_one(R"LAXIS((defn ps-explorer (size)
  (scroll size (append (list (button -36 "panel" "Workspace setup" "file-command" "solution-setup")
    (button -36 "panel" (text+ "Project: " (if (eq? project "") "None" project)) "choose-project" "")
    (button -36 "panel" "Project commands…" "project-menu" "")
    (button -36 "panel" "Projects…" "choose-project" "")
    (button -36 "panel" (text+ "Profile: " profile) "choose-profile" "") (git-editor-watch-label))
    (ps-tree project-prefix (ps-visible-files) 0)))))LAXIS"),
        read_one(R"LAXIS((defn ps-indent (n) (if (= n 0) "" (text+ "  " (ps-indent (- n 1))))))LAXIS"),
        read_one(R"LAXIS((defn ps-children (prefix files)
  (ps-unique (map (fn (p) (car (host-path-parts (host-relative p prefix)))) files))))LAXIS"),
        read_one(R"LAXIS((defn ps-tree-entry (prefix name files depth)
  (let ((p (text+ prefix name)) (indent (ps-indent depth)))
    (if (member? p files)
      (list (button -38 (if (eq? active p) "selected" "panel") (text+ indent (git-explorer-indicator p) name) "open" p))
      (let ((folder (text+ p "/")))
        (let ((rel (host-relative folder project-prefix)))
          (append (list (button -38 "panel" (text+ indent (if (member? rel expanded-folders) "▾ " "▸ ") name) "tree-toggle" rel))
            (if (member? rel expanded-folders) (ps-tree folder files (+ depth 1)) nil))))))))LAXIS"),
        read_one(R"LAXIS((defn ps-tree (prefix files depth)
  (let ((children (filter (fn (p) (text-prefix? p prefix)) files)))
    (reduce append (map (fn (name) (ps-tree-entry prefix name children depth)) (ps-children prefix children)) nil))))LAXIS"),
        read_one(R"LAXIS((defn ps-import-plan (path)
  (let ((plan (ps-plan path))) (if (car plan)
    (list true (reduce append (map (fn (r) (at r 2)) (at plan 1)) nil)) plan))))LAXIS"),
    };
    static const Value studio_run_tests=read_one("(defn run-tests () (run-tests-mode false))");
    if (std::find(studio_project_inventory.begin(),studio_project_inventory.end(),source)!=studio_project_inventory.end() ||
        std::find(studio_layout_tree_queries.begin(),studio_layout_tree_queries.end(),source)!=studio_layout_tree_queries.end() ||
        source==studio_editor_record || source==studio_file_group || std::find(studio_editor_actions.begin(),studio_editor_actions.end(),source)!=studio_editor_actions.end() ||
        std::find(studio_menu_handlers.begin(),studio_menu_handlers.end(),source)!=studio_menu_handlers.end() ||
        source==studio_compile_buffer || source==studio_debug_break || source==studio_debug_watch || source==studio_debug_report || source==studio_profile_report ||
        source==studio_export_files || source==studio_request_build ||
        source==native_pair::original_studio_run_tests_definition() || source==studio_run_tests ||
        source==studio_wiki_entry || source==studio_wiki_resolved || source==studio_wiki_request ||
        source==studio_run_one_test || source==studio_build_project || source==studio_agent_manifest_task || source==studio_agent_task_core ||
        source==studio_agent_task || source==project_all || source==assembly_file || source==module_dependencies || source==project_plan ||
        source==build_prelude || source==project_mode || source==build_total || source==named_sources || source==runtime_sources || source==all_sources || source==test_prelude || source==test_paths || source==test_result_lines)
        return compile_ordinary_lexical_function(source);
    const auto forms=list(source);
    if (forms==studio_project_fields_definition() || forms==studio_outer_view_definition() ||
        forms==original_assistant_journal_state_definition() || source==native_pair::original_assistant_diagnostics())
        return compile_ordinary_lexical_function(source);
    if (forms.size()>=4 && forms[0]==Value(Symbol{"defn"}) && is_list(forms[2])) {
        const auto wide_text=[](auto&& self,const Value& expression,unsigned depth) -> bool {
            if (depth>=24 || !std::holds_alternative<Pair>(expression.data) || !is_list(expression)) return false;
            const auto part=list(expression);
            if (part.empty() || part.front()==Value(Symbol{"quote"})) return false;
            if (part.front()==Value(Symbol{"text+"}) &&
                native_pair::checked_wide_text_arity("text+",part.size()-1)) return true;
            return std::any_of(part.begin(),part.end(),[&](const auto& child) {
                return self(self,child,depth+1);
            });
        };
        if ((forms[1]==Value(Symbol{"agent-test-items"}) || forms[1]==Value(Symbol{"debug-continue"}) ||
             forms[1]==Value(Symbol{"ld-effective-size"}) || forms[1]==Value(Symbol{"ld-node-at"}) ||
             forms[1]==Value(Symbol{"ld-prefix?"}) || forms[1]==Value(Symbol{"ld-collect-row-children"})) &&
            native_pair::assistant_tail_sites(symbol(forms[1]),forms[2],std::span(forms).subspan(3))) {
            PairMachineSink emit;
            native_pair::LexicalControlSections sections;
            const auto checked=native_pair::scoped_recursive_control_plan(symbol(forms[1]),forms[2],
                std::span(forms).subspan(3),&emit,&sections);
            if (!checked) throw Error("cannot verify exact Studio tail frame");
            return finish_outlined_control(emit,*checked,sections);
        }
        if (list(forms[2]).size()>self_tail_max_arguments ||
            std::any_of(forms.begin()+3,forms.end(),[&](const auto& body) {return wide_text(wide_text,body,0);}))
            return compile_ordinary_lexical_function(source);
    }
#endif
    return lisp::compile_managed_pair_program(source);
}
PairProgram compile_isolated_self_tail(const lisp::Value& source) {
    // The isolated worker uses the managed self-tail frame, not the
    // ordinary lexical frame (whose slot and thunk layout differs).
    if (!lisp::has_lexical_context(source))
        if (const auto plan=lisp::named_managed_self_tail(lisp::list(source)))
            return lisp::HostedPairs<PairMachineSink>().emit_named_managed_tail(*plan);
    throw lisp::Error("unsupported managed self-tail program for an isolated worker");
}
PairProgram compile_ordinary_lexical_function(const lisp::Value& definition) {
    using namespace lisp;
    const auto parts=list(definition);
    if (parts.size()<4 || parts.front()!=Value(Symbol{"defn"}))
        throw Error("ordinary lexical compiler requires a named definition");
    PairMachineSink sink;
    native_pair::LexicalControlSections sections;
    const auto plan=native_pair::ordinary_lexical_control_plan(
        parts[2],std::span(parts).subspan(3),&sink,&sections);
    if (!plan) throw Error("unsupported ordinary lexical function");
    auto program=finish_outlined_control(sink,*plan,sections);
    program.ordinary_lexical_entry=true;
    return program;
}
std::optional<PairProgram> compile_closed_pair_expression(const lisp::Value& source) {
    using namespace lisp;
    const auto* pair=std::get_if<Pair>(&source.data);
    if (has_lexical_context(source)) return {};
    if (!pair) {
        if (!standalone_managed_atom(source) && !std::holds_alternative<bool>(source.data) &&
            !std::holds_alternative<std::int64_t>(source.data) && !std::holds_alternative<double>(source.data) &&
            !std::holds_alternative<Text>(source.data)) return {};
        laxis::native::PairMachineSink sink;
        native_pair::LexicalControlSections sections;
        if (const auto plan=native_pair::ordinary_lexical_control_plan(
                Nil{},std::span<const Value>(&source,1),&sink,&sections)) {
            auto program=finish_outlined_control(sink,*plan,sections);
            program.ordinary_lexical_entry=true;
            return program;
        }
        return {};
    }
    if (!is_list(source)) return {};
    if (checked_native_module_request(source))
        return HostedPairs<PairMachineSink>().emit_native_module_call(source);
    using Phase=SavedPhase;
    const auto emit_phase=[](Phase operation,std::string_view bytes) {
        PairMachineSink sink;
        sink.saved_phase(operation,bytes,0);
        return sink.finish(1,0,0,0);
    };
    if (const auto* name=standalone_source_load(list(source)))
        return emit_phase(Phase::LoadSource,*name->storage);
    if (const auto value=standalone_literal_compile_time(list(source)))
        return emit_phase(Phase::CompileTime,repr(*value));
    if (const auto plan=standalone_literal_sequence(list(source));plan
        && plan->call==native_pair::LiteralSequenceCall::ForList)
        return emit_phase(Phase::ForListIdentity,repr(plan->values));
    if (const auto plan=standalone_warning_signal(list(source)))
        return emit_phase(Phase::WarningSignal,repr(List{plan->message,plan->tail}));
    if (const auto plan=standalone_syntax_scope(list(source)))
        return emit_phase(Phase::SyntaxScope,repr(List{plan->datum,plan->body}));
    if (const auto plan=standalone_function_inspection(list(source));plan
        && plan->operation==native_pair::LiteralFunctionInspection::IdentityKind)
        return emit_phase(Phase::IdentityFunctionKind,plan->parameter);
    const auto phase_with_child=[&](Phase operation,std::string origin,const Value& child) {
        const auto artifact=laxis::native::make_pair_file_artifact(repr(child));
        if (origin.size()>4096 || artifact.size()>4096) throw Error("saved native phase child limit");
        std::string payload;
        payload.push_back(static_cast<char>(origin.size()&255));
        payload.push_back(static_cast<char>(origin.size()>>8));
        payload+=origin;
        payload.append(reinterpret_cast<const char*>(artifact.data()),artifact.size());
        return emit_phase(operation,payload);
    };
    if (const auto origin=native_pair::literal_lazy_builder_ir(source)) {
        auto bytes=native_pair::literal_lazy_builder_ir_bytes(*origin);
        const auto forms=list(native_pair::materialize_literal_lazy_builder_form(bytes));
        const auto definition=list(list(forms[1]).front());
        const auto make=list(definition[1]);
        const auto fn=list(make[2]);
        return phase_with_child(Phase::LazyBuilder,std::move(bytes),
            List{Symbol{"defn"},Symbol{"%owned-lazy-transform"},fn[1],fn[2]});
    }
    if (const auto origin=native_pair::literal_phase_module_ir(source)) {
        auto bytes=native_pair::literal_phase_module_ir_bytes(*origin);
        const auto forms=list(native_pair::materialize_literal_phase_module_form(bytes));
        const auto runtime=list(list(forms[1])[3]);
        return phase_with_child(Phase::PhaseModule,std::move(bytes),runtime[2]);
    }
    if (const auto origin=native_pair::literal_defsymbol_ir(source))
        return emit_phase(Phase::Defsymbol,native_pair::literal_defsymbol_ir_bytes(*origin));
    if (const auto origin=native_pair::literal_compiler_macro_ir(source))
        return emit_phase(Phase::CompilerMacro,native_pair::literal_compiler_macro_ir_bytes(*origin));
    if (const auto origin=native_pair::literal_setter_ir(source))
        return emit_phase(Phase::Setter,native_pair::literal_setter_ir_bytes(*origin));
    if (const auto origin=native_pair::literal_operative_ir(source))
        return emit_phase(Phase::Operative,native_pair::literal_operative_ir_bytes(*origin));
    if (const auto origin=native_pair::literal_reader_dispatch_ir(source))
        return emit_phase(Phase::Reader,native_pair::literal_reader_dispatch_ir_bytes(*origin));
    if (const auto origin=native_pair::literal_handler_restart_ir(source))
        return emit_phase(Phase::HandlerRestart,native_pair::literal_handler_restart_ir_bytes(*origin));
    if (const auto origin=native_pair::literal_syntax_quote_ir(source))
        return emit_phase(Phase::SyntaxQuote,native_pair::literal_syntax_quote_ir_bytes(*origin));
    if (const auto origin=native_pair::literal_macroexpand_ir(source))
        return emit_phase(Phase::InertMacroexpand,native_pair::literal_macroexpand_ir_bytes(*origin));
    if (const auto origin=native_pair::literal_throw_catch_ir(source))
        return emit_phase(Phase::ThrowCatch,native_pair::literal_throw_catch_ir_bytes(*origin));
    if (const auto origin=native_pair::literal_macro_inspect_ir(source))
        return emit_phase(Phase::MacroInspect,native_pair::literal_macro_inspect_ir_bytes(*origin));
    if (const auto origin=native_pair::literal_active_macro_ir(source))
        return emit_phase(Phase::ActiveMacro,native_pair::literal_active_macro_ir_bytes(*origin));
    if (const auto origin=native_pair::literal_raw_macro_ir(source))
        return emit_phase(Phase::RawMacro,native_pair::literal_raw_macro_ir_bytes(*origin));
    if (const auto origin=native_pair::literal_macro_add_ir(source))
        return emit_phase(Phase::MacroAdd,native_pair::literal_macro_add_ir_bytes(*origin));
    if (const auto origin=native_pair::literal_variadic_macro_ir(source))
        return emit_phase(Phase::VariadicMacro,native_pair::literal_variadic_macro_payload(*origin).bytes);
    if (const auto origin=native_pair::literal_restart_inspect_ir(source))
        return emit_phase(Phase::RestartInspect,native_pair::literal_restart_inspect_ir_bytes(*origin));
    if (const auto origin=native_pair::literal_restart_transfer_ir(source))
        return emit_phase(Phase::RestartTransfer,native_pair::literal_restart_transfer_ir_bytes(*origin));
    if (const auto wiki=native_pair::bundled_wiki_call(source)) {
        const auto tree=named_verified_import_tree({},Nil{},wiki->expression);
        if (!tree || tree->arity || tree->sites.size()!=1) return {};
        return HostedPairs<PairMachineSink>().emit(wiki->text_predicate
            ? Value(List{Symbol{"string?"},tree->body}) : tree->body,0);
    }
    if (!standalone_literal_eval_add(list(source)) && standalone_callable_name((*pair)->head) &&
        !native_pair::checked_closed_core(symbol((*pair)->head),list(source).size()-1) &&
        !native_pair::checked_closed_bundle(symbol((*pair)->head))) {
        const auto call=list(source);
        const auto bundled=lisp::native_pair::bundled_force_expression(source);
        const bool simple=call.size()>=2 && call.size()<=9 &&
            std::all_of(call.begin()+1,call.end(),[](const Value& arg) {
                return std::holds_alternative<Nil>(arg.data) ||
                       std::holds_alternative<bool>(arg.data) ||
                       std::holds_alternative<std::int64_t>(arg.data) ||
                       std::holds_alternative<double>(arg.data);
            });
        if (bundled || native_pair::closed_literal_quote_call(source) || simple) {
            const auto tree=named_verified_import_tree({},Nil{},source);
            if (tree && !tree->arity && tree->sites.size()==(bundled ? 2u : 1u))
                return HostedPairs<PairMachineSink>().emit(tree->body,0);
        }
    }
    const auto items=list(source);
    if (items.empty()) return {};
    // Names reserved for declarations remain module records, not expressions.
    if (const auto* head=std::get_if<Symbol>(&items.front().data);head &&
        (head->name().starts_with("def") || head->name()=="load" || head->name()=="fn")) return {};
    laxis::native::PairMachineSink sink;
    native_pair::LexicalControlSections sections;
    if (const auto plan=native_pair::ordinary_lexical_control_plan(
            Nil{},std::span<const Value>(&source,1),&sink,&sections)) {
        auto program=finish_outlined_control(sink,*plan,sections);
        program.ordinary_lexical_entry=true;
        return program;
    }
    return {};
}
}

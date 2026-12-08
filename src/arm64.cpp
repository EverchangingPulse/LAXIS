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
    if (n.op == Op::If && n.children[0].type == Type::I64) return std
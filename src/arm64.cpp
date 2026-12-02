#include "lisp.hpp"
#include <sstream>

namespace lisp {
namespace {
enum class Type { I64, Bool };
enum class Op { Constant, Argument, Add, Sub, Mul, Less, Greater, Equal, If, TailCall };
struct Node {
    Op op;
    Type type;
    std::int64_t value = 0;
    std::vector<Node> children;
};
Type parse_type(const Value& value) {
    const auto& name = symbol(value);
    if (name == ":i64") return Type::I64;
    if (name == ":bool") return Type::Bool;
    throw Error("unsupported native type: " + name);
}
class Lowerer {
    std::unordered_map<std::string, Node> arguments_;
    std::string function_name_;
    std::vector<Type> parameter_types_;
    Type return_type_ = Type::I64;
public:
    Node expression(const Value& value, bool tail = false) const {
        if (auto n = std::get_if<std::int64_t>(&value.data)) return {Op::Constant, Type::I64, *n, {}};
        if (auto b = std::get_if<bool>(&value.data)) return {Op::Constant, Type::Bool, *b, {}};
        if (auto s = std::get_if<Symbol>(&value.data)) {
            if (auto it = arguments_.find(s->name()); it != arguments_.end()) return it->second;
            throw Error("unbound native symbol: " + s->name());
        }
        const auto& xs = list(value);
        if (xs.empty()) throw Error("empty native expression");
        const auto& op = symbol(xs[0]);
        if (op == "cond") {
            if (xs.size() < 2) throw Error("native cond requires a final else clause");
            auto final = list(xs.back());
            if (final.size() != 2 || !std::holds_alternative<Symbol>(final[0].data) || symbol(final[0]) != "else")
                throw Error("native cond requires a final else clause with one expression");
            auto result = expression(final[1], tail);
            for (std::size_t i = xs.size() - 1; i > 1; --i) {
                auto clause = list(xs[i - 1]);
                if (clause.size() != 2) throw Error("native cond requires one expression per clause");
                if (std::holds_alternative<Symbol>(clause[0].data) && symbol(clause[0]) == "else")
                    throw Error("cond else must be the final clause");
                auto test = std::holds_alternative<Nil>(clause[0].data) ? Node{Op::Constant, Type::Bool, 0, {}} : expression(clause[0]);
                auto branch = expression(clause[1], tail);
                if (branch.type != result.type) throw Error("native conditional type mismatch");
                auto type = result.type;
                result = Node{Op::If, type, 0, {std::move(test), std::move(branch), std::move(result)}};
            }
            return result;
        }
        if (op == "if") {
            if (xs.size() != 4) throw Error("invalid native conditional");
            auto c = std::holds_alternative<Nil>(xs[1].data) ? Node{Op::Constant, Type::Bool, 0, {}} : expression(xs[1]);
            auto a = expression(xs[2], tail); auto b = expression(xs[3], tail);
            if (a.type != b.type) throw Error("native conditional type mismatch");
            return {Op::If, a.type, 0, {std::move(c), std::move(a), std::move(b)}};
        }
        if (!function_name_.empty() && op == function_name_) {
            if (arguments_.contains(op)) throw Error("native parameter shadows function name");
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
        if (xs.size() != 3) throw Error("native backend requires binary expressions");
        auto a = expression(xs[1]); auto b = expression(xs[2]);
        if (a.type != b.type || (op != "=" && a.type != Type::I64)) throw Error("native operand type mismatch");
        Op code; Type type = Type::I64;
        if (op == "+") code = Op::Add;
        else if (op == "-") code = Op::Sub;
        else if (op == "*") code = Op::Mul;
        else if (op == "<") { code = Op::Less; type = Type::Bool; }
        else if (op == ">") { code = Op::Greater; type = Type::Bool; }
        else if (op == "=") { code = Op::Equal; type = Type::Bool; }
        else throw Error("unsupported native operation: " + op);
        return {code, type, 0, {std::move(a), std::move(b)}};
    }
    Node function(const List& xs) {
        if (xs.size() != 5) throw Error("native defn requires typed parameters, return type and one expression");
        function_name_ = symbol(xs[1]);
        for (const auto* reserved : {"+", "-", "*", "/", "<", ">", "=", "if", "cond", "do", "quote", "def", "set", "fn", "defn", "let", "loop", "let-values", "parallel"}) {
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
        auto result = expression(xs[4], true);
        if (result.type != return_type_) throw Error("native return type mismatch");
        return result;
    }
    std::size_t arity() const { return arguments_.size(); }
};
Node optimize(Node n) {
    for (auto& child : n.children) child = optimize(std::move(child));
    if (n.op == Op::If && n.children[0].type == Type::I64) return std::move(n.children[1]);
    if (n.op == Op::If && n.children[0].op == Op::Constant) return std::move(n.children[n.children[0].value ? 1 : 2]);
    if (n.op == Op::TailCall || n.children.size() != 2) return n;
    auto& a = n.children[0]; auto& b = n.children[1];
    if (a.op == Op::Constant && b.op == Op::Constant) {
        std::int64_t result;
        switch (n.op) {
            case Op::Add: result = add(a.value,b.value); break;
            case Op::Sub: result = sub(a.value,b.value); break;
            case Op::Mul: result = mul(a.value,b.value); break;
            case Op::Less: result = a.value < b.value; break;
            case Op::Greater: result = a.value > b.value; break;
            case Op::Equal: result = a.value == b.value; break;
            default: return n;
        }
        return {Op::Constant,n.type,result,{}};
    }
    if (n.op == Op::Add && b.op == Op::Constant && b.value == 0) return std::move(a);
    if (n.op == Op::Sub && b.op == Op::Constant && b.value == 0) return std::move(a);
    if (n.op == Op::Mul && b.op == Op::Constant && b.value == 1) return std::move(a);
    return n;
}
class Arm64Emitter {
    std::ostream& out_;
    unsigned label_ = 0;
    void constant(std::int64_t n) {
        auto bits = static_cast<std::uint64_t>(n);
        out_ << "    movz x0, #" << (bits & 65535) << '\n';
        for (unsigned shift = 16; shift < 64; shift += 16) {
            auto part = (bits >> shift) & 65535;
            if (part) out_ << "    movk x0, #" << part << ", lsl #" << shift << '\n';
        }
    }
    void binary(Op op, const std::string& a, const std::string& b) {
        if (op == Op::Add || op == Op::Sub || op == Op::Mul) {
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
        if (n.children.size() <= 7) {
            for (std::size_t i = 0; i < n.children.size(); ++i) {
                expression(n.children[i]);
                out_ << "    mov x" << i + 2 << ", x0\n";
            }
            for (std::size_t i = 0; i < n.children.size(); ++i) out_ << "    mov x" << i + 9 << ", x" << i + 2 << '\n';
        } else {
            for (const auto& arg : n.children) {
                expression(arg);
                out_ << "    str x0, [sp, #-16]!\n";
            }
            for (auto i = n.children.size(); i > 0; --i) out_ << "    ldr x" << i + 8 << ", [sp], #16\n";
        }
        out_ << "    b .Ltail_entry\n";
    }
    void expression(const Node& n) {
        if (n.op == Op::TailCall) { tail_call(n); return; }
        if (n.op == Op::Constant) { constant(n.value); return; }
        if (n.op == Op::Argument) { out_ << "    mov x0, x" << n.value + 9 << '\n'; return; }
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
        const auto& rhs = n.children[1];
        if (rhs.op == Op::Constant && rhs.value >= 0 && rhs.value <= 4095 && n.op != Op::Mul) {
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
        expression(n.children[0]);
        out_ << "    str x0, [sp, #-16]!\n";
        expression(n.children[1]);
        out_ << "    ldr x1, [sp], #16\n";
        binary(n.op, "x1", "x0");
    }
public:
    explicit Arm64Emitter(std::ostream& out) : out_(out) {}
    void emit(const Node& n, std::size_t arity) {
        if (n.op != Op::If && n.op != Op::TailCall && n.children.size() == 2 && n.children[0].op == Op::Argument && n.children[1].op == Op::Argument) {
            binary(n.op, "x" + std::to_string(n.children[0].value), "x" + std::to_string(n.children[1].value));
            return;
        }
        for (std::size_t i = 0; i < arity; ++i) out_ << "    mov x" << i + 9 << ", x" << i << '\n';
        if (has_tail_call(n)) out_ << ".Ltail_entry:\n";
        expression(n);
    }
};
const char* op_name(Op op) {
    switch(op) {
        case Op::Constant:return "constant";case Op::Argument:return "argument";
        case Op::Add:return "+";case Op::Sub:return "-";case Op::Mul:return "*";
        case Op::Less:return "<";case Op::Greater:return ">";case Op::Equal:return "=";
        case Op::If:return "if";case Op::TailCall:return "tail-call";
    }
    throw Error("unknown native IR operation");
}
Value type_value(Type type){return Symbol{type==Type::I64?":i64":":bool"};}
Value encode_node(const Node& node) {
    List children;for(auto& child:node.children)children.push_back(encode_node(child));
    return List{Symbol{op_name(node.op)},type_value(node.type),node.value,children};
}
Value ir_expression(const Value& value,const List& params,const Value& name,unsigned depth) {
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
    if(payload!=0)throw Error("invalid native IR payload");
    if(op!="tail-call" && op!="if" && op!="+" && op!="-" && op!="*" && op!="<" && op!=">" && op!="=")throw Error("invalid native IR operation");
    if(op=="tail-call" && std::holds_alternative<Nil>(name.data))throw Error("tail call requires function");
    List expression{op=="tail-call"?name:fields[0]};
    for(auto& child:children)expression.push_back(ir_expression(child,params,name,depth+1));
    return expression;
}

}
Value native_ir(const Value& value) {
    if(has_lexical_context(value))throw Error("contextual syntax is not yet supported by native IR");
    Lowerer lowerer;
    auto forms=std::holds_alternative<Pair>(value.data)?list(value):List{};
    auto head=forms.empty()?nullptr:std::get_if<Symbol>(&forms[0].data);
    if(head && head->name()=="defn") {
        auto node=lowerer.function(forms);return List{Symbol{"native-ir-v1"},forms[1],forms[2],forms[3],encode_node(node)};
    }
    auto node=lowerer.expression(value);return List{Symbol{"native-ir-v1"},Nil{},Nil{},type_value(node.type),encode_node(node)};
}
void emit_arm64_ir(const Value& ir,std::ostream& output) {
    auto fields=list(ir);if(fields.size()!=5 || symbol(fields[0])!="native-ir-v1")throw Error("invalid native IR header");
    auto params=list(fields[2]);auto expression=ir_expression(fields[4],params,fields[1],0);
    Value source=expression;
    if(!std::holds_alternative<Nil>(fields[1].data))source=List{Symbol{"defn"},fields[1],fields[2],fields[3],expression};
    else if(!params.empty())throw Error("native expression IR cannot have parameters");
    if(!(native_ir(source)==ir))throw Error("native IR type or structure mismatch");
    emit_arm64(source,output);
}
void emit_arm64(const Value& value, std::ostream& output) {
    if(has_lexical_context(value))throw Error("contextual syntax is not yet supported by native backend");
    Lowerer lowerer;
    auto forms = std::holds_alternative<Pair>(value.data) ? list(value) : List{};
    const auto* xs = &forms;
    const auto* head = xs && !xs->empty() ? std::get_if<Symbol>(&(*xs)[0].data) : nullptr;
    auto node = head && head->name() == "defn" ? lowerer.function(*xs) : lowerer.expression(value);
    std::ostringstream assembly;
    assembly << ".text\n.p2align 2\n.global lisp_entry\n.type lisp_entry, %function\nlisp_entry:\n";
    Arm64Emitter(assembly).emit(optimize(std::move(node)), lowerer.arity());
    assembly << "    ret\n.size lisp_entry, .-lisp_entry\n.section .note.GNU-stack,\"\",%progbits\n";
    output << assembly.str();
}
}

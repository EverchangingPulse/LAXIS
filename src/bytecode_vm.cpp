#include "bytecode_vm.hpp"
#include <algorithm>
#include <string_view>
#include <vector>

namespace lisp {
namespace {
constexpr std::size_t max_instructions = 1000000;
enum class Opcode { Push, Argument, Binary, BranchFalse, Jump };
struct Instruction {
    Opcode op;
    Value operand;
    std::size_t target = 0;
};
struct BytecodeProgram final : AdvancedCollection {
    std::size_t arity;
    std::vector<Instruction> instructions;
    explicit BytecodeProgram(std::size_t count) : AdvancedCollection("bytecode-program"), arity(count) {}
    std::size_t size() const override { return instructions.size(); }
};
void append(BytecodeProgram& program, Opcode op, Value operand = Nil{}, std::size_t target = 0) {
    if (program.instructions.size() >= max_instructions) throw Error("bytecode instruction limit exceeded");
    program.instructions.push_back({op, std::move(operand), target});
}
void compile_sequence(BytecodeProgram& program, const Value& sequence, unsigned depth) {
    if (depth > 128) throw Error("bytecode branch nesting limit exceeded");
    for (const auto& instruction : list(sequence)) {
        auto fields = list(instruction);
        if (fields.empty()) throw Error("empty bytecode instruction");
        const auto op = symbol(fields[0]);
        if (op == "push") {
            if (fields.size() != 2 || (!std::holds_alternative<std::int64_t>(fields[1].data) && !std::holds_alternative<bool>(fields[1].data))) throw Error("invalid bytecode push");
            append(program, Opcode::Push, fields[1]);
        } else if (op == "argument") {
            if (fields.size() != 2) throw Error("invalid bytecode argument");
            auto index = integer(fields[1]);
            if (index < 0 || static_cast<std::uint64_t>(index) >= program.arity) throw Error("bytecode argument out of bounds");
            append(program, Opcode::Argument, fields[1]);
        } else if (op == "binary") {
            if (fields.size() != 2) throw Error("invalid bytecode binary operation");
            auto name = symbol(fields[1]);
            if (name != "+" && name != "-" && name != "*" && name != "/" && name != "%" && name != "<" && name != ">" && name != "=") throw Error("unsupported bytecode binary operation");
            append(program, Opcode::Binary, fields[1]);
        } else if (op == "branch") {
            if (fields.size() != 3) throw Error("invalid bytecode branch");
            auto branch = program.instructions.size(); append(program, Opcode::BranchFalse);
            compile_sequence(program, fields[1], depth + 1);
            auto jump = program.instructions.size(); append(program, Opcode::Jump);
            program.instructions[branch].target = program.instructions.size();
            compile_sequence(program, fields[2], depth + 1);
            program.instructions[jump].target = program.instructions.size();
        } else throw Error("unknown bytecode instruction");
    }
}
const BytecodeProgram& program(const Value& value) {
    auto p = std::get_if<AdvancedCollectionRef>(&value.data);
    if (!p || !*p) throw Error("expected bytecode program");
    auto result = dynamic_cast<const BytecodeProgram*>(p->get());
    if (!result) throw Error("expected bytecode program");
    return *result;
}
}
void install_bytecode_vm(const std::function<std::shared_ptr<Function>(const std::string&, Function::Native)>& bind) {
    bind("bytecode-vm-compile", [](Runtime&, Environment&, const List& args) -> Value {
        if (args.size() != 1) throw Error("bytecode-vm-compile expects one program");
        auto fields = list(args[0]);
        if (fields.size() != 4 || !std::holds_alternative<bool>(fields[0].data) || !std::get<bool>(fields[0].data)) throw Error("invalid bytecode program");
        auto result = std::make_shared<BytecodeProgram>(list(fields[1]).size());
        compile_sequence(*result, fields[3], 0);
        return AdvancedCollectionRef(std::move(result));
    });
    bind("bytecode-vm-run", [](Runtime& rt, Environment& env, const List& args) -> Value {
        if (args.size() != 2) throw Error("bytecode-vm-run expects program and arguments");
        const auto& code = program(args[0]); auto arguments = list(args[1]);
        if (arguments.size() != code.arity) throw Error("bytecode arity mismatch");
        List stack; stack.reserve(16);
        for (std::size_t ip = 0; ip < code.instructions.size();) {
            const auto& instruction = code.instructions[ip++];
            switch (instruction.op) {
                case Opcode::Push: stack.push_back(instruction.operand); break;
                case Opcode::Argument: stack.push_back(arguments[static_cast<std::size_t>(integer(instruction.operand))]); break;
                case Opcode::Binary: {
                    if (stack.size() < 2) throw Error("invalid bytecode stack");
                    auto right = std::move(stack.back()); stack.pop_back();
                    auto left = std::move(stack.back()); stack.pop_back();
                    stack.push_back(rt.invoke(env.get(symbol(instruction.operand)), List{left, right}, env));
                    break;
                }
                case Opcode::BranchFalse: {
                    if (stack.empty()) throw Error("invalid bytecode stack");
                    bool choice = truth(stack.back()); stack.pop_back();
                    if (!choice) ip = instruction.target;
                    break;
                }
                case Opcode::Jump: ip = instruction.target; break;
            }
        }
        if (stack.size() != 1) throw Error("invalid bytecode stack");
        return stack.back();
    });
}
}

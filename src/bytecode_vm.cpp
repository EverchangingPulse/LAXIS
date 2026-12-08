#include "bytecode_vm.hpp"
#include <algorithm>
#include <array>
#include <string_view>
#include <vector>

namespace lisp {
Value native_ir_debug(const Value& value);
namespace {
constexpr std::size_t max_instructions = 1000000;
enum class Opcode { Push, Argument, StoreArgument, Binary, BranchFalse, Jump };
struct Instruction {
    Opcode op;
    Value operand;
    std::size_t target = 0;
};
// Populated only by an internal debug compilation; never stored in normal programs.
struct BranchOrigin {
    std::size_t begin, end;
    std::shared_ptr<const SourceOrigin> origin;
};
struct BytecodeProgram final : AdvancedCollection {
    std::size_t arity;
    std::vector<Instruction> instructions;
    bool captures_environment = false;
    explicit BytecodeProgram(std::size_t count) : AdvancedCollection("bytecode-program"), arity(count) {}
    std::size_t size() const override { return instructions.size(); }
    bool parallel_immutable() const override { return !captures_environment; }
};
void append(BytecodeProgram& program, Opcode op, Value operand = Nil{}, std::size_t target = 0) {
    if (program.instructions.size() >= max_instructions) throw Error("bytecode instruction limit exceeded");
    program.instructions.push_back({op, std::move(operand), target});
}
std::size_t compile_sequence(BytecodeProgram& program, const Value& sequence, unsigned depth, std::size_t stack_height, std::vector<BranchOrigin>* debug_ranges = nullptr) {
    if (depth > 128) throw Error("bytecode branch nesting limit exceeded");
    for (const auto& instruction : list(sequence)) {
        auto fields = list(instruction);
        if (fields.empty()) throw Error("empty bytecode instruction");
        const auto op = symbol(fields[0]);
        if (op == "push") {
            if (fields.size() != 2 || (!std::holds_alternative<std::int64_t>(fields[1].data) && !std::holds_alternative<bool>(fields[1].data))) throw Error("invalid bytecode push");
            append(program, Opcode::Push, fields[1]);
            ++stack_height;
        } else if (op == "argument" || op == "store-argument") {
            if (fields.size() != 2) throw Error("invalid bytecode argument");
            auto index = integer(fields[1]);
            if (index < 0 || static_cast<std::uint64_t>(index) >= program.arity) throw Error("bytecode argument out of bounds");
            if (op == "store-argument") {
                if (stack_height == 0) throw Error("invalid bytecode stack");
                append(program, Opcode::StoreArgument, Nil{}, static_cast<std::size_t>(index));
                --stack_height;
            } else {
                append(program, Opcode::Argument, fields[1]);
                ++stack_height;
            }
        } else if (op == "binary") {
            if (fields.size() != 2) throw Error("invalid bytecode binary operation");
            auto name = symbol(fields[1]);
            if (name != "+" && name != "-" && name != "*" && name != "/" && name != "%" && name != "<" && name != ">" && name != "=") throw Error("unsupported bytecode binary operation");
            if (stack_height < 2) throw Error("invalid bytecode stack");
            --stack_height;
            if (std::get<Symbol>(fields[1].data).lexical_context) program.captures_environment = true;
            append(program, Opcode::Binary, fields[1]);
        } else if (op == "while") {
            if (fields.size() != 3) throw Error("invalid bytecode while");
            const auto header = program.instructions.size();
            // Verify each block once above a protected stack prefix. The test
            // supplies one predicate and the body must restore the entry height.
            if (compile_sequence(program, fields[1], depth + 1, 0, debug_ranges) != 1)
                throw Error("invalid bytecode loop condition stack");
            const auto exit = program.instructions.size();
            append(program, Opcode::BranchFalse);
            if (compile_sequence(program, fields[2], depth + 1, 0, debug_ranges) != 0)
                throw Error("invalid bytecode loop body stack");
            append(program, Opcode::Jump, Nil{}, header);
            program.instructions[exit].target = program.instructions.size();
        } else if (op == "branch") {
            if (fields.size() != 3) throw Error("invalid bytecode branch");
            if (stack_height == 0) throw Error("invalid bytecode stack");
            --stack_height;
            auto branch = program.instructions.size(); append(program, Opcode::BranchFalse);
            const auto true_begin = program.instructions.size();
            auto true_height = compile_sequence(program, fields[1], depth + 1, stack_height, debug_ranges);
            auto jump = program.instructions.size(); append(program, Opcode::Jump);
            program.instructions[branch].target = program.instructions.size();
            const auto false_begin = program.instructions.size();
            stack_height = compile_sequence(program, fields[2], depth + 1, stack_height, debug_ranges);
            if (true_height != stack_height) throw Error("inconsistent bytecode branch stack");
            program.instructions[jump].target = program.instructions.size();
            if (debug_ranges && instruction.origin) {
                debug_ranges->push_back({true_begin, jump, instruction.origin});
                debug_ranges->push_back({false_begin, program.instructions.size(), instruction.origin});
            }
        } else throw Error("unknown bytecode instruction");
    }
    return stack_height;
}
std::shared_ptr<BytecodeProgram> compile_program(const Value& input, std::vector<BranchOrigin>* debug_ranges = nullptr) {
    auto fields = list(input);
    if (fields.size() != 4 || !std::holds_alternative<bool>(fields[0].data) || !std::get<bool>(fields[0].data)) throw Error("invalid bytecode program");
    auto result = std::make_shared<BytecodeProgram>(list(fields[1]).size());
    if (compile_sequence(*result, fields[3], 0, 0, debug_ranges) != 1) throw Error("invalid bytecode stack");
    return result;
}
// Private opt-in: debug metadata has a separate lifetime from the VM program.
struct DebugCompilation {
    std::shared_ptr<BytecodeProgram> program;
    std::vector<BranchOrigin> ranges;
};
// C++-internal only; no Lisp binding or global mutation is installed.
[[maybe_unused]] DebugCompilation compile_for_debug(Runtime& rt, Environment& env, const Value& definition) {
    auto ir = list(native_ir_debug(definition));
    if (ir.size() != 5 || std::holds_alternative<Nil>(ir[1].data)) throw Error("typed defn required");
    if (!truth(rt.invoke(env.get("bc-parameter-list?"), List{ir[2], Nil{}}, env))) throw Error("invalid parameters");
    auto source = env.get("bc-ir-code");
    auto function = std::get_if<std::shared_ptr<Function>>(&source.data);
    if (!function || !*function || (*function)->native) throw Error("expected Lisp bytecode lowerer");
    Environment private_env;
    private_env.parent = (*function)->closure;
    auto lowerer = std::make_shared<Function>(**function);
    lowerer->closure = &private_env;
    auto private_list = std::make_shared<Function>();
    private_list->native = [](Runtime&, Environment& local, const List& args) -> Value {
        Value result(args);
        if (args.size() == 3 && std::holds_alternative<Symbol>(args[0].data) && symbol(args[0]) == "branch")
            result.origin = local.get("op").origin;
        return result;
    };
    private_env.define("list", private_list);
    private_env.define("bc-ir-code", lowerer);
    auto code = rt.invoke(lowerer, List{ir[4]}, private_env);
    Value input(List{true, ir[2], ir[3], code});
    DebugCompilation result;
    result.program = compile_program(input, &result.ranges);
    return result;
}
Value execute_program(Runtime& rt, Environment& env, const BytecodeProgram& code, List arguments, std::size_t& ip) {
    if (arguments.size() != code.arity) throw Error("bytecode arity mismatch");
    List stack; stack.reserve(16);
    for (; ip < code.instructions.size();) {
        const auto& instruction = code.instructions[ip++];
        switch (instruction.op) {
            case Opcode::Push: stack.push_back(instruction.operand); break;
            case Opcode::Argument: stack.push_back(arguments[static_cast<std::size_t>(integer(instruction.operand))]); break;
            case Opcode::StoreArgument:
                arguments[instruction.target] = std::move(stack.back());
                stack.pop_back();
                break;
            case Opcode::Binary: {
                if (stack.size() < 2) throw Error("invalid bytecode stack");
                auto right = std::move(stack.back()); stack.pop_back();
                auto left = std::move(stack.back()); stack.pop_back();
                const auto& op = std::get<Symbol>(instruction.operand.data);
                auto& bindings = op.lexical_context ? *op.lexical_context->closure : env;
                stack.push_back(rt.invoke(bindings.get(op.name()), List{left, right}, env, instruction.operand.origin));
                break;
            }
            case Opcode::BranchFalse: {
                if (stack.empty()) throw Error("invalid bytecode stack");
                bool choice = truth(stack.back()); stack.pop_back();
                if (!choice) ip = instruction.target;
                break;
            }
            case Opcode::Jump:
                if (instruction.target < ip) rt.consume_evaluation_step();
                ip = instruction.target;
                break;
        }
    }
    if (stack.size() != 1) throw Error("invalid bytecode stack");
    return stack.back();
}
const BytecodeProgram& program(const Value& value) {
    auto p = std::get_if<AdvancedCollectionRef>(&value.data);
    if (!p || !*p) throw Error("expected bytecode program");
    auto result = dynamic_cast<const BytecodeProgram*>(p->get());
    if (!result) throw Error("expected bytecode program");
    return *result;
}
}
std::optional<Value> try_studio_bytecode(const Value& bytecode, const List& arguments) {
    const auto& code = program(bytecode);
    if (arguments.size() != code.arity) return std::nullopt;
    std::array<Value, 32> stack;
    std::size_t count = 0;
    for (std::size_t ip = 0; ip < code.instructions.size();) {
        const auto& instruction = code.instructions[ip++];
        switch (instruction.op) {
        case Opcode::Push:
        case Opcode::Argument:
            if (count == stack.size()) return std::nullopt;
            stack[count++] = instruction.op == Opcode::Push ? instruction.operand
                : arguments[static_cast<std::size_t>(integer(instruction.operand))];
            break;
        case Opcode::Binary: {
            auto left = std::get_if<std::int64_t>(&stack[count - 2].data);
            auto right = std::get_if<std::int64_t>(&stack[count - 1].data);
            if (!left || !right) return std::nullopt;
            const auto& op = std::get<Symbol>(instruction.operand.data).name();
            std::int64_t result;
            if (op == "+") { if (__builtin_add_overflow(*left, *right, &result)) return std::nullopt; }
            else if (op == "-") { if (__builtin_sub_overflow(*left, *right, &result)) return std::nullopt; }
            else if (op == "*") { if (__builtin_mul_overflow(*left, *right, &result)) return std::nullopt; }
            else if (op == "<") { stack[count - 2] = *left < *right; --count; break; }
            else if (op == ">") { stack[count - 2] = *left > *right; --count; break; }
            else if (op == "=") { stack[count - 2] = *left == *right; --count; break; }
            else return std::nullopt;
            stack[count - 2] = result;
            --count;
            break;
        }
        case Opcode::BranchFalse:
            if (!truth(stack[--count])) ip = instruction.target;
            break;
        case Opcode::Jump:
            if (instruction.target < ip) return std::nullopt;
            ip = instruction.target;
            break;
        case Opcode::StoreArgument:
            return std::nullopt;
        }
    }
    return count == 1 ? std::optional<Value>(std::move(stack[0])) : std::nullopt;
}
// Internal debug invocation only; the scope is linked to this Runtime, never global.
struct BytecodeDebugAccess {
    static std::shared_ptr<const SourceOrigin> lookup(const void* data, std::size_t ip) {
        const auto& ranges = *static_cast<const std::vector<BranchOrigin>*>(data);
        for (const auto& range : ranges) if (range.begin <= ip && ip < range.end) return range.origin;
        return {};
    }
    struct Scope {
        Runtime& runtime;
        Runtime::DebugTraceContext context;
        Scope(Runtime& rt, const std::vector<BranchOrigin>& ranges, const std::size_t& ip)
            : runtime(rt), context{rt.debug_trace_, &ranges, &ip, &lookup} { rt.debug_trace_ = &context; }
        ~Scope() { runtime.debug_trace_ = context.previous; }
    };
    [[maybe_unused]] static Value run(Runtime& rt, Environment& env, const Value& definition, List args) {
        auto debug = compile_for_debug(rt, env, definition);
        std::size_t ip = 0;
        Scope scope(rt, debug.ranges, ip);
        try { return execute_program(rt, env, *debug.program, std::move(args), ip); }
        catch (const ConditionError&) { throw; }
        catch (const std::bad_alloc&) { throw; }
        catch (const std::exception& failure) { rt.raise_runtime_error(failure, env); }
    }
};
void install_bytecode_vm(const std::function<std::shared_ptr<Function>(const std::string&, Function::Native)>& bind) {
    bind("bytecode-vm-compile", [](Runtime&, Environment&, const List& args) -> Value {
        if (args.size() != 1) throw Error("bytecode-vm-compile expects one program");
        return AdvancedCollectionRef(compile_program(args[0]));
    });
    bind("bytecode-vm-run", [](Runtime& rt, Environment& env, const List& args) -> Value {
        if (args.size() != 2) throw Error("bytecode-vm-run expects program and arguments");
        const auto& code = program(args[0]);
        auto arguments = list(args[1]);
        std::size_t ip = 0;
        return execute_program(rt, env, code, std::move(arguments), ip);
    });
}
}

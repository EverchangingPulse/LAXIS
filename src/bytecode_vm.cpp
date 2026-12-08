#include "bytecode_vm.hpp"
#ifdef LAXIS_PORT_AOT
#include "native-pair-trace.hpp"
#include "native-pair-bindings.hpp"
#include <array>
#endif
#include <algorithm>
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
template<bool Checked=false>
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
#ifdef LAXIS_PORT_AOT
                if constexpr (Checked) {
                    using namespace native_pair;
                    static constexpr std::array<std::pair<std::string_view,Primitive>,8> operators{{
                        {"+",Primitive::Add},{"-",Primitive::Subtract},{"*",Primitive::Multiply},
                        {"/",Primitive::Divide},{"%",Primitive::Remainder},{"<",Primitive::Less},
                        {">",Primitive::Greater},{"=",Primitive::NumericEqual}
                    }};
                    const auto operation=std::find_if(operators.begin(),operators.end(),
                        [&](const auto& candidate){ return candidate.first==op.name(); });
                    if (operation==operators.end() || !bindings_match(bindings,mask(operation->second)))
                        throw Error("compiled console VM requires the original arithmetic binding: "+op.name());
                    const auto fn=std::get<std::shared_ptr<Function>>(bindings.get(op.name()).data);
                    Value call=List{instruction.operand};
                    call.origin=instruction.operand.origin;
                    const std::array path{call};
                    stack.push_back(NativePairTraceAccess::invoke_native_multicall(rt,env,path,*fn,{left,right}));
                } else
#endif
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
namespace {
struct ConsoleVmService {
    Runtime* owner;
    Environment* scope;
    bool run;
    Value operator()(Runtime& rt,Environment& env,const List& args) const {
        if (!run) {
            if (args.size()!=1) throw Error("bytecode-vm-compile expects one program");
            return AdvancedCollectionRef(compile_program(args[0]));
        }
        if (args.size()!=2) throw Error("bytecode-vm-run expects program and arguments");
        std::size_t ip=0;
        return execute_program(rt,env,program(args[0]),list(args[1]),ip);
    }
};
}
void install_bytecode_vm(Runtime& runtime,Environment& scope,
        const std::function<std::shared_ptr<Function>(const std::string&, Function::Native)>& bind) {
    bind("bytecode-vm-compile",ConsoleVmService{&runtime,&scope,false});
    bind("bytecode-vm-run",ConsoleVmService{&runtime,&scope,true});
}

#ifdef LAXIS_PORT_AOT
namespace {
const Value& console_vm_link_source() {
    static const auto definition=read_one(R"LAXIS(
        (defn bytecode-vm-link (program)
            (if (not (car program)) (error (at program 1))
                (let ((compiled (bytecode-vm-compile program)))
                    (eval (list 'fn (at program 1) (at program 2)
                        (list bytecode-vm-run (list 'quote compiled) (cons list (map car (at program 1)))))))))
    )LAXIS");
    return definition;
}
struct VerifiedConsoleVmClosure {
    Runtime* owner;
    Environment* scope;
    Value code;
    std::weak_ptr<Function> definition;
    Value operator()(Runtime& rt,Environment&,const List& arguments) const {
        const auto fn=definition.lock();
        if (&rt!=owner || !fn || !scope->active)
            throw Error("compiled VM closure lost its owning console scope");
        NativePairTraceAccess::require_native_context(rt);
        (void)checked_console_vm_service(rt,*scope,true);
        if (arguments.size()!=fn->params.size() || arguments.size()!=fn->types.size())
            throw Error("incorrect console VM argument count");
        NativePairTraceAccess::LexicalScopes frames(rt);
        auto& activation=frames.push(scope);
        for (std::size_t i=0;i<arguments.size();++i) {
            NativePairTraceAccess::validate_declared_argument(arguments[i],fn->types[i]);
            activation.define(fn->params[i],arguments[i]);
        }
        std::size_t ip=0;
        auto result=execute_program<true>(rt,activation,program(code),arguments,ip);
        NativePairTraceAccess::validate_declared_result(result,fn->result_type);
        return result;
    }
};
}
bool original_console_bytecode_link(const Value& source) { return source==console_vm_link_source(); }
bool original_console_bytecode_link(const Function& fn) {
    if (fn.debug_name!="bytecode-vm-link" || fn.params.size()!=1 || fn.params[0]!="program" ||
        fn.types.size()!=1 || !fn.types[0].empty() || !fn.result_type.empty() || fn.body.size()!=1)
        return false;
    static const auto body=list(console_vm_link_source())[3];
    return fn.body[0]==body;
}
Value checked_console_vm_service(Runtime& rt,Environment& caller,bool run) {
    const auto* name=run ? "bytecode-vm-run" : "bytecode-vm-compile";
    const auto binding=caller.get(name);
    const auto* fn=std::get_if<std::shared_ptr<Function>>(&binding.data);
    const auto* service=fn && *fn ? (*fn)->native.target<ConsoleVmService>() : nullptr;
    if (!service || service->owner!=&rt || service->run!=run || !service->scope || !service->scope->active ||
        (*fn)->debug_name!=name || (*fn)->replacement || !(*fn)->body.empty() ||
        (*fn)->macro || (*fn)->operative || (*fn)->symbol_macro || (*fn)->generic ||
        (*fn)->evaluates_code || (*fn)->evaluates_in_closure || (*fn)->calls_function || (*fn)->applies_function)
        throw Error("compiled VM link requires its original console-only service");
    for (auto* env=&caller;env;env=env->parent)
        if (env==service->scope && env->get(name)==binding) return binding;
    throw Error("compiled VM link requires its original console scope");
}
Value prepare_checked_console_vm_closure(Runtime& rt,Environment& caller,const Value& lambda) {
    const auto run=checked_console_vm_service(rt,caller,true);
    const auto compile=checked_console_vm_service(rt,caller,false);
    const auto run_fn=std::get<std::shared_ptr<Function>>(run.data);
    const auto run_service=run_fn->native.target<ConsoleVmService>();
    if (std::get<std::shared_ptr<Function>>(compile.data)->native.target<ConsoleVmService>()->scope!=run_service->scope)
        throw Error("compiled VM services must belong to one console scope");
    const auto form=list(lambda);
    if (form.size()!=4 || form[0]!=Value(Symbol{"fn"}) || !is_list(form[1]))
        throw Error("invalid compiled console VM closure");
    const auto body=list(form[3]);
    if (body.size()!=3 || body.front()!=run)
        throw Error("compiled VM closure differs from the original runner");
    const auto quoted=list(body[1]), arguments=list(body[2]), params=list(form[1]);
    if (quoted.size()!=2 || quoted.front()!=Value(Symbol{"quote"}) ||
        arguments.size()!=params.size()+1 || arguments.front()!=run_service->scope->get("list") ||
        !native_pair::bindings_match(*run_service->scope,native_pair::mask(native_pair::Primitive::List)))
        throw Error("invalid compiled console VM closure payload");
    for (std::size_t i=0;i<params.size();++i)
        if (list(params[i]).size()!=2 || car(params[i])!=arguments[i+1])
            throw Error("invalid compiled console VM parameter sequence");
    const auto& code=program(quoted[1]);
    if (code.arity!=params.size() || code.captures_environment)
        throw Error("compiled console VM cannot capture hidden syntax bindings");
    const List named{Symbol{"defn"},Symbol{"%console-bytecode-closure"},form[1],form[2],form[3]};
    auto value=NativePairTraceAccess::prepare_definition(rt,named,lambda,*run_service->scope);
    const auto& fn=std::get<std::shared_ptr<Function>>(value.data);
    fn->debug_name.clear();
    fn->native=VerifiedConsoleVmClosure{&rt,run_service->scope,quoted[1],fn};
    return value;
}
#endif
}

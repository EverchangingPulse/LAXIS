#pragma once
#include "lisp.hpp"
#include <exception>
#include <span>

namespace lisp {
// Passed across the no-unwind native ABI, then raised under the mapped
// Lisp call site rather than from the machine bridge.
struct DeferredLiteralError { Value message; };
const Function* canonical_literal_error(const Environment&);

// Private adapter: exact evaluator trace scopes, built only after a native failure.
struct NativePairTraceAccess {
    static Environment& top_level(Runtime& rt) { return *rt.global_; }
    static const Environment& top_level(const Runtime& rt) { return *rt.global_; }
    // Private compiler linkage; never replaces the stored or visible Lisp binding.
    static Function::Native link_bundled_promise_constructor(Runtime&,bool forwarding=false);
    static bool canonical_bundled_promise_binding(Runtime& rt,const Environment& current,const std::string& name) {
        const auto* force=std::get_if<std::shared_ptr<Function>>(&rt.promise_force_.data);
        if (!force || !*force || !(*force)->closure) return false;
        const auto& origin=*(*force)->closure;
        const auto expected=origin.get(name);
        return (name!="force" || expected==rt.promise_force_) && current.get(name)==expected;
    }
    static Function::Native link_bundled_force(Runtime&);
#ifdef LAXIS_PORT_AOT
    static List original_promise_definitions(Runtime&);
    static std::optional<Value> budget_force_projection(const Value& source);
    static Value install_budget_force(Runtime&,const Value&,const laxis::native::PairProgram&);
    static bool is_prepared_promise_member(const Runtime&,const Environment&,std::string_view,const Value&);
    static void set_prepared_stage_lookup(Runtime& rt,
        std::function<std::optional<Value>(std::string_view,const Value&)> lookup) {
        rt.prepared_stage_lookup_=std::move(lookup);
    }
    static Value prepared_stage(Runtime& rt,std::string_view operation,const Value& operand) {
        if (rt.prepared_stage_lookup_)
            if (auto result=rt.prepared_stage_lookup_(operation,operand)) return std::move(*result);
        throw Error("compiled stage has no prepared LAXIS route for "+std::string(operation));
    }
    static void set_prepared_sequence_leaves(Runtime& rt,std::shared_ptr<const void> leaves) {
        rt.prepared_sequence_leaves_=std::move(leaves);
    }
    static const std::shared_ptr<const void>& prepared_sequence_leaves(const Runtime& rt) {
        return rt.prepared_sequence_leaves_;
    }
    static void set_prepared_sequence_callback_lookup(Runtime& rt,
        std::function<std::shared_ptr<const laxis::native::PairProgram>(const Value&)> lookup) {
        rt.prepared_sequence_callback_lookup_=std::move(lookup);
    }
    static std::shared_ptr<const laxis::native::PairProgram> prepared_sequence_callback(
        Runtime& rt,const Value& source) {
        if (!rt.prepared_sequence_callback_lookup_) throw Error("missing prepared sequence callback");
        auto program=rt.prepared_sequence_callback_lookup_(source);
        if (!program) throw Error("sequence callback was not emitted in the prepared source set");
        return program;
    }
    static bool checked_native_expander(Runtime& rt,Environment& env,const Value& form) {
        const auto fn=rt.macro_binding(form,env);
        return !fn || !fn->macro ||
            (!fn->operative && !fn->symbol_macro && static_cast<bool>(fn->native));
    }
    static void set_prepared_promise_lookup(Runtime& rt,
        std::function<std::shared_ptr<const laxis::native::PairProgram>(const Value&)> lookup) {
        rt.prepared_promise_lookup_=std::move(lookup);
    }
    static std::shared_ptr<const laxis::native::PairProgram> prepared_promise_program(Runtime& rt,const Value& source) {
        if (!rt.prepared_promise_lookup_) throw Error("missing prepared Promise program set");
        auto program=rt.prepared_promise_lookup_(source);
        if (!program) throw Error("Promise source differs from the prepared program set");
        return program;
    }
#endif
    using CallPolicy=std::function<Value(const Value&,const List&)>;
    static std::shared_ptr<Function> dispatch_generic_using(Runtime&,
        const std::shared_ptr<Function>&,const List&,const CallPolicy&);
    static Value read_slot_using(Runtime&,const List&,const CallPolicy&);
    static bool canonical_bundled_source(Runtime& rt,const Environment& env,
                                        const std::string& name,const Value& binding) {
        if (!rt.module_base_ || env.get(name)!=binding || rt.module_base_->get(name)!=binding) return false;
        const auto* fn=std::get_if<std::shared_ptr<Function>>(&binding.data);
        return fn && *fn && (*fn)->closure && !(*fn)->closure->parent && (*fn)->closure->active &&
            !(*fn)->native && !(*fn)->body.empty() && !(*fn)->replacement &&
            !(*fn)->macro && !(*fn)->operative && !(*fn)->generic && !(*fn)->symbol_macro &&
            !(*fn)->evaluates_code && !(*fn)->evaluates_in_closure && !(*fn)->calls_function &&
            !(*fn)->applies_function && (*fn)->rest_parameter.empty() && (*fn)->caller_parameter.empty();
    }
    static bool canonical_core_leaf(Runtime& rt,const Environment& env,const std::string& name) {
        if (!rt.module_base_) return false;
        const auto expected=rt.module_base_->get(name);
        const auto* binding=std::get_if<std::shared_ptr<Function>>(&expected.data);
        if (!binding || !*binding || env.get(name)!=expected) return false;
        const auto& fn=**binding;
        return fn.native && fn.body.empty() && !fn.replacement && !fn.macro &&
            !fn.operative && !fn.generic && !fn.symbol_macro && !fn.evaluates_code &&
            !fn.evaluates_in_closure && !fn.calls_function && !fn.applies_function;
    }
    static bool is_original_bundled_force(const Runtime& runtime,const Value& candidate) {
        return runtime.promise_force_==candidate;
    }

    static Value with_native_recursion_depth(Runtime& rt,const auto& action) {
        Runtime::DepthGuard depth(rt.depth_);
        return action();
    }

    static Value invoke_scoped_native_multicall(Runtime& rt,Environment& env,std::span<const Value> path,
        const Function& original,const auto& native,const List& arguments) {
        return with_native_call_path(rt,path,[&] {
            enter_native_call(rt,original,path.back());
            try { return native(rt,env,arguments); }
            catch (...) { raise_native_terminal(rt,env,std::current_exception()); }
        });
    }
    static void require_graphics_context(const Runtime& rt) {
        if (rt.isolated_) throw Error("graphics operations are restricted to the main runtime");
    }
    static void require_main_graphics(const Runtime& rt) {
        if (rt.isolated_) throw Error("graphics operations are restricted to the main runtime");
    }
    static void require_isolated_native_leaf(const Runtime& rt,const Runtime* owner) {
        if (&rt!=owner || !rt.isolated_ || rt.module_syntax_phase_ || rt.expansion_fuel_ || rt.validation_fuel_)
            throw Error("compiled worker leaf used outside its owning isolated runtime");
    }
    static void require_native_context(const Runtime& rt) {
        if(rt.isolated_ || rt.module_syntax_phase_ || rt.expansion_fuel_ || rt.validation_fuel_)
            throw Error("native execution unavailable in isolated or compile-time evaluation");
    }
    static Environment& push_syntax_context(Runtime::ScopeChain& scopes,Environment& env,const Value& context) {
        auto& nested=scopes.push(&env);
        nested.define("%syntax-context",context);
        return nested;
    }
    static unsigned run_syntax_context(Runtime& rt,Environment& env,const Value& context,void* opaque,
                                       unsigned (*body)(void*,Environment*)) {
        Runtime::ScopeChain scopes(rt);
        auto& nested=push_syntax_context(scopes,env,context);
        return body(opaque,&nested);
    }
    static Value current_syntax_context(const Runtime& rt) {
        return rt.expansion_contexts_.empty()?Value(Nil{}):rt.expansion_contexts_.back();
    }
    [[noreturn]] static void raise_error_value(Runtime&,Environment&,const Value&);
    static void print_primary_value(Runtime&,const Value&);
    static Value read_text_file(Runtime&,const Value&);
    static Value capture_stack_trace(const Runtime& runtime) { return runtime.capture_trace(); }
    static Value run_literal_defsymbol(Runtime&,Environment&,const Value&);
    static Value run_literal_compiler_macro(Runtime&,Environment&,const Value&);
    static Value run_literal_setter(Runtime&,Environment&,const Value&);
    static Value run_literal_operative(Runtime&,Environment&,const Value&);
    static Value run_literal_reader_dispatch(Runtime&,Environment&,const Value&);
    static Value run_literal_handler_restart(Runtime&,Environment&,const Value&);
    static bool has_inert_expansion(Runtime& rt,Environment& env,const Value& form) {
        // For the verified flat (+ i64 i64) shape, expand_tree can consult
        // only the pair head and then its symbol as an atom.
        return !rt.macro_binding(form,env) && !rt.macro_binding(car(form),env);
    }
    [[noreturn]] static void raise_from_throw(Runtime&,Environment&,const Value&);
    static Value run_literal_throw_catch(Runtime&,Environment&,const Value&);
    using ParallelArithmeticEntry = std::int64_t (*)(std::int64_t,std::int64_t) noexcept;
    struct ParallelArithmeticBranch {
        char operation;
        std::int64_t left,right;
        ParallelArithmeticEntry entry;
    };
    static Value run_parallel_arithmetic(Runtime&,Environment&,std::span<const ParallelArithmeticBranch>);
    using IsolatedSequenceCallback=std::function<void(Runtime&,const Value&)>;
    static IsolatedSequenceCallback prepare_isolated_sequence_callback(Runtime&,const Value&);
    using IsolatedBranchEntry=std::function<Value(std::size_t,Runtime&,Environment&,const Value&)>;
    static Value run_outlined_parallel(Runtime&,Environment&,std::size_t,const Value&,const IsolatedBranchEntry&,
                                       const Runtime* isolated_owner=nullptr);

    static Value run_literal_lazy_builder(Runtime&,Environment&,const Value&,std::string_view);
    using LazyTransformInstaller=std::function<Value(Runtime&,Environment&,const Value&)>;
    static Value run_authenticated_lazy_builder(Runtime&,Environment&,const Value&,const LazyTransformInstaller&);
    static Value prepare_authenticated_lazy_transform(Runtime&,Environment&,const Value&,
        const Value&,const laxis::native::PairProgram&);
    static Value load_and_call_checked_native_module(Runtime&,const Value&);
    static Value prepare_owned_lazy_transform(Runtime&,Environment&,const Value&,std::string_view);
    using PhaseDefinitionInstaller=std::function<void(Runtime&,Environment&,const Value&)>;
    static Value run_authenticated_phase_module(Runtime&,Environment&,const Value&,const PhaseDefinitionInstaller&);
    static Value run_literal_phase_module(Runtime&,Environment&,const Value&,std::string_view);
    static void install_literal_phase_definition(Runtime&,Environment&,const Value&,std::string_view);
    static Value interpreter_read(Runtime&,Environment&,const List&);
    static Value macroexpand_once(Runtime&,Environment&,const Value&);
    static Value expand_local_macro(Runtime&,Environment&,const Value&);
    static Value transform_local_macro(Runtime&,Environment&,const Value&);
    static Value expand_macro_addition(Runtime&,Environment&,const Value&);
    static Value expand_variadic_macro(Runtime&,Environment&,const Value&);
    static Value apply_local_plus(Runtime&,Environment&,const std::shared_ptr<Function>&,const List&);
    static Value macro_function(Runtime&,Environment&,const Value&);
    static Value macro_transform(Runtime&,Environment&,const Value&,const Value&);
    [[noreturn]] static void throw_native_macro_refusal(Runtime&);
    static Value compute_restarts(const Runtime&);
    static Value find_restart(const Runtime&,const Value&);
    static Value inspect_restart(Runtime&,Environment&,const Value&);
    [[noreturn]] static void invoke_restart(Runtime&,const List&);
    static Value transfer_restart(Runtime&,Environment&,const Value&);
    static bool is_macro(Runtime& runtime,Environment& env,const std::string& name) {
        const auto fn=runtime.lookup_transformer(name,env);
        return fn && fn->macro;
    }
    static bool has_call_transformer(Runtime& runtime,Environment& env,const Value& form) {
        return bool(runtime.macro_binding(form,env));
    }
    static void register_macro(Runtime& runtime,Environment& env,const Value& definition) {
        runtime.define_transformer(definition,list(definition),env,false);
    }
    static Value prepare_generic(Runtime&,std::int64_t);
    static Value prepare_identity_lambda(Runtime& rt,std::string name) {
        const Value parameter=Symbol{std::move(name)};
        return rt.make_function(Value(List{parameter}),List{parameter},0,*rt.global_);
    }
    static Value prepare_literal_lambda(Runtime& rt,std::int64_t result) {
        return rt.make_function(Nil{},List{Value(result)},0,*rt.global_);
    }
    static Value make_owned_predicate(Runtime& rt,Environment& env,const Value& source,
                                      const Function::Native& invoke) {
        const auto lambda=list(source);
        auto value=rt.make_function(lambda[1],lambda,2,env);
        std::get<std::shared_ptr<Function>>(value.data)->native=invoke;
        return value;
    }
    static Value prepare_definition(Runtime& rt,const List& forms,const Value& source,Environment& lexical) {
        auto value=rt.make_function(forms[2],forms,3,lexical);
        const auto fn=std::get<std::shared_ptr<Function>>(value.data);
        fn->debug_name=symbol(forms[1]);
        fn->definition_origin=source.origin;
        return value;
    }
    static Value prepare_template_macro(Runtime& rt,const List& forms,const Value& source,Environment& lexical) {
        auto value=rt.make_function(forms[2],forms,3,lexical,true);
        const auto& fn=std::get<std::shared_ptr<Function>>(value.data);
        if (forms[0]==Value(Symbol{"defmacro"})) {
            fn->debug_name=symbol(forms[1]);
            fn->definition_origin=source.origin;
        }
        return value;
    }
    static void enable_transformer_lookup(Runtime& rt) { rt.has_transformers_=true; }
    using LexicalScopes=Runtime::ScopeChain;
    using CapturedBinding=std::pair<const std::string*,const Value*>;
    static Value make_captured_function(Runtime& rt,Environment& root,const Value& source,
                                        std::span<const CapturedBinding> bindings) {
        Runtime::ScopeChain frames(rt);
        auto& env=frames.push(&root);
        for (const auto& [name,value]:bindings) env.define(*name,*value);
        const auto form=list(source);
        return rt.make_function(form[1],form,2,env);
    }
    static Value make_captured_function(Runtime& rt,Environment& root,const Value& source,
                                        const std::string& capture,const Value& input) {
        const CapturedBinding binding{&capture,&input};
        return make_captured_function(rt,root,source,{&binding,1});
    }
    static Value prepare_definition(Runtime& rt,const List& forms,const Value& source) {
        return prepare_definition(rt,forms,source,top_level(rt));
    }
    static void repeat_native_tail(Runtime& rt,const Function& owner,const Value& source,std::size_t count) {
        if (rt.trace_) rt.trace_->repeat_identical_tail(owner,source,count);
    }
    static void replay_binary_native_tail(Runtime& rt,const Function& owner,const Value& first,
                                          const Value& second,std::uint64_t history,std::size_t count) {
        if (rt.trace_) rt.trace_->replay_binary_tail(owner,first,second,history,count);
    }
    template<class Action>
    static Value within_loaded_expression(Runtime& rt,const Value& source,Action&& action) {
        Runtime::TraceScope trace(rt);
        trace.expression(source);
        return action();
    }
    static void native_failure_expression(Runtime& rt,const Value& source) {
        if (rt.trace_) rt.trace_->expression(source);
    }
    static void enter_native_call(Runtime& rt,const Function& fn,const Value& source) {
        if (rt.trace_) rt.trace_->enter(fn,source);
    }
    // Explicit eval is a language operation, not a recovery path for failed
    // compilation. Keep its lexical activation and the current tail trace.
    static Value evaluate_explicit_native_tail(Runtime& rt,const Function& owner,const Function& evaluator,
                                               const Value& site,const Value& expression,std::span<const Value> arguments) {
        Runtime::ScopeChain scopes(rt);
        auto& lexical=scopes.push(owner.closure);
        for (std::size_t n=0;n<arguments.size();++n) lexical.define(owner.params[n],arguments[n]);
        if (!rt.trace_) return rt.eval(expression,lexical);
        rt.trace_->expression(site);
        rt.trace_->enter(evaluator,site);
        return rt.eval_loop(expression,lexical,nullptr,*rt.trace_);
    }
    static bool matches_compiled_condition(const std::string&,const Value&);
    static Value invoke_scoped_expander(Runtime& rt,Environment& env,std::span<const Value> path,
        const Function& owner,const Function& primitive,const List& input,std::span<const Value> bindings) {
        Runtime::ScopeChain scopes(rt);
        auto& lexical=scopes.push(owner.closure);
        for (std::size_t n=0;n<bindings.size();++n) lexical.define(owner.params[n],bindings[n]);
        return with_native_call_path(rt,path,[&] {
            try { return invoke_native_terminal(rt,lexical,path.back(),primitive,input); }
            catch (...) { raise_native_terminal(rt,env,std::current_exception()); }
        })ive_call(Runtime& rt,const Function& fn,const Value& source) {
        if (rt.trace_) rt.trace_->enter(fn,source);
    }
    // Explicit eval is a language operation, not a recovery path for failed
    // compilation. Keep its lexical activation and the current tail trace.
    static Value evaluate_explicit_native_tail(Runtime& rt,const Function& owner,const Function& evaluator,
                                               const Value& site,const Value& expression,std::span<const Value> arguments) {
        Runtime::ScopeChain scopes(rt);
        auto& lexical=scopes.push(owner.closure);
        for (std::size_t n=0;n<arguments.size();++n) lexical.define(owner.params[n],arguments[n]);
        if (!rt.trace_) return rt.eval(expression,lexical);
        rt.trace_->expression(site);
        rt.trace_->enter(evaluator,site);
        return rt.eval_loop(expression,lexical,nullptr,*rt.trace_);
    }
    static bool matches_compiled_condition(const std::string&,const Value&);
    static Value invoke_scoped_expander(Runtime& rt,Environment& env,std::span<const Value> path,
        const Function& owner,const Function& primitive,const List& input,std::span<const Value> bindings) {
        Runtime::ScopeChain scopes(rt);
        auto& lexical=scopes.push(owner.closure);
        for (std::size_t n=0;n<bindings.size();++n) lexical.define(owner.params[n],bindings[n]);
        return with_native_call_path(rt,path,[&] {
            try { return invoke_native_terminal(rt,lexical,path.back(),primitive,input); }
            catch (...) { raise_native_terminal(rt,env,std::current_exception()); }
        });
    }
    static Value reduce_native_verified(Runtime&,Environment&,std::span<const Value>,const Function&,const List&);
    static Value reduce_native_primitive(Runtime&,Environment&,std::span<const Value>,const Function&,const List&);
    template<class Finish=std::nullptr_t>
    static Value invoke_lexical_primitive(Runtime& rt,Environment& env,Environment& definition,
        std::span<const Value> path,const Function& primitive,const List& input,
        std::span<const std::pair<std::string,unsigned>> bindings,std::span<const Value> slots,Finish finish=nullptr) {
        Runtime::ScopeChain scopes(rt);
        auto& lexical=scopes.push(&definition);
        for (const auto& [name,index]:bindings) lexical.define(name,slots[index]);
        return with_native_call_path(rt,path,[&] {
            try {
                if constexpr (std::is_same_v<Finish,std::nullptr_t>)
                    return invoke_native_terminal(rt,lexical,path.back(),primitive,input);
                else {
                    // Explicit eval stays in its current evaluator trace, as
                    // in the REPL, rather than adding an extra eval call frame.
                    enter_native_call(rt,primitive,path.back());
                    auto result=rt.trace_ ? rt.eval_loop(input.front(),lexical,nullptr,*rt.trace_)
                                          : rt.eval(input.front(),lexical);
                    finish(lexical,result);
                    return result;
                }
            } catch (...) { raise_native_terminal(rt,env,std::current_exception()); }
        });
    }
    template<class Action>
    static Value run_scoped_catch_section(Runtime& rt,std::span<const Value> path,Action action) {
        return with_native_call_path(rt,path,std::move(action));
    }
    static void validate_declared_argument(const Value& value,std::string_view type) {
        if (type==":i64") (void)integer(value);
        else if (type==":bool" && !std::holds_alternative<bool>(value.data))
            throw TypedError(":type-error","expected Boolean argument");
        else if (type==":f64" && !std::holds_alternative<double>(value.data))
            throw TypedError(":type-error","expected f64 argument");
    }
    static void validate_declared_result(const Value& value,std::string_view type) {
        if (type==":i64") (void)integer(value);
        else if (type==":bool" && !std::holds_alternative<bool>(value.data))
            throw TypedError(":type-error","expected Boolean return value");
        else if (type==":f64" && !std::holds_alternative<double>(value.data))
            throw TypedError(":type-error","expected f64 return value");
    }
    static Value invoke_native_terminal(Runtime& rt,Environment& env,const Value& source,
                                        const Function& fn,const List& arguments) {
        enter_native_call(rt,fn,source);
        if (fn.body.empty()) return fn.native(rt,env,arguments);
        if (arguments.size()!=fn.params.size())
            throw TypedError(":arity-error","incorrect argument count",
                List{Symbol{"expected"},std::int64_t(fn.params.size()),Symbol{"actual"},std::int64_t(arguments.size())});
        if (fn.types.size()!=arguments.size()) throw Error("invalid saved function signature");
        for (std::size_t n=0;n<arguments.size();++n) validate_declared_argument(arguments[n],fn.types[n]);
        auto result=fn.native(rt,env,arguments);
        validate_declared_result(result,fn.result_type);
        return result;
    }
    [[noreturn]] static void raise_native_terminal(Runtime& rt,Environment& env,const std::exception_ptr& failure) {
        try { std::rethrow_exception(failure); }
        catch (const ConditionError& condition) {
            if (condition.owner()==&rt) throw;
            rt.raise_condition(rt.trace_condition(condition.condition(),true),env);
        }
        catch (const std::bad_alloc&) { throw; }
        catch (const std::exception& cause) { rt.raise_runtime_error(cause,env); }
        std::terminate();
    }
    static Value invoke_native_initializer(Runtime& rt,Environment& env,const Value& enclosing,
                                           const Value& source,const Function& fn,const List& arguments) {
        native_failure_expression(rt,enclosing);
        Runtime::TraceScope nested(rt);
        nested.expression(source);
        nested.enter(fn,source);
        try { return fn.native(rt,env,arguments); }
        catch (...) { raise_native_terminal(rt,env,std::current_exception()); }
    }
    [[noreturn]] static void raise_native_initializer(Runtime& rt,Environment& env,
                                                       const Value& enclosing,const Value& source,
                                                       const std::exception_ptr& failure) {
        native_failure_expression(rt,enclosing);
        Runtime::TraceScope nested(rt);
        nested.expression(source);
        raise_native_terminal(rt,env,failure);
    }
    template<class Action>
    static void run_native_section_path(Runtime& rt,std::span<const Value> path,Action action) {
        with_native_call_path(rt,path,[&] { action(); return Value(Unit{}); });
    }
    static Value filter_native_unary(Runtime&,Environment&,std::span<const Value> path,
                                     const Function& filter,const Value& callback,const Value& input);
    static Value filter_native_unary(Runtime&,Environment&,std::span<const Value> path,const Value& callback,const Value& input);
    static Value map_native_unary(Runtime&,Environment&,std::span<const Value> path,
                                  const Function& map,const Value& callback,const Value& input,bool trace_callback=false);
    static Value map_native_unary(Runtime&,Environment&,std::span<const Value> path,const Value& callback,const Value& input);
    static Value map_native_unary(Runtime& rt,Environment& env,const Value& outer,
                                       const Value& map,const Value& callback,const Value& input);
    static Value invoke_native_multicall(Runtime& rt,Environment& env,std::span<const Value> path,
                                         const Function& fn,const List& arguments) {
        return with_native_call_path(rt,path,[&] {
            try { return invoke_native_terminal(rt,env,path.back(),fn,arguments); }
            catch (...) { raise_native_terminal(rt,env,std::current_exception()); }
        });
    }
    static bool is_runtime_interpreted_function(const Runtime& rt,const Function& fn) {
        return !fn.native && !fn.replacement && !fn.body.empty() && fn.closure &&
            rt.scopes_.contains(fn.closure) && fn.closure->captured;
    }
    // Boundary for an explicitly interpreted user callback selected by a
    // checked Control call site. The values have already been evaluated.
    static Value invoke_evaluated_control_callback(Runtime& rt,Environment& env,std::span<const Value> path,
                                                   Value target,List arguments) {
        return with_native_call_path(rt,path,[&] {
            try {
                Runtime::EvaluatedCall call{std::move(target),std::move(arguments)};
                if (rt.trace_) return rt.eval_loop(path.back(),env,nullptr,*rt.trace_,&call);
                Runtime::TraceScope trace(rt);
                return rt Environment& env,
                                   std::span<const Value* const> ancestors,
                                   const Function& primitive, const std::exception_ptr& failure) {
        if (!rt.trace_ || ancestors.empty()) std::rethrow_exception(failure);
        rt.trace_->expression(*ancestors.front());
        raise_at(rt, env, *rt.trace_, ancestors, &primitive, failure);
    }
    [[noreturn]] static void raise_literal_error(Runtime& rt,Environment& env,
                                                 std::span<const Value* const> ancestors,
                                                 const Function* primitive,const std::exception_ptr& failure) {
        if (!rt.trace_ || ancestors.empty()) finish_literal_error(rt,env,primitive,failure);
        rt.trace_->expression(*ancestors.front());
        raise_at(rt,env,*rt.trace_,ancestors,primitive,failure);
    }
private:
    template<class Action>
    static Value descend_native_call_path(Runtime& rt,std::span<const Value> path,Action& action) {
        if (path.size()==1) return action();
        Runtime::TraceScope nested(rt);
        auto inner=path.subspan(1);
        nested.expression(inner.front());
        return descend_native_call_path(rt,inner,action);
    }
    template<class Action>
    static Value with_native_call_path(Runtime& rt,std::span<const Value> path,Action action) {
        if (!rt.trace_ || path.empty()) return action();
        rt.trace_->expression(path.front());
        return descend_native_call_path(rt,path,action);
    }
    [[noreturn]] static void finish_literal_error(Runtime&,Environment&,const Function*,
                                                  const std::exception_ptr&);
    [[noreturn]] static void raise_at(Runtime& rt, Environment& env, Runtime::TraceScope& trace,
                                      std::span<const Value* const> level, const Function* primitive,
                                      const std::exception_ptr& failure) {
        if (level.size()>1) {
            Runtime::TraceScope nested(rt);
            nested.expression(*level[1]);
            raise_at(rt,env,nested,level.subspan(1),primitive,failure);
        }
        if (primitive) trace.enter(*primitive,*level.front());
        try { std::rethrow_exception(failure); }
        catch (const DeferredLiteralError&) { finish_literal_error(rt,env,primitive,failure); }
        catch (const ConditionError& condition) {
            if (condition.owner()==&rt) throw;
            rt.raise_condition(rt.trace_condition(condition.condition(),true),env);
        }
        catch (const std::bad_alloc&) { throw; }
        catch (const std::exception& cause) { rt.raise_runtime_error(cause,env); }
        std::terminate();
    }
};
}

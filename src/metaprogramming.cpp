#include "native-activation.hpp"
#include <array>
#include "lisp.hpp"
#include "native-pair-bindings.hpp"
#include "native-pair-trace.hpp"
#include <bit>
#include <sstream>
#include <algorithm>
#include <unordered_set>

namespace lisp {
namespace {
Value origin_record(const std::shared_ptr<const SourceOrigin>& origin,unsigned depth,unsigned& budget) {
    if(!origin || depth>=32 || budget==0)return Nil{};
    --budget;
    return List{origin->source,std::int64_t(origin->line),std::int64_t(origin->column),std::int64_t(origin->end_line),std::int64_t(origin->end_column),origin->transformer,origin_record(origin->previous,depth+1,budget),origin_record(origin->definition,depth+1,budget)};
}
}
Value source_origin(const std::shared_ptr<const SourceOrigin>& origin,unsigned depth) {unsigned budget=128;return origin_record(origin,depth,budget);}
Value syntax_source_map(const Value& value) {
    List records;
    bool complete=true;
    std::function<void(const Value&,List,std::shared_ptr<const SourceOrigin>,unsigned)> visit;
    visit=[&](const Value& node,List path,std::shared_ptr<const SourceOrigin> inherited,unsigned depth){
        if(records.size()>=512 || depth>=128){complete=false;return;}
        auto origin=node.origin?node.origin:inherited;
        if(origin)records.emplace_back(List{path,source_origin(origin),bool(node.origin)});
        if(std::holds_alternative<Pair>(node.data)) {
            if(is_list(node)) {
                auto children=list(node);
                for(std::size_t i=0;i<children.size()&&complete;++i){auto next=path;next.emplace_back(std::int64_t(i));visit(children[i],next,origin,depth+1);}
            }else {
                auto first=path;first.emplace_back(Symbol{"car"});visit(car(node),first,origin,depth+1);
                path.emplace_back(Symbol{"cdr"});visit(cdr(node),path,origin,depth+1);
            }
        }
    };
    visit(value,{},nullptr,0);
    return List{complete,records};
}
void Runtime::configure_reader(Reader& reader) {
    reader.set_dispatch([this](const std::string& tag,const Value& operand){return read_dispatch(tag,operand,*global_);});
}
Value Runtime::read_dispatch(const std::string& tag,const Value& form,Environment& env) {
    return read_dispatch_with(tag,form,env,[&](const auto& fn) {
        return apply_transformer(fn,List{form},env);
    });
}
template<class Body>
Value Runtime::read_dispatch_with(const std::string& tag,const Value& form,Environment& env,Body body) {
    auto fn=lookup_transformer("%reader:"+tag,env);
    if(!fn || !fn->macro)throw Error("unknown reader extension: "+tag);
    auto result=body(fn);
    if(form.origin) {auto origin=*form.origin;origin.transformer="#@"+tag;origin.previous=form.origin;origin.definition=fn->definition_origin;result.origin=std::make_shared<SourceOrigin>(std::move(origin));}
    return result;
}
namespace {
bool named(const Value& value, const char* name) {
    auto s = std::get_if<Symbol>(&value.data);
    return s && s->name() == name;
}
bool headed(const Value& value, const char* name) {
    return std::holds_alternative<Pair>(value.data) && named(car(value), name);
}
}
bool has_lexical_context(const Value& value) {
    std::vector<const Value*> pending{&value};
    while(!pending.empty()) {
        auto item=pending.back();pending.pop_back();
        if(auto id=std::get_if<Symbol>(&item->data);id && (id->lexical_context || id->name().starts_with("%hygiene-")))return true;
        if(auto pair=std::get_if<Pair>(&item->data)){pending.push_back(&(*pair)->head);pending.push_back(&(*pair)->tail);}
    }
    return false;
}
Value syntax_datum(const Value& value,unsigned depth) {
    if(depth>128)throw Error("syntax datum nesting limit");
    if(auto id=std::get_if<Symbol>(&value.data))return Symbol{id->name()};
    if(std::holds_alternative<Pair>(value.data))return cons(syntax_datum(car(value),depth+1),syntax_datum(cdr(value),depth+1));
    auto result=value;result.origin.reset();return result;
}
Value Runtime::hygienic_template(const Value& form,Environment& env,const std::shared_ptr<Function>& context,
    const std::unordered_map<std::string,Value>& bindings,unsigned depth) {
    return hygienic_template_with(form,context,bindings,depth,[&](const Value& expression) { return eval(expression,env); });
}
template<class Unquote>
Value Runtime::hygienic_template_with(const Value& form,const std::shared_ptr<Function>& context,
    const std::unordered_map<std::string,Value>& bindings,unsigned depth,const Unquote& unquote) {
    if(depth>128)throw Error("hygienic template nesting limit");
    auto walk=[&](const Value& value,const auto& names){return hygienic_template_with(value,context,names,depth+1,unquote);};
    if(auto id=std::get_if<Symbol>(&form.data)) {
        if(auto it=bindings.find(id->name());it!=bindings.end())return it->second;
        if(id->name().starts_with(":"))return form;
        auto result=form;std::get<Symbol>(result.data).lexical_context=context;return result;
    }
    if(!std::holds_alternative<Pair>(form.data))return form;
    if(headed(form,"unquote")) {auto parts=list(form);if(parts.size()!=2)throw Error("invalid hygienic unquote");return unquote(parts[1]);}
    if(headed(form,"quote"))return form;
    if(headed(form,"quasiquote")||headed(form,"syntax-quote")||headed(form,"hygienic-quote"))throw Error("nested quotation in hygienic template is not yet supported");
    auto parts=list(form);auto head=parts.front();
    auto fresh=[&](const Value& name,auto& names){
        auto key=symbol(name);static std::atomic<std::uint64_t> next{0};Value generated=Symbol{"%hygiene-"+std::to_string(++next)};names.insert_or_assign(key,generated);return generated;
    };
    if(named(head,"let") || named(head,"let-values")) {
        if(parts.size()<3)throw Error("invalid hygienic binding form");
        auto names=bindings;List declarations;
        for(auto& declaration:list(parts[1])) {
            auto fields=list(declaration);if(fields.size()!=2)throw Error("invalid hygienic binding");
            auto expression=walk(fields[1],bindings);Value name;
            if(named(head,"let-values")) {List keys;for(auto& key:list(fields[0]))keys.push_back(fresh(key,names));name=keys;}
            else name=fresh(fields[0],names);
            declarations.emplace_back(List{name,expression});
        }
        List result{head,declarations};for(std::size_t i=2;i<parts.size();++i)result.push_back(walk(parts[i],names));return result;
    }
    if(named(head,"fn")) {
        if(parts.size()<3)throw Error("invalid hygienic lambda");
        auto names=bindings;List parameters;
        for(auto& param:list(parts[1])) {
            if(std::holds_alternative<Pair>(param.data)) {auto fields=list(param);if(fields.size()!=2)throw Error("invalid hygienic typed parameter");parameters.emplace_back(List{fresh(fields[0],names),fields[1]});}
            else parameters.push_back(fresh(param,names));
        }
        List result{head,parameters};for(std::size_t i=2;i<parts.size();++i)result.push_back(walk(parts[i],names));return result;
    }
    if(named(head,"def")||named(head,"defn")||named(head,"defmacro")||named(head,"defclass")||named(head,"defgeneric")||named(head,"defmethod")||named(head,"for/list")||named(head,"defsymbol")||named(head,"defreader")||named(head,"macro")||named(head,"defoperative"))throw Error("declaration or unsupported binder in hygienic template");
    List result;
    for(std::size_t i=0;i<parts.size();++i) {
        auto& item=parts[i];
        if(headed(item,"unquote-splicing")) {auto splice=list(item);if(splice.size()!=2)throw Error("invalid hygienic splice");auto values=list(unquote(splice[1]));result.insert(result.end(),values.begin(),values.end());}
        else if(i==0 && (named(item,"if")||named(item,"cond")||named(item,"do")||named(item,"set")||named(item,"loop")||named(item,"unwind-protect")||named(item,"parallel")))result.push_back(item);
        else result.push_back(walk(item,bindings));
    }
    Value value(result);value.origin=form.origin;return value;
}
namespace {
Value quasiquote_cons(const Value& source,const Value& head,const Value& tail) {
    auto result=cons(head,tail);
    result.origin=source.origin;
    return result;
}
Value expansion_origin(Value result,const Value& form,const Function& fn) {
    if (form.origin) {
        auto origin=*form.origin;
        origin.transformer=repr(car(form));
        origin.previous=form.origin;
        origin.definition=fn.definition_origin;
        result.origin=std::make_shared<SourceOrigin>(std::move(origin));
    }
    return result;
}
}
Value Runtime::quasiquote(const Value& form, Environment& env, unsigned level, unsigned depth, std::unordered_map<std::string,Value>* fresh) {
    if (depth > 128) throw Error("quasiquote nesting limit exceeded");
    if (!std::holds_alternative<Pair>(form.data)) {
        if(fresh && level==1) if(auto id=std::get_if<Symbol>(&form.data);id && id->name().size()>1 && id->name().back()=='#') {
            auto found=fresh->find(id->name());if(found!=fresh->end())return found->second;
            auto generated=invoke(global_->get("gensym"),{},env);fresh->emplace(id->name(),generated);return generated;
        }
        return form;
    }
    if (headed(form, "syntax-quote") || headed(form, "quasiquote") || headed(form, "unquote") || headed(form, "unquote-splicing")) {
        auto parts = list(form);
        if (parts.size() != 2) throw Error("incorrect quasiquote form arity");
        if (named(parts[0], "quasiquote") || named(parts[0], "syntax-quote")) return List{parts[0], quasiquote(parts[1], env, level+1, depth+1,fresh)};
        if (level == 1) {
            if (named(parts[0], "unquote-splicing")) throw Error("splice requires a list element");
            return eval(parts[1], env);
        }
        return List{parts[0], quasiquote(parts[1], env, level-1, depth+1,fresh)};
    }
    auto head = car(form);
    auto tail = cdr(form);
    if (level == 1 && headed(head, "unquote-splicing")) {
        auto parts = list(head);
        if (parts.size()!=2) throw Error("incorrect splice arity");
        auto values = list(eval(parts[1], env));
        auto result = quasiquote(tail, env, level, depth+1,fresh);
        for (auto it=values.rbegin();it!=values.rend();++it) result=cons(*it,result);
        return result;
    }
    auto first = quasiquote(head, env, level, depth+1,fresh);
    return quasiquote_cons(form,first,quasiquote(tail,env,level,depth+1,fresh));
}
std::shared_ptr<Function> Runtime::lookup_transformer(const std::string& key, Environment& env) {
    for (auto frame=&env; frame; frame=frame->parent) {
        auto it=frame->bindings.find(key);
        if(it==frame->bindings.end()) continue;
        auto fn=std::get_if<std::shared_ptr<Function>>(&it->second.data);
        return fn && ((*fn)->macro || (*fn)->operative) ? *fn : nullptr;
    }
    return {};
}
std::shared_ptr<Function> Runtime::macro_binding(const Value& form, Environment& env) {
    if(auto name=std::get_if<Symbol>(&form.data)) {
        auto fn=lookup_transformer(name->name(),name->lexical_context?*name->lexical_context->closure:env);
        return fn && fn->symbol_macro ? fn : nullptr;
    }
    if (!std::holds_alternative<Pair>(form.data)) return {};
    auto head=car(form);
    auto name=std::get_if<Symbol>(&head.data);
    if (!name) return {};
    const auto& key=name->name();
    if(key=="set") {
        auto xs=list(form);
        if(xs.size()!=3)return {};
        if(auto target=std::get_if<Symbol>(&xs[1].data)) {
            auto fn=lookup_transformer(target->name(),target->lexical_context?*target->lexical_context->closure:env);
            return fn && fn->symbol_macro ? fn : nullptr;
        }
        if(std::holds_alternative<Pair>(xs[1].data)) {
            auto accessor=car(xs[1]);
            if(auto id=std::get_if<Symbol>(&accessor.data))return lookup_transformer("%setter:"+id->name(),env);
        }
        return {};
    }
    if(key=="quote" || key=="quasiquote" || key=="hygienic-quote" || key=="syntax-quote" || key=="defphase-module" || key=="import-phase" || key=="defreader" || key=="defmacro" || key=="defoperative" || key=="with-syntax-context" || key=="compile-time" || key=="unquote" || key=="unquote-splicing" || key=="defsymbol" || key=="macro" || key=="defsetter" || key=="defcompiler-macro")return {};
    auto fn=lookup_transformer(key,name->lexical_context?*name->lexical_context->closure:env);
    return fn && !fn->symbol_macro ? fn : nullptr;
}
Value Runtime::expand_once(const Value& form, Environment& env) {
    auto fn=macro_binding(form,env);
    if(!fn)return form;
    if(fn->symbol_macro) {
        auto replacement=apply_transformer(fn,{},env);
        if(headed(form,"set"))return List{Symbol{"set"},replacement,list(form)[2]};
        return replacement;
    }
    if(headed(form,"set")) {
        auto xs=list(form);
        auto args=list(cdr(xs[1]));args.push_back(xs[2]);
        return apply_transformer(fn,args,env);
    }
    return expansion_origin(apply_transformer(fn,list(cdr(form)),env),form,*fn);
}
Value Runtime::apply_transformer(const std::shared_ptr<Function>& fn,const List& args,Environment& env) {
    return apply_transformer_body(fn,args,env,[&](Environment& frame) {
        if (fn->macro && !fn->operative && fn->native) {
            List bound(args.begin(),args.begin()+fn->params.size());
            if (!fn->rest_parameter.empty()) bound.push_back(frame.get(fn->rest_parameter));
            TraceScope body_trace(*this);
            body_trace.expression(fn->body.front());
            return fn->native(*this,frame,bound);
        }
        return sequence(fn->body,0,frame);
    });
}
template<class Body>
Value Runtime::apply_transformer_body(const std::shared_ptr<Function>& fn,const List& args,Environment& env,Body body) {
    TraceScope trace(*this);
    Value call = Symbol{fn->debug_name.empty() ? "<transformer>" : fn->debug_name};
    call.origin = fn->definition_origin;
    trace.expression(call);
    trace.enter(*fn, call);
    try {
    if(args.size()<fn->params.size() || (fn->rest_parameter.empty() && args.size()!=fn->params.size())) throw Error("incorrect macro argument count");
    ScopeChain chain(*this);
    auto& frame=chain.push(fn->closure);
    for(std::size_t i=0;i<fn->params.size();++i) frame.define(fn->params[i],args[i]);
    if(!fn->rest_parameter.empty()) frame.define(fn->rest_parameter,List(args.begin()+fn->params.size(),args.end()));
    if(fn->operative) {
        auto evaluator=std::make_shared<Function>();
        evaluator->evaluates_in_closure=true; evaluator->closure=&env;
        for(auto* scope=&env;scope;scope=scope->parent) scope->captured=true;
        functions_.push_back(evaluator);
        frame.define(fn->caller_parameter,evaluator);
    }
    Value context=expansion_contexts_.empty()?Value(Nil{}):expansion_contexts_.back();
    for(auto* caller=&env;caller;caller=caller->parent) {
        auto it=caller->bindings.find("%syntax-context");
        if(it!=caller->bindings.end()) {context=it->second;break;}
    }
    expansion_contexts_.push_back(context);
    struct ContextGuard {std::vector<Value>& contexts; ~ContextGuard(){contexts.pop_back();}} guard{expansion_contexts_};
    transformer_contexts_.push_back(fn);
    struct TransformerGuard {std::vector<std::shared_ptr<Function>>& contexts;~TransformerGuard(){contexts.pop_back();}} transformer_guard{transformer_contexts_};
    return body(frame);
    } catch (const ConditionError& failure) {
        if (failure.owner() == this) throw;
        raise_condition(trace_condition(failure.condition(), true), env);
    } catch (const std::bad_alloc&) {
        throw;
    } catch (const std::exception& failure) {
        raise_runtime_error(failure, env);
    }
}
Value NativePairTraceAccess::macroexpand_once(Runtime& rt,Environment& env,const Value& form) {
    const auto fn=rt.macro_binding(form,env);
    return fn && fn->macro ? rt.expand_once(form,env) : form;
}
Value NativePairTraceAccess::expand_local_macro(Runtime& rt,Environment& env,const Value& form) {
    using namespace native_pair;
    const auto sequence=list(form);
    const auto definition=list(sequence[1]);
    const auto query=list(sequence[2]);
    const bool once=symbol(query[0])=="macroexpand-1";
    const auto input=list(query[1])[1];
    const auto template_form=list(definition[3])[1];
    if (rt.handlers_ || has_call_transformer(rt,env,form) || !canonical_active_macroexpand(env,once)
        || (!once && rt.macro_binding(template_form,env))) {
        throw_native_macro_refusal(rt);
    }
    auto function_value=rt.define_transformer(sequence[1],definition,env,false);
    const auto fn=rt.macro_binding(input,env);
    if (!fn || fn!=std::get<std::shared_ptr<Function>>(function_value.data))
        throw_native_macro_refusal(rt);
    return expansion_origin(apply_local_plus(rt,env,fn,list(cdr(input))),input,*fn);
}
Value NativePairTraceAccess::apply_local_plus(Runtime& rt,Environment& env,
    const std::shared_ptr<Function>& fn,const List& args) {
    // All callers have already verified the bounded template. Each original
    // spine origin goes on its fresh cell, as in ordinary quasiquote.
    const auto quotation=list(fn->body[0]);
    const auto& template_form=quotation[1];
    return rt.apply_transformer_body(fn,args,env,[&](Environment& lexical) {
        if (named(quotation[0],"hygienic-quote")) {
            return rt.hygienic_template_with(template_form,rt.transformer_contexts_.back(),{},0,
                [&](const Value& expression) {
                    const auto* id=std::get_if<Symbol>(&expression.data);
                    if (!id || id->lexical_context || id->name()!=fn->params[0])
                        throw Error("unsupported unquote in compiled hygienic template");
                    return lexical.get(id->name());
                });
        }
        const auto middle=cdr(template_form);
        const auto last=cdr(middle);
        const auto parameter=list(car(middle))[1];
        return quasiquote_cons(template_form,car(template_form),
            quasiquote_cons(middle,lexical.get(symbol(parameter)),
                quasiquote_cons(last,car(last),cdr(last))));
    });
}
Value NativePairTraceAccess::run_literal_setter(Runtime& rt,Environment& env,const Value& form) {
    using namespace native_pair;
    require_native_context(rt);
    const auto sequence=list(form);
    const auto definition=list(sequence[1]);
    const auto object=list(sequence[2]);
    const auto make=list(object[2]);
    const auto assignment=list(sequence[4]);
    const auto read=list(sequence[5]);

    if (rt.handlers_ || has_call_transformer(rt,env,form))
        throw_native_macro_refusal(rt);
    const auto check_call=[&](const Value& source) {
        if (has_call_transformer(rt,env,source)) throw_native_macro_refusal(rt);
    };
    const auto primitive=[&](ObjectCall call) -> const Function& {
        if (!canonical_object_call(env,call)) throw_native_macro_refusal(rt);
        return *std::get<std::shared_ptr<Function>>(env.bindings.at(object_call_name(call)).data);
    };
    Runtime::TraceScope outer(rt);
    outer.expression(form);
    const auto bind_class=[&] {
        Runtime::TraceScope statement(rt);
        statement.expression(sequence[1]);
        check_call(sequence[1]);
        const auto key=symbol(definition[1]);
        const auto& cls=primitive(ObjectCall::Class);
        // Same argument values as defclass's ordinary (class name nil slots).
        const auto type=invoke_native_initializer(rt,env,sequence[1],sequence[1],cls,
            List{Symbol{key},Nil{},definition[3]});
        env.define(key,type);
    };
    bind_class();
    {
        Runtime::TraceScope statement(rt);
        statement.expression(sequence[2]);
        check_call(sequence[2]);
        check_call(object[2]);
        const auto& allocate=primitive(ObjectCall::New);
        auto created=invoke_native_initializer(rt,env,sequence[2],object[2],allocate,
            List{env.get(symbol(make[1])),make[2]});
        env.define(symbol(object[1]),std::move(created));
    }

    const auto registered=rt.define_auxiliary_transformer(list(sequence[3]),env,true);
    const auto fn=rt.macro_binding(sequence[4],env);
    if (!fn || fn!=std::get<std::shared_ptr<Function>>(registered.data))
        throw_native_macro_refusal(rt);
    const auto place=list(assignment[1]);
    const auto templ=list(fn->body[0])[1];
    {
        Runtime::TraceScope statement(rt);
        statement.expression(sequence[4]);
        const auto expanded=rt.apply_transformer_body(fn,List{place[1],assignment[2]},env,[&](Environment& lexical) {
            const auto inputs=cdr(templ);
            const auto quoted=cdr(inputs);
            const auto last=cdr(quoted);
            const auto key=car(quoted);
            const auto operand=cdr(key);
            const auto quote=quasiquote_cons(key,car(key),quasiquote_cons(operand,car(operand),cdr(operand)));
            const auto target=lexical.get(symbol(list(car(inputs))[1]));
            const auto value=lexical.get(symbol(list(car(last))[1]));
            return quasiquote_cons(templ,car(templ),quasiquote_cons(inputs,target,
                quasiquote_cons(quoted,quote,quasiquote_cons(last,value,cdr(last)))));
        });
        check_call(expanded);
        const auto write=list(expanded);
        const auto& writer=primitive(ObjectCall::SetSlot);
        // The fresh parentless class cannot have a live user slot callback:
        // policy registration keys by ClassRef identity, not the class name.
        statement.expression(expanded);
        try {
            invoke_native_terminal(rt,env,expanded,writer,
                List{env.get(symbol(write[1])),list(write[2])[1],write[3]});
        } catch (...) { raise_native_terminal(rt,env,std::current_exception()); }
    }
    check_call(sequence[5]);
    outer.expression(sequence[5]);
    const auto& observer=primitive(ObjectCall::Slot);
    try {
        return invoke_native_terminal(rt,env,sequence[5],observer,
            List{env.get(symbol(read[1])),list(read[2])[1]});
    } catch (...) { raise_native_terminal(rt,env,std::current_exception()); }
}
Value NativePairTraceAccess::run_literal_operative(Runtime& rt,Environment& env,const Value& form) {
    using namespace native_pair;
    require_native_context(rt);
    const auto sequence=list(form);
    const auto definition=list(sequence[1]);
    const auto call=list(sequence[2]);
    if (rt.handlers_ || has_call_transformer(rt,env,form))
        throw_native_macro_refusal(rt);
    Runtime::TraceScope outer(rt);
    outer.expression(form);
    Value registered;
    {
        Runtime::TraceScope declaration(rt);
        declaration.expression(sequence[1]);
        registered=rt.define_operative(sequence[1],definition,env);
    }
    outer.expression(sequence[2]);
    const auto fn=rt.macro_binding(sequence[2],env);
    if (!fn || fn!=std::get<std::shared_ptr<Function>>(registered.data) || !fn->operative)
        throw_native_macro_refusal(rt);
    const auto selected=rt.apply_transformer_body(fn,List{call[1],call[2]},env,[&](Environment& lexical) {
        const auto call_form=fn->body[0];
        if (!canonical_forwarding_call(lexical,ForwardingCall::Funcall)
            || has_call_transformer(rt,lexical,call_form))
            throw_native_macro_refusal(rt);
        const auto action=list(call_form);
        const auto capability=lexical.get(symbol(action[1]));
        const auto* caller=std::get_if<std::shared_ptr<Function>>(&capability.data);
        if (!caller || !*caller || (*caller)->closure!=&env || !(*caller)->evaluates_in_closure
            || (*caller)->replacement || (*caller)->macro || (*caller)->operative)
            throw_native_macro_refusal(rt);
        const auto argument=lexical.get(symbol(action[2]));
        // i64 is self-evaluating in the verified caller's lexical environment.
        // No other form and no unselected operand reaches evaluator dispatch.
        if (!std::holds_alternative<std::int64_t>(argument.data)) throw_native_macro_refusal(rt);
        return argument;
    });
    return expansion_origin(selected,sequence[2],*fn);
}
Value NativePairTraceAccess::run_literal_reader_dispatch(Runtime& rt,Environment& env,const Value& form) {
    using namespace native_pair;
    require_native_context(rt);
    const auto seq=list(form);
    const auto eval_call=list(seq[2]);
    const auto read_call=list(eval_call[1]);
    if (rt.handlers_ || has_call_transformer(rt,env,form))
        throw_native_macro_refusal(rt);
    Runtime::TraceScope outer(rt);
    outer.expression(form);
    Value registered;
    {
        Runtime::TraceScope definition(rt);
        definition.expression(seq[1]);
        registered=rt.define_transformer(seq[1],list(seq[1]),env,true);
    }
    outer.expression(seq[2]);
    if (!canonical_eval(env) || has_call_transformer(rt,env,seq[2])
        || !canonical_literal_meta(env,LiteralMeta::Read) || has_call_transformer(rt,env,eval_call[1]))
        throw_native_macro_refusal(rt);
    const auto fn=std::get<std::shared_ptr<Function>>(registered.data);
    Reader reader(*std::get<Text>(read_call[1].data).storage,"<read>");
    reader.set_dispatch([&](const std::string& tag,const Value& operand) {
        if (tag!="v") throw_native_macro_refusal(rt);
        return rt.read_dispatch_with(tag,operand,env,[&](const auto& live) {
            if (live!=fn) throw_native_macro_refusal(rt);
            return rt.apply_transformer_body(fn,List{operand},env,[&](Environment& lexical) {
                const auto templ=list(fn->body[0])[1];
                const auto splice=cdr(templ);
                const auto name=list(car(splice))[1];
                const auto values=list(lexical.get(symbol(name)));
                auto tail=cdr(splice);
                for (auto it=values.rbegin();it!=values.rend();++it) tail=cons(*it,tail);
                return quasiquote_cons(templ,car(templ),tail);
            });
        });
    });
    std::optional<Value> expanded;
    {
        Runtime::TraceScope read(rt);
        read.expression(eval_call[1]);
        const auto read_fn=std::get<std::shared_ptr<Function>>(env.get("read").data);
        read.enter(*read_fn,eval_call[1]);
        expanded=reader.next();
        if (!expanded || reader.next()) throw_native_macro_refusal(rt);
    }
    if (!bindings_match(env,mask(Primitive::List)) || has_call_transformer(rt,env,*expanded))
        throw_native_macro_refusal(rt);
    const auto fields=list(*expanded);
    if (fields.empty() || !named(fields[0],"list") ||
        !std::all_of(fields.begin()+1,fields.end(),[](const auto& v) { return std::holds_alternative<std::int64_t>(v.data); }))
        throw_native_macro_refusal(rt);
    // Verified expansion calls the real list primitive with self-evaluating
    // operands. Nothing arbitrary is executed.
    outer.expression(*expanded);
    const auto list_fn=std::get<std::shared_ptr<Function>>(env.get("list").data);
    return invoke_native_terminal(rt,env,*expanded,*list_fn,List(fields.begin()+1,fields.end()));
}
Value NativePairTraceAccess::transform_local_macro(Runtime& rt,Environment& env,const Value& form) {
    using namespace native_pair;
    const auto outer=list(form);
    const bool named=symbol(outer[0])=="do";
    const auto transform=named ? list(outer[2]) : outer;
    if (rt.handlers_ || (named && has_call_transformer(rt,env,form))
        || !canonical_raw_macro(env,named)) throw_native_macro_refusal(rt);
    Value function;
    if (named) {
        const auto definition=list(outer[1]);
        rt.define_transformer(outer[1],definition,env,false);
        const auto lookup=list(transform[1]);
        const auto quoted_name=list(lookup[1])[1];
        function=MacroFunctionEntry{}(rt,env,List{quoted_name});
    } else {
        const auto literal=list(transform[1]);
        rt.has_transformers_=true;
        function=rt.make_function(literal[1],literal,2,env,true);
    }
    const auto quote=list(transform[2]);
    const auto fn=std::get<std::shared_ptr<Function>>(function.data);
    return apply_local_plus(rt,env,fn,list(quote[1]));
}
Value NativePairTraceAccess::expand_macro_addition(Runtime& rt,Environment& env,const Value& form) {
    const auto outer=list(form);
    const bool named=symbol(outer[0])=="do";
    if (rt.handlers_ || has_call_transformer(rt,env,form)
        || !native_pair::bindings_match(env,native_pair::mask(native_pair::Primitive::Add)))
        throw_native_macro_refusal(rt);
    const auto execute=[&](Environment& caller,const std::shared_ptr<Function>& fn) {
        const auto bound=rt.macro_binding(outer[2],caller);
        if (!bound || bound!=fn) throw_native_macro_refusal(rt);
        const auto expansion=apply_local_plus(rt,caller,fn,list(cdr(outer[2])));
        return expansion_origin(expansion,outer[2],*fn);
    };
    if (named) {
        const auto definition=list(outer[1]);
        const auto value=rt.define_transformer(outer[1],definition,env,false);
        return execute(env,std::get<std::shared_ptr<Function>>(value.data));
    }
    const auto binding=list(car(outer[1]));
    const auto literal=list(binding[1]);
    Runtime::ScopeChain scopes(rt);
    auto& local=scopes.push(&env);
    rt.has_transformers_=true;
    // The initializer captures the parent. The macro name exists only in
    // the child scope, as with ordinary let.
    auto value=rt.make_function(literal[1],literal,2,env,true);
    auto fn=std::get<std::shared_ptr<Function>>(value.data);
    local.define(symbol(binding[0]),std::move(value));
    return execute(local,fn);
}
Value NativePairTraceAccess::expand_variadic_macro(Runtime& rt,Environment& env,const Value& form) {
    using namespace native_pair;
    const auto outer=list(form);
    const auto def=list(outer[1]);
    const bool rest=symbol(def[1])=="collect-remaining";
    const auto dependencies=mask(Primitive::Cons)|mask(Primitive::List);
    if (rt.handlers_ || has_call_transformer(rt,env,form) ||
        (rest ? !bindings_match(env,dependencies) : !canonical_at(env)))
        throw_native_macro_refusal(rt);
    const auto value=rt.define_transformer(outer[1],def,env,false);
    const auto fn=rt.macro_binding(outer[2],env);
    if (!fn || fn!=std::get<std::shared_ptr<Function>>(value.data))
        throw_native_macro_refusal(rt);
    const auto expanded=rt.apply_transformer_body(fn,list(cdr(outer[2])),env,[&](Environment& lexical) -> Value {
        const auto body=list(fn->body[0]);
        if (rest) return cons(list(body[1])[1],lexical.get(symbol(body[2])));
        return list_at(lexical.get(symbol(body[1])),body[2]);
    });
    return expansion_origin(expanded,outer[2],*fn);
}
Value Runtime::expand(const Value& form, Environment& env, bool recursive) {
    if(recursive) return expand_tree(form,env,0);
    auto result=form;
    for(unsigned i=0;; ++i) {
        auto fn=macro_binding(result,env); if(!fn || fn->operative) break;
        if(i>=128) throw Error("macro expansion limit exceeded");
        result=expand_once(result,env);
    }
    return result;
}
Value Runtime::expand_tree(const Value& form, Environment& env, unsigned depth) {
    if(depth>128) throw Error("recursive macro expansion limit exceeded");
    auto result=expand(form,env,false);
    if(!std::holds_alternative<Pair>(result.data)) return result;
    auto xs=list(result);
    auto head=xs.front();
    if(auto fn=macro_binding(result,env);fn && fn->operative) return result;
    if(named(head,"quote") || named(head,"quasiquote") || named(head,"hygienic-quote") || named(head,"syntax-quote") || named(head,"defphase-module") || named(head,"import-phase") || named(head,"defreader") || named(head,"defmacro") || named(head,"defoperative") || named(head,"compile-time") || named(head,"defclass") || named(head,"defgeneric") || named(head,"defsymbol") || named(head,"macro") || named(head,"defsetter") || named(head,"defcompiler-macro")) return result;
    if(expansion_fuel_) if(auto name=std::get_if<Symbol>(&head.data)) {
        auto key=name->name();
        for(auto* frame=&env;frame;frame=frame->parent) {
            if(frame->bindings.contains("%compiler-macro:"+key)) {
                if(auto fn=lookup_transformer("%compiler-macro:"+key,*frame)) {
                    auto replacement=apply_transformer(fn,list(cdr(result)),env);
                    if(!named(replacement,":keep-original") && !(replacement==result))return expand_tree(replacement,env,depth+1);
                }
                break;
            }
            if(frame->bindings.contains(key))break;
        }
    }
    std::size_t start=0;
    ScopeChain chain(*this);
    Environment* body_env=&env;
    if(named(head,"with-syntax-context")) {
        if(xs.size()<3 || !headed(xs[1],"quote") || list(xs[1]).size()!=2)throw Error("compiler syntax context must be literal quoted data");
        auto& frame=chain.push(&env);frame.define("%syntax-context",list(xs[1])[1]);
        List body{Symbol{"do"}};
        for(std::size_t i=2;i<xs.size();++i)body.push_back(expand_tree(xs[i],frame,depth+1));
        if(body.size()==2)return body[1];
        return body;
    }
    if(named(head,"defn") || named(head,"defmethod") || named(head,"fn")) {
        start=named(head,"fn")?2:3;
        if(xs.size()<start)throw Error("missing function parameters");
        auto& frame=chain.push(&env);
        if(named(head,"defn"))frame.define(symbol(xs[1]),Unit{});
        for(const auto& p:list(xs[start-1]))frame.define(symbol(std::holds_alternative<Pair>(p.data)?car(p):p),Unit{});
        body_env=&frame;
    } else if(named(head,"def") || named(head,"set")) start=2;
    else if(named(head,"let") || named(head,"let-values")) {
        if(xs.size()<2) throw Error("missing binding list");
        auto bindings=list(xs[1]);
        for(auto& binding:bindings) {auto b=list(binding);if(b.size()!=2)throw Error("invalid binding");b[1]=expand_tree(b[1],env,depth+1);binding=b;}
        auto& frame=chain.push(&env);
        for(const auto& binding:bindings) {
            auto key=car(binding);
            if(named(head,"let-values")) {for(auto& n:list(key))frame.define(symbol(n),Unit{});}
            else if(headed(list(binding)[1],"macro")) frame.define(symbol(key),eval(list(binding)[1],env));
            else frame.define(symbol(key),Unit{});
        }
        xs[1]=bindings;start=2;body_env=&frame;
    } else if(named(head,"for/list")) return result;
    for(std::size_t i=start;i<xs.size();++i) xs[i]=expand_tree(xs[i],*body_env,depth+1);
    Value rebuilt(xs);rebuilt.origin=result.origin;return rebuilt;
}
Value Runtime::define_phase_module(const List& forms,Environment&) {
    return define_phase_module_with(forms,[&](const List& runtime,Environment& runtime_scope) {
        sequence(runtime,2,runtime_scope);
    });
}
template<class Run>
Value Runtime::define_phase_module_with(const List& forms,Run&& initialize_runtime) {
    if(forms.size()!=4)throw Error("defphase-module requires name, syntax and runtime sections");
    auto module_name=symbol(forms[1]);
    auto syntax=list(forms[2]);auto runtime=list(forms[3]);
    if(syntax.size()<2||runtime.size()<2||!named(syntax[0],"syntax")||!named(runtime[0],"runtime"))throw Error("expected syntax then runtime sections");
    auto exports=[&](const List& section,Environment& frame,bool placeholder) {
        List entries;std::unordered_set<std::string> seen;
        for(auto& id:list(section[1])) {
            auto key=symbol(id);if(!seen.insert(key).second)throw Error("duplicate module export: "+key);
            if(placeholder)entries.emplace_back(List{id,Unit{}});
            else {
                auto found=frame.bindings.find(key);if(found==frame.bindings.end())throw Error("undefined module export: "+key);
                entries.emplace_back(List{id,found->second});
            }
        }
        return entries;
    };
    ScopeChain scopes(*this);
    auto& compile_base=scopes.push(nullptr);compile_base.bindings=module_base_->bindings;
    auto& compile_scope=scopes.push(&compile_base);
    struct PhaseGuard {bool& phase;bool previous;~PhaseGuard(){phase=previous;}} guard{module_syntax_phase_,module_syntax_phase_};
    module_syntax_phase_=true;
    sequence(syntax,2,compile_scope);
    auto syntax_exports=exports(syntax,compile_scope,false);
    auto& runtime_base=scopes.push(nullptr);runtime_base.bindings=module_base_->bindings;
    auto& runtime_scope=scopes.push(&runtime_base);
    module_syntax_phase_=false;
    for(auto& entry:syntax_exports)runtime_scope.define(symbol(car(entry)),list(entry)[1]);
    if(!expansion_fuel_)initialize_runtime(runtime,runtime_scope);
    auto runtime_exports=exports(runtime,runtime_scope,bool(expansion_fuel_));
    auto descriptor=Value(List{syntax_exports,runtime_exports});
    global_->define("%phase-module:"+module_name,descriptor);
    return true;
}
Value Runtime::import_phase(const List& forms,Environment& env) {
    if(forms.size()<4)throw Error("import-phase requires module, phase and exported names");
    auto descriptor=list(global_->get("%phase-module:"+symbol(forms[1])));
    auto phase=symbol(forms[2]);if(phase!="syntax"&&phase!="runtime")throw Error("invalid module phase");
    if(module_syntax_phase_ && phase=="runtime")throw Error("runtime imports unavailable in syntax phase");
    auto entries=list(descriptor[phase=="syntax"?0:1]);List selected;std::unordered_set<std::string> aliases;
    for(std::size_t i=3;i<forms.size();++i) {
        auto id=forms[i],alias=id;
        if(std::holds_alternative<Pair>(id.data)){auto names=list(id);if(names.size()!=2)throw Error("import alias requires name and alias");id=names[0];alias=names[1];}
        auto name=symbol(id);auto key=symbol(alias);if(!aliases.insert(key).second)throw Error("duplicate import alias");
        auto found=std::find_if(entries.begin(),entries.end(),[&](const Value& entry){return symbol(car(entry))==name;});
        if(found==entries.end())throw Error("not exported by module: "+name);
        selected.emplace_back(List{alias,list(*found)[1]});
    }
    for(auto& entry:selected)env.define(symbol(car(entry)),list(entry)[1]);
    return true;
}
Value NativePairTraceAccess::run_literal_lazy_builder(Runtime& rt,Environment& env,const Value& source,
                                                       std::string_view artifact) {
    return run_authenticated_lazy_builder(rt,env,source,[&](Runtime& runtime,Environment& scope,const Value& lambda) {
        return prepare_owned_lazy_transform(runtime,scope,lambda,artifact);
    });
}
Value NativePairTraceAccess::run_authenticated_lazy_builder(Runtime& rt,Environment& env,const Value& source,
                                                            const LazyTransformInstaller& installer) {
    using namespace native_pair;
    const auto block=list(source);
    const auto definition=list(list(block[1]).front());
    const auto make=list(definition[1]);
    const auto contribute=list(block[2]);
    const auto select=list(block[4]);
    if (rt.macro_binding(source,env) || rt.macro_binding(make[2],env))
        throw Error("compiled lazy builder requires unshadowed let and fn syntax");
    if (!canonical_lazy_builder_call(env,LazyBuilderCall::Make) ||
        !canonical_lazy_builder_call(env,LazyBuilderCall::Contribute) ||
        !canonical_lazy_builder_call(env,LazyBuilderCall::Seal) ||
        !canonical_array_ref(env) || !canonical_object_call(env,ObjectCall::New) ||
        !has_inert_expansion(rt,env,list(make[2])[2]))
        throw Error("compiled lazy builder requires canonical operation bindings");
    const auto transform=installer(rt,env,make[2]);
    const auto builder=make_checked_lazy_builder(rt,env,{make[1],transform});
    Runtime::ScopeChain scopes(rt);
    auto& local=scopes.push(&env);
    local.define("a",builder);
    LazyBuilderEntry<LazyBuilderCall::Contribute>{}(rt,local,{builder,contribute[2],contribute[3]});
    LazyBuilderEntry<LazyBuilderCall::Seal>{}(rt,local,{builder});
    return ArrayRefEntry{}.read(rt,local,{builder,select[2]},[&](const Value& callable,const List& args) {
        if (callable!=transform) throw Error("compiled lazy builder callback changed");
        const auto& fn=*std::get<std::shared_ptr<Function>>(callable.data);
        return invoke_native_terminal(rt,local,block[4],fn,args);
    });
}
Value NativePairTraceAccess::run_literal_phase_module(Runtime& rt,Environment& env,const Value& source,
                                                       std::string_view artifact) {
    return run_authenticated_phase_module(rt,env,source,[&](Runtime& runtime,Environment& scope,const Value& definition) {
        install_literal_phase_definition(runtime,scope,definition,artifact);
    });
}
Value NativePairTraceAccess::run_authenticated_phase_module(Runtime& rt,Environment& env,const Value& source,
                                                           const PhaseDefinitionInstaller& install) {
    const auto forms=list(source);
    if (rt.macro_binding(source,env)) throw Error("compiled phase module requires unshadowed do syntax");
    rt.define_phase_module_with(list(forms[1]),[&](const List& runtime,Environment& scope) {
        if (rt.macro_binding(runtime[2],scope)) throw Error("compiled phase module requires unshadowed defn syntax");
        install(rt,scope,runtime[2]);
    });
    rt.import_phase(list(forms[2]),env);
    const auto value=env.get(symbol(car(forms[3])));
    const auto* fn=std::get_if<std::shared_ptr<Function>>(&value.data);
    if (!fn || !*fn || !(*fn)->native || (*fn)->replacement || !(*fn)->params.empty())
        throw Error("compiled phase import requires its verified native entry");
    return invoke_native_terminal(rt,env,forms[3],**fn,{});
}
void Runtime::restrict_expansion() {
    expansion_fuel_=1000000;
    isolated_=true;
    for (auto name:{"tcp-connect","tcp-send","tcp-set-timeout","tcp-read-line","tcp-read-all","socket-close","udp-exchange"}) {
        bind_host(name,[](Runtime&,Environment&,const List&)->Value{throw Error("network unavailable during compile-time expansion");});
    }
    module_base_->bindings=global_->bindings;
}
namespace {
List expand_sources(const std::vector<std::pair<std::string,std::string>>& sources, bool preserve_definitions,
                    bool last_only,bool retain_single_native_phase) {
    Runtime runtime;
    runtime.restrict_expansion();
    List forms;
    bool active=false;
    std::size_t total=0;
    std::optional<Value> solo_phase;
    bool saw_form=false;
    for(const auto& [name,source]:sources) {
        const bool emit=!last_only || &source==&sources.back().second;
        if(source.size()>1024*1024 || total>4*1024*1024-source.size())throw Error("macro source too large");
        total+=source.size();
        Reader reader(source,name);runtime.configure_reader(reader);
        try {
            while(auto form=reader.next()) {
                auto expanded=active?runtime.expand(*form,emit):*form;
                if (retain_single_native_phase && sources.size()==1) {
                    if (saw_form) solo_phase.reset();
                    else if (native_literal_compile_time(expanded)) solo_phase=expanded;
                    saw_form=true;
                }
                if(headed(expanded,"defphase-module") || headed(expanded,"import-phase") || headed(expanded,"defreader") || headed(expanded,"defmacro") || headed(expanded,"defsymbol") || headed(expanded,"defsetter") || headed(expanded,"defcompiler-macro") || headed(expanded,"compile-time")) {
                    runtime.eval(expanded);active=true;
                    if(emit && preserve_definitions)forms.push_back(expanded);
                } else {
                    if(headed(expanded,"defoperative")) {runtime.eval(expanded);active=true;}
                    else if(headed(expanded,"def") || headed(expanded,"defn") || headed(expanded,"defclass") || headed(expanded,"defgeneric")) {
                        auto declaration=list(expanded);
                        if(declaration.size()>=2 && std::holds_alternative<Symbol>(declaration[1].data)) runtime.bind_host(symbol(declaration[1]),[](Runtime&,Environment&,const List&)->Value{throw Error("runtime definition unavailable at compile time; use compile-time");});
                    }
                    if(emit) {if(has_lexical_context(expanded))throw Error("contextual syntax is not yet portable to static artifacts");forms.push_back(expanded);}
                }
            }
        } catch(const Error& error) {throw Error(name+":"+std::to_string(reader.line())+": "+error.what());}
    }
    // Native preview requests a value for its single closed expression. The ordinary macro
    // expander still processes phase effects exactly as before and discards phase results.
    if (solo_phase && forms.empty()) forms.push_back(std::move(*solo_phase));
    return forms;
}
}
List expand_macro_sources(const std::vector<std::pair<std::string,std::string>>& sources,bool preserve_definitions,bool last_only) {
    return expand_sources(sources,preserve_definitions,last_only,false);
}
List expand_native_preview_sources(const std::vector<std::pair<std::string,std::string>>& sources) {
    auto forms=expand_sources(sources,false,false,true);
    return sources.size()==1 ? bundle_checked_native_module(std::move(forms)) : std::move(forms);
}
List expand_macro_source(const std::string& source, bool preserve_definitions) {
    return expand_macro_sources({{"source",source}},preserve_definitions);
}
}

namespace {
constexpr std::string_view origin_template_magic="LXo1";
constexpr std::size_t origin_template_limit=4096, origin_depth_limit=64, origin_node_limit=127;
enum class OriginTemplateTag : unsigned char { Nil, Integer, Pair, Plus, MacroSymbol, RestartSymbol, CatchSymbol, CatchText, SymbolMacroSymbol, CompilerMacroSymbol, PhaseSymbol, CompilerText, BuilderSymbol };
enum class OriginTemplateSymbols { None, Plus, Macro, Restart, Catch, SymbolMacro, CompilerMacro, Phase, Builder };
constexpr std::array<std::string_view,26> macro_origin_symbols{
    "do","defmacro","local-plus","x","quasiquote","unquote","macro?","quote","macroexpand","macroexpand-1",
    "macro","macro-function","macro-transform","let","m","a","hygienic-quote",
    "collect-remaining","&rest","rest","cons","list","last-body","&body","body","at"
};
constexpr std::array<std::string_view,9> restart_origin_symbols{
    "restart-case","find-restart","compute-restarts","use-value","x","quote",":use-value",
    "invoke-restart","v"
};
constexpr std::array<std::string_view,16> catch_origin_symbols{
    "try","throw","ex-info","catch","error","c","ex-data","condition-trace","handler-case",
    "handler-bind","fn","restart-case","invoke-restart","quote","use-value","value"
};
constexpr std::array<std::string_view,5> symbol_macro_origin_symbols{
    "do","def","base","defsymbol","alias"
};
constexpr std::array<std::string_view,33> compiler_macro_origin_symbols{
    "do","defcompiler-macro","local-plus","x","quasiquote","unquote","+",
    "defclass","Parcel","def","obj","new","defsetter","parcel-x","p","val",
    "set-slot","quote","set","slot","defoperative","select-one","yes","no","caller","funcall",
    "defreader","v","items","list","unquote-splicing","eval","read"
};
constexpr std::array<std::string_view,8> phase_origin_symbols{
    "do","defphase-module","PS","syntax","runtime","f","defn","import-phase"
};
constexpr std::array<std::string_view,9> builder_origin_symbols{
    "let","a","lazy-builder","fn","v","+","lazy-contribute!","lazy-seal!","array-ref"
};
bool source_span(unsigned line,unsigned column,unsigned end_line,unsigned end_column) {
    return line && column && end_column && (end_line>line || (end_line==line && end_column>=column));
}
class OriginTemplateWriter {
    std::string bytes_{origin_template_magic};
    std::size_t count_=0;
    std::optional<std::string_view> source_override_;
    OriginTemplateSymbols symbols_;
    void number(std::uint64_t value,std::size_t width) {
        for (std::size_t i=0;i<width;++i) {
            bytes_.push_back(static_cast<char>(value&0xff));
            value>>=8;
        }
    }
    bool origin(const std::shared_ptr<const lisp::SourceOrigin>& source) {
        number(bool(source),1);
        if (!source) return true;
        if (source->previous || source->definition || !source->transformer.empty()
            || !source_span(source->line,source->column,source->end_line,source->end_column)) return false;
        const auto name=source_override_.value_or(std::string_view(source->source));
        constexpr std::size_t fields_size=2+4*4;
        if (name.empty() || name.size()>origin_template_limit || name.find('\0')!=std::string_view::npos
            || bytes_.size()+fields_size+name.size()>origin_template_limit) return false;
        number(name.size(),2);
        bytes_.append(name);
        number(source->line,4);
        number(source->column,4);
        number(source->end_line,4);
        number(source->end_column,4);
        return true;
    }
    bool node(const lisp::Value& value,std::size_t depth) {
        if (depth>=origin_depth_limit || ++count_>origin_node_limit || bytes_.size()+10>origin_template_limit)
            return false;
        if (std::holds_alternative<lisp::Nil>(value.data)) {
            number(static_cast<unsigned>(OriginTemplateTag::Nil),1);
            return origin(value.origin);
        }
        if (const auto* integer=std::get_if<std::int64_t>(&value.data)) {
            number(static_cast<unsigned>(OriginTemplateTag::Integer),1);
            number(std::bit_cast<std::uint64_t>(*integer),8);
            return origin(value.origin);
        }
        if (const auto* symbol=std::get_if<lisp::Symbol>(&value.data);
            (symbols_==OriginTemplateSymbols::Plus || symbols_==OriginTemplateSymbols::Macro) && symbol && !symbol->lexical_context && symbol->name()=="+") {
            number(static_cast<unsigned>(OriginTemplateTag::Plus),1);
            return origin(value.origin);
        }
        if (const auto* symbol=std::get_if<lisp::Symbol>(&value.data); symbol && !symbol->lexical_context) {
            std::span<const std::string_view> names;
            OriginTemplateTag tag;
            if (symbols_==OriginTemplateSymbols::Macro) {
                names=macro_origin_symbols;
                tag=OriginTemplateTag::MacroSymbol;
            } else if (symbols_==OriginTemplateSymbols::Restart) {
                names=restart_origin_symbols;
                tag=OriginTemplateTag::RestartSymbol;
            } else if (symbols_==OriginTemplateSymbols::Catch) {
                names=catch_origin_symbols;
                tag=OriginTemplateTag::CatchSymbol;
            } else if (symbols_==OriginTemplateSymbols::SymbolMacro) {
                names=symbol_macro_origin_symbols;
                tag=OriginTemplateTag::SymbolMacroSymbol;
            } else if (symbols_==OriginTemplateSymbols::CompilerMacro) {
                names=compiler_macro_origin_symbols;
                tag=OriginTemplateTag::CompilerMacroSymbol;
            } else if (symbols_==OriginTemplateSymbols::Phase) {
                names=phase_origin_symbols;
                tag=OriginTemplateTag::PhaseSymbol;
            } else if (symbols_==OriginTemplateSymbols::Builder) {
                names=builder_origin_symbols;
                tag=OriginTemplateTag::BuilderSymbol;
            } else return false;
            const auto found=std::find(names.begin(),names.end(),symbol->name());
            if (found==names.end()) return false;
            number(static_cast<unsigned>(tag),1);
            number(found-names.begin(),1);
            return origin(value.origin);
        }
        if (const auto* text=std::get_if<lisp::Text>(&value.data); text && (symbols_==OriginTemplateSymbols::Catch || symbols_==OriginTemplateSymbols::CompilerMacro)) {
            if (text->storage->size()>origin_template_limit) return false;
            number(static_cast<unsigned>(symbols_==OriginTemplateSymbols::Catch?OriginTemplateTag::CatchText:OriginTemplateTag::CompilerText),1);
            number(text->storage->size(),2);
            bytes_.append(*text->storage);
            return origin(value.origin);
        }
        if (const auto* pair=std::get_if<lisp::Pair>(&value.data); pair && *pair) {
            number(static_cast<unsigned>(OriginTemplateTag::Pair),1);
            return origin(value.origin) && node((*pair)->head,depth+1) && node((*pair)->tail,depth+1);
        }
        return false;
    }
public:
    explicit OriginTemplateWriter(std::optional<std::string_view> source_override,OriginTemplateSymbols symbols=OriginTemplateSymbols::None):
        source_override_(source_override),symbols_(symbols) {}
    std::optional<std::string> encode(const lisp::Value& value) {
        if (!node(value,0) || bytes_.size()>origin_template_limit) return std::nullopt;
        return std::move(bytes_);
    }
};
class OriginTemplateReader {
    std::string_view bytes_;
    std::size_t count_=0;
    OriginTemplateSymbols symbols_;
    [[noreturn]] static void invalid() { throw lisp::Error("invalid native syntax origin descriptor"); }
    std::string_view take(std::size_t length) {
        if (length>bytes_.size()) invalid();
        const auto part=bytes_.substr(0,length);
        bytes_.remove_prefix(length);
        return part;
    }
    std::uint64_t number(std::size_t width) {
        auto part=take(width);
        std::uint64_t result=0;
        for (std::size_t i=0;i<part.size();++i)
            result|=static_cast<std::uint64_t>(static_cast<unsigned char>(part[i]))<<(8*i);
        return result;
    }
    std::shared_ptr<const lisp::SourceOrigin> origin() {
        const auto flag=number(1);
        if (!flag) return {};
        if (flag!=1) invalid();
        const auto name=take(number(2));
        if (name.empty() || name.find('\0')!=std::string_view::npos) invalid();
        const auto line=static_cast<unsigned>(number(4)), column=static_cast<unsigned>(number(4)),
                   end_line=static_cast<unsigned>(number(4)), end_column=static_cast<unsigned>(number(4));
        if (!source_span(line,column,end_line,end_column)) invalid();
        return std::make_shared<lisp::SourceOrigin>(lisp::SourceOrigin{
            std::string(name),line,column,end_line,end_column,{},nullptr,nullptr});
    }
    lisp::Value node(std::size_t depth) {
        if (depth>=origin_depth_limit || ++count_>origin_node_limit) invalid();
        const auto tag=static_cast<OriginTemplateTag>(number(1));
        lisp::Value result;
        if (tag==OriginTemplateTag::Nil) result=lisp::Nil{};
        else if (tag==OriginTemplateTag::Integer) result=std::bit_cast<std::int64_t>(number(8));
        else if (tag==OriginTemplateTag::Plus && (symbols_==OriginTemplateSymbols::Plus || symbols_==OriginTemplateSymbols::Macro)) result=lisp::Symbol{"+"};
        else if ((tag==OriginTemplateTag::MacroSymbol && symbols_==OriginTemplateSymbols::Macro)
                  || (tag==OriginTemplateTag::RestartSymbol && symbols_==OriginTemplateSymbols::Restart)) {
            const std::span<const std::string_view> names=tag==OriginTemplateTag::MacroSymbol
                ? std::span<const std::string_view>(macro_origin_symbols)
                : std::span<const std::string_view>(restart_origin_symbols);
            const auto index=number(1);
            if (index>=names.size()) invalid();
            result=lisp::Symbol{std::string(names[index])};
        }
        else if (tag==OriginTemplateTag::CatchSymbol && symbols_==OriginTemplateSymbols::Catch) {
            const auto index=number(1);
            if (index>=catch_origin_symbols.size()) invalid();
            result=lisp::Symbol{std::string(catch_origin_symbols[index])};
        }
        else if (tag==OriginTemplateTag::SymbolMacroSymbol && symbols_==OriginTemplateSymbols::SymbolMacro) {
            const auto index=number(1);
            if (index>=symbol_macro_origin_symbols.size()) invalid();
            result=lisp::Symbol{std::string(symbol_macro_origin_symbols[index])};
        }
        else if (tag==OriginTemplateTag::CompilerMacroSymbol && symbols_==OriginTemplateSymbols::CompilerMacro) {
            const auto index=number(1);
            if (index>=compiler_macro_origin_symbols.size()) invalid();
            result=lisp::Symbol{std::string(compiler_macro_origin_symbols[index])};
        }
        else if (tag==OriginTemplateTag::PhaseSymbol && symbols_==OriginTemplateSymbols::Phase) {
            const auto index=number(1);
            if (index>=phase_origin_symbols.size()) invalid();
            result=lisp::Symbol{std::string(phase_origin_symbols[index])};
        }
        else if (tag==OriginTemplateTag::BuilderSymbol && symbols_==OriginTemplateSymbols::Builder) {
            const auto index=number(1);
            if (index>=builder_origin_symbols.size()) invalid();
            result=lisp::Symbol{std::string(builder_origin_symbols[index])};
        }
        else if ((tag==OriginTemplateTag::CatchText && symbols_==OriginTemplateSymbols::Catch)
                 || (tag==OriginTemplateTag::CompilerText && symbols_==OriginTemplateSymbols::CompilerMacro))
            result=std::string(take(number(2)));
        else if (tag!=OriginTemplateTag::Pair) invalid();
        auto source=origin();
        if (tag==OriginTemplateTag::Pair) {
            const auto head=node(depth+1);
            const auto tail=node(depth+1);
            result=lisp::cons(head,tail);
        }
        result.origin=std::move(source);
        return result;
    }
public:
    explicit OriginTemplateReader(std::string_view bytes,OriginTemplateSymbols symbols=OriginTemplateSymbols::None):
        bytes_(bytes),symbols_(symbols) {}
    lisp::Value decode() {
        if (bytes_.size()>origin_template_limit || take(origin_template_magic.size())!=origin_template_magic) invalid();
        auto result=node(0);
        if (!bytes_.empty()) invalid();
        return result;
    }
};
std::string origin_hex(std::string_view bytes) {
    constexpr std::string_view digits="0123456789abcdef";
    std::string result;
    result.reserve(bytes.size()*2);
    for (unsigned char byte:bytes) {
        result.push_back(digits[byte>>4]);
        result.push_back(digits[byte&15]);
    }
    return result;
}
std::string origin_unhex(std::string_view hex) {
    if (hex.size()%2 || hex.size()>2*origin_template_limit)
        throw lisp::Error("invalid native syntax origin descriptor");
    const auto digit=[](char c)->unsigned {
        if (c>='0' && c<='9') return c-'0';
        if (c>='a' && c<='f') return c-'a'+10;
        throw lisp::Error("invalid native syntax origin descriptor");
    };
    std::string result;
    result.reserve(hex.size()/2);
    for (std::size_t i=0;i<hex.size();i+=2)
        result.push_back(static_cast<char>((digit(hex[i])<<4)|digit(hex[i+1])));
    return result;
}
const lisp::ConsCell* origin_pair(const lisp::Value& value) {
    const auto* pair=std::get_if<lisp::Pair>(&value.data);
    return pair ? pair->get() : nullptr;
}
bool origin_named(const lisp::Value& value,std::string_view name) {
    const auto* symbol=std::get_if<lisp::Symbol>(&value.data);
    return symbol && !symbol->lexical_context && symbol->name()==name;
}
const lisp::Value* unary_origin_form(const lisp::Value& value,std::string_view name) {
    const auto* call=origin_pair(value);
    if (!call || !origin_named(call->head,name)) return nullptr;
    const auto* argument=origin_pair(call->tail);
    return argument && std::holds_alternative<lisp::Nil>(argument->tail.data) ? &argument->head : nullptr;
}
bool inert_plus_form(const lisp::Value& value) {
    const auto* call=origin_pair(value);
    if (!call || !origin_named(call->head,"+")) return false;
    const auto* left=origin_pair(call->tail);
    const auto* right=left ? origin_pair(left->tail) : nullptr;
    return right && std::holds_alternative<std::int64_t>(left->head.data)
        && std::holds_alternative<std::int64_t>(right->head.data)
        && std::holds_alternative<lisp::Nil>(right->tail.data);
}
template<std::size_t N>
std::optional<std::array<const lisp::Value*,N>> origin_call_arguments(const lisp::Value& form,std::string_view name) {
    auto* cell=origin_pair(form);
    if (!cell || !origin_named(cell->head,name)) return std::nullopt;
    std::array<const lisp::Value*,N> args;
    for (auto& arg:args) {
        cell=origin_pair(cell->tail);
        if (!cell) return std::nullopt;
        arg=&cell->head;
    }
    return std::holds_alternative<lisp::Nil>(cell->tail.data)?std::optional{args}:std::nullopt;
}
bool local_plus_template(const lisp::Value& params,const lisp::Value& body,
                         std::string_view name="x",bool hygienic=false) {
    if (!origin_call_arguments<0>(params,name)) return false;
    const auto* template_form=unary_origin_form(body,hygienic?"hygienic-quote":"quasiquote");
    const auto addition=template_form ? origin_call_arguments<2>(*template_form,"+") : std::nullopt;
    if (!addition || !std::holds_alternative<std::int64_t>((*addition)[1]->data)) return false;
    const auto* parameter=unary_origin_form(*(*addition)[0],"unquote");
    return parameter && origin_named(*parameter,name);
}
bool literal_throw_catch_form(const lisp::Value& form) {
    if (const auto handler=origin_call_arguments<2>(form,"handler-case")) {
        const auto* message=unary_origin_form(*(*handler)[0],"error");
        const auto clause=origin_call_arguments<2>(*(*handler)[1],"error");
        if (!message || !std::holds_alternative<lisp::Text>(message->data) || !clause)
            return false;
        const auto& params=*(*clause)[0];
        const auto& body=*(*clause)[1];
        if (std::holds_alternative<lisp::Nil>(params.data))
            return std::holds_alternative<std::int64_t>(body.data);
        const auto* arg=unary_origin_form(body,"condition-trace");
        return arg && origin_named(*arg,"c") && origin_call_arguments<0>(params,"c").has_value();
    }
    const auto attempt=origin_call_arguments<2>(form,"try");
    if (!attempt) return false;
    const auto* thrown=unary_origin_form(*(*attempt)[0],"throw");
    const auto info=thrown ? origin_call_arguments<2>(*thrown,"ex-info") : std::nullopt;
    const auto clause=origin_call_arguments<3>(*(*attempt)[1],"catch");
    if (!info || !clause || !std::holds_alternative<lisp::Text>((*info)[0]->data)
        || !std::holds_alternative<std::int64_t>((*info)[1]->data)
        || !origin_named(*(*clause)[0],"error") || !origin_named(*(*clause)[1],"c"))
        return false;
    const auto* value=unary_origin_form(*(*clause)[2],"ex-data");
    if (!value) value=unary_origin_form(*(*clause)[2],"condition-trace");
    return value && origin_named(*value,"c");
}
bool literal_defsymbol_form(const lisp::Value& form) {
    const auto sequence=origin_call_arguments<3>(form,"do");
    if (!sequence || !origin_named(*(*sequence)[2],"alias")) return false;
    const auto definition=origin_call_arguments<2>(*(*sequence)[0],"def");
    const auto transformer=origin_call_arguments<2>(*(*sequence)[1],"defsymbol");
    return definition && transformer && origin_named(*(*definition)[0],"base")
        && std::holds_alternative<std::int64_t>((*definition)[1]->data)
        && origin_named(*(*transformer)[0],"alias") && origin_named(*(*transformer)[1],"base");
}
bool local_plus_definition(const lisp::Value& form,bool hygienic=false) {
    const auto definition=origin_call_arguments<3>(form,"defmacro");
    return definition && origin_named(*(*definition)[0],"local-plus")
        && local_plus_template(*(*definition)[1],*(*definition)[2],"x",hygienic);
}
bool literal_compiler_macro_form(const lisp::Value& form) {
    const auto sequence=origin_call_arguments<2>(form,"do");
    if (!sequence || !std::holds_alternative<std::int64_t>((*sequence)[1]->data)) return false;
    const auto definition=origin_call_arguments<3>(*(*sequence)[0],"defcompiler-macro");
    if (!definition || !origin_named(*(*definition)[0],"local-plus")
        || !origin_call_arguments<0>(*(*definition)[1],"x")) return false;
    const auto* templ=unary_origin_form(*(*definition)[2],"quasiquote");
    const auto call=templ ? origin_call_arguments<2>(*templ,"+") : std::nullopt;
    if (!call || !std::holds_alternative<std::int64_t>((*call)[1]->data)) return false;
    const auto* parameter=unary_origin_form(*(*call)[0],"unquote");
    return parameter && origin_named(*parameter,"x");
}
bool literal_setter_form(const lisp::Value& form) {
    const auto sequence=origin_call_arguments<5>(form,"do");
    if (!sequence) return false;
    const auto type=origin_call_arguments<3>(*(*sequence)[0],"defclass");
    const auto object=origin_call_arguments<2>(*(*sequence)[1],"def");
    const auto setter=origin_call_arguments<3>(*(*sequence)[2],"defsetter");
    const auto assignment=origin_call_arguments<2>(*(*sequence)[3],"set");
    const auto read=origin_call_arguments<2>(*(*sequence)[4],"slot");
    if (!type || !object || !setter || !assignment || !read) return false;
    const auto make=origin_call_arguments<2>(*(*object)[1],"new");
    const auto params=origin_call_arguments<1>(*(*setter)[1],"p");
    const auto* templ=unary_origin_form(*(*setter)[2],"quasiquote");
    const auto write=templ?origin_call_arguments<3>(*templ,"set-slot"):std::nullopt;
    const auto* p=write?unary_origin_form(*(*write)[0],"unquote"):nullptr;
    const auto* v=write?unary_origin_form(*(*write)[2],"unquote"):nullptr;
    const auto* x=write?unary_origin_form(*(*write)[1],"quote"):nullptr;
    const auto* target=unary_origin_form(*(*assignment)[0],"parcel-x");
    const auto* key=unary_origin_form(*(*read)[1],"quote");
    return origin_named(*(*type)[0],"Parcel") && std::holds_alternative<lisp::Nil>((*type)[1]->data)
        && origin_call_arguments<0>(*(*type)[2],"x") && origin_named(*(*object)[0],"obj")
        && make && origin_named(*(*make)[0],"Parcel") && std::holds_alternative<std::int64_t>((*make)[1]->data)
        && origin_named(*(*setter)[0],"parcel-x") && params && origin_named(*(*params)[0],"val")
        && p && origin_named(*p,"p") && v && origin_named(*v,"val") && x && origin_named(*x,"x")
        && target && origin_named(*target,"obj") && std::holds_alternative<std::int64_t>((*assignment)[1]->data)
        && origin_named(*(*read)[0],"obj") && key && origin_named(*key,"x");
}
bool literal_operative_form(const lisp::Value& form) {
    const auto sequence=origin_call_arguments<2>(form,"do");
    if (!sequence) return false;
    const auto definition=origin_call_arguments<4>(*(*sequence)[0],"defoperative");
    const auto call=origin_call_arguments<2>(*(*sequence)[1],"select-one");
    if (!definition || !call || !origin_named(*(*definition)[0],"select-one")
        || !origin_named(*(*definition)[2],"caller")) return false;
    const auto params=origin_call_arguments<1>(*(*definition)[1],"yes");
    const auto body=origin_call_arguments<2>(*(*definition)[3],"funcall");
    return params && origin_named(*(*params)[0],"no") && body
        && origin_named(*(*body)[0],"caller") && origin_named(*(*body)[1],"yes")
        && std::holds_alternative<std::int64_t>((*call)[0]->data)
        && std::holds_alternative<std::int64_t>((*call)[1]->data);
}
bool literal_reader_dispatch_form(const lisp::Value& form) {
    const auto sequence=origin_call_arguments<2>(form,"do");
    if (!sequence) return false;
    const auto definition=origin_call_arguments<3>(*(*sequence)[0],"defreader");
    const auto* read=unary_origin_form(*(*sequence)[1],"eval");
    const auto* source=read?unary_origin_form(*read,"read"):nullptr;
    const auto* text=source?std::get_if<lisp::Text>(&source->data):nullptr;
    if (!definition || !text || !origin_named(*(*definition)[0],"v")
        || !origin_call_arguments<0>(*(*definition)[1],"items")) return false;
    const auto* templ=unary_origin_form(*(*definition)[2],"quasiquote");
    const auto* splice=templ?unary_origin_form(*templ,"list"):nullptr;
    const auto* items=splice?unary_origin_form(*splice,"unquote-splicing"):nullptr;
    if (!items || !origin_named(*items,"items")) return false;
    const std::string_view content(*text->storage);
    if (!content.starts_with("#@v(") || !content.ends_with(')') || content.size()>512)
        return false;
    const auto body=content.substr(4,content.size()-5);
    if (!lisp::native_pair::safe_literal_read_source(body) || body.find_first_of("()[]")!=std::string_view::npos)
        return false;
    try {
        const auto entries=lisp::list(lisp::native_pair::read_literal_syntax(content.substr(3)));
        return entries.size()<=32 && std::all_of(entries.begin(),entries.end(),[](const auto& value) {
            return std::holds_alternative<std::int64_t>(value.data);
        });
    } catch (const lisp::Error&) { return false; }
}
bool literal_handler_restart_form(const lisp::Value& form) {
    const auto top=origin_call_arguments<2>(form,"handler-bind");
    if (!top) return false;
    const auto* entry=origin_pair(*(*top)[0]);
    if (!entry || !std::holds_alternative<lisp::Nil>(entry->tail.data)) return false;
    const auto handler=unary_origin_form(entry->head,"error");
    const auto lambda=handler?origin_call_arguments<2>(*handler,"fn"):std::nullopt;
    const auto scope=origin_call_arguments<2>(*(*top)[1],"restart-case");
    if (!lambda || !scope || !origin_call_arguments<0>(*(*lambda)[0],"c")) return false;
    const auto call=origin_call_arguments<2>(*(*lambda)[1],"invoke-restart");
    const auto clause=origin_call_arguments<2>(*(*scope)[1],"use-value");
    const auto* message=unary_origin_form(*(*scope)[0],"error");
    if (!call || !clause || !message || !std::holds_alternative<lisp::Text>(message->data)) return false;
    const auto* name=unary_origin_form(*(*call)[0],"quote");
    const auto* trace=unary_origin_form(*(*call)[1],"condition-trace");
    const auto numeric=std::holds_alternative<std::int64_t>((*call)[1]->data);
    return name && origin_named(*name,"use-value")
        && (numeric || (trace && origin_named(*trace,"c")))
        && origin_call_arguments<0>(*(*clause)[0],"value")
        && origin_named(*(*clause)[1],"value");
}
bool literal_macro_inspect_form(const lisp::Value& form) {
    const auto sequence=origin_call_arguments<2>(form,"do");
    if (!sequence || !local_plus_definition(*(*sequence)[0])) return false;
    const auto* query=unary_origin_form(*(*sequence)[1],"macro?");
    const auto* quoted=query ? unary_origin_form(*query,"quote") : nullptr;
    return quoted && origin_named(*quoted,"local-plus");
}
bool literal_active_macro_form(const lisp::Value& form) {
    const auto sequence=origin_call_arguments<2>(form,"do");
    if (!sequence || !local_plus_definition(*(*sequence)[0])) return false;
    auto* query=unary_origin_form(*(*sequence)[1],"macroexpand");
    if (!query) query=unary_origin_form(*(*sequence)[1],"macroexpand-1");
    const auto* quoted=query ? unary_origin_form(*query,"quote") : nullptr;
    const auto* argument=quoted ? unary_origin_form(*quoted,"local-plus") : nullptr;
    return argument && std::holds_alternative<std::int64_t>(argument->data);
}
bool literal_raw_macro_form(const lisp::Value& form) {
    const auto outer=origin_call_arguments<2>(form,"do");
    if (outer && !local_plus_definition(*(*outer)[0])) return false;
    const auto args=origin_call_arguments<2>(outer ? *(*outer)[1] : form,"macro-transform");
    if (!args) return false;
    const auto* quoted=unary_origin_form(*(*args)[1],"quote");
    const auto* data=quoted ? origin_pair(*quoted) : nullptr;
    if (!data || !std::holds_alternative<std::int64_t>(data->head.data)
        || !std::holds_alternative<lisp::Nil>(data->tail.data)) return false;
    if (outer) {
        const auto* lookup=unary_origin_form(*(*args)[0],"macro-function");
        const auto* name=lookup ? unary_origin_form(*lookup,"quote") : nullptr;
        return name && origin_named(*name,"local-plus");
    }
    const auto thunk=origin_call_arguments<2>(*(*args)[0],"macro");
    return thunk && local_plus_template(*(*thunk)[0],*(*thunk)[1]);
}
bool literal_macro_add_form(const lisp::Value& form) {
    if (const auto seq=origin_call_arguments<2>(form,"do")) {
        const auto* arg=unary_origin_form(*(*seq)[1],"local-plus");
        return arg && std::holds_alternative<std::int64_t>(arg->data)
            && (local_plus_definition(*(*seq)[0]) || local_plus_definition(*(*seq)[0],true));
    }
    const auto let=origin_call_arguments<2>(form,"let");
    if (!let) return false;
    const auto* bindings=origin_pair(*(*let)[0]);
    if (!bindings || !std::holds_alternative<lisp::Nil>(bindings->tail.data)) return false;
    const auto* initializer=unary_origin_form(bindings->head,"m");
    const auto closure=initializer ? origin_call_arguments<2>(*initializer,"macro") : std::nullopt;
    const auto* arg=unary_origin_form(*(*let)[1],"m");
    return closure && local_plus_template(*(*closure)[0],*(*closure)[1],"a")
        && arg && std::holds_alternative<std::int64_t>(arg->data);
}
bool literal_variadic_macro_form(const lisp::Value& form) {
    const auto outer=origin_call_arguments<2>(form,"do");
    if (!outer) return false;
    const auto definition=origin_call_arguments<3>(*(*outer)[0],"defmacro");
    if (!definition) return false;
    const auto all_literals=[](const auto& args) {
        return args && std::all_of(args->begin(),args->end(),[](const auto* arg) {
            return std::holds_alternative<std::int64_t>(arg->data);
        });
    };
    if (origin_named(*(*definition)[0],"collect-remaining")) {
        const auto args=origin_call_arguments<3>(*(*outer)[1],"collect-remaining");
        const auto parameters=origin_call_arguments<2>(*(*definition)[1],"x");
        const auto body=origin_call_arguments<2>(*(*definition)[2],"cons");
        if (!all_literals(args) || !parameters || !body
            || !origin_named(*(*parameters)[0],"&rest") || !origin_named(*(*parameters)[1],"rest")
            || !origin_named(*(*body)[1],"rest")) return false;
        const auto* op=unary_origin_form(*(*body)[0],"quote");
        return op && origin_named(*op,"list");
    }
    const auto args=origin_call_arguments<2>(*(*outer)[1],"last-body");
    const auto parameter=unary_origin_form(*(*definition)[1],"&body");
    const auto body=origin_call_arguments<2>(*(*definition)[2],"at");
    if (!origin_named(*(*definition)[0],"last-body") || !all_literals(args) || !parameter || !body
        || !origin_named(*parameter,"body") || !origin_named(*(*body)[0],"body")) return false;
    const auto* index=std::get_if<std::int64_t>(&(*body)[1]->data);
    return index && (*index==0 || *index==1);
}
bool literal_restart_inspect_form(const lisp::Value& form) {
    const auto scope=origin_call_arguments<2>(form,"restart-case");
    if (!scope) return false;
    auto clause=origin_call_arguments<2>(*(*scope)[1],"use-value");
    if (!clause) clause=origin_call_arguments<2>(*(*scope)[1],":use-value");
    if (!clause || !origin_call_arguments<0>(*(*clause)[0],"x") || !origin_named(*(*clause)[1],"x"))
        return false;
    if (origin_call_arguments<0>(*(*scope)[0],"compute-restarts")) return true;
    const auto* arg=unary_origin_form(*(*scope)[0],"find-restart");
    const auto* name=arg ? unary_origin_form(*arg,"quote") : nullptr;
    return name && (origin_named(*name,"use-value") || origin_named(*name,":use-value"));
}
bool literal_restart_transfer_form(const lisp::Value& form) {
    const auto scope=origin_call_arguments<2>(form,"restart-case");
    if (!scope) return false;
    auto clause=origin_call_arguments<2>(*(*scope)[1],"use-value");
    if (!clause) clause=origin_call_arguments<2>(*(*scope)[1],":use-value");
    if (!clause || !origin_call_arguments<0>(*(*clause)[0],"v") || !origin_named(*(*clause)[1],"v"))
        return false;
    const auto call=origin_call_arguments<2>(*(*scope)[0],"invoke-restart");
    if (!call || !std::holds_alternative<std::int64_t>((*call)[1]->data)) return false;
    const auto* name=unary_origin_form(*(*call)[0],"quote");
    return name && (origin_named(*name,"use-value") || origin_named(*name,":use-value"));
}
bool literal_phase_module_form(const lisp::Value& form) {
    const auto block=origin_call_arguments<3>(form,"do");
    if (!block) return false;
    const auto definition=origin_call_arguments<3>(*(*block)[0],"defphase-module");
    const auto imported=origin_call_arguments<3>(*(*block)[1],"import-phase");
    if (!definition || !imported || !origin_named(*(*definition)[0],"PS") ||
        !origin_named(*(*imported)[0],"PS") || !origin_named(*(*imported)[1],"runtime") ||
        !origin_named(*(*imported)[2],"f") || !origin_call_arguments<0>(*(*block)[2],"f")) return false;
    const auto syntax=origin_call_arguments<1>(*(*definition)[1],"syntax");
    const auto runtime=origin_call_arguments<2>(*(*definition)[2],"runtime");
    if (!syntax || !runtime || !std::holds_alternative<lisp::Nil>((*syntax)[0]->data) ||
        !origin_call_arguments<0>(*(*runtime)[0],"f")) return false;
    const auto callable=origin_call_arguments<3>(*(*runtime)[1],"defn");
    return callable && origin_named(*(*callable)[0],"f") &&
        std::holds_alternative<lisp::Nil>((*callable)[1]->data) &&
        std::holds_alternative<std::int64_t>((*callable)[2]->data);
}
bool literal_lazy_builder_form(const lisp::Value& form) {
    const auto block=origin_call_arguments<4>(form,"let");
    if (!block) return false;
    const auto* bindings=origin_pair(*(*block)[0]);
    if (!bindings || !std::holds_alternative<lisp::Nil>(bindings->tail.data)) return false;
    const auto binding=origin_call_arguments<1>(bindings->head,"a");
    const auto contribute=origin_call_arguments<3>(*(*block)[1],"lazy-contribute!");
    const auto seal=origin_call_arguments<1>(*(*block)[2],"lazy-seal!");
    const auto select=origin_call_arguments<2>(*(*block)[3],"array-ref");
    if (!binding || !contribute || !seal || !select || !origin_named(*(*contribute)[0],"a") ||
        !origin_named(*(*seal)[0],"a") || !origin_named(*(*select)[0],"a")) return false;
    const auto make=origin_call_arguments<2>(*(*binding)[0],"lazy-builder");
    const auto i64=[](const lisp::Value& value) {return std::holds_alternative<std::int64_t>(value.data);};
    if (!make || !i64(*(*make)[0]) || !i64(*(*contribute)[1]) || !i64(*(*contribute)[2]) || !i64(*(*select)[1]))
        return false;
    const auto fn=origin_call_arguments<2>(*(*make)[1],"fn");
    if (!fn || !origin_call_arguments<0>(*(*fn)[0],"v")) return false;
    const auto plus=origin_call_arguments<2>(*(*fn)[1],"+");
    return plus && origin_named(*(*plus)[0],"v") && i64(*(*plus)[1]);
}
std::string origin_ir_decode(const lisp::Value& ir) {
    auto fields=lisp::list(ir);
    if (fields.size()!=5 || !std::holds_alternative<lisp::Nil>(fields[1].data)
        || !std::holds_alternative<lisp::Nil>(fields[2].data) || !origin_named(fields[3],":value"))
        throw lisp::Error("invalid native syntax origin descriptor");
    const auto* text=std::get_if<lisp::Text>(&fields[4].data);
    if (!text) throw lisp::Error("invalid native syntax origin descriptor");
    return origin_unhex(*text->storage);
}
}
std::optional<lisp::Value> lisp::native_pair::literal_lazy_builder_ir(const Value& source,
    std::optional<std::string_view> source_override) {
    if (!literal_lazy_builder_form(source)) return std::nullopt;
    const auto bytes=OriginTemplateWriter(source_override,OriginTemplateSymbols::Builder).encode(source);
    if (!bytes) return std::nullopt;
    return List{Symbol{literal_lazy_builder_ir_tag},Nil{},Nil{},Symbol{":value"},origin_hex(*bytes)};
}
bool lisp::native_pair::is_literal_lazy_builder_ir(const Value& value) {
    const auto* pair=std::get_if<Pair>(&value.data);
    return pair && origin_named((*pair)->head,literal_lazy_builder_ir_tag);
}
std::string lisp::native_pair::literal_lazy_builder_ir_bytes(const Value& ir) {
    if (!is_literal_lazy_builder_ir(ir)) throw Error("invalid native lazy builder descriptor");
    auto bytes=origin_ir_decode(ir);
    static_cast<void>(materialize_literal_lazy_builder_form(bytes));
    return bytes;
}
lisp::Value lisp::native_pair::materialize_literal_lazy_builder_form(std::string_view bytes) {
    auto form=OriginTemplateReader(bytes,OriginTemplateSymbols::Builder).decode();
    if (!literal_lazy_builder_form(form)) throw Error("invalid native lazy builder form");
    return form;
}
std::optional<lisp::Value> lisp::native_pair::literal_phase_module_ir(const Value& source,
    std::optional<std::string_view> source_override) {
    if (!literal_phase_module_form(source)) return std::nullopt;
    const auto bytes=OriginTemplateWriter(source_override,OriginTemplateSymbols::Phase).encode(source);
    if (!bytes) return std::nullopt;
    return List{Symbol{literal_phase_module_ir_tag},Nil{},Nil{},Symbol{":value"},origin_hex(*bytes)};
}
bool lisp::native_pair::is_literal_phase_module_ir(const Value& value) {
    const auto* pair=std::get_if<Pair>(&value.data);
    return pair && origin_named((*pair)->head,literal_phase_module_ir_tag);
}
std::string lisp::native_pair::literal_phase_module_ir_bytes(const Value& ir) {
    if (!is_literal_phase_module_ir(ir)) throw Error("invalid native phase module descriptor");
    auto bytes=origin_ir_decode(ir);
    static_cast<void>(materialize_literal_phase_module_form(bytes));
    return bytes;
}
lisp::Value lisp::native_pair::materialize_literal_phase_module_form(std::string_view bytes) {
    auto form=OriginTemplateReader(bytes,OriginTemplateSymbols::Phase).decode();
    if (!literal_phase_module_form(form)) throw Error("invalid native phase module form");
    return form;
}
std::optional<lisp::Value> lisp::native_pair::literal_defsymbol_ir(const Value& source,
    std::optional<std::string_view> source_override) {
    if (!literal_defsymbol_form(source)) return std::nullopt;
    const auto bytes=OriginTemplateWriter(source_override,OriginTemplateSymbols::SymbolMacro).encode(source);
    if (!bytes) return std::nullopt;
    return List{Symbol{literal_defsymbol_ir_tag},Nil{},Nil{},Symbol{":value"},origin_hex(*bytes)};
}
bool lisp::native_pair::is_literal_defsymbol_ir(const Value& value) {
    const auto* pair=origin_pair(value);
    return pair && origin_named(pair->head,literal_defsymbol_ir_tag);
}
std::string lisp::native_pair::literal_defsymbol_ir_bytes(const Value& ir) {
    if (!is_literal_defsymbol_ir(ir)) throw Error("invalid native defsymbol descriptor");
    auto bytes=origin_ir_decode(ir);
    static_cast<void>(materialize_defsymbol_form(bytes));
    return bytes;
}
lisp::Value lisp::native_pair::materialize_defsymbol_form(std::string_view bytes) {
    auto form=OriginTemplateReader(bytes,OriginTemplateSymbols::SymbolMacro).decode();
    if (!literal_defsymbol_form(form)) throw Error("invalid native defsymbol form");
    return form;
}

std::optional<lisp::Value> lisp::native_pair::literal_compiler_macro_ir(const Value& source,
    std::optional<std::string_view> source_override) {
    if (!literal_compiler_macro_form(source)) return std::nullopt;
    const auto bytes=OriginTemplateWriter(source_override,OriginTemplateSymbols::CompilerMacro).encode(source);
    if (!bytes) return std::nullopt;
    return List{Symbol{literal_compiler_macro_ir_tag},Nil{},Nil{},Symbol{":value"},origin_hex(*bytes)};
}
bool lisp::native_pair::is_literal_compiler_macro_ir(const Value& value) {
    const auto* pair=origin_pair(value);
    return pair && origin_named(pair->head,literal_compiler_macro_ir_tag);
}
std::string lisp::native_pair::literal_compiler_macro_ir_bytes(const Value& ir) {
    if (!is_literal_compiler_macro_ir(ir)) throw Error("invalid native compiler_macro descriptor");
    auto bytes=origin_ir_decode(ir);
    static_cast<void>(materialize_compiler_macro_form(bytes));
    return bytes;
}
lisp::Value lisp::native_pair::materialize_compiler_macro_form(std::string_view bytes) {
    auto form=OriginTemplateReader(bytes,OriginTemplateSymbols::CompilerMacro).decode();
    if (!literal_compiler_macro_form(form)) throw Error("invalid native compiler_macro form");
    return form;
}

std::optional<lisp::Value> lisp::native_pair::literal_setter_ir(const Value& source,
    std::optional<std::string_view> source_override) {
    if (!literal_setter_form(source)) return std::nullopt;
    const auto bytes=OriginTemplateWriter(source_override,OriginTemplateSymbols::CompilerMacro).encode(source);
    if (!bytes) return std::nullopt;
    return List{Symbol{literal_setter_ir_tag},Nil{},Nil{},Symbol{":value"},origin_hex(*bytes)};
}
bool lisp::native_pair::is_literal_setter_ir(const Value& value) {
    const auto* pair=origin_pair(value);
    return pair && origin_named(pair->head,literal_setter_ir_tag);
}
std::string lisp::native_pair::literal_setter_ir_bytes(const Value& ir) {
    if (!is_literal_setter_ir(ir)) throw Error("invalid native setter descriptor");
    auto bytes=origin_ir_decode(ir);
    static_cast<void>(materialize_setter_form(bytes));
    return bytes;
}
lisp::Value lisp::native_pair::materialize_setter_form(std::string_view bytes) {
    auto form=OriginTemplateReader(bytes,OriginTemplateSymbols::CompilerMacro).decode();
    if (!literal_setter_form(form)) throw Error("invalid native setter form");
    return form;
}

std::optional<lisp::Value> lisp::native_pair::literal_operative_ir(const Value& source,
    std::optional<std::string_view> source_override) {
    if (!literal_operative_form(source)) return std::nullopt;
    const auto bytes=OriginTemplateWriter(source_override,OriginTemplateSymbols::CompilerMacro).encode(source);
    if (!bytes) return std::nullopt;
    return List{Symbol{literal_operative_ir_tag},Nil{},Nil{},Symbol{":value"},origin_hex(*bytes)};
}
bool lisp::native_pair::is_literal_operative_ir(const Value& value) {
    const auto* pair=origin_pair(value);
    return pair && origin_named(pair->head,literal_operative_ir_tag);
}
std::string lisp::native_pair::literal_operative_ir_bytes(const Value& ir) {
    if (!is_literal_operative_ir(ir)) throw Error("invalid native operative descriptor");
    auto bytes=origin_ir_decode(ir);
    static_cast<void>(materialize_operative_form(bytes));
    return bytes;
}
lisp::Value lisp::native_pair::materialize_operative_form(std::string_view bytes) {
    auto form=OriginTemplateReader(bytes,OriginTemplateSymbols::CompilerMacro).decode();
    if (!literal_operative_form(form)) throw Error("invalid native operative form");
    return form;
}

std::optional<lisp::Value> lisp::native_pair::literal_reader_dispatch_ir(const Value& source,
    std::optional<std::string_view> source_override) {
    if (!literal_reader_dispatch_form(source)) return std::nullopt;
    const auto bytes=OriginTemplateWriter(source_override,OriginTemplateSymbols::CompilerMacro).encode(source);
    if (!bytes) return std::nullopt;
    return List{Symbol{literal_reader_dispatch_ir_tag},Nil{},Nil{},Symbol{":value"},origin_hex(*bytes)};
}
bool lisp::native_pair::is_literal_reader_dispatch_ir(const Value& value) {
    const auto* pair=origin_pair(value);
    return pair && origin_named(pair->head,literal_reader_dispatch_ir_tag);
}
std::string lisp::native_pair::literal_reader_dispatch_ir_bytes(const Value& ir) {
    if (!is_literal_reader_dispatch_ir(ir)) throw Error("invalid native reader dispatch descriptor");
    auto bytes=origin_ir_decode(ir);
    static_cast<void>(materialize_reader_dispatch_form(bytes));
    return bytes;
}
lisp::Value lisp::native_pair::materialize_reader_dispatch_form(std::string_view bytes) {
    auto form=OriginTemplateReader(bytes,OriginTemplateSymbols::CompilerMacro).decode();
    if (!literal_reader_dispatch_form(form)) throw Error("invalid native reader dispatch form");
    return form;
}

std::optional<lisp::Value> lisp::native_pair::literal_handler_restart_ir(const Value& source,
    std::optional<std::string_view> source_override) {
    if (!literal_handler_restart_form(source)) return std::nullopt;
    const auto bytes=OriginTemplateWriter(source_override,OriginTemplateSymbols::Catch).encode(source);
    if (!bytes) return std::nullopt;
    return List{Symbol{literal_handler_restart_ir_tag},Nil{},Nil{},Symbol{":value"},origin_hex(*bytes)};
}
bool lisp::native_pair::is_literal_handler_restart_ir(const Value& value) {
    const auto* pair=origin_pair(value);
    return pair && origin_named(pair->head,literal_handler_restart_ir_tag);
}
std::string lisp::native_pair::literal_handler_restart_ir_bytes(const Value& ir) {
    if (!is_literal_handler_restart_ir(ir)) throw Error("invalid native handler/restart descriptor");
    auto bytes=origin_ir_decode(ir);
    static_cast<void>(materialize_handler_restart_form(bytes));
    return bytes;
}
lisp::Value lisp::native_pair::materialize_handler_restart_form(std::string_view bytes) {
    auto form=OriginTemplateReader(bytes,OriginTemplateSymbols::Catch).decode();
    if (!literal_handler_restart_form(form)) throw Error("invalid native handler/restart form");
    return form;
}

std::optional<lisp::Value> lisp::native_pair::literal_syntax_quote_ir(const Value& source,
    std::optional<std::string_view> source_override) {
    const auto* pair=std::get_if<Pair>(&source.data);
    if (!pair || !*pair) return std::nullopt;
    const auto* head=std::get_if<Symbol>(&(*pair)->head.data);
    if (!head || head->lexical_context || head->name()!="syntax-quote") return std::nullopt;
    const auto* tail=std::get_if<Pair>(&(*pair)->tail.data);
    if (!tail || !*tail || !std::holds_alternative<Nil>((*tail)->tail.data)) return std::nullopt;
    const auto body=OriginTemplateWriter(source_override).encode((*tail)->head);
    if (!body) return std::nullopt;
    return List{Symbol{literal_syntax_quote_ir_tag},Nil{},Nil{},Symbol{":value"},origin_hex(*body)};
}
bool lisp::native_pair::is_literal_syntax_quote_ir(const Value& value) {
    const auto* pair=std::get_if<Pair>(&value.data);
    if (!pair || !*pair) return false;
    const auto* name=std::get_if<Symbol>(&(*pair)->head.data);
    return name && !name->lexical_context && name->name()==literal_syntax_quote_ir_tag;
}
std::string lisp::native_pair::literal_syntax_quote_ir_bytes(const Value& ir) {
    if (!is_literal_syntax_quote_ir(ir)) throw Error("invalid native syntax origin descriptor");
    auto bytes=origin_ir_decode(ir);
    static_cast<void>(materialize_literal_syntax_quote(bytes));
    return bytes;
}
lisp::Value lisp::native_pair::materialize_literal_syntax_quote(std::string_view bytes) {
    return OriginTemplateReader(bytes).decode();
}

std::optional<lisp::Value> lisp::native_pair::literal_macroexpand_ir(const Value& source,
    std::optional<std::string_view> source_override) {
    const auto* argument=unary_origin_form(source,"macroexpand-all");
    const auto* quoted=argument ? unary_origin_form(*argument,"quote") : nullptr;
    if (!quoted || !inert_plus_form(*quoted)) return std::nullopt;
    const auto bytes=OriginTemplateWriter(source_override,OriginTemplateSymbols::Plus).encode(*quoted);
    if (!bytes) return std::nullopt;
    return List{Symbol{literal_macroexpand_ir_tag},Nil{},Nil{},Symbol{":value"},origin_hex(*bytes)};
}
bool lisp::native_pair::is_literal_macroexpand_ir(const Value& value) {
    const auto* pair=origin_pair(value);
    return pair && origin_named(pair->head,literal_macroexpand_ir_tag);
}
std::string lisp::native_pair::literal_macroexpand_ir_bytes(const Value& ir) {
    if (!is_literal_macroexpand_ir(ir)) throw Error("invalid native syntax origin descriptor");
    auto bytes=origin_ir_decode(ir);
    static_cast<void>(materialize_literal_macroexpand(bytes));
    return bytes;
}
lisp::Value lisp::native_pair::materialize_literal_macroexpand(std::string_view bytes) {
    auto form=OriginTemplateReader(bytes,OriginTemplateSymbols::Plus).decode();
    if (!inert_plus_form(form)) throw Error("invalid native literal macroexpand input");
    // expand_tree rebuilds this proper list with the root/item origins and new
    // unannotated list spine links. The decoded cells are already fresh.
    auto* tail=&std::get<Pair>(form.data)->tail;
    for (;;) {
        tail->origin.reset();
        auto* pair=std::get_if<Pair>(&tail->data);
        if (!pair) break;
        tail=&(*pair)->tail;
    }
    return form;
}

std::optional<lisp::Value> lisp::native_pair::literal_macro_inspect_ir(const Value& source,
    std::optional<std::string_view> source_override) {
    if (!literal_macro_inspect_form(source)) return std::nullopt;
    const auto bytes=OriginTemplateWriter(source_override,OriginTemplateSymbols::Macro).encode(source);
    if (!bytes) return std::nullopt;
    return List{Symbol{literal_macro_inspect_ir_tag},Nil{},Nil{},Symbol{":value"},origin_hex(*bytes)};
}
bool lisp::native_pair::is_literal_macro_inspect_ir(const Value& value) {
    const auto* pair=origin_pair(value);
    return pair && origin_named(pair->head,literal_macro_inspect_ir_tag);
}
std::string lisp::native_pair::literal_macro_inspect_ir_bytes(const Value& ir) {
    if (!is_literal_macro_inspect_ir(ir)) throw Error("invalid native macro inspection descriptor");
    auto bytes=origin_ir_decode(ir);
    static_cast<void>(materialize_macro_inspect_form(bytes));
    return bytes;
}
lisp::Value lisp::native_pair::materialize_macro_inspect_form(std::string_view bytes) {
    auto form=OriginTemplateReader(bytes,OriginTemplateSymbols::Macro).decode();
    if (!literal_macro_inspect_form(form)) throw Error("invalid native macro inspection form");
    return form;
}

std::optional<lisp::Value> lisp::native_pair::literal_throw_catch_ir(const Value& source,
    std::optional<std::string_view> source_override) {
    if (!literal_throw_catch_form(source)) return std::nullopt;
    const auto bytes=OriginTemplateWriter(source_override,OriginTemplateSymbols::Catch).encode(source);
    if (!bytes) return std::nullopt;
    return List{Symbol{literal_throw_catch_ir_tag},Nil{},Nil{},Symbol{":value"},origin_hex(*bytes)};
}
bool lisp::native_pair::is_literal_throw_catch_ir(const Value& value) {
    const auto* pair=origin_pair(value);
    return pair && origin_named(pair->head,literal_throw_catch_ir_tag);
}
std::string lisp::native_pair::literal_throw_catch_ir_bytes(const Value& ir) {
    if (!is_literal_throw_catch_ir(ir)) throw Error("invalid native throw/catch descriptor");
    auto bytes=origin_ir_decode(ir);
    static_cast<void>(materialize_throw_catch_form(bytes));
    return bytes;
}
lisp::Value lisp::native_pair::materialize_throw_catch_form(std::string_view bytes) {
    auto form=OriginTemplateReader(bytes,OriginTemplateSymbols::Catch).decode();
    if (!literal_throw_catch_form(form)) throw Error("invalid native throw/catch form");
    return form;
}

std::optional<lisp::Value> lisp::native_pair::literal_restart_inspect_ir(const Value& source,
    std::optional<std::string_view> source_override) {
    if (!literal_restart_inspect_form(source)) return std::nullopt;
    const auto bytes=OriginTemplateWriter(source_override,OriginTemplateSymbols::Restart).encode(source);
    if (!bytes) return std::nullopt;
    return List{Symbol{literal_restart_inspect_ir_tag},Nil{},Nil{},Symbol{":value"},origin_hex(*bytes)};
}
bool lisp::native_pair::is_literal_restart_inspect_ir(const Value& value) {
    const auto* pair=origin_pair(value);
    return pair && origin_named(pair->head,literal_restart_inspect_ir_tag);
}
std::string lisp::native_pair::literal_restart_inspect_ir_bytes(const Value& ir) {
    if (!is_literal_restart_inspect_ir(ir)) throw Error("invalid native restart inspection descriptor");
    auto bytes=origin_ir_decode(ir);
    static_cast<void>(materialize_restart_inspect_form(bytes));
    return bytes;
}
lisp::Value lisp::native_pair::materialize_restart_inspect_form(std::string_view bytes) {
    auto form=OriginTemplateReader(bytes,OriginTemplateSymbols::Restart).decode();
    if (!literal_restart_inspect_form(form)) throw Error("invalid native restart inspection form");
    return form;
}

std::optional<lisp::Value> lisp::native_pair::literal_restart_transfer_ir(const Value& source,
    std::optional<std::string_view> source_override) {
    if (!literal_restart_transfer_form(source)) return std::nullopt;
    const auto bytes=OriginTemplateWriter(source_override,OriginTemplateSymbols::Restart).encode(source);
    if (!bytes) return std::nullopt;
    return List{Symbol{literal_restart_transfer_ir_tag},Nil{},Nil{},Symbol{":value"},origin_hex(*bytes)};
}
bool lisp::native_pair::is_literal_restart_transfer_ir(const Value& value) {
    const auto* pair=origin_pair(value);
    return pair && origin_named(pair->head,literal_restart_transfer_ir_tag);
}
std::string lisp::native_pair::literal_restart_transfer_ir_bytes(const Value& ir) {
    if (!is_literal_restart_transfer_ir(ir)) throw Error("invalid native restart transfer descriptor");
    auto bytes=origin_ir_decode(ir);
    static_cast<void>(materialize_restart_transfer_form(bytes));
    return bytes;
}
lisp::Value lisp::native_pair::materialize_restart_transfer_form(std::string_view bytes) {
    auto form=OriginTemplateReader(bytes,OriginTemplateSymbols::Restart).decode();
    if (!literal_restart_transfer_form(form)) throw Error("invalid native restart transfer form");
    return form;
}
std::optional<lisp::Value> lisp::native_pair::literal_active_macro_ir(const Value& source,
    std::optional<std::string_view> source_override) {
    if (!literal_active_macro_form(source)) return std::nullopt;
    const auto bytes=OriginTemplateWriter(source_override,OriginTemplateSymbols::Macro).encode(source);
    if (!bytes) return std::nullopt;
    return List{Symbol{literal_active_macro_ir_tag},Nil{},Nil{},Symbol{":value"},origin_hex(*bytes)};
}
bool lisp::native_pair::is_literal_active_macro_ir(const Value& value) {
    const auto* pair=origin_pair(value);
    return pair && origin_named(pair->head,literal_active_macro_ir_tag);
}
std::string lisp::native_pair::literal_active_macro_ir_bytes(const Value& ir) {
    if (!is_literal_active_macro_ir(ir)) throw Error("invalid native active macro expansion descriptor");
    auto bytes=origin_ir_decode(ir);
    static_cast<void>(materialize_active_macro_form(bytes));
    return bytes;
}
lisp::Value lisp::native_pair::materialize_active_macro_form(std::string_view bytes) {
    auto form=OriginTemplateReader(bytes,OriginTemplateSymbols::Macro).decode();
    if (!literal_active_macro_form(form)) throw Error("invalid native active macro expansion form");
    return form;
}


std::optional<lisp::Value> lisp::native_pair::literal_raw_macro_ir(const Value& source,
    std::optional<std::string_view> source_override) {
    if (!literal_raw_macro_form(source)) return std::nullopt;
    const auto bytes=OriginTemplateWriter(source_override,OriginTemplateSymbols::Macro).encode(source);
    if (!bytes) return std::nullopt;
    return List{Symbol{literal_raw_macro_ir_tag},Nil{},Nil{},Symbol{":value"},origin_hex(*bytes)};
}
bool lisp::native_pair::is_literal_raw_macro_ir(const Value& value) {
    const auto* pair=origin_pair(value);
    return pair && origin_named(pair->head,literal_raw_macro_ir_tag);
}
std::string lisp::native_pair::literal_raw_macro_ir_bytes(const Value& ir) {
    if (!is_literal_raw_macro_ir(ir)) throw Error("invalid native raw macro transform descriptor");
    auto bytes=origin_ir_decode(ir);
    static_cast<void>(materialize_raw_macro_form(bytes));
    return bytes;
}
lisp::Value lisp::native_pair::materialize_raw_macro_form(std::string_view bytes) {
    auto form=OriginTemplateReader(bytes,OriginTemplateSymbols::Macro).decode();
    if (!literal_raw_macro_form(form)) throw Error("invalid native raw macro transform form");
    return form;
}


std::optional<lisp::Value> lisp::native_pair::literal_macro_add_ir(const Value& source,
    std::optional<std::string_view> source_override) {
    if (!literal_macro_add_form(source)) return std::nullopt;
    const auto bytes=OriginTemplateWriter(source_override,OriginTemplateSymbols::Macro).encode(source);
    if (!bytes) return std::nullopt;
    return List{Symbol{literal_macro_add_ir_tag},Nil{},Nil{},Symbol{":value"},origin_hex(*bytes)};
}
bool lisp::native_pair::is_literal_macro_add_ir(const Value& value) {
    const auto* pair=origin_pair(value);
    return pair && origin_named(pair->head,literal_macro_add_ir_tag);
}
std::string lisp::native_pair::literal_macro_add_ir_bytes(const Value& ir) {
    if (!is_literal_macro_add_ir(ir)) throw Error("invalid native expanded macro addition descriptor");
    auto bytes=origin_ir_decode(ir);
    static_cast<void>(materialize_macro_add_form(bytes));
    return bytes;
}
lisp::Value lisp::native_pair::materialize_macro_add_form(std::string_view bytes) {
    auto form=OriginTemplateReader(bytes,OriginTemplateSymbols::Macro).decode();
    if (!literal_macro_add_form(form)) throw Error("invalid native expanded macro addition form");
    return form;
}


std::optional<lisp::Value> lisp::native_pair::literal_variadic_macro_ir(const Value& source,
    std::optional<std::string_view> source_override) {
    if (!literal_variadic_macro_form(source)) return std::nullopt;
    const auto bytes=OriginTemplateWriter(source_override,OriginTemplateSymbols::Macro).encode(source);
    if (!bytes) return std::nullopt;
    return List{Symbol{literal_variadic_macro_ir_tag},Nil{},Nil{},Symbol{":value"},origin_hex(*bytes)};
}
bool lisp::native_pair::is_literal_variadic_macro_ir(const Value& value) {
    const auto* pair=origin_pair(value);
    return pair && origin_named(pair->head,literal_variadic_macro_ir_tag);
}
lisp::native_pair::VariadicMacroPayload lisp::native_pair::literal_variadic_macro_payload(const Value& ir) {
    if (!is_literal_variadic_macro_ir(ir)) throw Error("invalid native variadic macro descriptor");
    auto bytes=origin_ir_decode(ir);
    const auto form=materialize_variadic_macro_form(bytes);
    const bool as_list=origin_named(list(list(form)[1])[1],"collect-remaining");
    return {std::move(bytes),as_list};
}
lisp::Value lisp::native_pair::materialize_variadic_macro_form(std::string_view bytes) {
    auto form=OriginTemplateReader(bytes,OriginTemplateSymbols::Macro).decode();
    if (!literal_variadic_macro_form(form)) throw Error("invalid native variadic macro form");
    return form;
}


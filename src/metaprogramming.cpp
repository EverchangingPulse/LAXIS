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
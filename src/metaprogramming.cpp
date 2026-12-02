#include "lisp.hpp"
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
    auto fn=lookup_transformer("%reader:"+tag,env);
    if(!fn || !fn->macro)throw Error("unknown reader extension: "+tag);
    auto result=apply_transformer(fn,List{form},env);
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
Value Runtime::hygienic_template(const Value& form,Environment& env,const std::shared_ptr<Function>& context,const std::unordered_map<std::string,Value>& bindings,unsigned depth) {
    if(depth>128)throw Error("hygienic template nesting limit");
    auto walk=[&](const Value& value,const auto& names){return hygienic_template(value,env,context,names,depth+1);};
    if(auto id=std::get_if<Symbol>(&form.data)) {
        if(auto it=bindings.find(id->name());it!=bindings.end())return it->second;
        if(id->name().starts_with(":"))return form;
        auto result=form;std::get<Symbol>(result.data).lexical_context=context;return result;
    }
    if(!std::holds_alternative<Pair>(form.data))return form;
    if(headed(form,"unquote")) {auto parts=list(form);if(parts.size()!=2)throw Error("invalid hygienic unquote");return eval(parts[1],env);}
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
        if(headed(item,"unquote-splicing")) {auto splice=list(item);if(splice.size()!=2)throw Error("invalid hygienic splice");auto values=list(eval(splice[1],env));result.insert(result.end(),values.begin(),values.end());}
        else if(i==0 && (named(item,"if")||named(item,"cond")||named(item,"do")||named(item,"set")||named(item,"loop")||named(item,"unwind-protect")||named(item,"parallel")))result.push_back(item);
        else result.push_back(walk(item,bindings));
    }
    Value value(result);value.origin=form.origin;return value;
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
    auto result=cons(first, quasiquote(tail, env, level, depth+1,fresh));result.origin=form.origin;return result;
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
    auto result=apply_transformer(fn,list(cdr(form)),env);
    if(form.origin) {auto origin=*form.origin;origin.transformer=repr(car(form));origin.previous=form.origin;origin.definition=fn->definition_origin;result.origin=std::make_shared<SourceOrigin>(std::move(origin));}
    return result;
}
Value Runtime::apply_transformer(const std::shared_ptr<Function>& fn, const List& args, Environment& env) {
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
    return sequence(fn->body,0,frame);
    } catch (const ConditionError& failure) {
        if (failure.owner() == this) throw;
        raise_condition(trace_condition(failure.condition(), true), env);
    } catch (const std::bad_alloc&) {
        throw;
    } catch (const std::exception& failure) {
        raise_runtime_error(failure, env);
    }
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
Value Runtime::define_phase_module(const List& forms,Environment& env) {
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
    if(!expansion_fuel_)sequence(runtime,2,runtime_scope);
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
void Runtime::restrict_expansion() {
    expansion_fuel_=1000000;
    isolated_=true;
    for (auto name:{"tcp-connect","tcp-send","tcp-set-timeout","tcp-read-line","tcp-read-all","socket-close","udp-exchange"}) {
        bind_host(name,[](Runtime&,Environment&,const List&)->Value{throw Error("network unavailable during compile-time expansion");});
    }
    module_base_->bindings=global_->bindings;
}
List expand_macro_sources(const std::vector<std::pair<std::string,std::string>>& sources, bool preserve_definitions, bool last_only) {
    Runtime runtime;
    runtime.restrict_expansion();
    List forms;
    bool active=false;
    std::size_t total=0;
    for(const auto& [name,source]:sources) {
        const bool emit=!last_only || &source==&sources.back().second;
        if(source.size()>1024*1024 || total>4*1024*1024-source.size())throw Error("macro source too large");
        total+=source.size();
        Reader reader(source,name);runtime.configure_reader(reader);
        try {
            while(auto form=reader.next()) {
                auto expanded=active?runtime.expand(*form,emit):*form;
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
    return forms;
}
List expand_macro_source(const std::string& source, bool preserve_definitions) {
    return expand_macro_sources({{"source",source}},preserve_definitions);
}
}

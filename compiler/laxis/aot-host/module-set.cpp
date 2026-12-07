// Side-by-side runtime translation unit. Use in place of native-activation.cpp
// for this host only, so its private checked operations remain private.
#include "native-activation.cpp"
#include "port-files.hpp"
#include "promise-intrinsic-sources.inc"

namespace laxis::aot {
namespace {
using Bytes = laxis::native::artifact::Bytes;
using Verified = laxis::native::VerifiedPairArtifact;
using namespace lisp;

const std::string& as_text(const Value& value) {
    const auto* t=std::get_if<Text>(&value.data);
    if (!t) throw Error("expected AOT text");
    return *t->storage;
}
struct Form {
    Value ast;
    std::string text;
};
std::vector<Form> split_forms(const HostLoadSource& unit) {
    if (unit.bytes.size()>native::artifact::source_limit) throw Error("AOT unit source limit");
    std::istringstream in(unit.bytes);
    Reader reader(in,unit.origin);
    std::vector<Form> forms;
    std::size_t begin=0;
    while (auto ast=reader.next()) {
        const auto pos=in.tellg();
        const auto end=pos==std::streampos(-1) ? unit.bytes.size() : static_cast<std::size_t>(pos);
        if (end<=begin || end>unit.bytes.size() || forms.size()>=128) throw Error("invalid AOT source extent");
        // Preserve byte columns and lines, including multibyte source in
        // earlier forms. The reader counts UTF-8 bytes when advancing columns.
        auto text=unit.bytes.substr(0,end);
        for (std::size_t i=0;i<begin;++i) if (text[i]!='\n') text[i]=' ';
        forms.push_back({std::move(*ast),std::move(text)});
        begin=end;
    }
    if (forms.empty()) throw Error("empty AOT unit");
    return forms;
}
Bytes octets(const Value& value) {
    Bytes bytes;
    for (const auto& item:list(value)) {
        const auto n=integer(item);
        if (n<0 || n>255 || bytes.size()>=native::artifact::module_byte_limit)
            throw Error("invalid AOT artifact octets");
        bytes.push_back(static_cast<std::uint8_t>(n));
    }
    return bytes;
}
bool headed(const Value& v,std::string_view name) {
    if (!std::holds_alternative<Pair>(v.data)) return false;
    const auto head=car(v);
    const auto* id=std::get_if<Symbol>(&head.data);
    return id && !id->lexical_context && id->name()==name;
}
#include "math-admission.hpp"
#include "complex-admission.inc"
#include "closed-phase.inc"
#include "typed-admission.inc"
#include "sequence-admission.inc"
#include "linalg-admission.inc"
#include "editor-admission.inc"
#include "layout-sequence-admission.inc"
#include "ui-meta-admission.inc"
#include "ui-request-group.inc"
#include "promise-intrinsic-bundle.inc"
#include "sequence-leaf-bundle.inc"
#include "prepared-ir-bundle.inc"
#include "lazy-sequence-admission.inc"
#include "reader-literal-admission.inc"
#include "layout-container-group.inc"
#include "lazy-matrix-admission.inc"
#include "egraph-admission.inc"
#include "partial-eval-admission.inc"
#include "meta-attribute-property-admission.inc"
#include "meta-optimizer-admission.inc"
#include "parallel-lazy-admission.inc"
#include "control-admission.inc"
#include "meta-staging-admission.inc"
#include "prepared-phase-child.inc"
bool numeric_leaf(const Value& source,const List& params,unsigned depth=0) {
    if (depth>=24) return false;
    if (std::holds_alternative<std::int64_t>(source.data)) return true;
    if (std::holds_alternative<Symbol>(source.data))
        return std::find(params.begin(),params.end(),source)!=params.end();
    if (!is_list(source) || !std::holds_alternative<Pair>(source.data)) return false;
    const auto f=list(source);
    const auto arity=headed(source,"if") ? 3u : 2u;
    if (f.size()!=1+arity || !(headed(source,"if") || headed(source,"+") || headed(source,"-") ||
            headed(source,"*") || headed(source,"<") || headed(source,">") || headed(source,"="))) return false;
    return std::all_of(f.begin()+1,f.end(),[&](const Value& x){return numeric_leaf(x,params,depth+1);});
}
bool numeric_import(const Value& v) {
    const auto extra=(headed(v,"complex") || headed(v,"rational")) ? 2u : extended_math_import_arity(v);
    if (!extra && !(headed(v,"min") || headed(v,"max") || headed(v,"math-abs"))) return false;
    const auto f=list(v);
    const auto arity=extra ? extra : (headed(v,"math-abs") ? 1u : 2u);
    return f.size()==1u+arity &&
        std::all_of(f.begin()+1,f.end(),[](const Value& x){return std::holds_alternative<std::int64_t>(x.data);});
}
bool literal_error_call(const Value& v) {
    if (!headed(v,"error")) return false;
    const auto fields=list(v);
    return fields.size()==2 && std::holds_alternative<Text>(fields[1].data);
}
bool bounded_control_or_collection(const Value& v) {
    if (literal_error_call(v)) return true;
    if (headed(v,"eval")) {
        const auto form=list(v);
        if (form.size()!=2 || !is_list(form[1]) || !headed(form[1],"quote")) return false;
        const auto quote=list(form[1]);
        if (quote.size()!=2 || !is_list(quote[1]) || !headed(quote[1],"+")) return false;
        const auto sum=list(quote[1]);
        return sum.size()==3 && std::holds_alternative<std::int64_t>(sum[1].data) &&
            std::holds_alternative<std::int64_t>(sum[2].data);
    }
    if (headed(v,"unwind-protect")) {
        const auto form=list(v);
        return form.size()>=3 && form.size()<=9 &&
            std::all_of(form.begin()+1,form.end(),[](const Value& x) {
                return std::holds_alternative<std::int64_t>(x.data) || literal_error_call(x);
            });
    }
    if (headed(v,"try")) {
        const auto form=list(v);
        if (form.size()!=3 || !headed(form[2],"finally")) return false;
        const auto clause=list(form[2]);
        const auto allowed=[](const Value& x) {
            return std::holds_alternative<std::int64_t>(x.data) || literal_error_call(x);
        };
        return clause.size()==2 && allowed(form[1]) && allowed(clause[1]);
    }
    if (!headed(v,"lazy-vector") && !headed(v,"lazy-tuple")) return false;
    const auto form=list(v);
    if (form.size()!=2 || !headed(form[1],"list")) return false;
    const auto args=list(form[1]);
    return args.size()<=9 && std::all_of(args.begin()+1,args.end(),[](const Value& x) {
        return std::holds_alternative<std::int64_t>(x.data);
    });
}
bool numeric_definition(const Value& v) {
    if (!headed(v,"defn")) return false;
    if (extended_math_definition(v)) return true;
    const auto f=list(v);
    if (f.size()!=4 || !std::holds_alternative<Symbol>(f[1].data) || !is_list(f[2])) return false;
    const auto name=symbol(f[1]); const auto params=list(f[2]);
    if (name.empty() || name.front()=='%' || name=="load" || params.size()>8) return false;
    return std::all_of(params.begin(),params.end(),[](const Value& x){return std::holds_alternative<Symbol>(x.data);}) &&
        numeric_leaf(f[3],params);
}
struct Action {
    Value source;
    std::optional<std::string> load;
    std::optional<Verified> artifact;
    bool definition=false;
    std::set<std::string> required_members;
    std::optional<Verified> phase_child;
    std::vector<Verified> declaration_group;
};
struct Unit { HostLoadSource source; std::vector<Action> actions; };
#include "meta-declaration-admission.inc"
// Only these original lexical groups have source-defined forward references.
// Their checked named thunks resolve at invocation, not during installation.
bool checked_lexical_peer(const Value& owner,std::string_view target) {
    if (!headed(owner,"defn")) return false;
    const auto name=symbol(list(owner)[1]);
    const auto matcher=[](std::string_view id) {
        return id=="meta-syntax-match" || id=="meta-syntax-match-items" || id=="meta-syntax-match-repeat";
    };
    const auto templater=[](std::string_view id) {
        return id=="meta-syntax-template" || id=="meta-syntax-template-repeat";
    };
    const bool extractor_forward=name=="egraph-extract-node" && target=="egraph-best";
    const bool matcher_forward=name=="egraph-match-children" && target=="egraph-match";
    return (matcher(name) && matcher(target)) || (templater(name) && templater(target)) ||
        extractor_forward || matcher_forward ||
        (name=="partial-residual-let" && target=="partial-residual") ||
        (name=="meta-coroutine-expression" && target=="meta-coroutine-sequence") ||
        ((name=="control-bind" || name=="control-sequence") && target=="control-compile");
}

Action authenticate_form(const Form& form,const Value& encoded,const std::string& origin) {
    const auto fields=list(encoded);
    if (fields.size()!=2) throw Error("invalid AOT action");
    if (headed(form.ast,"load")) {
        const auto call=list(form.ast);
        if (call.size()!=2 || fields[0]!=Value(Symbol{"load"}) || fields[1]!=call[1])
            throw Error("AOT load differs from source");
        const auto target=as_text(call[1]);
        if (!checked_native_load_name(target) && !checked_native_module_path(target))
            throw Error("unsupported AOT source-load path");
        return {form.ast,target,{},false};
    }
    if (fields[0]!=Value(Symbol{"artifact"})) throw Error("missing AOT artifact");
    if (original_pure_initializer(form.ast) || original_meta_template(form.ast) ||
        form.ast==original_layout_container_group()[1])
        return {form.ast,{},{},false,{},{},authenticate_pure_initializer(form,fields[1])};
    std::set<std::string> required_members;
    const auto admit_member=[&](auto predicate) {
        required_members.clear();
        return predicate(form.ast,required_members);
    };
    const bool member_definition=admit_member(original_lazy_sequence) || admit_member(original_lazy_matrix) ||
        admit_member(original_egraph_definition) || admit_member(original_derivative) ||
        admit_member(original_partial_eval) || admit_member(original_meta_attribute_or_property) ||
        admit_member(original_meta_optimizer) || admit_member(original_control_definition) ||
        admit_member(original_parallel_or_lazy) || admit_member(original_meta_staging) ||
        admit_member(complex_definition) || admit_member(sequence_definition) ||
        admit_member(linalg_definition) || admit_member(editor_definition) ||
        admit_member(layout_or_closure_definition) || admit_member(ui_or_meta_definition);
    if (!member_definition) required_members.clear();
    const bool named=member_definition || typed_named_definition(form.ast) || numeric_definition(form.ast);
    const bool phase=closed_saved_phase(form.ast);
    const bool graphical=!named && headed(form.ast,"g-wiki") && native_pair::bundled_wiki_call(form.ast).has_value();
    const bool member_expression=!named && complex_expression(form.ast,required_members);
    if (!named && !member_expression) required_members.clear();
    if (graphical) required_members={"%wiki-result"};
    bool staging=false;
    if (!named && !member_expression && !phase && !graphical) {
        std::set<std::string> staged_members;
        staging=bounded_staging_expression(form.ast,staged_members);
        if (staging) required_members=std::move(staged_members);
    }
    if (!named && !member_expression && !phase && !graphical && !staging && !checked_native_load_calls(form.ast) &&
        !numeric_import(form.ast) && !bounded_control_or_collection(form.ast) &&
        !bounded_promise_expression(form.ast) && !bounded_reader_literal(form.ast,form.text) && !bounded_parallel(form.ast))
        throw Error("unsupported AOT activation source");
    const auto data=octets(fields[1]);
    const auto magic=named ? native::artifact::magic : native::artifact::expression_magic;
    if (!native::artifact::has_magic(data,magic)) throw Error("wrong AOT artifact kind");
    auto header=std::span<const std::uint8_t>(data).subspan(magic.size());
    const auto size=native::artifact::take_u32(header);
    constexpr unsigned rest=4*sizeof(std::uint32_t);
    if (size!=form.text.size() || header.size()<rest+size ||
        std::string_view(reinterpret_cast<const char*>(header.data()+rest),size)!=form.text)
        throw Error("AOT artifact source differs from trusted unit");
    // This is the stock verifier, run only in preparation. It checks every
    // word plus metadata and returns privately owned, source-derived code.
    auto verified=native::verify_pair_machine_program(data,magic,!named,origin);
    if (verified.source!=form.ast || verified.program.saved_phase_entry!=phase)
        throw Error("unexpected AOT source or activation mode");
    if (!named && !phase && !graphical && !numeric_import(form.ast) && !verified.program.ordinary_lexical_entry)
        throw Error("expected ordinary lexical activation");
    std::optional<Verified> phase_child;
    if (phase && closed_phase_module(form.ast)) phase_child=authenticate_phase_child(verified);
    if (phase && closed_lazy_builder(form.ast)) phase_child=authenticate_phase_child(verified,true);
    return {form.ast,{},std::move(verified),named,std::move(required_members),std::move(phase_child)};
}
}

void install_native_bootstrap(Runtime& compiler,std::span<const std::string_view> units) {
    if (units.empty()) throw Error("independent compiler requires its old-compiler native bootstrap bundle");
    std::vector<Verified> group;
    std::set<std::string> names;
    for (const auto& unit:units) {
        const auto data=std::span(reinterpret_cast<const std::uint8_t*>(unit.data()),unit.size());
        for (auto& verified:native::verify_pair_file_artifact(data)) {
            if (group.size()>=4096 || verified.initializer || verified.program.saved_phase_entry)
                throw Error("invalid native compiler bootstrap declaration");
            const auto signature=list(verified.source);
            if (signature.size()<4 || !names.insert(symbol(signature[1])).second)
                throw Error("duplicate or invalid native compiler bootstrap binding");
            group.push_back(std::move(verified));
        }
    }
    if (!names.contains("arm64-emit-module-set") || !names.contains("arm64-compile-file-port"))
        throw Error("native compiler bootstrap is missing entry points");
    (void)activate_checked_artifacts(compiler,group);
}

Sources collect_sources(const std::string& entry,HostLoadSource source,const ResolveSource& resolve) {
    Sources catalog;
    std::size_t total=0;
    const auto collect=[&](auto&& self,const std::string& key,HostLoadSource unit)->void {
        if (catalog.size()>=128 || unit.bytes.size()>1024*1024-total)
            throw Error("AOT source catalog exceeds limit");
        total+=unit.bytes.size();
        const auto& saved=catalog.emplace(key,std::move(unit)).first->second;
        for (const auto& form:split_forms(saved)) {
            if (!headed(form.ast,"load")) continue;
            const auto call=list(form.ast);
            if (call.size()!=2) throw Error("expected a literal AOT load");
            const auto& dep=as_text(call[1]);
            if (!checked_native_load_name(dep) && !checked_native_module_path(dep))
                throw Error("unsupported AOT source-load path");
            if (!catalog.contains(dep)) self(self,dep,resolve(dep));
        }
    };
    collect(collect,entry,std::move(source));
    return catalog;
}

struct PreparedSet::Plan {
    std::string entry;
    std::map<std::string,Unit> units;
    std::shared_ptr<const PreparedPromiseBundle> promise_bundle;
    std::optional<SequenceLeafPrograms> sequence_leaves;
    std::shared_ptr<const PreparedIrBundle> ir;
};
lisp::Value emit(Runtime& compiler,const std::string& entry,const Sources& sources) {
    List inputs,fragment_rows;
    for (const auto& [key,source]:sources) {
        inputs.emplace_back(List{key,source.bytes});
        List fragments;
        for (auto& f:split_forms(source)) fragments.emplace_back(std::move(f.text));
        fragment_rows.push_back(cons(Value(key),Value(std::move(fragments))));
    }
    auto& env=NativePairTraceAccess::top_level(compiler);
    auto image=compiler.invoke(env.get("arm64-emit-module-set"),
        {entry,Value(std::move(inputs)),Value(std::move(fragment_rows))},env);
    const bool promises=uses_prepared_promises(sources);
    const bool sequence=uses_sequence_leaves(sources);
    const auto ir=prepared_ir_sources(sources);
    if (!promises && !sequence && ir.empty()) return image;
    auto records=list(image);
    if (promises) records.push_back(emit_promise_bundle(compiler,env));
    if (sequence) records.push_back(emit_sequence_leaves(compiler,env));
    if (!ir.empty()) records.push_back(emit_prepared_ir(compiler,env,ir));
    return Value(std::move(records));
}
PreparedSet PreparedSet::authenticate(Runtime& reference,const std::string& entry,
                                        const Sources& sources,const Value& image) {
    auto plan=std::make_shared<Plan>();
    plan->entry=entry;
    const auto needs_bundle=uses_prepared_promises(sources);
    const auto needs_sequence=uses_sequence_leaves(sources);
    const auto ir_sources=prepared_ir_sources(sources);
    for (const auto& raw:list(image)) {
        const auto record=list(raw);
        if (record.size()!=2) throw Error("invalid AOT unit record");
        const auto key=as_text(record[0]);
        if (key==promise_bundle_key) {
            if (!needs_bundle || plan->promise_bundle) throw Error("unexpected prepared Promise module");
            plan->promise_bundle=authenticate_promise_bundle(reference,record[1]);
            continue;
        }
        if (key==sequence_leaf_bundle_key) {
            if (!needs_sequence || plan->sequence_leaves) throw Error("unexpected prepared sequence leaf module");
            plan->sequence_leaves=authenticate_sequence_leaves(record[1]);
            continue;
        }
        if (key==prepared_ir_key) {
            if (ir_sources.empty() || plan->ir) throw Error("unexpected prepared IR module");
            plan->ir=authenticate_prepared_ir(ir_sources,record[1]);
            continue;
        }
        const auto it=sources.find(key);
        if (it==sources.end() || plan->units.contains(key)) throw Error("unknown or duplicate AOT unit");
        const auto forms=split_forms(it->second);
        const auto code=list(record[1]);
        if (code.size()!=forms.size()) throw Error("incomplete AOT unit");
        Unit unit{it->second,{}};
        std::map<std::string,const Form*,std::less<>> templates;
        for (std::size_t i=0;i<forms.size();++i) {
            if (forms[i].ast==original_ui_request_group().front()) {
                auto group=authenticate_ui_group(forms,code,i);
                i+=group.size()-1;
                const auto group_head=group.front().source;
                unit.actions.push_back({group_head,{},{},false,{},{},std::move(group)});
            } else if (original_layout_container_group_at(forms,i)) {
                auto group=authenticate_layout_container_group(forms,code,i);
                i+=group.size()-1;
                const auto group_head=group.front().source;
                unit.actions.push_back({group_head,{},{},false,{},{},std::move(group)});
            } else if (const auto macro=original_meta_invocation(forms[i].ast); !macro.empty()) {
                const auto declaration=templates.find(macro);
                if (declaration==templates.end()) throw Error("missing preceding original meta declaration");
                unit.actions.push_back(authenticate_meta_projection(forms[i],*declaration->second,code[i]));
            } else {
                if (original_meta_template(forms[i].ast))
                    templates.insert_or_assign(symbol(list(forms[i].ast)[1]),&forms[i]);
                unit.actions.push_back(authenticate_form(forms[i],code[i],unit.source.origin));
            }
        }
        plan->units.emplace(key,std::move(unit));
    }
    if (needs_bundle!=static_cast<bool>(plan->promise_bundle))
        throw Error("required prepared Promise module is missing");
    if (needs_sequence!=static_cast<bool>(plan->sequence_leaves))
        throw Error("required prepared sequence leaf module is missing");
    if ((!ir_sources.empty())!=static_cast<bool>(plan->ir))
        throw Error("required prepared IR module is missing");
    std::set<std::string> active,done;
    const auto visit=[&](auto&& self,const std::string& key)->void {
        if (done.contains(key)) return;
        if (active.size()>=128 || !active.insert(key).second) throw Error("cyclic or excessive AOT dependencies");
        const auto it=plan->units.find(key);
        if (it==plan->units.end()) throw Error("required AOT artifact is missing: "+key);
        for (const auto& action:it->second.actions) if (action.load) self(self,*action.load);
        active.erase(key); done.insert(key);
    };
    visit(visit,entry);
    if (done.size()!=plan->units.size()) throw Error("unreachable AOT unit");
    return PreparedSet(std::move(plan));
}
Value PreparedSet::activate(Runtime& target) const {
    require_pair_compiler_context(target);
    auto& root=NativePairTraceAccess::top_level(target);
    if (const auto& bundle=plan_->promise_bundle)
        NativePairTraceAccess::set_prepared_promise_lookup(target,
            [bundle](const Value& definition)->std::shared_ptr<const native::PairProgram> {
                const auto it=std::find_if(bundle->begin(),bundle->end(),[&](const Verified& member) {
                    return member.source==definition;
                });
                if (it==bundle->end()) return {};
                return {bundle,&it->program};
            });
    if (const auto& leaves=plan_->sequence_leaves) {
        auto prepared=std::make_shared<const SequenceLeafPair>(SequenceLeafPair{
            SequenceLeafCode((*leaves)[0]),SequenceLeafCode((*leaves)[1])});
        NativePairTraceAccess::set_prepared_sequence_leaves(target,std::move(prepared));
        NativePairTraceAccess::set_prepared_sequence_callback_lookup(target,
            [plan=plan_](const Value& definition)->std::shared_ptr<const native::PairProgram> {
                for (const auto& [key,unit]:plan->units)
                    for (const auto& action:unit.actions)
                        if (action.definition && action.artifact && action.artifact->source==definition) {
                            const auto& p=action.artifact->program;
                            if (p.arity==1 && p.slots==3 && p.result_slot==2 &&
                                p.dependencies==native_pair::mask(native_pair::Primitive::Add))
                                return {plan,&p};
                        }
                return {};
            });
    }
    NativePairTraceAccess::set_prepared_stage_lookup(target,
        [ir=plan_->ir](std::string_view operation,const Value& operand)->std::optional<Value> {
            if (!ir) return {};
            for (const auto& record:*ir) {
                if (operation=="native-ir" && record.source==operand) return record.ir;
                if (operation=="native-emit-ir" && record.ir==operand) return record.assembly;
            }
            return {};
        });
    std::map<std::string,Value> installed;
    const auto replay=[&](auto&& self,const std::string& key)->Value {
        const auto& unit=plan_->units.at(key);
        std::set<std::string> pending_peers;
        const auto require_prepared_peers=[&] {
            for (const auto& name:pending_peers) {
                const auto found=installed.find(name);
                if (found==installed.end() || found->second!=root.get(name))
                    throw Error("unresolved checked lexical peer: "+name);
            }
            pending_peers.clear();
        };
        Value result;
        for (const auto& action:unit.actions) {
            if (!action.definition) require_prepared_peers();
            result=NativePairTraceAccess::within_loaded_expression(target,action.source,[&]()->Value {
                if (NativePairTraceAccess::has_call_transformer(target,root,action.source))
                    throw Error("AOT source has an active transformer");
                if (action.load) {
                    const auto& expected=plan_->units.at(*action.load).source;
                    const auto actual=checked_source_host(root).resolve_source(*action.load);
                    if (actual.bytes!=expected.bytes || actual.origin!=expected.origin)
                        throw Error("AOT dependency no longer matches its authenticated source");
                    return self(self,*action.load);
                }
                if (!action.declaration_group.empty()) {
                    auto value=activate_checked_artifacts(target,action.declaration_group);
                    for (const auto& entry:action.declaration_group) {
                        const auto name=symbol(list(entry.source)[1]);
                        installed.insert_or_assign(name,root.get(name));
                    }
                    return value;
                }
                const auto& verified=action.artifact.value();
                if (!native_pair::bindings_match(root,verified.program.dependencies))
                    throw Error("AOT dependency bindings changed");
                for (const auto& member:action.required_members) {
                    const auto previous=installed.find(member);
                    if (previous==installed.end() && action.definition && checked_lexical_peer(action.source,member)) {
                        const auto peers=std::count_if(unit.actions.begin(),unit.actions.end(),[&](const Action& candidate) {
                            return candidate.definition && candidate.artifact &&
                                symbol(list(candidate.source)[1])==member;
                        });
                        if (peers==1) {
                            pending_peers.insert(member);
                            continue;
                        }
                    }
                    if (previous==installed.end() || previous->second!=root.get(member))
                        throw Error("AOT member was not installed from this prepared set: "+member);
                }
                if (action.definition) {
                    const auto name=symbol(list(verified.source)[1]);
                    if (name=="gcd" && extended_math_definition(verified.source)) {
                        const auto absolute=installed.find("math-abs");
                        if (absolute==installed.end() || absolute->second!=root.get("math-abs"))
                            throw Error("AOT gcd requires math-abs from this prepared set");
                    }
                    if (name=="power" && extended_math_definition(verified.source)) {
                        const auto step=installed.find("power-step");
                        if (step==installed.end() || step->second!=root.get("power-step"))
                            throw Error("AOT power requires power-step from this prepared set");
                    }
                    const auto value=activate_checked_artifacts(target,{verified});
                    installed.insert_or_assign(name,root.get(name));
                    return value;
                }
                if (numeric_import(action.source)) {
                    const auto name=symbol(car(action.source));
                    const auto known=installed.find(name);
                    if (known==installed.end() || known->second!=root.get(name))
                        throw Error("AOT call target was not installed from this prepared set: "+name);
                }
                if (auto calls=checked_native_load_calls(action.source))
                    for (const auto& call:*calls)
                        if (NativePairTraceAccess::has_call_transformer(target,root,call))
                            throw Error("AOT arithmetic contains an active transformer");
                if (headed(action.source,"g-wiki"))
                    if (const auto call=native_pair::bundled_wiki_call(action.source))
                        return activate_standard_expression(target,verified,*call);
                if (action.phase_child)
                    return activate_phase_child(target,root,verified.source,*action.phase_child);
                if (verified.program.saved_phase_entry)
                    return activate_closed_saved_phase(target,verified);
                Function owner;
                owner.closure=&root; owner.body.push_back(verified.source);
                owner.native=prepare_checked_native(owner,verified.program,root);
                link_verified_import(owner,owner.native,root,root);
                check_verified_import_chain(owner,owner,owner.native,root,root);
                return owner.native(target,root,{});
            });
        }
        require_prepared_peers();
        return result;
    };
    return replay(replay,plan_->entry);
}
}

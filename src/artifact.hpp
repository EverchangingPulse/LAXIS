#pragma once
#include "managed-code.hpp"
#ifdef LAXIS_PORT_AOT
#include "native-studio-chat-command.hpp"
#include "native-studio-git-dispatch.hpp"
#endif
#include <algorithm>
#include <array>
#include <span>
#include <string_view>

namespace laxis::native {
struct MethodInitializer {
    lisp::List parameters, specializers;
};
struct ModuleInitializer {
    std::string binding;
    lisp::Value name, slots;
    bool wiki_tables=false;
    bool template_macro=false;
    // Derived from the validated source; not a new on-disk field.
    std::vector<std::pair<std::string,unsigned>> phase_helpers{};
    bool native_transformer=false;
    bool native_value_factory=false;
    std::string native_factory_operation{};
    std::optional<lisp::Value> literal_binding{};
    std::optional<lisp::Value> class_parent{};
    std::optional<unsigned> generic_arity{};
    std::optional<MethodInitializer> method{};
};
struct VerifiedPairArtifact {
    lisp::Value source;
    PairProgram program;
    std::optional<ModuleInitializer> initializer{};
};
namespace artifact {
using Bytes=std::vector<std::uint8_t>;
inline constexpr std::string_view magic="LAXCX1\r\n";
inline constexpr std::string_view expression_magic="LAXCE1\r\n";
inline constexpr std::string_view module_magic="LAXCM1\r\n";
// Mixed native modules add an explicit, typed initializer record. The original
// named-only format and machine words remain unmodified.
inline constexpr std::string_view mixed_module_magic="LAXCI1\r\n";
enum class Record : std::uint32_t { Definition, LiteralClass, EmptyWikiTables, TemplateMacro, NativeTemplateMacro, NativeClosureFactory, LiteralBinding, InheritedClass, Generic, NativeMethod };
// Bound record bookkeeping independently of the unchanged source/byte limits.
inline constexpr std::size_t module_limit=128;
inline constexpr std::size_t module_byte_limit=1024*1024;
inline constexpr std::size_t source_limit=64*1024;
inline constexpr std::size_t word_limit=128*1024;
inline constexpr std::array<std::string_view,3> named_declaration_prefixes{
    "meta-derive-","meta-attribute-","meta-typed-"
};
inline void put_u32(Bytes& dest,std::uint32_t val) {
    for(unsigned shift=0;shift<32;shift+=8)dest.push_back(static_cast<std::uint8_t>(val>>shift));
}
inline std::uint32_t take_u32(std::span<const std::uint8_t>& bytes) {
    if(bytes.size()<4)throw lisp::Error("truncated native artifact");
    std::uint32_t val=0;
    for(unsigned i=0;i<4;++i)val|=std::uint32_t(bytes[i])<<(8*i);
    bytes=bytes.subspan(4);
    return val;
}
// A module registers these bounded syntax declarations without running a
// Lisp expression at native load. Explicit eval runs only in the macro phase.
inline bool syntax_rules_data(const lisp::Value& value) {
    using namespace lisp;
    if (!is_list(value) || has_lexical_context(value)) return false;
    const auto rules=list(value);
    return !rules.empty() && rules.size()<=32 &&
        std::all_of(rules.begin(),rules.end(),[](const auto& rule) {
            if (!is_list(rule)) return false;
            const auto parts=list(rule);
            return parts.size()==2 || parts.size()==3;
        });
}
inline std::optional<ModuleInitializer> template_transformer(const lisp::List& declaration) {
    using namespace lisp;
    const bool setter=declaration.size()==4 && declaration[0]==Value(Symbol{"defsetter"});
    if (declaration.size()!=4 || (!setter && declaration[0]!=Value(Symbol{"defmacro"})) ||
        !std::holds_alternative<Symbol>(declaration[1].data) || !is_list(declaration[2]) ||
        !std::holds_alternative<Pair>(declaration[3].data) || !is_list(declaration[3])) return {};
    const auto& id=std::get<Symbol>(declaration[1].data);
    if (id.lexical_context || id.name().empty() || id.name().size()>256) return {};
    const auto params=list(declaration[2]);
    if (params.size()>8) return {};
    std::vector<std::string> names;
    std::optional<std::string> rest;
    for (std::size_t n=0;n<params.size();++n) {
        const auto* name=std::get_if<Symbol>(&params[n].data);
        if (!name || name->lexical_context || name->name().empty()) return {};
        if (name->name()=="&body" || name->name()=="&rest") {
            if (n+2!=params.size()) return {};
            name=std::get_if<Symbol>(&params[++n].data);
            if (!name || name->lexical_context || name->name().empty() || name->name().starts_with("&") ||
                std::find(names.begin(),names.end(),name->name())!=names.end()) return {};
            rest=name->name();
            break;
        }
        if (name->name().starts_with("&") || std::find(names.begin(),names.end(),name->name())!=names.end()) return {};
        names.push_back(name->name());
    }
    const auto parameter=[&](const Value& value) {
        const auto* arg=std::get_if<Symbol>(&value.data);
        return arg && !arg->lexical_context && ((rest && arg->name()==*rest) ||
            std::find(names.begin(),names.end(),arg->name())!=names.end());
    };
    const auto body=list(declaration[3]);
    ModuleInitializer macro{setter ? "%setter:"+id.name() : id.name(),Nil{},Nil{},false,true};
    if (!setter && !rest && names.size()==1 && body.size()==2 &&
        body[0]==Value(Symbol{"hygienic-quote"}) && is_list(body[1])) {
        const auto call=list(body[1]);
        if (call.size()==2 && (call[0]==Value(Symbol{"make-promise"}) ||
                              call[0]==Value(Symbol{"%make-forward-promise"})) &&
            !parameter(call[0]) && !parameter(Symbol{"fn"}) && !parameter(body[0]) &&
            is_list(call[1])) {
            const auto closure=list(call[1]);
            if (closure==List{Symbol{"fn"},Nil{},List{Symbol{"unquote"},Symbol{names.front()}}})
                return macro;
        }
    }
    if (!setter && !rest && names.empty() && body.size()==2 && body[0]==Value(Symbol{"quote"}) &&
        !has_lexical_context(body[1])) return macro;
    if (setter) {
        if (names.size()!=3 || rest || parameter(Symbol{"set-slot"})) return {};
        List expansion{Symbol{"set-slot"}};
        for (const auto& name:names) expansion.emplace_back(List{Symbol{"unquote"},Symbol{name}});
        return body==List{Symbol{"quasiquote"},Value(std::move(expansion))}
            ? std::optional<ModuleInitializer>(macro) : std::nullopt;
    }
    const auto phase_helper=[&](const List& call,std::string_view helper,unsigned arity) {
        if (call.size()!=arity+1 || !std::holds_alternative<Symbol>(call[0].data)) return false;
        const auto& op=std::get<Symbol>(call[0].data);
        if (op.lexical_context || op.name()!=helper || parameter(call[0]) ||
            !std::all_of(call.begin()+1,call.end(),parameter)) return false;
        macro.phase_helpers.emplace_back(helper,arity);
        return true;
    };
    if (rest && names.empty() && body.size()==3 && body[0]==Value(Symbol{"meta-syntax-choose"}) &&
        !parameter(body[0]) && body[1]==Value(Symbol{*rest}) && is_list(body[2])) {
        const auto quoted=list(body[2]);
        if (quoted.size()==2 && quoted[0]==Value(Symbol{"quote"}) && syntax_rules_data(quoted[1])) {
            macro.phase_helpers.emplace_back("meta-syntax-choose",2);
            return macro;
        }
    }
    if (phase_helper(body,"meta-specialize",3)) return macro;
    if (body.size()==4 && body[0]==Value(Symbol{"reduce"}) && body[1]==Value(Symbol{"meta-apply-attribute"}) &&
        !parameter(body[0]) && !parameter(body[1]) && parameter(body[2]) && parameter(body[3])) {
        macro.phase_helpers.emplace_back("meta-apply-attribute",2);
        return macro;
    }
    const auto native_coroutine_phase=[&] {
        if (setter || names.size()!=2 || !rest) return false;
        const auto unquote=[](const Value& expr) { return Value(List{Symbol{"unquote"},expr}); };
        const auto quasi=list(declaration[3]);
        if (quasi.size()!=2 || quasi[0]!=Value(Symbol{"quasiquote"}) || !is_list(quasi[1])) return false;
        const auto code=list(quasi[1]);
        if (code.size()!=4 || code[0]!=Value(Symbol{"defn"}) || code[1]!=unquote(Symbol{names[0]}) ||
            code[2]!=unquote(Symbol{names[1]}) || !is_list(code[3])) return false;
        const auto entry=list(code[3]);
        if (entry.size()!=2 || entry[0]!=Value(Symbol{"meta-coroutine-driver"}) || !is_list(entry[1])) return false;
        const auto fn=list(entry[1]);
        if (fn.size()!=3 || fn[0]!=Value(Symbol{"fn"}) || fn[1]!=Value(Nil{}) || !is_list(fn[2])) return false;
        const auto hole=list(fn[2]);
        if (hole.size()!=2 || hole[0]!=Value(Symbol{"unquote"}) || !is_list(hole[1])) return false;
        const auto step=list(hole[1]);
        if (step.size()!=3 || step[0]!=Value(Symbol{"meta-coroutine-sequence"}) ||
            parameter(step[0]) || step[1]!=Value(Symbol{*rest}) || !is_list(step[2])) return false;
        const auto callback=list(step[2]);
        if (callback.size()!=3 || callback[0]!=Value(Symbol{"fn"}) ||
            parameter(callback[0]) || !is_list(callback[1])) return false;
        const auto args=list(callback[1]);
        return args.size()==1 && std::holds_alternative<Symbol>(args[0].data) &&
            callback[2]==Value(List{Symbol{"quasiquote"},List{Symbol{"list"},
                List{Symbol{"quote"},Symbol{"done"}},unquote(args[0]),Nil{}}});
    };
    if (native_coroutine_phase()) {
        macro.phase_helpers.emplace_back("meta-coroutine-sequence",2);
        macro.native_transformer=true;
        return macro;
    }
    const auto phase_eval=[&](const Value& expression) {
        if (!std::holds_alternative<Pair>(expression.data) || !is_list(expression)) return false;
        const auto call=list(expression);
        return call.size()==2 && call[0]==Value(Symbol{"eval"}) && parameter(call[1]);
    };
    if (body.size()==4 && body[0]==Value(Symbol{"if"}) &&
        phase_eval(body[1]) && parameter(body[2]) && parameter(body[3]))
        return ModuleInitializer{id.name(),Nil{},Nil{},false,true};
    if (!body.empty() && body[0]==Value(Symbol{"list"}) && body.size()<=9) {
        const auto operand=[&](const Value& value) {
            if (std::holds_alternative<Symbol>(value.data)) return parameter(value);
            if (!std::holds_alternative<Pair>(value.data) || !is_list(value)) return false;
            const auto quoted=list(value);
            return quoted.size()==2 && quoted[0]==Value(Symbol{"quote"});
        };
        if (std::all_of(body.begin()+1,body.end(),operand))
            return ModuleInitializer{id.name(),Nil{},Nil{},false,true};
        return {};
    }
    auto form_body=body;
    std::vector<Symbol> fresh;
    if (body.size()==3 && body[0]==Value(Symbol{"let"})) {
        if (!is_list(body[1]) || !std::holds_alternative<Pair>(body[2].data) ||
            !is_list(body[2]) || parameter(body[0]) || parameter(Symbol{"gensym"})) return {};
        const auto bindings=list(body[1]);
        if (bindings.empty() || bindings.size()>8) return {};
        for (const auto& entry:bindings) {
            if (!is_list(entry)) return {};
            const auto binding=list(entry);
            if (binding.size()!=2 || !is_list(binding[1]) ||
                list(binding[1])!=List{Value(Symbol{"gensym"})}) return {};
            const auto* name=std::get_if<Symbol>(&binding[0].data);
            if (!name || name->lexical_context || name->name().empty() ||
                name->name().starts_with("&") || parameter(binding[0]) ||
                std::find(fresh.begin(),fresh.end(),*name)!=fresh.end()) return {};
            fresh.push_back(*name);
        }
        form_body=list(body[2]);
    }
    if (form_body.size()!=2 || form_body[0]!=Value(Symbol{"quasiquote"})) return {};
    const auto local_macro_bindings=[&](const List& projection) {
        if (projection.size()!=3 || projection[0]!=Value(Symbol{"map"}) ||
            parameter(projection[0]) || !parameter(projection[2]) || !is_list(projection[1])) return false;
        const auto fn=list(projection[1]);
        if (fn.size()!=3 || fn[0]!=Value(Symbol{"fn"}) || parameter(fn[0]) || !is_list(fn[1])) return false;
        const auto args=list(fn[1]);
        if (args.size()!=1) return false;
        const auto* binding=std::get_if<Symbol>(&args.front().data);
        if (!binding || binding->lexical_context || binding->name().empty() || binding->name().starts_with("&"))
            return false;
        for (const auto* op:{"list","car","cons","quote","cdr"})
            if (*binding==Symbol{op} || parameter(Symbol{op})) return false;
        // A phase-only map that converts binding declarations to local
        // macro values. The quoted macro tag is syntax, not an operator.
        return fn[2]==Value(List{Symbol{"list"},List{Symbol{"car"},*binding},
            List{Symbol{"cons"},List{Symbol{"quote"},Symbol{"macro"}},List{Symbol{"cdr"},*binding}}});
    };
    const auto prefixed_phase_name=[&](const List& projection) {
        if (projection.size()!=2 || projection[0]!=Value(Symbol{"read"}) ||
            parameter(projection[0]) || !is_list(projection[1])) return false;
        const auto text=list(projection[1]);
        if (text.size()!=3 || text[0]!=Value(Symbol{"text+"}) || parameter(text[0]) ||
            !parameter(text[2])) return false;
        const auto* prefix=std::get_if<Text>(&text[1].data);
        return prefix && std::find(named_declaration_prefixes.begin(),named_declaration_prefixes.end(),
            *prefix->storage)!=named_declaration_prefixes.end();
    };
    const auto phase_derivations=[&](const List& projection) {
        if (projection.size()!=3 || projection[0]!=Value(Symbol{"map"}) ||
            parameter(projection[0]) || !parameter(projection[2]) || !is_list(projection[1])) return false;
        const auto fn=list(projection[1]);
        if (fn.size()!=3 || fn[0]!=Value(Symbol{"fn"}) || parameter(fn[0]) ||
            !is_list(fn[1]) || !is_list(fn[2])) return false;
        const auto args=list(fn[1]), call=list(fn[2]);
        if (args.size()!=1 || call.size()!=3 || call[0]!=Value(Symbol{"meta-apply-derive"}) ||
            parameter(call[0]) || !parameter(call[1]) || call[1]==args[0] || call[2]!=args[0]) return false;
        const auto* binding=std::get_if<Symbol>(&args[0].data);
        if (!binding || binding->lexical_context || binding->name().empty() ||
            binding->name().starts_with("&") || args[0]==call[0]) return false;
        macro.phase_helpers.emplace_back("meta-apply-derive",2);
        return true;
    };
    const auto valid=[&](auto&& walk,const Value& fragment,unsigned depth) -> bool {
        if (depth>=48) return false;
        if (const auto* atom=std::get_if<Symbol>(&fragment.data)) return !atom->lexical_context;
        if (!std::holds_alternative<Pair>(fragment.data)) return true;
        if (!is_list(fragment)) return false;
        const auto form=list(fragment);
        // An explicitly evaluated value may be inserted as quoted data.
        // Match the quote boundary rather than allowing arbitrary computed
        // unquotes through the template validator.
        if (form.size()==2 && form.front()==Value(Symbol{"quote"}) &&
            std::holds_alternative<Pair>(form[1].data) && is_list(form[1])) {
            const auto hole=list(form[1]);
            if (hole.size()==2 && hole[0]==Value(Symbol{"unquote"}) && phase_eval(hole[1]))
                return true;
        }
        if (form.front()==Value(Symbol{"unquote"})) {
            if (form.size()!=2) return false;
            if (parameter(form[1])) return true;
            if (const auto* id=std::get_if<Symbol>(&form[1].data);
                id && std::find(fresh.begin(),fresh.end(),*id)!=fresh.end()) return true;
            if (!std::holds_alternative<Pair>(form[1].data) || !is_list(form[1])) return false;
            const auto projection=list(form[1]);
            if (phase_helper(projection,"meta-schema-class",2) ||
                local_macro_bindings(projection) || prefixed_phase_name(projection)) return true;
            if (rest && projection.size()==4 && projection[0]==Value(Symbol{"control-sequence"}) &&
                !parameter(projection[0]) && projection[1]==Value(Symbol{*rest}) &&
                projection[2]==Value(List{Symbol{"quote"},List{Symbol{"fn"},List{Symbol{"value"}},Symbol{"value"}}})) {
                const auto* context=std::get_if<Symbol>(&projection[3].data);
                if (context && std::find(fresh.begin(),fresh.end(),*context)!=fresh.end()) {
                    macro.phase_helpers.emplace_back("control-sequence",3);
                    return true;
                }
            }
            if (projection.size()==2 && (projection[0]==Value(Symbol{"car"}) || projection[0]==Value(Symbol{"cdr"})))
                return parameter(projection[1]);
            if (projection.size()!=3 || projection[0]!=Value(Symbol{"at"}) || !parameter(projection[1])) return false;
            const auto* index=std::get_if<std::int64_t>(&projection[2].data);
            return index && *index>=0;
        }
        if (form.front()==Value(Symbol{"unquote-splicing"})) {
            if (!depth || form.size()!=2) return false;
            // Splicing a local syntax argument reads data; it does not
            // execute forms contained in that argument.
            if (parameter(form[1])) return true;
            return std::holds_alternative<Pair>(form[1].data) && is_list(form[1]) &&
                   (phase_helper(list(form[1]),"meta-schema-accessors",2) || phase_derivations(list(form[1])));
        }
        if (form.front()==Value(Symbol{"quasiquote"})) return false;
        return std::all_of(form.begin(),form.end(),[&](const auto& item) { return walk(walk,item,depth+1); });
    };
    if (!valid(valid,form_body[1],0)) return {};
    return macro;
}
// These initializers only create lexical cells and closures. None of their
// function bodies run while the containing artifact is being published.
inline bool closure_factory_initializer(const lisp::Value& source) {
    using namespace lisp;
    const auto inert_fn=[](const Value& expr) {
        if (!std::holds_alternative<Pair>(expr.data) || !is_list(expr)) return false;
        const auto fn=list(expr);
        return fn.size()>=3 && fn.size()<=34 && fn[0]==Value(Symbol{"fn"}) && is_list(fn[1]);
    };
    if (!std::holds_alternative<Pair>(source.data) || !is_list(source)) return false;
    const auto form=list(source);
    if (form.size()!=3 || form[0]!=Value(Symbol{"let"}) || !is_list(form[1]) || !inert_fn(form[2]))
        return false;
    const auto bindings=list(form[1]);
    return !bindings.empty() && bindings.size()<=8 && std::all_of(bindings.begin(),bindings.end(),[&](const auto& entry) {
        if (!is_list(entry)) return false;
        const auto binding=list(entry);
        return binding.size()==2 && std::holds_alternative<Symbol>(binding[0].data) &&
            (binding[1]==Value(Nil{}) || inert_fn(binding[1]));
    });
}
inline lisp::Value closure_factory_definition(const lisp::Value& source) {
    const auto form=lisp::list(source);
    return lisp::List{lisp::Symbol{"defn"},form[1],lisp::Nil{},form[2]};
}
inline std::optional<ModuleInitializer> module_initializer(const lisp::Value& source) {
    using namespace lisp;
    const auto named=[](const Value& value,std::string_view name) {
        const auto* id=std::get_if<Symbol>(&value.data);
        return id && !id->lexical_context && id->name()==name;
    };
    const auto plain=[](const Value& value) {
        const auto* id=std::get_if<Symbol>(&value.data);
        return id && !id->lexical_context && id->name().size()<=256;
    };
    const auto quoted=[&](const Value& value)->std::optional<Value> {
        if (!std::holds_alternative<Pair>(value.data) || !is_list(value)) return {};
        const auto xs=list(value);
        if (xs.size()!=2 || !named(xs[0],"quote")) return {};
        return xs[1];
    };
    if (!std::holds_alternative<Pair>(source.data) || !is_list(source)) return {};
    const auto def=list(source);
    if (auto transformer=template_transformer(def)) return transformer;
    if (def.size()==3 && named(def[0],"defgeneric") && plain(def[1]) && is_list(def[2])) {
        const auto params=list(def[2]);
        if (params.size()>8) return {};
        for (auto iter=params.begin();iter!=params.end();++iter)
            if (!plain(*iter) || symbol(*iter).starts_with('&') ||
                std::find(params.begin(),iter,*iter)!=iter) return {};
        ModuleInitializer result{symbol(def[1]),def[1],Nil{}};
        result.generic_arity=static_cast<unsigned>(params.size());
        return result;
    }
    if (def.size()>=4 && def.size()<=35 && named(def[0],"defmethod") && plain(def[1]) && is_list(def[2])) {
        const auto signature=list(def[2]);
        if (signature.empty() || signature.size()>8) return {};
        MethodInitializer method;
        for (const auto& param:signature) {
            if (plain(param)) {
                method.parameters.push_back(param);
                method.specializers.emplace_back(Nil{});
            } else if (is_list(param)) {
                const auto pair=list(param);
                if (pair.size()!=2 || !plain(pair[0]) || !plain(pair[1])) return {};
                method.parameters.push_back(pair[0]);
                method.specializers.push_back(pair[1]);
            } else return {};
            const auto param_name=symbol(method.parameters.back());
            if (param_name.starts_with('&') ||
                std::count(method.parameters.begin(),method.parameters.end(),method.parameters.back())!=1) return {};
        }
        ModuleInitializer result{symbol(def[1]),def[1],Nil{}};
        result.method=std::move(method);
        return result;
    }
    if (def.size()==4 && named(def[0],"defclass") && plain(def[1]) &&
        is_list(def[2]) && is_list(def[3])) {
        const auto parents=list(def[2]);
        const auto slots=list(def[3]);
        if (parents.size()>1 || (!parents.empty() && !plain(parents.front())) ||
            slots.size()>8 || !std::all_of(slots.begin(),slots.end(),plain))
            return {};
        ModuleInitializer result{symbol(def[1]),def[1],def[3]};
        if (!parents.empty()) result.class_parent=parents.front();
        return result;
    }
    if (def.size()==3 && named(def[0],"def") && plain(def[1]) && is_list(def[2])) {
        const auto call=list(def[2]);
        if (call.size()==2 && named(call[0],"generic")) {
            const auto* count=std::get_if<std::int64_t>(&call[1].data);
            if (!count || *count<0 || *count>8) return {};
            ModuleInitializer result{symbol(def[1]),def[1],Nil{}};
            result.generic_arity=static_cast<unsigned>(*count);
            return result;
        }
    }
    if (def.size()==3 && named(def[0],"def") && named(def[1],"%wiki-tables") &&
        std::holds_alternative<Nil>(def[2].data))
        return ModuleInitializer{"%wiki-tables",Nil{},Nil{},true};
    if (def.size()==3 && named(def[0],"def") && plain(def[1]) &&
        (std::holds_alternative<Nil>(def[2].data) || std::holds_alternative<bool>(def[2].data) ||
         std::holds_alternative<std::int64_t>(def[2].data) || std::holds_alternative<double>(def[2].data) ||
         std::holds_alternative<Text>(def[2].data))) {
        ModuleInitializer result{symbol(def[1]),Nil{},Nil{}};
        result.literal_binding=def[2];
        return result;
    }
    if (def.size()!=3 || !named(def[0],"def") || !plain(def[1]) ||
        !std::holds_alternative<Pair>(def[2].data) || !is_list(def[2])) return {};
    if (const auto atom=quoted(def[2]); atom &&
        (std::holds_alternative<Nil>(atom->data) || std::holds_alternative<bool>(atom->data) ||
         std::holds_alternative<std::int64_t>(atom->data))) {
        ModuleInitializer result{symbol(def[1]),Nil{},Nil{}};
        result.literal_binding=*atom;
        return result;
    }
    if (closure_factory_initializer(def[2])) {
        ModuleInitializer result{symbol(def[1]),Nil{},Nil{}};
        result.native_value_factory=true;
        return result;
    }
    const auto ctor=list(def[2]);
    if (ctor.size()==3 && (named(ctor[0],"meta-pass") || named(ctor[0],"meta-language")) &&
        quoted(ctor[1])==std::optional<Value>(def[1]) &&
        std::holds_alternative<Pair>(ctor[2].data) && is_list(ctor[2])) {
        const auto operand=list(ctor[2]);
        const bool pass=named(ctor[0],"meta-pass");
        if ((pass && operand.size()>=3 && operand.size()<=34 && named(operand[0],"fn") && is_list(operand[1])) ||
            (!pass && !operand.empty() && operand.size()<=9 && named(operand[0],"list") &&
             std::all_of(operand.begin()+1,operand.end(),plain))) {
            ModuleInitializer result{symbol(def[1]),Nil{},Nil{}};
            result.native_value_factory=true;
            result.native_factory_operation=symbol(ctor[0]);
            return result;
        }
    }
    if (ctor.size()==4 && named(ctor[0],"meta-rule") && quoted(ctor[1]) && quoted(ctor[2]) &&
        std::holds_alternative<Pair>(ctor[3].data) && is_list(ctor[3])) {
        const auto guard=list(ctor[3]);
        if (guard.size()>=3 && guard.size()<=34 && named(guard[0],"fn") && is_list(guard[1])) {
            ModuleInitializer result{symbol(def[1]),Nil{},Nil{}};
            result.native_value_factory=true;
            result.native_factory_operation="meta-rule";
            return result;
        }
    }
    if (ctor.size()!=4 || !named(ctor[0],"class") || !std::holds_alternative<Nil>(ctor[2].data))
        return {};
    auto name=quoted(ctor[1]), slots=quoted(ctor[3]);
    if (!name || !plain(*name) || !slots || !is_list(*slots)) return {};
    const auto members=list(*slots);
    if (members.size()>8 || !std::all_of(members.begin(),members.end(),plain)) return {};
    return ModuleInitializer{symbol(def[1]),std::move(*name),std::move(*slots)};
}
inline void require_named(const lisp::Value& source) {
    const auto forms=lisp::list(source);
    bool oversized=forms.size()>35;
#ifdef LAXIS_PORT_AOT
    if (oversized && forms.size()<=64 &&
        (source==original_studio_chat_command() || source==original_studio_git_admin_event() ||
         source==original_studio_git_command() || source==original_studio_ui_command() ||
         source==original_assistant_develop_budgeted())) oversized=false;
#endif
    if((forms.size()<4 || oversized) || !std::holds_alternative<lisp::Symbol>(forms[0].data) ||
       lisp::symbol(forms[0])!="defn" || !std::holds_alternative<lisp::Symbol>(forms[1].data))
        throw lisp::Error("native artifact requires a named definition");
}
}
inline artifact::Bytes encode_pair_machine_program(std::string_view source,const PairProgram& p,
                                                  std::string_view magic) {
    if(p.words.empty() || p.words.size()>artifact::word_limit)
        throw lisp::Error("native artifact instruction limit");
    artifact::Bytes out(magic.begin(),magic.end());
    artifact::put_u32(out,static_cast<std::uint32_t>(source.size()));
    artifact::put_u32(out,static_cast<std::uint32_t>(p.words.size()));
    artifact::put_u32(out,p.slots);
    artifact::put_u32(out,p.result_slot);
    artifact::put_u32(out,p.dependencies);
    out.insert(out.end(),source.begin(),source.end());
    for(const auto word:p.words)artifact::put_u32(out,word);
    return out;
}
inline artifact::Bytes encode_single_pair_artifact(std::string_view source,const lisp::Value& definition) {
    artifact::require_named(definition);
    return encode_pair_machine_program(source,compile_pair_program(definition),artifact::magic);
}
inline artifact::Bytes make_pair_artifact(std::string_view source) {
    if(source.empty() || source.size()>artifact::source_limit)throw lisp::Error("native source size limit");
    return encode_single_pair_artifact(source,lisp::read_one(std::string(source)));
}
// The compact compiler and the checked lexical compiler have distinct
// encodings. Some forms require ordinary lexical lowering; verify it in LAXAOT
// module records. Keep bootstrap and other artifact readers unchanged.
inline bool needs_ordered_scope(const lisp::Value& expression,unsigned depth=0) {
    using namespace lisp;
    if (depth>=24 || !std::holds_alternative<Pair>(expression.data) || !is_list(expression)) return false;
    const auto parts=list(expression);
    if (parts.empty() || parts.front()==Value(Symbol{"quote"})) return false;
    if (parts.front()==Value(Symbol{"for/list"}) || parts.front()==Value(Symbol{"host-read"}) ||
        parts.front()==Value(Symbol{"host-write"}) || parts.front()==Value(Symbol{"choose-action"}) ||
#ifdef LAXIS_PORT_AOT
        (parts.front()==Value(Symbol{"agent-trim"}) && parts.size()==4) ||
        parts.front()==Value(Symbol{"error"}) ||
        parts.front()==Value(Symbol{"device-capabilities"}) ||
        parts.front()==Value(Symbol{"device-call"}) ||
        parts.front()==Value(Symbol{"device-capability-status"}) ||
        parts.front()==Value(Symbol{"device-sensor"}) ||
        parts.front()==Value(Symbol{"device-orientation"}) ||
#endif
        parts.front()==Value(Symbol{"do"}) ||
        parts.front()==Value(Symbol{"set"})) return true;
    if (parts.front()==Value(Symbol{"let"}) && parts.size()>3) return true;
    return std::any_of(parts.begin(),parts.end(),[&](const auto& part) {return needs_ordered_scope(part,depth+1);});
}
#ifdef LAXIS_PORT_AOT
// Compatibility: existing artifacts retain their original verified lowering.
// Named literal text joins may alternatively use the checked lexical frame.
inline bool allows_ordered_named_text_join(const lisp::List& forms) {
    using namespace lisp;
    if (forms.size()!=4 || !is_list(forms[2]) ||
        !std::holds_alternative<Pair>(forms[3].data) || !is_list(forms[3])) return false;
    const auto params=list(forms[2]), body=list(forms[3]);
    return params.size()<=8 && body.size()<=9 && body.front()==Value(Symbol{"text+"}) &&
        std::all_of(params.begin(),params.end(),[](const auto& v) { return std::holds_alternative<Symbol>(v.data); }) &&
        std::all_of(body.begin()+1,body.end(),[&](const auto& operand) {
            return std::holds_alternative<Text>(operand.data) ||
                std::find(params.begin(),params.end(),operand)!=params.end();
        });
}
#endif
inline VerifiedPairArtifact verify_pair_machine_program(std::span<const std::uint8_t> bytes,
                                                         std::string_view magic,bool expression,
                                                         std::string_view source_name="<input>",
                                                         bool allow_ordered_let=false,
                                                         bool require_ordinary_peer=false) {
    if (bytes.size()<magic.size() || !std::equal(magic.begin(),magic.end(),bytes.begin()))
        throw lisp::Error("invalid native artifact format");
    bytes=bytes.subspan(magic.size());
    const auto source_size=artifact::take_u32(bytes);
    const auto word_count=artifact::take_u32(bytes);
    const auto slots=artifact::take_u32(bytes);
    const auto result_slot=artifact::take_u32(bytes);
    const auto deps=artifact::take_u32(bytes);
    if (!source_size || source_size>artifact::source_limit || !word_count ||
        word_count>artifact::word_limit || bytes.size()!=source_size+4*std::size_t(word_count))
        throw lisp::Error("invalid native artifact length");
    const std::string_view source_text(reinterpret_cast<const char*>(bytes.data()),source_size);
    // Verify against the same source label used by the emitter. Some phase
    // payloads include spans, so relabeling before re-emission changes bytes.
    auto source=lisp::read_one(std::string(source_text));
    bytes=bytes.subspan(source_size);
    // Data read from outside the runtime never becomes executable. Re-emit
    // using the trusted compiler, verify the artifact, and activate fresh code.
    const auto compile_expected=[&] {
        if (expression) {
            auto compiled=compile_closed_pair_expression(source);
            if (!compiled) throw lisp::Error("unsupported closed native expression");
            return std::move(*compiled);
        }
        artifact::require_named(source);
        return compile_pair_program(source);
    };
    const auto metadata_matches=[&](const PairProgram& p) {
        return p.words.size()==word_count && p.slots==slots && p.result_slot==result_slot && p.dependencies==deps;
    };
    const auto bytes_match=[&](const PairProgram& p) {
        auto remaining=bytes;
        return std::all_of(p.words.begin(),p.words.end(),[&](auto word) {
            return artifact::take_u32(remaining)==word;
        });
    };
    const auto verify=[&](const PairProgram& p) {
        if (!metadata_matches(p)) throw lisp::Error("native artifact metadata does not match code");
        if (!bytes_match(p)) throw lisp::Error("native artifact bytes do not match source");
    };
    auto program=[&]() {
        if (require_ordinary_peer) {
            if (expression) throw lisp::Error("intra-unit peer artifact must define a function");
            artifact::require_named(source);
            auto expected=compile_ordinary_lexical_function(source);
            verify(expected);
            return expected;
        }
        try {
            auto expected=compile_expected();
            verify(expected);
            return expected;
        } catch (const lisp::Error&) {
            if (!allow_ordered_let || expression) throw;
            artifact::require_named(source);
            const auto forms=lisp::list(source);
            if (!std::any_of(forms.begin()+3,forms.end(),[](const auto& body){return needs_ordered_scope(body);})
#ifdef LAXIS_PORT_AOT
                && !allows_ordered_named_text_join(forms)
#endif
            ) throw;
            auto expected=compile_ordinary_lexical_function(source);
            verify(expected);
            return expected;
        }
    }();
    if (expression && source_name!="<input>" && !program.saved_phase_entry) {
        lisp::Reader diagnostic_reader(source_text,std::string(source_name));
        source=std::move(*diagnostic_reader.next()); // Validated above; only the span label changes.
    }
    return {std::move(source),std::move(program)};
}
inline VerifiedPairArtifact verify_pair_artifact(std::span<const std::uint8_t> bytes) {
    return verify_pair_machine_program(bytes,artifact::magic,false);
}
inline VerifiedPairArtifact verify_pair_expression_artifact(std::span<const std::uint8_t> bytes,
                                                            std::string_view source_name="<input>") {
    return verify_pair_machine_program(bytes,artifact::expression_magic,true,source_name);
}
namespace artifact {
inline bool has_magic(std::span<const std::uint8_t> bytes,std::string_view expected) {
    return bytes.size()>=expected.size() && std::equal(expected.begin(),expected.end(),bytes.begin());
}
struct ModuleItem {
    lisp::Value source;
    std::optional<ModuleInitializer> initializer;
    Record record() const noexcept {
        if (!initializer) return Record::Definition;
        if (initializer->literal_binding) return Record::LiteralBinding;
        if (initializer->class_parent) return Record::InheritedClass;
        if (initializer->generic_arity) return Record::Generic;
        if (initializer->method) return Record::NativeMethod;
        if (initializer->native_value_factory) return Record::NativeClosureFactory;
        if (initializer->template_macro)
            return initializer->native_transformer ? Record::NativeTemplateMacro : Record::TemplateMacro;
        return initializer->wiki_tables ? Record::EmptyWikiTables : Record::LiteralClass;
    }
};
// A persisted module is verified without running arbitrary compile-time code.
// Project this closed, reader-independent declaration template from the actual
// preceding source. Both the writer and verifier retain the original form spans.
inline std::optional<std::string_view> named_declaration_prefix(const lisp::Value& source) {
    using namespace lisp;
    const auto forms=list(source);
    if (forms.size()!=4 || forms[0]!=Value(Symbol{"defmacro"})) return {};
    const auto params=list(forms[2]);
    if (params.size()!=4 || (params[2]!=Value(Symbol{"&body"}) &&
                             params[2]!=Value(Symbol{"&rest"}))) return {};
    for (const auto prefix:named_declaration_prefixes)
        if (forms[3]==Value(List{Symbol{"quasiquote"},List{Symbol{"defn"},
            List{Symbol{"unquote"},List{Symbol{"read"},List{Symbol{"text+"},std::string(prefix),params[0]}}},
            List{Symbol{"unquote"},params[1]},List{Symbol{"unquote-splicing"},params[3]}}}))
            return prefix;
    return {};
}
inline lisp::Value project_named_declaration(const lisp::Value& call,
        std::string_view prefix,const lisp::Value& declaration) {
    using namespace lisp;
    const auto parts=list(call);
    if (parts.size()<4 || parts.size()>35 || !is_list(parts[2]))
        throw Error("invalid native declaration template arguments");
    const auto* name=std::get_if<Symbol>(&parts[1].data);
    // Closed reader subset: concatenating this identifier cannot invoke a
    // reader extension, produce another datum, or reference a lexical mark.
    if (!name || name->lexical_context || name->name().empty() || name->name().size()>128 ||
        !std::all_of(name->name().begin(),name->name().end(),[](unsigned char ch) {
            return (ch>='a' && ch<='z') || (ch>='0' && ch<='9') || ch=='-' || ch=='_' || ch=='?';
        })) throw Error("invalid native declaration template name");
    List projected{Symbol{"defn"},Symbol{std::string(prefix)+name->name()}};
    projected.insert(projected.end(),parts.begin()+2,parts.end());
    Value definition(std::move(projected));
    if (call.origin) {
        auto origin=*call.origin;
        origin.transformer=repr(parts[0]);
        origin.previous=call.origin;
        origin.definition=declaration.origin;
        definition.origin=std::make_shared<SourceOrigin>(std::move(origin));
    }
    return definition;
}
inline bool ui_container_template(const lisp::Value& source) {
    using namespace lisp;
    if (!std::holds_alternative<Pair>(source.data) || !is_list(source)) return false;
    const auto forms=list(source);
    if (forms.size()!=4 || forms[0]!=Value(Symbol{"defmacro"}) ||
        forms[1]!=Value(Symbol{"define-container"}) || !is_list(forms[2])) return false;
    const auto params=list(forms[2]);
    if (params.size()!=2 || !template_transformer(forms)) return false;
    return forms[3]==Value(List{Symbol{"quasiquote"},List{Symbol{"defn"},
        List{Symbol{"unquote"},params[0]},List{Symbol{"weight"},Symbol{"children"}},
        List{Symbol{"node"},List{Symbol{"unquote"},params[1]},Symbol{"weight"},
             std::string("panel"),std::string{},std::string{},std::string{},Symbol{"children"}}}});
}
inline lisp::Value project_ui_container(const lisp::Value& call,const lisp::Value& macro) {
    using namespace lisp;
    const auto parts=list(call);
    if (parts.size()!=3 || parts.front()!=Value(Symbol{"define-container"}) ||
        !std::holds_alternative<Text>(parts[2].data) || !ui_container_template(macro))
        throw Error("invalid compiled container declaration");
    const auto* name=std::get_if<Symbol>(&parts[1].data);
    if (!name || name->lexical_context || name->name().empty() || name->name().size()>128 ||
        name->name().starts_with('%') || name->name().starts_with('&'))
        throw Error("compiled container requires an ordinary name");
    const auto declaration=list(macro);
    auto definition=list(list(declaration[3])[1]);
    definition[1]=parts[1];
    auto body=list(definition[3]);
    body[1]=parts[2];
    definition[3]=std::move(body);
    Value projected=std::move(definition);
    if (call.origin) {
        auto origin=*call.origin;
        origin.transformer=repr(parts[0]);
        origin.previous=call.origin;
        origin.definition=macro.origin;
        projected.origin=std::make_shared<SourceOrigin>(std::move(origin));
    }
    return projected;
}
inline lisp::Value native_transformer_signature(const lisp::Value& source) {
    using namespace lisp;
    const auto declaration=list(source);
    auto parameters=list(declaration[2]);
    // The verified macro descriptor requires a single trailing rest binding.
    // The phase entry receives the already packed list as an ordinary value.
    parameters.erase(parameters.end()-2);
    return Value(std::move(parameters));
}
inline lisp::Value method_definition(const ModuleItem& item) {
    using namespace lisp;
    const auto source=list(item.source);
    List definition{Symbol{"defn"},source[1],item.initializer->method->parameters};
    definition.insert(definition.end(),source.begin()+3,source.end());
    Value prepared=std::move(definition);
    prepared.origin=item.source.origin;
    return prepared;
}
inline PairProgram module_program(const ModuleItem& item) {
    if (!item.initializer) return compile_pair_program(item.source);
    if (item.initializer->native_value_factory) return compile_pair_program(closure_factory_definition(item.source));
    if (item.initializer->method) return compile_pair_program(method_definition(item));
    if (!item.initializer->native_transformer) return {};
    const auto declaration=lisp::list(item.source);
    return compile_pair_program(lisp::List{lisp::Symbol{"defn"},declaration[1],
        native_transformer_signature(item.source),declaration[3]});
}
inline std::vector<ModuleItem> module_source(std::string_view source,std::string origin="<input>",
                                            std::optional<PairProgram>* expression=nullptr) {
    if(source.empty() || source.size()>source_limit) throw lisp::Error("native source size limit");
    lisp::Reader reader(source,std::move(origin));
    std::vector<ModuleItem> items;
    std::vector<std::string> names;
    std::unordered_map<std::string,std::pair<std::string_view,lisp::Value>> declaration_templates;
    std::optional<lisp::Value> container_template;
    bool code=false;
    unsigned class_initializers=0;
    while (auto definition=reader.next()) {
        if (expression && items.empty())
            if (auto compiled=compile_closed_pair_expression(*definition)) {
                if (reader.next()) throw lisp::Error("closed native entry requires exactly one expression");
                *expression=std::move(compiled);
                return {};
            }
        if (items.size()==module_limit) throw lisp::Error("native module definition limit");
        if (std::holds_alternative<lisp::Pair>(definition->data)) {
            const auto head=lisp::car(*definition);
            if (const auto* op=std::get_if<lisp::Symbol>(&head.data);op && !op->lexical_context)
                if (const auto template_form=declaration_templates.find(op->name());template_form!=declaration_templates.end()) {
                    for (const std::string_view dependency:{"read","text+","defn","quasiquote"})
                        if (std::find(names.begin(),names.end(),dependency)!=names.end())
                            throw lisp::Error("shadowed native declaration template dependency");
                    *definition=project_named_declaration(*definition,template_form->second.first,template_form->second.second);
                }
        }
        if (container_template && std::holds_alternative<lisp::Pair>(definition->data) &&
            lisp::car(*definition)==lisp::Value(lisp::Symbol{"define-container"})) {
            if (std::find(names.begin(),names.end(),"node")==names.end())
                throw lisp::Error("compiled container requires its preceding node function");
            *definition=project_ui_container(*definition,*container_template);
        }
        auto initializer=module_initializer(*definition);
        if (initializer) {
            // A native transformer has executable words just like a
            // native method or value factory. Literal templates do not.
            if (initializer->native_value_factory || initializer->method || initializer->native_transformer) code=true;
            else if (!initializer->wiki_tables && !initializer->template_macro &&
                     !initializer->literal_binding && !initializer->class_parent && !initializer->generic_arity &&
                     ++class_initializers>2)
                throw lisp::Error("native module permits at most two literal class initializers");
        } else {
            require_named(*definition);
            code=true;
        }
        auto name=initializer ? initializer->binding : lisp::symbol(lisp::car(lisp::cdr(*definition)));
        if ((!initializer || !initializer->method) && std::find(names.begin(),names.end(),name)!=names.end())
            throw lisp::Error("native module requires distinct definition names");
        if (initializer && initializer->template_macro) {
            if (ui_container_template(*definition)) container_template=*definition;
            if (auto prefix=named_declaration_prefix(*definition))
                declaration_templates.emplace(name,std::pair{*prefix,*definition});
        }
        if (!initializer || !initializer->method) names.push_back(std::move(name));
        items.push_back({std::move(*definition),std::move(initializer)});
    }
    if (items.empty()) throw lisp::Error("expected expression");
    if (!code) throw lisp::Error("native module requires executable code");
    std::vector<std::string_view> templates;
    for (const auto& item:items)
        if (item.initializer && item.initializer->template_macro) templates.emplace_back(item.initializer->binding);
    if (!templates.empty()) {
        const auto check=[&](auto&& walk,const lisp::Value& form) -> void {
            if (!std::holds_alternative<lisp::Pair>(form.data)) return;
            const auto& pair=std::get<lisp::Pair>(form.data);
            if (const auto* id=std::get_if<lisp::Symbol>(&pair->head.data);
                id && std::find(templates.begin(),templates.end(),id->name())!=templates.end())
                throw lisp::Error("native executable source requires template expansion before code generation");
            walk(walk,pair->head);
            // Visit actual operands, not an artificial call with the first
            // operand as operator.
            const lisp::Value* tail=&pair->tail;
            while (const auto* next=std::get_if<lisp::Pair>(&tail->data)) {
                walk(walk,(*next)->head);
                tail=&(*next)->tail;
            }
        };
        for (const auto& item:items) if (!item.initializer || item.initializer->method) {
            const auto definition=lisp::list(item.source);
            for (std::size_t n=3;n<definition.size();++n) check(check,definition[n]);
        }
    }
    return items;
}
}
// This envelope is still a .lxc native artifact, not a bytecode or source-only cache.
// A single named definition retains exactly the existing serialized representation.
inline artifact::Bytes make_pair_file_artifact(std::string_view source) {
    using namespace artifact;
    std::optional<PairProgram> expression;
    auto definitions=module_source(source,"<input>",&expression);
    if (expression) return encode_pair_machine_program(source,*expression,expression_magic);
    if (definitions.size()==1 && !definitions.front().initializer)
        return encode_single_pair_artifact(source,definitions.front().source);
    const auto mixed=std::any_of(definitions.begin(),definitions.end(),[](const auto& item) { return item.initializer.has_value(); });
    const auto magic=mixed ? mixed_module_magic : module_magic;
    Bytes out(magic.begin(),magic.end());
    put_u32(out,static_cast<std::uint32_t>(source.size()));
    put_u32(out,static_cast<std::uint32_t>(definitions.size()));
    out.insert(out.end(),source.begin(),source.end());
    for (const auto& definition:definitions) {
        if (mixed) {
            if (out.size()+4>module_byte_limit) throw lisp::Error("native module artifact size limit");
            put_u32(out,static_cast<std::uint32_t>(definition.record()));
        }
        if (definition.initializer && !definition.initializer->native_transformer &&
            !definition.initializer->native_value_factory && !definition.initializer->method) continue;
        const auto program=module_program(definition);
        if (program.words.empty() || program.words.size()>word_limit)
            throw lisp::Error("native artifact instruction limit");
        if (16+4*program.words.size()>module_byte_limit-out.size())
            throw lisp::Error("native module artifact size limit");
        put_u32(out,static_cast<std::uint32_t>(program.words.size()));
        put_u32(out,program.slots);
        put_u32(out,program.result_slot);
        put_u32(out,program.dependencies);
        for (auto word:program.words) put_u32(out,word);
    }
    return out;
}
inline std::vector<VerifiedPairArtifact> verify_pair_file_artifact(std::span<const std::uint8_t> bytes) {
    using namespace artifact;
    const auto mixed=has_magic(bytes,mixed_module_magic);
    if (!mixed && !has_magic(bytes,module_magic)) {
        std::vector<VerifiedPairArtifact> single;
        single.push_back(verify_pair_artifact(bytes));
        return single;
    }
    if (bytes.size()>module_byte_limit) throw lisp::Error("native module artifact size limit");
    bytes=bytes.subspan(mixed ? mixed_module_magic.size() : module_magic.size());
    const auto source_size=take_u32(bytes);
    const auto count=take_u32(bytes);
    if (!source_size || source_size>source_limit || source_size>bytes.size() || count<(mixed ? 1u : 2u) || count>module_limit)
        throw lisp::Error("invalid native module metadata");
    // Parse the complete source once, so all members keep their original relative source spans.
    const std::string_view source(reinterpret_cast<const char*>(bytes.data()),source_size);
    auto definitions=module_source(source);
    if (definitions.size()!=count) throw lisp::Error("invalid native module definition count");
    if (mixed!=std::any_of(definitions.begin(),definitions.end(),[](const auto& item) { return item.initializer.has_value(); }))
        throw lisp::Error("invalid native module initializer format");
    bytes=bytes.subspan(source_size);
    std::vector<VerifiedPairArtifact> verified;
    verified.reserve(count);
    for (auto& definition:definitions) {
        if (mixed) {
            const auto tag=take_u32(bytes);
            if (tag!=static_cast<std::uint32_t>(definition.record()))
                throw lisp::Error("native module record does not match source");
        }
        if (definition.initializer && !definition.initializer->native_transformer &&
            !definition.initializer->native_value_factory && !definition.initializer->method) {
            verified.push_back({std::move(definition.source),{},std::move(definition.initializer)});
            continue;
        }
        const auto words=take_u32(bytes), slots=take_u32(bytes);
        const auto result=take_u32(bytes), dependencies=take_u32(bytes);
        if (!words || words>word_limit || 4*std::size_t(words)>bytes.size())
            throw lisp::Error("invalid native module program length");
        auto program=module_program(definition);
        if (program.words.size()!=words || program.slots!=slots ||
            program.result_slot!=result || program.dependencies!=dependencies)
            throw lisp::Error("native module metadata does not match code");
        for (auto word:program.words)
            if (take_u32(bytes)!=word) throw lisp::Error("native module bytes do not match source");
        verified.push_back({std::move(definition.source),std::move(program),std::move(definition.initializer)});
    }
    if (!bytes.empty()) throw lisp::Error("invalid native module trailing bytes");
    return verified;
}
}

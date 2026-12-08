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
                const auto* context=std::get_if<Symbol>(&proj
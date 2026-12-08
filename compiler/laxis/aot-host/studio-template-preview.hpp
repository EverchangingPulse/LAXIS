#pragma once
#include "studio-plain-forms.hpp"
#include "native-pair-trace.hpp"
#include "port-files.hpp"
#include <sstream>

#include <unordered_map>
#include <unordered_set>

namespace laxis::aot::detail {
struct StudioTemplatePreview {
    lisp::Value tuple;
    lisp::List expanded;
};

namespace studio_template_preview {
using namespace lisp;
using Names=std::unordered_set<std::string>;

[[noreturn]] inline void refuse() {
    throw Error("Unsupported independent Studio prelude form");
}
inline List fields(const Value& form) {
    if (!is_list(form)) refuse();
    return list(form);
}
inline std::string name(const Value& value) {
    const auto* id=std::get_if<Symbol>(&value.data);
    if (!id || id->lexical_context) refuse();
    return std::string(id->name());
}
inline bool headed(const Value& form,std::string_view expected) {
    if (!std::holds_alternative<Pair>(form.data)) return false;
    const auto head=car(form);
    const auto* id=std::get_if<Symbol>(&head.data);
    return id && !id->lexical_context && id->name()==expected;
}

inline List symbol_names(const Names& names) {
    List result;
    result.reserve(names.size());
    for (const auto& id:names) result.emplace_back(Symbol{id});
    return result;
}

class Phase {
    StudioPreviewPolicy policy_;
    std::unordered_map<std::string,Value> macros_;
    Names functions_;
    std::istringstream input_;
    std::ostringstream diagnostics_;
    Runtime runtime_{input_,diagnostics_};
    std::size_t budget_=4096;

    Value transform(const Value& definition,const Value& call,const Names& lexical) {
        NativePairTraceAccess::LexicalScopes frames(runtime_);
        auto& scope=frames.push(&NativePairTraceAccess::top_level(runtime_));
        for (const auto& id:lexical) scope.define(id,Unit{});
        const auto request=Value(List{Symbol{"do"},definition,
            List{Symbol{"macroexpand-1"},List{Symbol{"quote"},call}}});
        // Existing verified-shape native template operation. The transformer
        // is installed only in a fresh scope and its body is never evaluated.
        return NativePairTraceAccess::expand_local_macro(runtime_,scope,request);
    }

    Value expression(const Value& form,const Names& lexical,unsigned depth) {
        if (depth>64 || budget_==0) refuse();
        --budget_;
        if (std::holds_alternative<Symbol>(form.data)) {
            if (!truth(policy_.decide(StudioPreviewQuery::Lexical,List{form,symbol_names(lexical)}))) refuse();
            return form;
        }
        if (!std::holds_alternative<Pair>(form.data) || headed(form,"quote")) {
            if (!studio_plain_preview::allowed(form,budget_,depth)) refuse();
            return form;
        }
        auto form_fields=fields(form);
        List macro_names;
        macro_names.reserve(macros_.size());
        for (const auto& item:macros_) macro_names.emplace_back(Symbol{item.first});
        const auto mode=policy_.decide(StudioPreviewQuery::Call,List{form_fields[0],
            std::int64_t(form_fields.size()-1),symbol_names(lexical),symbol_names(functions_),std::move(macro_names)});
        if (mode==Value(Symbol{":template"}))
            return expression(transform(macros_.at(name(form_fields[0])),form,lexical),lexical,depth+1);
        if (mode!=Value(Symbol{":ordinary"})) refuse();
        for (auto it=form_fields.begin()+1;it!=form_fields.end();++it)
            *it=expression(*it,lexical,depth+1);
        if (macros_.empty()) return form; // The stock phase walker is not yet active.
        Value rebuilt(std::move(form_fields));
        rebuilt.origin=form.origin;
        return rebuilt;
    }
public:
    void register_template(const Value& form) {
        const auto admitted=policy_.decide(StudioPreviewQuery::Template,form);
        if (std::holds_alternative<Nil>(admitted.data)) refuse();
        const auto id=name(admitted);
        if (functions_.contains(id) || macros_.contains(id)) refuse();
        macros_.emplace(id,form);
    }

    Value definition(const Value& form) {
        const auto admitted=policy_.decide(StudioPreviewQuery::Definition,form);
        if (std::holds_alternative<Nil>(admitted.data)) refuse();
        auto parts=fields(form);
        const auto id=name(parts[1]);
        if (macros_.contains(id) || functions_.contains(id)) refuse();
        Names scope;
        for (const auto& binding:fields(admitted)) scope.insert(name(binding));
        parts[4]=expression(parts[4],scope,0);
        functions_.insert(id);
        if (macros_.empty()) return form;
        Value rebuilt(std::move(parts));
        rebuilt.origin=form.origin;
        return rebuilt;
    }

    Value ordinary(const Value& form,bool emit) {
        // Stock pretends an ordinary prelude initializer does not run. In
        // this bounded subset only the known inert error-expression shape
        // can be skipped, and never an arbitrary declaration or phase call.
        if (!emit && headed(form,"error")) {
            const auto parts=fields(form);
            if (parts.size()==2 && std::holds_alternative<Text>(parts[1].data)) return form;
            refuse();
        }
        if (headed(form,"defn")) return definition(form);
        return expression(form,{},0);
    }
};
}

inline StudioTemplatePreview preview_studio_templates(const lisp::Value& input) {
    using namespace studio_template_preview;
    try {
        std::vector<std::pair<std::string,std::string_view>> sources;
        if (const auto* text=std::get_if<Text>(&input.data))
            sources.emplace_back("source",*text->storage);
        else for (const auto& row:fields(input)) {
            const auto parts=fields(row);
            if (parts.size()!=2) throw Error("incorrect host argument count");
            sources.emplace_back(studio_plain_preview::text(parts[0]),studio_plain_preview::text(parts[1]));
        }
        if (sources.empty()) throw Error("compiler source required");
        Phase phase;
        List text,expanded;
        std::size_t bytes=0,form_count=0;
        std::int64_t macros=0;
        for (const auto& [source,contents]:sources) {
            if (contents.size()>1024*1024 || bytes>4*1024*1024-contents.size()) throw Error("macro source too large");
            bytes+=contents.size();
            Reader reader(contents,source);
            while (true) {
                std::optional<Value> form;
                try { form=reader.next(); }
                catch (const Error& error) { throw Error(source+":"+std::to_string(reader.line())+": "+error.what()); }
                if (!form) break;
                if (++form_count>128) refuse();
                const bool emit=&contents==&sources.back().second;
                if (headed(*form,"defmacro")) {
                    phase.register_template(*form);
                    if (emit) ++macros;
                } else {
                    auto result=phase.ordinary(*form,emit);
                    if (emit) {
                        text.emplace_back(repr(result));
                        expanded.emplace_back(std::move(result));
                    }
                }
            }
        }
        return {Value(List{true,std::move(text),macros}),std::move(expanded)};
    } catch (const std::exception& error) {
        return {Value(List{false,std::string(error.what())}),{}};
    }
}
}

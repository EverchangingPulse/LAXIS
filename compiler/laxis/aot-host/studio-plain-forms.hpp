#pragma once
#include "lisp.hpp"

namespace laxis::aot::detail {
namespace studio_plain_preview {
inline const std::string& text(const lisp::Value& value) {
    const auto* string=std::get_if<lisp::Text>(&value.data);
    if (!string) throw lisp::Error("expected text");
    return *string->storage;
}

inline bool allowed(const lisp::Value& value,std::size_t& budget,unsigned depth,bool quoted=false) {
    using namespace lisp;
    if (depth>64 || budget==0) return false;
    --budget;
    if (const auto* pair=std::get_if<Pair>(&value.data)) {
        if (quoted)
            return allowed((*pair)->head,budget,depth+1,true) && allowed((*pair)->tail,budget,depth+1,true);
        const auto* symbol=std::get_if<Symbol>(&(*pair)->head.data);
        if (!symbol || symbol->lexical_context) return false;
        const auto* arg=std::get_if<Pair>(&(*pair)->tail.data);
        if (!arg) return false;
        if (symbol->name()=="quote")
            return std::holds_alternative<Nil>((*arg)->tail.data) && allowed((*arg)->head,budget,depth+1,true);
        if (symbol->name()!="+") return false;
        const auto* rhs=std::get_if<Pair>(&(*arg)->tail.data);
        return rhs && std::holds_alternative<Nil>((*rhs)->tail.data) &&
            allowed((*arg)->head,budget,depth+1) && allowed((*rhs)->head,budget,depth+1);
    }
    if (const auto* symbol=std::get_if<Symbol>(&value.data)) return quoted && !symbol->lexical_context;
    return std::holds_alternative<Nil>(value.data) || std::holds_alternative<Unit>(value.data) ||
        std::holds_alternative<bool>(value.data) || std::holds_alternative<std::int64_t>(value.data) ||
        std::holds_alternative<Text>(value.data);
}
}

// A proof seam, not a Studio host binding. No runtime, resolver, reader hook,
// evaluator or writer is reachable. Out-of-subset inputs fail, even in a prelude.
inline lisp::Value preview_plain_studio_forms(const lisp::Value& input) {
    using namespace lisp;
    try {
        std::vector<std::pair<std::string,std::string_view>> sources;
        if (const auto* text=std::get_if<Text>(&input.data))
            sources.emplace_back("source",*text->storage);
        else for (const auto& entry:list(input)) {
            const auto fields=list(entry);
            if (fields.size()!=2) throw Error("incorrect host argument count");
            // Copy the source name; refer to the immutable text still owned by input.
            sources.emplace_back(studio_plain_preview::text(fields[0]),studio_plain_preview::text(fields[1]));
        }
        if (sources.empty()) throw Error("compiler source required");

        List result;
        std::size_t total=0, budget=4096;
        for (const auto& [name,source]:sources) {
            if (source.size()>1024*1024 || total>4*1024*1024-source.size()) throw Error("macro source too large");
            total+=source.size();
            Reader reader(source,name);
            while (true) {
                std::optional<Value> form;
                try { form=reader.next(); }
                catch (const Error& error) { throw Error(name+":"+std::to_string(reader.line())+": "+error.what()); }
                if (!form) break;
                if (!studio_plain_preview::allowed(*form,budget,0))
                    throw Error("Unsupported independent Studio preview form");
                if (&source==&sources.back().second) result.emplace_back(repr(*form));
            }
        }
        return List{true,std::move(result),std::int64_t{0}};
    } catch (const std::exception& error) {
        return List{false,std::string(error.what())};
    }
}
}

#pragma once

// Source-derived, one-hop caller/callee graph. Reuse the checked lexical index
// to resolve operator bindings; never execute project code to find a call.
#include "editor_binding_index.hpp"
#include <map>
#include <optional>
#include <set>
#include <algorithm>

namespace lisp {
namespace editor_hierarchy_detail {

using Id = std::int64_t;
struct Location {
    std::string path;
    EditorRefactorSpan range;
};
struct Occurrence {
    Id id;
    std::string name;
    bool declaration;
    Location site;
};
struct Source {
    std::string path, role;
    EditorRefactorSyntax syntax;
    std::map<std::size_t,Occurrence> occurrences;
    Source(std::string path_,std::string role_,std::string_view bytes)
        :path(std::move(path_)), role(std::move(role_)), syntax(bytes) {}

    Location where(const Value& token) const {return {path,syntax.span(token)};}

    const Occurrence* lookup(const Value& token) const {
        if(!token.origin||!std::holds_alternative<Symbol>(token.data))return nullptr;
        const auto range=syntax.span(token);
        auto at=occurrences.find(range.begin);
        return at!=occurrences.end()&&at->second.site.range==range?&at->second:nullptr;
    }
};
struct Owner {
    Id id=0;
    std::string label, enclosing_name;
    std::optional<Location> anchor;
};
struct Call {
    Owner caller;
    Id possible_callee;
    std::string name;
    Location site;
    bool builtin, callback;
};

inline const std::string& text(const Value& value) {
    return *std::get<Text>(value.data).storage;
}
inline bool named(const Value& value,std::string_view word) {
    const auto* key=std::get_if<Symbol>(&value.data);
    return key&&!key->lexical_context&&key->name()==word;
}
inline bool fn_literal(const Value& value) {
    if(!std::holds_alternative<Pair>(value.data)||!is_list(value))return false;
    return named(list(value)[0],"fn");
}
inline List row(const Location& location,const std::string& label,
                const std::optional<Location>& other) {
    List result{location.path,std::int64_t(location.range.begin),
        std::int64_t(location.range.end),label};
    if(other) {
        result.emplace_back(other->path);
        result.emplace_back(std::int64_t(other->range.begin));
        result.emplace_back(std::int64_t(other->range.end));
    } else {
        result.emplace_back(Nil{});
        result.emplace_back(Nil{});
        result.emplace_back(Nil{});
    }
    return result;
}

class Graph {
    Id selected_;
    std::vector<Source> sources_;
    std::map<Id,Occurrence> functions_;
    std::set<Id> assigned_;
    std::vector<Call> calls_;

    Owner function_owner(const Source& source,const Value& name) {
        const auto* occurrence=source.lookup(name);
        if(!occurrence||!occurrence->declaration)
            throw Error("A function declaration did not match its checked binding");
        if(!functions_.emplace(occurrence->id,*occurrence).second)
            throw Error("An ambiguous function declaration was found");
        return {occurrence->id,occurrence->name,occurrence->name,occurrence->site};
    }

    void body(const Source& source,const List& fields,std::size_t from,const Owner& owner) {
        // Type annotations are bare symbols, not calls. The binding index
        // has already checked their placement and every executable expression.
        for(;from<fields.size();++from)expr(source,fields[from],owner);
    }

    void expr(const Source& source,const Value& form,const Owner& owner) {
        if(!std::holds_alternative<Pair>(form.data))return;
        const auto fields=list(form); // index already rejected improper applications
        const auto* head=std::get_if<Symbol>(&fields[0].data);
        if(head) {
            const auto& op=head->name();
            if(op=="quote")return;
            if(op=="if"||op=="loop"||op=="do") {body(source,fields,1,owner);return;}
            if(op=="fn") {
                const auto label=owner.enclosing_name.empty()?"anonymous fn":"anonymous fn in "+owner.enclosing_name;
                body(source,fields,2,{0,label,owner.enclosing_name,source.where(fields[0])});
                return;
            }
            if(op=="let"||op=="let-values") {
                for(const auto& binding:list(fields[1])) {
                    const auto pair=list(binding);
                    if(op=="let"&&fn_literal(pair[1])) {
                        const auto named_owner=function_owner(source,pair[0]);
                        body(source,list(pair[1]),2,named_owner);
                    } else expr(source,pair[1],owner);
                }
                body(source,fields,2,owner);
                return;
            }
            if(op=="set") {
                const auto* target=source.lookup(fields[1]);
                if(!target||target->declaration)
                    throw Error("A written binding did not match its checked source token");
                assigned_.insert(target->id);
                expr(source,fields[2],owner);
                return;
            }
            const auto* target=source.lookup(fields[0]);
            if(target&&target->declaration)
                throw Error("A call operator could not be matched to a binding reference");
            if(!target&&!editor_binding_detail::stock_primitives.contains(op))
                throw Error("Call Hierarchy does not know this expression type");
            static const std::set<std::string> callback_words{
                "apply","funcall","map","filter","fold-left"};
            calls_.push_back({owner,target?target->id:0,op,source.where(fields[0]),
                              !target,!target&&callback_words.contains(op)});
        } else {
            // Evaluation can call inside a computed operator as well as invoke
            // the computed value. The latter is not a named static edge.
            calls_.push_back({owner,0,fn_literal(fields[0])?"Anonymous function":"Computed function value",
                              source.where(fields[0]),false,false});
            expr(source,fields[0],owner);
        }
        body(source,fields,1,owner);
    }

    void top_level(const Source& source,const Value& form) {
        if(std::holds_alternative<Pair>(form.data)&&is_list(form)) {
            const auto fields=list(form);
            if(named(fields[0],"defn")) {
                const auto owner=function_owner(source,fields[1]);
                body(source,fields,3,owner);
                return;
            }
            if(named(fields[0],"def")) {
                if(fn_literal(fields[2])) {
                    const auto owner=function_owner(source,fields[1]);
                    body(source,list(fields[2]),2,owner);
                    return;
                }
                const auto* slot=source.lookup(fields[1]);
                if(!slot||!slot->declaration)throw Error("Unverified initializer");
                expr(source,fields[2],{0,"initializer of "+slot->name,{},slot->site});
                return;
            }
        }
        const auto label=source.role=="test"?"configured test":
                         (source.role=="entry"?"project entry":"top-level expression");
        expr(source,form,{0,label,{},std::nullopt});
    }

public:
    Graph(Id selected,const List& files,const List& occurrences) : selected_(selected) {
        sources_.reserve(files.size());
        for(const auto& file:files) {
            const auto fields=list(file);
            sources_.emplace_back(text(fields[0]),fields.size()==3?text(fields[2]):std::string{},text(fields[1]));
        }
        for(const auto& token:occurrences) {
            const auto fields=list(token);
            const auto first=static_cast<std::size_t>(integer(fields[2]));
            const auto end=static_cast<std::size_t>(integer(fields[3]));
            auto source=std::find_if(sources_.begin(),sources_.end(),[&](const auto& candidate) {
                return candidate.path==text(fields[1]);
            });
            if(source==sources_.end())throw Error("A call location is outside the checked project");
            Occurrence occurrence{integer(fields[0]),text(fields[4]),std::get<bool>(fields[5].data),
                                  {source->path,{first,end}}};
            if(source->syntax.text(occurrence.site.range)!=occurrence.name||
               !source->occurrences.emplace(first,std::move(occurrence)).second)
                throw Error("A hierarchy token did not match its original source bytes");
        }
    }

    List summarize() {
        for(const auto& source:sources_)
            for(const auto& form:source.syntax.forms())top_level(source,form);
        const auto chosen=functions_.find(selected_);
        if(chosen==functions_.end())throw Error("Select the name of a declared function or a use of it");
        const auto target=chosen->second.name;
        const bool rebound=assigned_.contains(selected_);
        std::set<std::pair<std::string,std::size_t>> incoming_sites;
        List incoming,outgoing;
        std::int64_t unresolved_out=0;
        for(const auto& call:calls_) {
            if(call.possible_callee==selected_) {
                auto label=call.caller.label;
                if(rebound)label+=" (target may be rebound)";
                incoming.emplace_back(row(call.site,label,call.caller.anchor));
                incoming_sites.emplace(call.site.path,call.site.range.begin);
            }
            if(call.caller.id!=selected_)continue;
            const auto other=functions_.find(call.possible_callee);
            if(other!=functions_.end()&&!assigned_.contains(other->first)) {
                outgoing.emplace_back(row(call.site,other->second.name,other->second.site));
            } else if(call.builtin) {
                auto label=call.name+(call.callback?" (built-in; callback may vary)":" (built-in)");
                outgoing.emplace_back(row(call.site,label,std::nullopt));
                if(call.callback)++unresolved_out;
            } else {
                ++unresolved_out;
                auto label=call.name+(other!=functions_.end()?" (target may be rebound)":" (indirect target)");
                outgoing.emplace_back(row(call.site,label,std::nullopt));
            }
        }
        std::int64_t unclassified_in=0;
        for(const auto& source:sources_)
            for(const auto& [first,use]:source.occurrences)
                if(!use.declaration&&use.id==selected_&&!incoming_sites.contains({source.path,first}))
                    ++unclassified_in;
        return {target,Value(std::move(incoming)),Value(std::move(outgoing)),
                unclassified_in,unresolved_out,rebound};
    }
};
} // namespace editor_hierarchy_detail

// (selected name, incoming, outgoing, non-direct selected uses, uncertain
// outgoing targets, selected name may be rebound?).
// Each incoming/outgoing row is (path, start-byte, end-byte, caller/callee
// label, matching declaration path or nil, declaration start or nil,
// declaration end or nil). The main location is always the actual call site.
inline List editor_call_hierarchy(const List& files,std::string_view active,
        std::size_t begin,std::size_t end,const Environment& stock) {
    const auto scope=editor_binding_index(files,active,begin,end,stock);
    return editor_hierarchy_detail::Graph(integer(scope[0]),files,list(scope[1])).summarize();
}

} // namespace lisp

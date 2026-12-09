#pragma once

#include "editor_refactor_syntax.hpp"
#include <algorithm>
#include <set>
#include <string>
#include <string_view>

namespace lisp {

// Facts are issued only for a complete standalone program. A project caller
// must separately prove that there are no other sources or live overlays in
// its execution scope before reusing this gateway.
struct EditorRefactorFunctionFacts {
    List forms;
    EditorRefactorSelection selected;
    std::size_t insertion;
    List reserved;
    List stable;
};

inline EditorRefactorFunctionFacts editor_refactor_function_facts(
        std::string_view source,std::size_t begin,std::size_t end,const Environment& stock) {
    if(source.size()>64*1024)throw Error("Extract Function requires a source snapshot of at most 64 KiB");
    EditorRefactorSyntax syntax(source);
    auto selected=syntax.defn_body_selection(begin,end);
    std::set<std::string> reserved_names{
        "def","defn","defmacro","fn","lambda","let","let-values","if","cond","do","loop","recur",
        "set","quote","quasiquote","unquote","and","or","try","catch","finally","return",
        "defclass","defgeneric","defmethod","true","false","nil","unit","else","load","require"
    };
    for(auto* env=&stock;env;env=env->parent)
        for(const auto& [name,_]:env->bindings)reserved_names.insert(name);

    std::set<std::string> operators;
    for(const auto* name:{"+","-","*","=","<",">"}) {
        const auto value=stock.get(name);
        const auto* function=std::get_if<std::shared_ptr<Function>>(&value.data);
        if(!function||!*function||!(*function)->native||(*function)->replacement||(*function)->macro||
           (*function)->symbol_macro||(*function)->operative||(*function)->generic)
            throw Error("Stock numeric bindings are unavailable for refactoring");
        operators.insert(name);
    }

    // Reject files that can change bindings, execute macros from source, or
    // acquire names outside the snapshot. No user forms are evaluated here.
    std::set<std::string> declarations;
    for(const auto& value:syntax.forms()) {
        if(!is_list(value))throw Error("Extract Function requires a closed file of plain definitions");
        const auto fields=list(value);
        if(fields.size()<4||!std::holds_alternative<Symbol>(fields[0].data)||symbol(fields[0])!="defn"||
           !std::holds_alternative<Symbol>(fields[1].data)||!is_list(fields[2]))
            throw Error("Extract Function requires a closed file of plain definitions");
        const auto name=symbol(fields[1]);
        if(reserved_names.contains(name)||!declarations.insert(name).second)
            throw Error("A declaration shadows a reserved name or another declaration");
    }

    auto is_closed=[&](auto&& recur,const Value& value,const std::set<std::string>& params,
                       unsigned depth)->bool {
        if(depth>128)return false;
        if(const auto* name=std::get_if<Symbol>(&value.data))
            return !name->lexical_context&&params.contains(name->name());
        if(!is_list(value))
            return std::holds_alternative<Text>(value.data)||std::holds_alternative<std::int64_t>(value.data)||
                   std::holds_alternative<double>(value.data)||std::holds_alternative<bool>(value.data);
        auto row=list(value);
        if(row.empty())return true;
        const auto* name=std::get_if<Symbol>(&row[0].data);
        if(!name||name->lexical_context||params.contains(name->name())||
           (!operators.contains(name->name())&&!declarations.contains(name->name())))
            return false;
        for(std::size_t i=1;i<row.size();++i)
            if(!recur(recur,row[i],params,depth+1))return false;
        return true;
    };
    for(const auto& value:syntax.forms()) {
        const auto fields=list(value);
        std::set<std::string> params;
        for(const auto& param:list(fields[2])) {
            const auto* name=std::get_if<Symbol>(&param.data);
            if(!name||name->lexical_context||name->name().starts_with('&')||name->name().starts_with(':')||
               !params.insert(name->name()).second)throw Error("Unsupported parameter in refactoring scope");
        }
        for(std::size_t i=3;i<fields.size();++i)
            if(!is_closed(is_closed,fields[i],params,0))
                throw Error("Cannot prove that the file's bindings stay unchanged");
    }

    List forms, reserved, stable;
    forms.insert(forms.end(),syntax.forms().begin(),syntax.forms().end());
    reserved_names.insert(declarations.begin(),declarations.end());
    for(const auto& name:reserved_names)reserved.emplace_back(Symbol{name});
    for(const auto& name:operators)stable.emplace_back(Symbol{name});
    const auto insertion=selected.insertion_offset;
    return {std::move(forms),std::move(selected),insertion,std::move(reserved),std::move(stable)};
}

} // namespace lisp

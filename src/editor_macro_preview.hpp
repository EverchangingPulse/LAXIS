#pragma once

// A read-only adapter for the real LAXIS one-step macro expander. It proves
// which template owns the selected source expression, then gives the runtime
// just that definition and raw argument syntax. No project code, source file
// initializer, or arbitrary macro body is run.
#include "editor_refactor_syntax.hpp"
#include "native-pair-trace.hpp"
#include <sstream>
#include <unordered_map>
#include <unordered_set>

namespace lisp {
namespace editor_macro_detail {

using Names=std::unordered_set<std::string>;
using Definitions=std::unordered_map<std::string,Value>;

inline const Symbol* name(const Value& value) {
    const auto* result=std::get_if<Symbol>(&value.data);
    return result&&!result->lexical_context?result:nullptr;
}
inline bool named(const Value& value,std::string_view word) {
    const auto* id=name(value);
    return id&&id->name()==word;
}
inline const Pair* pair(const Value& value) {return std::get_if<Pair>(&value.data);}
inline bool headed(const Value& value,std::string_view word) {
    const auto* cells=pair(value);
    return cells&&named((*cells)->head,word);
}
inline bool declaration_name(const Value& value) {
    const auto* id=name(value);
    return id&&!id->name().empty()&&id->name().size()<=128&&
        id->name().find_first_of("%&:")!=0;
}
inline bool has_name(const Names& names,const Value& value) {
    return name(value)&&names.contains(symbol(value));
}

// Compiler syntax must not be a project-defined transformer or callable.
inline const Names syntax_names{
    "quote","quasiquote","unquote","unquote-splicing","syntax-quote","hygienic-quote",
    "defmacro","defreader","macro","defsymbol","defsetter","defcompiler-macro",
    "defoperative","defphase-module","import-phase","compile-time","with-syntax-context",
    "if","cond","try","handler-case","handler-bind","restart-case","unwind-protect","do",
    "def","set","fn","defn","defclass","defgeneric","defmethod","parallel","for/list",
    "let-values","let","loop"
};

inline const std::string& declaration_id(const Value& value) {
    if(!declaration_name(value)||syntax_names.contains(symbol(value)))
        throw Error("Macro preview cannot verify this declaration name");
    return symbol(value);
}

inline bool contains(EditorRefactorSpan outer,EditorRefactorSpan inner) {
    return outer.begin<=inner.begin&&outer.end>=inner.end;
}

struct Limit {
    std::size_t visits=0;
    void node(unsigned depth){
        if(depth>96||++visits>8192)throw Error("Macro preview exceeds its syntax budget");
    }
};

inline bool immutable_atom(const Value& value) {
    return !name(value)&&!pair(value);
}

// Earlier siblings and earlier declarations can affect compiler expansion
// even if no user code has run at runtime yet. Do not claim a binding is
// known after an unchecked transformer has had an opportunity to rebind it.
inline void check_expansion_prefix(const Value& form,const Definitions& macros,
                                   const Environment& stock,Limit& limit,unsigned depth=0) {
    limit.node(depth);
    if(!pair(form))return;
    const auto& fields=list(form);
    if(fields.empty()||named(fields[0],"quote"))return;
    if(const auto* head=name(fields[0])){
        const auto& word=head->name();
        if(macros.contains(word)||word=="macro"||word=="defmacro"||
           word=="defoperative"||word=="defreader"||word=="defsymbol"||
           word=="defsetter"||word=="defcompiler-macro"||word=="defphase-module"||
           word=="import-phase"||word=="compile-time"||word=="with-syntax-context")
            throw Error("Macro preview cannot verify scope after an earlier transformer");
        for(auto frame=&stock;frame;frame=frame->parent){
            const auto prior=frame->bindings.find(word);
            if(prior==frame->bindings.end())continue;
            const auto* function=std::get_if<std::shared_ptr<Function>>(&prior->second.data);
            if(function&&*function&&((*function)->macro||(*function)->operative))
                throw Error("Macro preview cannot verify scope after an earlier stock transformer");
            break;
        }
    }
    for(const auto& field:fields)check_expansion_prefix(field,macros,stock,limit,depth+1);
}

// Follow exactly the same cdr recursion as Runtime::quasiquote. A tail can
// itself be (unquote ...), so checking each element of a flattened list would
// not prove that the expander can't evaluate an arbitrary expression there.
inline void check_template(const Value& form,const Names& parameters,
                           Limit& limit,unsigned depth=0) {
    limit.node(depth);
    const auto* cell=pair(form);
    if(!cell)return;
    const auto& head=(*cell)->head;
    const auto& tail=(*cell)->tail;
    if(named(head,"quasiquote")||named(head,"syntax-quote"))
        throw Error("Macro preview does not support nested quotation templates");
    if(named(head,"unquote")||named(head,"unquote-splicing")) {
        const auto* operand=pair(tail);
        if(!operand||!std::holds_alternative<Nil>((*operand)->tail.data)||
           !has_name(parameters,(*operand)->head))
            throw Error("Macro preview only substitutes a macro parameter; it never runs unquote code");
        if(named(head,"unquote-splicing"))
            throw Error("Macro preview only splices a parameter as a list element");
        return;
    }
    if(headed(head,"unquote-splicing")) {
        limit.node(depth+1);
        const auto* operand=pair((*pair(head))->tail);
        if(!operand||!std::holds_alternative<Nil>((*operand)->tail.data)||
           !has_name(parameters,(*operand)->head))
            throw Error("Macro preview only splices a macro parameter; it never runs unquote code");
    }else check_template(head,parameters,limit,depth+1);
    check_template(tail,parameters,limit,depth+1);
}

inline void check_definition(const Value& definition) {
    const auto fields=list(definition);
    if(fields.size()!=4)
        throw Error("Macro preview requires a defmacro with one quote or parameter-only quasiquote template");
    Names parameters;
    const auto& pattern=list(fields[2]);
    for(std::size_t i=0;i<pattern.size();++i) {
        if(named(pattern[i],"&rest")||named(pattern[i],"&body")) {
            if(i+2!=pattern.size()) throw Error("The macro has an invalid rest parameter");
            ++i;
        }
        if(!declaration_name(pattern[i])||!parameters.insert(symbol(pattern[i])).second)
            throw Error("Macro preview needs distinct plain macro parameters");
    }
    if(has_name(parameters,fields[3]))return; // e.g. (defmacro literal (x) x)
    if(!headed(fields[3],"quote")&&!headed(fields[3],"quasiquote"))
        throw Error("Macro preview does not run macro code; use one quote or parameter-only quasiquote template");
    const auto quotation=list(fields[3]);
    if(quotation.size()!=2)throw Error("The macro has an invalid quotation template");
    if(named(quotation[0],"quasiquote")){
        Limit limit;
        check_template(quotation[1],parameters,limit);
    }
}

inline void note_declaration(const Value& form,Definitions& macros,Names& functions,
                             const Environment& stock) {
    if(!pair(form))return; // inert by compiler, never evaluated by the preview
    const auto fields=list(form);
    if(fields.empty())return;
    if(named(fields[0],"defmacro")){
        if(fields.size()<4)throw Error("Cannot verify a preceding macro declaration");
        const auto& word=declaration_id(fields[1]);
        if(stock.bindings.contains(word))throw Error("Macro preview cannot prove a shadowed stock name");
        macros.insert_or_assign(word,form);
        functions.erase(word);
    }else if(named(fields[0],"defn")||named(fields[0],"def")){
        const auto is_function=named(fields[0],"defn");
        if((is_function&&fields.size()<4)||(!is_function&&fields.size()!=3))
            throw Error("Cannot verify a preceding declaration");
        const auto& word=declaration_id(fields[1]);
        if(!is_function&&!immutable_atom(fields[2])&&!headed(fields[2],"quote"))
            throw Error("Macro preview cannot establish scope after an executable initializer");
        if(is_function){
            Limit limit;
            for(std::size_t i=3;i<fields.size();++i)
                check_expansion_prefix(fields[i],macros,stock,limit);
        }
        macros.erase(word);
        functions.insert(word); // compiler hides any previous top-level transformer
    }else if(!headed(form,"quote")){
        throw Error("Macro preview cannot establish scope after preceding executable top-level code");
    }
}

inline bool genuine_callable(const Environment& stock,const std::string& name){
    for(auto frame=&stock;frame;frame=frame->parent){
        const auto found=frame->bindings.find(name);
        if(found==frame->bindings.end())continue;
        const auto* fn=std::get_if<std::shared_ptr<Function>>(&found->second.data);
        return fn&&*fn&&!(*fn)->macro&&!(*fn)->operative;
    }
    return false;
}

inline void add_parameters(const Value& pattern,Names& shadowed){
    for(const auto& item:list(pattern)){
        if(pair(item)){
            const auto& typed=list(item);
            if(typed.size()!=2)throw Error("Cannot verify the enclosing parameter pattern");
            shadowed.insert(declaration_id(typed[0]));
        }else shadowed.insert(declaration_id(item));
    }
}

// Descend only through expression positions the current compiler expands. In
// particular, quoted data, binders, and operands of outer macros aren't calls
// at this lexical site. let initializers use the outer scope.
inline Value find_call(const EditorRefactorSyntax& syntax,const Value& candidate,
                       EditorRefactorSpan target,const Definitions& macros,
                       const Names& functions,const Environment& stock,
                       const Names& shadowed,Limit& limit,unsigned depth=0) {
    limit.node(depth);
    if(!candidate.origin||!contains(syntax.span(candidate),target))return Nil{};
    if(!pair(candidate))throw Error("Select the entire macro call, including its delimiters");
    const auto fields=list(candidate);
    const auto* op=name(fields[0]);
    if(!op)throw Error("Macro preview cannot verify the enclosing expression");
    const auto& word=op->name();
    const auto macro=macros.find(word);
    if(syntax.span(candidate)==target){
        if(macro!=macros.end()&&!shadowed.contains(word))return candidate;
        throw Error("The selected call does not resolve to a preceding project defmacro");
    }
    if(macro!=macros.end()&&!shadowed.contains(word))
        throw Error("Select the entire macro call first (the outer macro); its operands may not be expanded");
    const auto child=[&](const Value& value,const Names& scope) -> Value {
        if(!value.origin||!contains(syntax.span(value),target))return Nil{};
        return find_call(syntax,value,target,macros,functions,stock,scope,limit,depth+1);
    };
    const auto expressions=[&](std::size_t start,const Names& scope) -> Value {
        for(auto i=start;i<fields.size();++i){
            auto found=child(fields[i],scope);
            if(pair(found))return found;
            if(fields[i].origin&&syntax.span(fields[i]).end<=target.begin)
                check_expansion_prefix(fields[i],macros,stock,limit,depth+1);
        }
        return Nil{};
    };
    Value found;
    if(word=="defn"||word=="fn"){
        const auto params=word=="fn"?1u:2u;
        if(fields.size()<=params+1)throw Error("Cannot verify incomplete enclosing function");
        auto body_scope=shadowed;
        if(word=="defn")body_scope.insert(declaration_id(fields[1]));
        add_parameters(fields[params],body_scope);
        found=expressions(params+1,body_scope);
    }else if(word=="let"||word=="let-values"){
        if(fields.size()<3)throw Error("Cannot verify incomplete enclosing let");
        auto body_scope=shadowed;
        for(const auto& binding:list(fields[1])){
            const auto locals=list(binding);
            if(locals.size()!=2||headed(locals[1],"macro"))
                throw Error("Macro preview cannot verify a local transformer or binding");
            if(word=="let")body_scope.insert(declaration_id(locals[0]));
            else add_parameters(locals[0],body_scope);
            auto found_init=child(locals[1],shadowed);
            if(pair(found_init))return found_init;
            if(locals[1].origin&&syntax.span(locals[1]).end<=target.begin)
                check_expansion_prefix(locals[1],macros,stock,limit,depth+1);
        }
        found=expressions(2,body_scope);
    }else if(word=="do"){
        for(std::size_t i=1;i<fields.size();++i){
            auto found_body=child(fields[i],shadowed);
            if(pair(found_body))return found_body;
            // Do not guess whether an earlier expression changes the scope.
            if(!immutable_atom(fields[i])&&!headed(fields[i],"quote"))
                throw Error("Macro preview cannot verify scope after an earlier do expression");
        }
    }else if(word=="def"||word=="set"){
        found=expressions(2,shadowed);
    }else if(word=="if"||word=="loop"||
             (!syntax_names.contains(word)&&(shadowed.contains(word)||
                  functions.contains(word)||genuine_callable(stock,word)))){
        found=expressions(1,shadowed);
    }else{
        throw Error("Macro preview cannot verify this enclosing form or quoted data");
    }
    if(!pair(found))throw Error("Select a macro call in an expression, not a declaration or binding name");
    return found;
}

inline void result_budget(const Value& value,Limit& limit,std::size_t& bytes,unsigned depth=0){
    limit.node(depth);
    bytes+=1;
    if(pair(value)){
        const Value* cursor=&value;
        while(const auto* cell=pair(*cursor)){
            limit.node(depth);bytes+=1;
            result_budget((*cell)->head,limit,bytes,depth+1);
            cursor=&(*cell)->tail;
        }
        if(!std::holds_alternative<Nil>(cursor->data))result_budget(*cursor,limit,bytes,depth+1);
    }else if(const auto* str=std::get_if<Text>(&value.data))bytes+=str->storage->size()*2;
    else if(const auto* s=name(value))bytes+=s->name().size();
    else bytes+=repr(value).size(); // reader-produced inert scalar only
    if(bytes>64*1024)throw Error("Macro preview result exceeds 64 KiB");
}

} // namespace editor_macro_detail

inline std::string editor_macro_preview(const List& files,std::string_view active,
                    std::size_t begin,std::size_t end,const Environment& stock) {
    using namespace editor_macro_detail;
    if(files.empty()||files.size()>8)throw Error("Macro preview needs a closed project of at most eight source files");
    Definitions macros;
    Names functions,visited;
    for(const auto& row:files){
        const auto fields=list(row);
        if(fields.size()!=2||!std::holds_alternative<Text>(fields[0].data)||
           !std::holds_alternative<Text>(fields[1].data))
            throw Error("Invalid macro preview source graph");
        const auto path=*std::get<Text>(fields[0].data).storage;
        const auto& source=*std::get<Text>(fields[1].data).storage;
        if(!visited.insert(path).second||source.size()>64*1024)
            throw Error("Invalid or oversized macro preview source file");
        const EditorRefactorSyntax syntax(source);
        const auto selection=path==active?syntax.selection(begin,end):EditorRefactorSpan{0,0};
        for(const auto& form:syntax.forms()){
            if(path==active&&contains(syntax.span(form),selection)){
                Limit limit;
                const auto call=find_call(syntax,form,selection,macros,functions,stock,{},limit);
                const auto& definition=macros.at(symbol(car(call)));
                check_definition(definition);
                std::istringstream input;
                std::ostringstream output;
                Runtime runtime(input,output);
                runtime.restrict_expansion();
                // Bare defmacro only installs a closure. The certified body
                // can read scoped parameters but cannot invoke any code.
                runtime.eval(definition);
                auto& root=NativePairTraceAccess::top_level(runtime);
                const auto result=NativePairTraceAccess::macroexpand_once(runtime,root,call);
                Limit display;
                std::size_t bytes=0;
                result_budget(result,display,bytes);
                auto printed=repr(result);
                if(printed.size()>64*1024)throw Error("Macro preview result exceeds 64 KiB");
                return printed;
            }
            if(path==active&&syntax.span(form).begin>=selection.begin)break;
            note_declaration(form,macros,functions,stock);
        }
        if(path==active)throw Error("Select exactly one complete macro call");
    }
    throw Error("The active source file is outside the macro preview graph");
}

} // namespace lisp

#pragma once

#include "editor_refactor_syntax.hpp"
#include "native-pair-bindings.hpp"

#include <algorithm>
#include <map>
#include <set>
#include <string>
#include <string_view>
#include <utility>
#include <vector>

namespace lisp {

// Facts are for a complete standalone execution snapshot. The caller must
// establish that no project dependencies, Console state or other overlays
// can participate in binding, method dispatch or object setup.
struct EditorRefactorMethodFacts {
    List forms;
    EditorRefactorMethodSelection selected;
    List ordered_parameters;
    List reserved;
    List stable;
    std::string snapshot;
    std::string helper_name;

    List planner_inputs() const {
        return {snapshot,Value(forms),selected.definition,selected.expression,
                Value(selected.region()),helper_name,Value(reserved),Value(stable)};
    }

    List planner_inputs(std::string_view source,const std::string& helper) const {
        if(source!=snapshot||helper!=helper_name)
            throw Error("Extract Method source or helper name changed after analysis");
        return planner_inputs();
    }
};

namespace editor_refactor_method_detail {

inline bool identifier(std::string_view name) {
    if(name.empty()||name.size()>64||name.front()<'a'||name.front()>'z')return false;
    return std::all_of(name.begin(),name.end(),[](char ch){
        return (ch>='a'&&ch<='z')||(ch>='0'&&ch<='9')||ch=='-';
    });
}

inline const Symbol* ordinary_symbol(const Value& value) {
    const auto* name=std::get_if<Symbol>(&value.data);
    return name&&!name->lexical_context&&!name->name().empty()&&
           !name->name().starts_with('&')&&!name->name().starts_with(':')?name:nullptr;
}

inline const std::string& require_symbol(const Value& value,const char* why) {
    const auto* name=ordinary_symbol(value);
    if(!name)throw Error(why);
    return name->name();
}

template<class Entry>
inline void require_stock(const Environment& stock,const char* name) {
    const auto binding=stock.get(name);
    const auto* fn=std::get_if<std::shared_ptr<Function>>(&binding.data);
    if(!fn||!*fn||!(*fn)->native.target<Entry>()||(*fn)->replacement||(*fn)->macro||
       (*fn)->operative||(*fn)->symbol_macro||(*fn)->generic)
        throw Error(std::string("Noncanonical Extract Method binding: ")+name);
}

struct Parameter {
    std::string name;
    std::string specializer;
};

inline std::vector<Parameter> parameters(const EditorRefactorSyntax& syntax,const Value& pattern,
        bool method) {
    if(!is_list(pattern))throw Error("Extract Method needs a proper parameter list");
    auto fields=list(pattern);
    if(fields.size()>32)throw Error("Extract Method supports at most 32 parameters");
    std::vector<Parameter> result;
    std::set<std::string> seen;
    for(const auto& part:fields) {
        Parameter parameter;
        if(const auto* name=ordinary_symbol(part))parameter.name=name->name();
        else if(method&&is_list(part)) {
            const auto raw=syntax.text(syntax.span(part));
            const auto pair=list(part);
            if((raw.front()!='('&&raw.front()!='[')||pair.size()!=2)
                throw Error("Extract Method needs explicit named class specializers");
            parameter.name=require_symbol(pair[0],"Invalid method parameter name");
            parameter.specializer=require_symbol(pair[1],"Invalid method class specializer");
        }
        if(!identifier(parameter.name)||!seen.insert(parameter.name).second)
            throw Error("Extract Method needs distinct plain lowercase parameter names");
        result.push_back(std::move(parameter));
    }
    return result;
}

using Names=std::set<std::string>;
using Classes=std::map<std::string,Names>;

inline bool contains_name(const Value& value,std::string_view name,unsigned depth=0) {
    if(depth>128)throw Error("Extract Method source nesting limit");
    if(const auto* word=std::get_if<Symbol>(&value.data))return word->name()==name;
    if(const auto* pair=std::get_if<Pair>(&value.data)) {
        // Follow a list iteratively so a long flat form does not use the C++
        // stack like nested syntax or miss names inside an improper tail.
        const Value* next=&value;
        const Pair* item=pair;
        do {
            if(contains_name((*item)->head,name,depth+1))return true;
            next=&(*item)->tail;
            item=std::get_if<Pair>(&next->data);
        }while(item);
        if(const auto* tail=std::get_if<Symbol>(&next->data))return tail->name()==name;
    }
    return false;
}

inline bool supported_value(const Value& value,const std::vector<Parameter>& params,
        const Classes& classes,const Names& numeric,unsigned depth=0) {
    if(depth>128)return false;
    const auto parameter=[&](std::string_view name){
        return std::find_if(params.begin(),params.end(),[&](const Parameter& p){return p.name==name;});
    };
    if(const auto* name=ordinary_symbol(value))return parameter(name->name())!=params.end();
    if(!is_list(value))
        return std::holds_alternative<Text>(value.data)||std::holds_alternative<std::int64_t>(value.data)||
               std::holds_alternative<double>(value.data)||std::holds_alternative<BigInt>(value.data)||
               std::holds_alternative<bool>(value.data);
    const auto fields=list(value);
    if(fields.empty())return true;
    const auto* op=ordinary_symbol(fields[0]);
    if(!op||parameter(op->name())!=params.end())return false;
    if(op->name()=="raw-slot") {
        if(fields.size()!=3||!is_list(fields[2]))return false;
        const auto* receiver=ordinary_symbol(fields[1]);
        const auto quoted=list(fields[2]);
        if(!receiver||quoted.size()!=2)return false;
        const auto* quote=ordinary_symbol(quoted[0]);
        const auto* key=ordinary_symbol(quoted[1]);
        // 'quote within raw-slot must still be the unshadowed reader/evaluator
        // form; and the slot has to exist for every object this receiver matches.
        if(!quote||quote->name()!="quote"||parameter("quote")!=params.end()||!key)return false;
        const auto bound=parameter(receiver->name());
        if(bound==params.end()||bound->specializer.empty())return false;
        const auto cls=classes.find(bound->specializer);
        return cls!=classes.end()&&cls->second.contains(key->name());
    }
    if(!numeric.contains(op->name()))return false;
    return std::all_of(fields.begin()+1,fields.end(),[&](const Value& arg){
        return supported_value(arg,params,classes,numeric,depth+1);
    });
}

} // namespace editor_refactor_method_detail

inline EditorRefactorMethodFacts editor_refactor_method_facts(std::string_view source,
        std::size_t begin,std::size_t end,std::string_view helper,const Environment& stock) {
    using namespace editor_refactor_method_detail;
    if(source.size()>64*1024)throw Error("Extract Method requires a source snapshot of at most 64 KiB");
    if(!identifier(helper))throw Error("Use a lowercase method name with letters, digits or hyphens");
    const EditorRefactorSyntax syntax(source);
    auto selected=syntax.defmethod_body_selection(begin,end);

    Names reserved_names{
        "def","defn","defmacro","fn","lambda","let","let-values","if","cond","do","loop","recur",
        "set","quote","quasiquote","unquote","and","or","try","catch","finally","return",
        "defclass","defgeneric","defmethod","true","false","nil","unit","else","load","require"
    };
    for(auto* env=&stock;env;env=env->parent)
        for(const auto& [name,_]:env->bindings)reserved_names.insert(name);
    if(reserved_names.contains(std::string(helper)))
        throw Error("Extract Method helper name is already in scope");

    for(const auto* name:{"defclass","defgeneric","defmethod","defn","quote"})
        native_pair::require_unshadowed_managed_syntax(stock,name,"Extract Method requires unshadowed stock syntax");
    require_stock<native_pair::ObjectClassEntry>(stock,"class");
    require_stock<native_pair::GenericEntry>(stock,"generic");
    require_stock<native_pair::AddMethodEntry>(stock,"add-method");
    require_stock<native_pair::ObjectRawSlotReadEntry>(stock,"raw-slot");
    require_stock<native_pair::AddEntry>(stock,"+");
    require_stock<native_pair::SubtractEntry>(stock,"-");
    require_stock<native_pair::MultiplyEntry>(stock,"*");
    require_stock<native_pair::NumericEqualEntry>(stock,"=");
    require_stock<native_pair::LessEntry>(stock,"<");
    require_stock<native_pair::GreaterEntry>(stock,">");
    const Names numeric{"+","-","*","=","<",">"};

    using Dispatch=std::pair<std::string,std::vector<std::string>>;
    Names declarations;
    Classes classes;
    std::map<std::string,std::size_t> generics;
    std::set<Dispatch> methods;
    List ordered_parameters;
    bool found=false;

    for(const auto& form:syntax.forms()) {
        if(contains_name(form,helper))throw Error("Extract Method helper name already appears in the source");
        if(!is_list(form))throw Error("Extract Method needs a closed declaration file");
        const auto fields=list(form);
        if(fields.size()<2)throw Error("Extract Method needs a closed declaration file");
        const auto kind=require_symbol(fields[0],"Invalid declaration operator for Extract Method");
        const auto name=require_symbol(fields[1],"Invalid declaration name for Extract Method");

        if(kind!="defmethod" &&
           (reserved_names.contains(name)||!declarations.insert(name).second))
            throw Error("A declaration shadows a reserved name or another declaration");

        if(kind=="defclass") {
            if(fields.size()!=4||!is_list(fields[2])||!is_list(fields[3]))
                throw Error("Extract Method requires plain class declarations");
            const auto parents=list(fields[2]);
            Names visible_slots;
            if(parents.size()>1)throw Error("Extract Method requires at most one parent class");
            if(!parents.empty()) {
                const auto parent=classes.find(require_symbol(parents[0],"Class parent must be an earlier named class"));
                if(parent==classes.end())throw Error("Class parent must be an earlier named class");
                visible_slots=parent->second;
            }
            for(const auto& slot:list(fields[3])) {
                const auto key=require_symbol(slot,"Class slots must be ordinary names");
                if(!identifier(key)||!visible_slots.insert(key).second)
                    throw Error("Class slots must be distinct from inherited slots");
            }
            classes.emplace(name,std::move(visible_slots));
        } else if(kind=="defgeneric") {
            if(fields.size()!=3)throw Error("Extract Method requires plain generic declarations");
            generics.emplace(name,parameters(syntax,fields[2],false).size());
        } else if(kind=="defmethod"||kind=="defn") {
            if(fields.size()<4)throw Error("Extract Method requires definitions with a body");
            const auto pattern=parameters(syntax,fields[2],kind=="defmethod");
            if(kind=="defmethod") {
                const auto generic=generics.find(name);
                if(generic==generics.end()||generic->second!=pattern.size())
                    throw Error("A method must match the arity of an earlier generic");
                std::vector<std::string> signature;
                for(const auto& param:pattern) {
                    if(!param.specializer.empty()&&!classes.contains(param.specializer))
                        throw Error("A method specializer must be an earlier named class");
                    signature.push_back(param.specializer);
                }
                if(!methods.emplace(name,std::move(signature)).second)
                    throw Error("Extract Method refuses duplicate dispatch signatures");
                if(syntax.span(form)==selected.definition_span) {
                    if(std::none_of(pattern.begin(),pattern.end(),[](const Parameter& p){return !p.specializer.empty();}))
                        throw Error("Extract Method needs at least one named class specializer");
                    for(const auto& param:pattern)ordered_parameters.emplace_back(Symbol{param.name});
                    found=true;
                }
            }
            for(std::size_t i=3;i<fields.size();++i)
                if(!supported_value(fields[i],pattern,classes,numeric))
                    throw Error("Cannot prove method file bodies are closed and free of dynamic mutation; only verified raw slot reads are supported");
        } else {
            throw Error("Extract Method needs a closed declaration file without executable setup");
        }
    }

    if(!found)throw Error("Selected method is not in this declaration snapshot");
    reserved_names.insert(declarations.begin(),declarations.end());
    List forms(syntax.forms().begin(),syntax.forms().end()),reserved,stable;
    for(const auto& name:reserved_names)reserved.emplace_back(Symbol{name});
    for(const auto& name:numeric)stable.emplace_back(Symbol{name});
    for(const auto* name:{"class","generic","add-method","raw-slot"})stable.emplace_back(Symbol{name});
    return {std::move(forms),std::move(selected),std::move(ordered_parameters),
            std::move(reserved),std::move(stable),std::string(source),std::string(helper)};
}

} // namespace lisp

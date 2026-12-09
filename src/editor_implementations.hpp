#pragma once

// A read-only view of method declarations in a closed stock-language project.
// Neither the source reader nor this index invokes any project code.
#include "editor_binding_index.hpp"
#include "editor_refactor_method_authority.hpp"
#include <cstddef>
#include <map>
#include <set>
#include <string>
#include <string_view>
#include <vector>

namespace lisp {
namespace editor_implementations_detail {

using editor_binding_detail::Source;
using editor_binding_detail::SourceRole;
using editor_binding_detail::syntax_names;
using editor_binding_detail::stock_primitives;

enum class DeclarationKind { function, value, generic, klass };
using Names=std::set<std::string>;

struct Declaration {
    DeclarationKind kind;
    SourceRole role;
    std::size_t location;
    std::size_t arity=0;
    Names slots;
};

struct MethodLocation {
    SourceRole role;
    Value row;
};

struct Parameter {
    std::string name;
    std::string specializer;
};

struct Frame {
    const Frame* parent;
    Names locals;
    bool shadows(const std::string& name) const {
        for(auto scope=this;scope;scope=scope->parent)
            if(scope->locals.contains(name))return true;
        return false;
    }
};

class Index {
    const Environment& stock_;
    std::string_view active_;
    EditorRefactorSpan chosen_;
    Names stock_names_, approved_primitives_;
    std::map<std::string,Declaration> declarations_;
    std::map<std::string,std::vector<MethodLocation>> methods_;
    std::set<std::pair<std::string,std::vector<std::string>>> dispatch_signatures_;
    std::string selected_;
    SourceRole active_role_=SourceRole::library;
    std::size_t visited_=0;

    [[noreturn]] static void reject(const std::string& message) {
        throw Error("Cannot verify implementations: "+message);
    }

    static const std::string& name_of(const Value& value) {
        const auto* name=std::get_if<Symbol>(&value.data);
        if(!name||name->lexical_context||name->name().empty()||name->name().front()==':'||
           name->name().front()=='&'||name->name().front()=='#'||syntax_names.contains(name->name()))
            reject("expected a plain identifier");
        return name->name();
    }

    static const std::string* form_head(const List& fields) {
        if(!fields.empty())
            if(const auto* head=std::get_if<Symbol>(&fields[0].data))return &head->name();
        return nullptr;
    }

    static List fields_of(const Value& form) {
        if(!is_list(form))reject("expected a proper source list");
        return list(form);
    }

    static bool annotation(const Value& value) {
        if(const auto* name=std::get_if<Symbol>(&value.data);name&&name->name().starts_with(':')) {
            if(name->name()!=":i64"&&name->name()!=":f64"&&name->name()!=":bool")
                reject("unsupported type annotation "+name->name());
            return true;
        }
        return false;
    }

    static std::vector<Parameter> parameters(const EditorRefactorSyntax& syntax,const Value& value,
                                             bool method,bool typed) {
        const auto source=syntax.text(syntax.span(value));
        if(source.front()!='('&&source.front()!='[')reject("expected an explicit parameter list");
        const auto forms=fields_of(value);
        if(forms.size()>32)reject("at most 32 parameters are supported");
        std::vector<Parameter> result;
        Names seen;
        for(const auto& part:forms) {
            Parameter param;
            if(std::holds_alternative<Symbol>(part.data))param.name=name_of(part);
            else if(method||typed) {
                const auto raw=syntax.text(syntax.span(part));
                const auto pair=fields_of(part);
                if((raw.front()!='('&&raw.front()!='[')||pair.size()!=2)
                    reject("expected explicit parameter pairs");
                param.name=name_of(pair.front());
                if(method)param.specializer=name_of(pair.back());
                else if(!annotation(pair.back()))reject("expected a native scalar parameter type");
            } else reject("expected distinct plain parameter names");
            if(!seen.insert(param.name).second)reject("duplicate parameter "+param.name);
            result.push_back(std::move(param));
        }
        return result;
    }

    static DeclarationKind kind_of(std::string_view head) {
        if(head=="defn")return DeclarationKind::function;
        if(head=="def")return DeclarationKind::value;
        if(head=="defclass")return DeclarationKind::klass;
        return DeclarationKind::generic;
    }

    static bool declaration_form(const std::string* head) {
        return head&&(*head=="defn"||*head=="def"||*head=="defclass"||*head=="defgeneric");
    }

    const Declaration* available(const std::string& name,SourceRole role,std::size_t through) const {
        const auto it=declarations_.find(name);
        if(it==declarations_.end()||it->second.location>=through||
           (role==SourceRole::test&&it->second.role!=SourceRole::library))return nullptr;
        return &it->second;
    }

    void select(const Source& source,const Value& value,const std::string& name) {
        if(source.path!=active_||!value.origin||source.syntax.span(value)!=chosen_)return;
        if(!selected_.empty()&&selected_!=name)reject("ambiguous selection");
        selected_=name;
    }

    void select_name(const Source& source,const Value& token,const std::string& name) {
        if(source.syntax.text(source.syntax.span(token))!=name)
            reject("identifier does not have an exact source span");
        select(source,token,name);
    }

    void check_primitive(const std::string& name) {
        if(approved_primitives_.contains(name))return;
        if(name=="new") {
            editor_refactor_method_detail::require_stock<native_pair::ObjectNewEntry>(stock_,"new");
        } else if(name=="raw-slot") {
            editor_refactor_method_detail::require_stock<native_pair::ObjectRawSlotReadEntry>(stock_,"raw-slot");
        } else if(name=="class-of") {
            editor_refactor_method_detail::require_stock<native_pair::ObjectOfEntry>(stock_,"class-of");
        } else if(name=="instance?") {
            editor_refactor_method_detail::require_stock<native_pair::ObjectInstanceEntry>(stock_,"instance?");
        } else {
            if(!stock_names_.contains(name)||!stock_primitives.contains(name))
                reject("dynamic or unsupported reference "+name);
            const auto binding=stock_.get(name);
            const auto* fn=std::get_if<std::shared_ptr<Function>>(&binding.data);
            if(!fn||!*fn||!(*fn)->native||!(*fn)->body.empty()||(*fn)->replacement||(*fn)->macro||
               (*fn)->operative||(*fn)->symbol_macro||(*fn)->generic||(*fn)->evaluates_code||
               (*fn)->evaluates_in_closure)
                reject("noncanonical stock primitive "+name);
        }
        approved_primitives_.insert(name);
    }

    void sequence(const Source& source,const List& forms,std::size_t first,const Frame& frame,
                  std::size_t through,unsigned depth) {
        for(;first<forms.size();++first)expression(source,forms[first],frame,through,depth);
    }

    void body(const Source& source,const List& fields,std::size_t first,const std::vector<Parameter>& params,
              const Frame& outer,std::size_t through,unsigned depth) {
        if(first<fields.size()&&annotation(fields[first]))++first;
        if(first>=fields.size())reject("missing procedure body");
        Frame local{&outer,{}};
        for(const auto& param:params)local.locals.insert(param.name);
        sequence(source,fields,first,local,through,depth);
    }

    void expression(const Source& source,const Value& value,const Frame& scope,std::size_t through,unsigned depth) {
        if(depth>=128||++visited_>64000)reject("project syntax exceeds the checked complexity limit");
        if(std::holds_alternative<Symbol>(value.data)) {
            const auto& name=name_of(value);
            if(scope.shadows(name))return;
            if(const auto* declared=available(name,source.role,through)) {
                if(declared->kind==DeclarationKind::generic)select_name(source,value,name);
            } else check_primitive(name);
            return;
        }
        if(!std::holds_alternative<Pair>(value.data))return;
        const auto fields=fields_of(value);
        if(const auto* head=form_head(fields)) {
            if(*head=="quote") {
                if(fields.size()!=2)reject("malformed quote");
                return;
            }
            if(*head=="if"||*head=="do"||*head=="loop") {
                if((*head=="if"&&fields.size()!=4)||(*head=="loop"&&fields.size()<3))
                    reject("malformed control form");
                sequence(source,fields,1,scope,through,depth+1);
                return;
            }
            if(*head=="fn") {
                if(fields.size()<3)reject("malformed fn");
                body(source,fields,2,parameters(source.syntax,fields[1],false,true),scope,through,depth+1);
                return;
            }
            if(*head=="let"||*head=="let-values") {
                if(fields.size()<3)reject("malformed let");
                Frame nested{&scope,{}};
                for(const auto& item:fields_of(fields[1])) {
                    const auto binding=fields_of(item);
                    if(binding.size()!=2)reject("malformed let binding");
                    expression(source,binding[1],scope,through,depth+1);
                    const auto names=*head=="let-values"?fields_of(binding[0]):List{binding[0]};
                    for(const auto& token:names)
                        if(!nested.locals.insert(name_of(token)).second)reject("duplicate let binding");
                }
                sequence(source,fields,2,nested,through,depth+1);
                return;
            }
            if(*head=="set") {
                if(fields.size()!=3||!scope.shadows(name_of(fields[1])))
                    reject("global rebinding or malformed set");
                expression(source,fields[2],scope,through,depth+1);
                return;
            }
            if(syntax_names.contains(*head))reject("unsupported syntax "+*head);
            if(!scope.shadows(*head))
                if(const auto* callee=available(*head,source.role,through);
                   callee&&callee->kind==DeclarationKind::generic) {
                    if(fields.size()-1!=callee->arity)reject("generic call has incorrect arity");
                    select(source,value,*head);
                }
        }
        sequence(source,fields,0,scope,through,depth+1);
    }

    void scan_declaration(const Source& source,const Value& value,const List& fields,std::size_t position) {
        if(source.role==SourceRole::test)reject("test-local top-level declarations are unsupported");
        if(fields.size()<3)reject("malformed declaration");
        const auto& head=*form_head(fields);
        const auto& name=name_of(fields[1]);
        if(stock_names_.contains(name)||declarations_.contains(name))
            reject("duplicate declaration or stock shadow "+name);
        Declaration declaration{kind_of(head),source.role,position,0,{}};
        switch(declaration.kind) {
            case DeclarationKind::klass:{
                if(fields.size()!=4)reject("expected a plain class declaration");
                const auto parents=fields_of(fields[2]);
                if(parents.size()>1)reject("the stock class form supports at most one parent");
                if(!parents.empty()) {
                    const auto* parent=available(name_of(parents[0]),source.role,position);
                    if(!parent||parent->kind!=DeclarationKind::klass)reject("parent must be an earlier named class");
                    declaration.slots=parent->slots;
                }
                for(const auto& slot:fields_of(fields[3]))
                    if(!declaration.slots.insert(name_of(slot)).second)reject("duplicate or inherited slot");
                break;
            }
            case DeclarationKind::generic:
                if(fields.size()!=3)reject("expected a plain generic declaration");
                declaration.arity=parameters(source.syntax,fields[2],false,false).size();
                select_name(source,fields[1],name);
                select(source,value,name);
                break;
            case DeclarationKind::function:
                if(fields.size()<4)reject("missing function body");
                declaration.arity=parameters(source.syntax,fields[2],false,true).size();
                break;
            case DeclarationKind::value:
                if(fields.size()!=3)reject("malformed def");
                break;
        }
        declarations_.emplace(name,std::move(declaration));
    }

    void method(const Source& source,const Value& value,const List& fields,std::size_t position,const Frame& root) {
        if(source.role==SourceRole::test)reject("test-local method installation is unsupported");
        if(fields.size()<4)reject("malformed method declaration");
        const auto& name=name_of(fields[1]);
        const auto* generic=available(name,source.role,position);
        const auto params=parameters(source.syntax,fields[2],true,false);
        if(!generic||generic->kind!=DeclarationKind::generic||generic->arity!=params.size())
            reject("method must match the arity of an earlier named generic");
        std::vector<std::string> signature;
        List specializers;
        for(const auto& param:params) {
            if(!param.specializer.empty()) {
                const auto* klass=available(param.specializer,source.role,position);
                if(!klass||klass->kind!=DeclarationKind::klass)
                    reject("method specializer must be an earlier named class");
            }
            signature.push_back(param.specializer);
            specializers.emplace_back(param.specializer);
        }
        if(!dispatch_signatures_.emplace(name,std::move(signature)).second)
            reject("duplicate dispatch signature would replace a method");
        select_name(source,fields[1],name);
        select(source,value,name);
        const auto span=source.syntax.span(fields[1]);
        methods_[name].push_back({source.role,List{source.path,std::int64_t(span.begin),std::int64_t(span.end),
                                                   Value(std::move(specializers))}});
        body(source,fields,3,params,root,std::string::npos,1);
    }

public:
    Index(const Environment& stock,std::string_view active,std::size_t begin,std::size_t end)
        :stock_(stock),active_(active),chosen_{begin,end} {
        for(auto scope=&stock;scope;scope=scope->parent)
            for(const auto& [name,_]:scope->bindings)stock_names_.insert(name);
        for(const auto* head:{"defclass","defgeneric","defmethod","defn","def","fn","quote","let","let-values","if","do","loop","set"})
            native_pair::require_unshadowed_managed_syntax(stock_,head,"The stock syntax must not be rebound");
        editor_refactor_method_detail::require_stock<native_pair::ObjectClassEntry>(stock_,"class");
        editor_refactor_method_detail::require_stock<native_pair::GenericEntry>(stock_,"generic");
        editor_refactor_method_detail::require_stock<native_pair::AddMethodEntry>(stock_,"add-method");
    }

    List project(const List& files) {
        if(files.empty()||files.size()>8)reject("expected one to eight source snapshots");
        Names paths;
        bool saw_entry=false;
        std::vector<Source> sources;
        sources.reserve(files.size());
        for(const auto& file:files) {
            const auto fields=fields_of(file);
            if(fields.size()<2||fields.size()>3)reject("malformed source snapshot");
            const auto* path=std::get_if<Text>(&fields[0].data);
            const auto* bytes=std::get_if<Text>(&fields[1].data);
            if(!path||path->storage->empty()||path->storage->size()>2048||path->storage->find('\0')!=std::string::npos||
               !unicode::valid(*path->storage)||!bytes||bytes->storage->size()>64*1024||!paths.insert(*path->storage).second)
                reject("invalid or duplicate source snapshot");
            SourceRole role=SourceRole::library;
            if(fields.size()==3) {
                const auto* tag=std::get_if<Text>(&fields[2].data);
                if(tag&&*tag->storage=="entry"&&!saw_entry){role=SourceRole::entry;saw_entry=true;}
                else if(tag&&*tag->storage=="test")role=SourceRole::test;
                else reject("invalid source role");
            }
            sources.emplace_back(*path->storage,*bytes->storage,role);
            if(*path->storage==active_) {
                active_role_=role;
                chosen_=sources.back().syntax.selection(chosen_.begin,chosen_.end);
            }
        }
        if(!paths.contains(std::string(active_)))reject("active source is not in the project");

        std::size_t position=0;
        for(const auto& source:sources)
            for(const auto& value:source.syntax.forms()) {
                if(is_list(value)) {
                    const auto fields=list(value);
                    if(declaration_form(form_head(fields)))scan_declaration(source,value,fields,position);
                }
                ++position;
            }
        position=0;
        const Frame root{nullptr,{}};
        for(const auto& source:sources)
            for(const auto& value:source.syntax.forms()) {
                const auto fields=is_list(value)?list(value):List{};
                const auto* head=form_head(fields);
                if(head&&*head=="defmethod")method(source,value,fields,position,root);
                else if(head&&*head=="defn")
                    body(source,fields,3,parameters(source.syntax,fields[2],false,true),root,std::string::npos,1);
                else if(head&&*head=="def")expression(source,fields[2],root,position,1);
                else if(!declaration_form(head))expression(source,value,root,position,0);
                ++position;
            }

        if(selected_.empty())reject("select a declared generic name, method name, or direct generic call");
        List visible;
        if(const auto found=methods_.find(selected_);found!=methods_.end())
            for(auto& location:found->second)
                if(active_role_!=SourceRole::test||location.role==SourceRole::library)
                    visible.push_back(std::move(location.row));
        return visible;
    }
};
} // namespace editor_implementations_detail

// Input ((path UTF-8-source optional-entry-or-test-tag) ...), in project order.
// Result ((path start-byte end-byte (specializer ...)) ...), in declaration
// order. Empty specializer text means an unspecialized parameter. The rows are
// possible implementations, not a prediction of runtime dispatch.
inline List editor_implementations(const List& files,std::string_view active,std::size_t begin,
                                   std::size_t end,const Environment& stock) {
    return editor_implementations_detail::Index(stock,active,begin,end).project(files);
}

} // namespace lisp

#pragma once

// Checked lexical source locations for the editor. This reader does not run
// project code, user macros, reader extensions, or arbitrary runtime hooks.
#include "editor_refactor_syntax.hpp"
#include <functional>
#include <map>
#include <set>
#include <utility>

namespace lisp {
namespace editor_binding_detail {

inline const std::set<std::string> syntax_names{
    "and","case","catch","compile-time","cond","def","defclass","defcompiler-macro",
    "define","defgeneric","deflanguage","defmacro","defmethod","defn","defoperative",
    "defphase-module","defreader","defsetter","defsymbol","do","else","false","finally",
    "fn","for/list","handler-bind","handler-case","hygienic-quote","if","import","import-phase",
    "lambda","let","let*","let-values","load","loop","macro","nil","or","parallel","quasiquote",
    "quote","recur","require","restart-case","return","set","syntax-quote","true","try",
    "unit","unless","unquote","unquote-splicing","unwind-protect","when","with-syntax-context"
};

// Stock primitives whose ordinary runtime semantics do not look up arbitrary
// project names, import code, expand/evaluate syntax, or change bindings. This
// is an allowlist, not a blacklist of known reflection facilities.
inline const std::set<std::string> stock_primitives{
    "%","*","+","-","/","<","=",">","abs","append","apply","array","array?",
    "array-length","assert-equal","at","bigint","bigint?","bit-and","bit-not","bit-or","bit-xor",
    "boolean?","car","cdr","cons","cons?","eq?","filter","first","float?","fold-left",
    "funcall","function?","integer?","length","list","list?","map","not","null?","number?",
    "print","real-pow","rest","reverse","sqrt","string?","symbol?","text+","text-length",
    "type-of","unit?","values","with-at"
};

// These are installed by Studio after constructing the stock Runtime.
// Inspection cannot prove their behavior, but they are not unbound symbols.
inline const std::set<std::string> studio_host_names{"compile-file","load","net-request"};

using Binding = std::int64_t;
struct Frame {
    const Frame* parent = nullptr;
    std::map<std::string,Binding> names;
    Binding lookup(const std::string& name) const {
        for(auto scope=this;scope;scope=scope->parent)
            if(const auto found=scope->names.find(name);found!=scope->names.end())return found->second;
        return 0;
    }
};
enum class SourceRole { library, entry, test };
struct Source {
    std::string path;
    EditorRefactorSyntax syntax;
    SourceRole role;
    Source(std::string path,std::string_view text,SourceRole role)
        :path(std::move(path)),syntax(text),role(role){}
};

// Observers are inspection-only: an unbound name is reported rather than
// authorizing a refactoring, and no selected binding facts are ever returned.
struct InspectionObserver {
    virtual ~InspectionObserver() = default;
    virtual void unresolved(const Source&,const Value&,const std::string&,bool assignment)=0;
    virtual void signature(Binding,std::size_t arity)=0;
    virtual void assignment(Binding)=0;
    virtual void invocation(const Source&,const Value& operation,Binding,std::size_t arguments)=0;
    virtual bool observes_types() const { return false; }
    virtual void bound_reference(const Source&,const Value&,Binding) {}
    virtual void initializer(const Source&,Binding,const Value&) {}
    virtual void function_shape(const Source&,const Value&,Binding,
        const std::vector<std::pair<Binding,std::string_view>>&,
        std::string_view,const Value& final_expression) {}
    virtual void application(const Source&,const Value&,Binding) {}
    virtual void pruned_type_branch(const Value&) {}
};

struct InspectionStop : Error {
    std::string path;
    EditorRefactorSpan extent;
    InspectionStop(const Source& source,EditorRefactorSpan extent,const char* why)
        :Error(why),path(source.path),extent(extent){}
};

class Index {
    const Environment& stock_;
    InspectionObserver* observer_;
    std::string_view active_;
    EditorRefactorSpan chosen_;
    Frame globals_, test_globals_;
    Binding next_ = 1, selected_ = 0;
    std::size_t visited_ = 0;
    std::set<std::string> reserved_ = syntax_names, verified_stock_;
    List rows_;

    [[noreturn]] static void reject(const std::string& detail) {
        throw Error("Cannot verify symbol bindings: "+detail);
    }

    template<class Check>
    void located(const Source& source,const Value& form,Check&& check) {
        try {
            check();
        } catch(const InspectionStop&) {
            throw;
        } catch(const Error& problem) {
            if(!observer_)throw;
            throw InspectionStop(source,source.syntax.span(form),problem.what());
        }
    }

    bool has_stock_name(const std::string& name) const {
        for(auto* frame=&stock_;frame;frame=frame->parent)
            if(frame->bindings.contains(name))return true;
        return false;
    }

    void observed_initializer(const Source& source,Binding binding,const Value& value) {
        if(!observer_)return;
        if(observer_->observes_types())observer_->initializer(source,binding,value);
        if(!std::holds_alternative<Pair>(value.data)||!is_list(value))return;
        const auto fields=list(value);
        const auto* key=std::get_if<Symbol>(&fields[0].data);
        if(key&&key->name()=="fn"&&fields.size()>=3&&is_list(fields[1]))
            observer_->signature(binding,list(fields[1]).size());
    }

    static const std::string& name_of(const Value& token) {
        const auto* key=std::get_if<Symbol>(&token.data);
        if(!key||key->lexical_context)reject("expected a plain identifier");
        return key->name();
    }

    void occurrence(const Source& source,const Value& token,const std::string& name,
                    Binding binding,bool declaration) {
        const auto extent=source.syntax.span(token);
        if(source.syntax.text(extent)!=name)reject("identifier source span could not be verified");
        if(observer_)return;
        if(rows_.size()>=16000)reject("too many symbol occurrences");
        if(source.path==active_&&extent==chosen_) {
            if(selected_)reject("ambiguous token selection");
            selected_=binding;
        }
        rows_.emplace_back(List{binding,source.path,std::int64_t(extent.begin),
                                std::int64_t(extent.end),name,declaration});
    }

    Binding declaration(const Source& source,const Value& token,Frame& scope,bool global) {
        const auto name=name_of(token);
        if(name.empty()||name.front()==':'||name.front()=='&'||name.front()=='#'||
           syntax_names.contains(name))
            reject("unsupported binding name "+name);
        if((global&&reserved_.contains(name))||scope.names.contains(name))
            reject("duplicate or reserved declaration "+name);
        // Keep all bare names away from any replacement: this simple invariant
        // prevents capture in either direction without guessing at user intent.
        reserved_.insert(name);
        const auto binding=next_++;
        scope.names.emplace(name,binding);
        occurrence(source,token,name,binding,true);
        return binding;
    }

    void check_stock(const std::string& name) {
        if(verified_stock_.contains(name))return;
        if(!stock_primitives.contains(name)||!reserved_.contains(name))
            reject("external or unsupported reference "+name);
        const auto value=stock_.get(name);
        const auto* fn=std::get_if<std::shared_ptr<Function>>(&value.data);
        if(!fn||!*fn||!(*fn)->native||!(*fn)->body.empty()||(*fn)->replacement||(*fn)->macro||
           (*fn)->operative||(*fn)->symbol_macro||(*fn)->generic||(*fn)->evaluates_code||
           (*fn)->evaluates_in_closure)
            reject("non-stock primitive "+name);
        verified_stock_.insert(name);
    }

    void reference(const Source& source,const Value& token,const Frame& scope,bool write=false) {
        const auto name=name_of(token);
        if(const auto id=scope.lookup(name)) {
            occurrence(source,token,name,id,false);
            if(observer_) {
                if(write)observer_->assignment(id);
                else if(observer_->observes_types())observer_->bound_reference(source,token,id);
            }
        } else {
            if(observer_&&!has_stock_name(name)) {
                if(studio_host_names.contains(name))reject("unsupported Studio host reference "+name);
                if(source.syntax.text(source.syntax.span(token))!=name)
                    reject("identifier source span could not be verified");
                observer_->unresolved(source,token,name,write);
                return;
            }
            if(write)reject("assignment outside the checked project: "+name);
            check_stock(name);
            if(observer_&&observer_->observes_types())observer_->bound_reference(source,token,0);
        }
    }

    static bool annotation(const Value& value) {
        if(const auto* name=std::get_if<Symbol>(&value.data)) {
            if(!name->name().starts_with(':'))return false;
            if(name->name()!=":i64"&&name->name()!=":f64"&&name->name()!=":bool")
                reject("unsupported type annotation "+name->name());
            return true;
        }
        return false;
    }

    void body(const Source& source,const List& fields,std::size_t from,const Frame& scope,
              unsigned depth) {
        for(;from<fields.size();++from)expression(source,fields[from],scope,depth);
    }

    void function(const Source& source,const Value& form,const List& fields,std::size_t params,
                  const Frame& scope,unsigned depth,Binding named=0) {
        if(fields.size()<=params+1||!is_list(fields[params]))reject("malformed function");
        Frame nested{&scope,{}};
        const bool observed=observer_&&observer_->observes_types();
        std::vector<std::pair<Binding,std::string_view>> typed;
        for(const auto& item:list(fields[params])) {
            // Fixed-arity parameters can carry a native scalar type.
            if(std::holds_alternative<Pair>(item.data)) {
                if(!is_list(item))reject("malformed typed parameter");
                const auto pair=list(item);
                if(pair.size()!=2||!annotation(pair[1]))reject("malformed typed parameter");
                const auto parameter=declaration(source,pair[0],nested,false);
                if(observed)typed.emplace_back(parameter,name_of(pair[1]));
            } else {
                const auto parameter=declaration(source,item,nested,false);
                if(observed)typed.emplace_back(parameter,std::string_view{});
            }
        }
        auto first=params+1;
        std::string_view result_type;
        if(annotation(fields[first]))result_type=name_of(fields[first++]);
        if(first==fields.size())reject("function body is missing");
        if(observed)observer_->function_shape(source,form,named,typed,result_type,fields.back());
        body(source,fields,first,nested,depth);
    }

    void lexical_bindings(const Source& source,const List& fields,const Frame& outer,
                          bool multiple,unsigned depth) {
        if(fields.size()<3||!is_list(fields[1]))reject("malformed let binding list");
        Frame nested{&outer,{}};
        for(const auto& binding:list(fields[1])) {
            if(!is_list(binding))reject("malformed let binding");
            const auto pair=list(binding);
            if(pair.size()!=2)reject("malformed let binding");
            expression(source,pair[1],outer,depth);
            if(multiple) {
                if(!is_list(pair[0]))reject("let-values requires a list of binding names");
                for(const auto& name:list(pair[0]))declaration(source,name,nested,false);
            } else observed_initializer(source,declaration(source,pair[0],nested,false),pair[1]);
        }
        body(source,fields,2,nested,depth);
    }

    void expression(const Source& source,const Value& form,const Frame& scope,unsigned depth) {
        if(!observer_)expression_checked(source,form,scope,depth);
        else located(source,form,[&]{expression_checked(source,form,scope,depth);});
    }

    void expression_checked(const Source& source,const Value& form,const Frame& scope,unsigned depth) {
        if(depth>=128||++visited_>64000)reject("project syntax exceeds the checked complexity limit");
        if(std::holds_alternative<Symbol>(form.data)) {
            reference(source,form,scope);return;
        }
        if(!std::holds_alternative<Pair>(form.data))return; // literal
        if(!is_list(form))reject("improper application");
        const auto fields=list(form);
        const auto* head=std::get_if<Symbol>(&fields[0].data);
        if(head) {
            const auto& op=head->name();
            if(op=="quote") {
                if(fields.size()!=2)reject("malformed quote");
                return; // literal data is never rewritten or executed
            }
            if(op=="if") {
                if(fields.size()!=4)reject("malformed if");
                if(observer_&&observer_->observes_types()){
                    if(const auto* chosen=std::get_if<bool>(&fields[1].data))
                        observer_->pruned_type_branch(fields[*chosen?3:2]);
                    else if(std::holds_alternative<Nil>(fields[1].data))
                        observer_->pruned_type_branch(fields[2]);
                }
                body(source,fields,1,scope,depth+1);
                return;
            }
            if(op=="loop"||op=="do") {
                if(op=="loop"&&fields.size()<3)reject("malformed loop");
                body(source,fields,1,scope,depth+1);
                return;
            }
            if(op=="fn") {function(source,form,fields,1,scope,depth+1);return;}
            if(op=="let"||op=="let-values") {
                lexical_bindings(source,fields,scope,op=="let-values",depth+1);
                return;
            }
            if(op=="set") {
                if(fields.size()!=3)reject("malformed set");
                reference(source,fields[1],scope,true);
                expression(source,fields[2],scope,depth+1);
                return;
            }
            if(syntax_names.contains(op))reject("unsupported syntax "+op);
        }
        // Every callable value is constructed by these checked expressions
        // or taken from an admitted primitive; no reader/eval/foreign hooks.
        body(source,fields,0,scope,depth+1);
        if(observer_&&(!head||scope.lookup(head->name())||has_stock_name(head->name()))) {
            const auto binding=head?scope.lookup(head->name()):0;
            observer_->invocation(source,fields[0],binding,fields.size()-1);
            if(observer_->observes_types())observer_->application(source,form,binding);
        }
    }

    static bool global_definition(const Value& value) {
        if(!is_list(value))return false;
        const auto form=list(value);
        if(form.empty())return false;
        const auto* head=std::get_if<Symbol>(&form[0].data);
        return head&&(head->name()=="defn"||head->name()=="def");
    }

public:
    Index(const Environment& stock,std::string_view active,std::size_t begin,std::size_t end,
          InspectionObserver* observer=nullptr)
        :stock_(stock),observer_(observer),active_(active),chosen_{begin,end} {
        for(auto* frame=&stock;frame;frame=frame->parent)
            for(const auto& [name,_]:frame->bindings)reserved_.insert(name);
    }

    // Live diagnostics can retain the parsed syntax for type analysis and
    // show Reader errors in more than one file without parsing twice.
    static std::vector<Source> read_project(const List& files,
        const std::function<void(const std::string&,std::string_view,const Error&)>& parse_error={}) {
        if(files.empty()||files.size()>8)reject("expected one to eight source snapshots");
        std::set<std::string> paths;
        bool saw_entry=false;
        std::vector<Source> sources;
        sources.reserve(files.size());
        for(const auto& file:files) {
            if(!is_list(file))reject("malformed source snapshot");
            const auto row=list(file);
            if((row.size()!=2&&row.size()!=3)||!std::holds_alternative<Text>(row[0].data)||
               !std::holds_alternative<Text>(row[1].data))reject("malformed source snapshot");
            const auto& path=*std::get<Text>(row[0].data).storage;
            const auto& bytes=*std::get<Text>(row[1].data).storage;
            if(path.empty()||!paths.insert(path).second||bytes.size()>65536)reject("invalid source snapshot");
            auto role=SourceRole::library;
            if(row.size()==3) {
                if(!std::holds_alternative<Text>(row[2].data))reject("invalid source role");
                const auto& tag=*std::get<Text>(row[2].data).storage;
                if(tag=="entry"&&!saw_entry) {role=SourceRole::entry;saw_entry=true;}
                else if(tag=="test")role=SourceRole::test;
                else reject("invalid source role");
            }
            try { sources.emplace_back(path,bytes,role); }
            catch(const Error& error) {
                if(!parse_error)throw;
                parse_error(path,bytes,error);
            }
        }
        return sources;
    }

    List project(const List& files) { return project_sources(read_project(files)); }

    List project_sources(const std::vector<Source>& sources) {
        bool active_found=false;
        for(const auto& source:sources)
            if(source.path==active_){
                chosen_=source.syntax.selection(chosen_.begin,chosen_.end);
                active_found=true;
                break;
            }
        if(!observer_&&!active_found)reject("active source is not in the project");

        // Definitions share one root frame. An earlier closure can refer to
        // a definition later in source order without it being in scope earlier
        // at runtime. The unique slot still receives the same rename.
        for(const auto& source:sources)
            for(const auto& value:source.syntax.forms())
                if(global_definition(value)) located(source,value,[&]{
                    const auto form=list(value);
                    if(form.size()<3)reject("malformed top-level definition");
                    if(source.role==SourceRole::test)reject("test-local top-level definitions are not supported");
                    const auto binding=declaration(source,form[1],globals_,true);
                    if(observer_){
                        if(name_of(form[0])=="defn"&&is_list(form[2]))
                            observer_->signature(binding,list(form[2]).size());
                        else if(name_of(form[0])=="def"&&form.size()==3)
                            observed_initializer(source,binding,form[2]);
                    }
                    if(source.role==SourceRole::library) {
                        const auto& name=name_of(form[1]);
                        test_globals_.names.emplace(name,binding);
                    }
                });

        for(const auto& source:sources)
            for(const auto& value:source.syntax.forms()) {
                if(global_definition(value)) located(source,value,[&]{
                    const auto form=list(value);
                    if(name_of(form[0])=="defn")
                        function(source,value,form,2,globals_,1,globals_.lookup(name_of(form[1])));
                    else {
                        if(form.size()!=3)reject("malformed def");
                        expression(source,form[2],globals_,1);
                    }
                });
                else {
                    // Configured tests run with library sources only, not the
                    // entry file or separate test files. Locals in each test
                    // still get distinct IDs, just like locals elsewhere.
                    const auto& scope=source.role==SourceRole::test?test_globals_:globals_;
                    expression(source,value,scope,0);
                }
            }

        if(observer_)return {};
        if(!selected_)throw Error("Select exactly one declared project symbol or a use of it");
        List names;
        names.reserve(reserved_.size());
        for(const auto& word:reserved_)names.emplace_back(word);
        return {selected_,Value(std::move(rows_)),Value(std::move(names))};
    }
};

} // namespace editor_binding_detail

// Input: ((path, source-bytes, optional entry/test role) ...).
// Output: (selected-id, rows, reserved),
// with rows (binding-id, path, byte-start, byte-end, name, declaration?).
inline List editor_binding_index(const List& files,std::string_view active,
                                 std::size_t begin,std::size_t end,const Environment& stock) {
    return editor_binding_detail::Index(stock,active,begin,end).project(files);
}

} // namespace lisp

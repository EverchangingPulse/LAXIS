#pragma once

// Bounded type facts for a checked source snapshot. Type inference never
// evaluates an initializer, macro, function, or editor buffer.
#include "editor_inspections.hpp"
#include <cstdint>
#include <unordered_map>
#include <unordered_set>

namespace lisp {
namespace editor_live_detail {

using Binding = editor_binding_detail::Binding;
using Source = editor_binding_detail::Source;
using Key = const SourceOrigin*;
using Type = std::uint16_t;
using editor_inspection_detail::Finding;

constexpr Type unknown=0, integer_type=1<<0, float_type=1<<1, bigint_type=1<<2, bool_type=1<<3,
               text_type=1<<4, symbol_type=1<<5, nil_type=1<<6, unit_type=1<<7, list_type=1<<8,
               dotted_type=1<<9, function_type=1<<10;
constexpr Type numeric=integer_type|float_type|bigint_type, native_real=integer_type|float_type,
               proper_list=nil_type|list_type, pair_or_nil=proper_list|dotted_type;
constexpr std::size_t maximum_work=160000, maximum_token=4096;

inline Key key(const Value& value){return value.origin.get();}
inline Type annotation(std::string_view type) {
    if(type==":i64")return integer_type;
    if(type==":f64")return float_type;
    if(type==":bool")return bool_type;
    return unknown;
}
inline bool impossible(Type actual,Type expected) {return actual&&expected&&!(actual&expected);}

inline std::string type_label(Type types) {
    if(types==numeric)return "number";
    if(types==native_real)return "i64 or f64";
    if(types==proper_list)return "proper list";
    if(types==pair_or_nil)return "pair or nil";
    static constexpr std::string_view names[]{"i64","f64","bigint","Boolean","text","symbol",
                                               "nil","unit","nonempty list","dotted pair","function"};
    std::string out;
    for(unsigned i=0;i<std::size(names);++i)
        if(types&(Type{1}<<i)){
            if(!out.empty())out+=" or ";
            out+=names[i];
        }
    return out.empty()?"unknown value":out;
}

inline Type datum(const Value& value) {
    if(std::holds_alternative<std::int64_t>(value.data))return integer_type;
    if(std::holds_alternative<double>(value.data))return float_type;
    if(std::holds_alternative<BigInt>(value.data))return bigint_type;
    if(std::holds_alternative<bool>(value.data))return bool_type;
    if(std::holds_alternative<Text>(value.data))return text_type;
    if(std::holds_alternative<Symbol>(value.data))return symbol_type;
    if(std::holds_alternative<Nil>(value.data))return nil_type;
    if(std::holds_alternative<Unit>(value.data))return unit_type;
    if(std::holds_alternative<Pair>(value.data))return is_list(value)?list_type:dotted_type;
    return unknown;
}

// Bound pathological bare integer/identifier tokens before the non-linear
// arbitrary-precision parser reaches them. Quoted text and comments are
// skipped, and all reported positions remain on ASCII or UTF-8 boundaries.
inline std::optional<EditorRefactorSpan> oversized_token(std::string_view source) {
    bool text=false,escape=false,comment=false;
    std::size_t length=0;
    for(std::size_t i=0;i<source.size();++i){
        const unsigned char c=source[i];
        if(comment){if(c=='\n')comment=false;continue;}
        if(text){
            if(escape)escape=false;
            else if(c=='\\')escape=true;
            else if(c=='"')text=false;
            continue;
        }
        if(c==';'||c=='"'){comment=c==';';text=c=='"';length=0;}
        else if(std::isspace(c)||c=='('||c==')'||c=='['||c==']'||c=='\''||c=='`'||c==',')length=0;
        else if(++length>maximum_token){const auto start=i+1-length;return EditorRefactorSpan{start,start};}
    }
    return std::nullopt;
}

struct Rule {
    Type first=unknown, second=unknown, each=unknown, result=unknown;
    bool arithmetic=false, comparable=false;
};

inline Rule primitive(std::string_view name) {
    if(name=="+"||name=="-"||name=="*"||name=="/"||name=="%")
        return {numeric,numeric,unknown,unknown,true,false};
    if(name=="<"||name==">")return {numeric,numeric,unknown,bool_type,false,true};
    if(name=="=")return {unknown,unknown,unknown,bool_type,false,true};
    if(name=="sqrt")return {native_real,unknown,unknown,float_type};
    if(name=="real-pow")return {native_real,native_real,unknown,float_type};
    if(name=="car"||name=="cdr"||name=="first"||name=="rest")return {pair_or_nil};
    if(name=="length")return {proper_list,unknown,unknown,integer_type};
    if(name=="reverse")return {proper_list,unknown,unknown,proper_list};
    if(name=="append")return {unknown,unknown,proper_list,proper_list};
    if(name=="at")return {proper_list,integer_type};
    if(name=="bigint")return {integer_type|bigint_type|text_type,unknown,unknown,bigint_type};
    if(name=="text-length")return {text_type,unknown,unknown,integer_type};
    if(name=="text+")return {unknown,unknown,unknown,text_type};
    if(name=="eq?"||name=="not"||name=="null?"||name=="list?"||name=="cons?"||name=="string?"||
       name=="bigint?"||name=="symbol?"||name=="number?"||name=="float?"||name=="integer?"||
       name=="boolean?"||name=="unit?"||name=="assert-equal")
        return {unknown,unknown,unknown,bool_type};
    if(name=="type-of")return {unknown,unknown,unknown,symbol_type};
    return {};
}

inline bool unsupported_mix(Type lhs,Type rhs) {
    return (lhs==float_type&&rhs==bigint_type)||(lhs==bigint_type&&rhs==float_type);
}

inline Type arithmetic_result(Type lhs,Type rhs) {
    lhs=lhs?static_cast<Type>(lhs&numeric):numeric;
    rhs=rhs?static_cast<Type>(rhs&numeric):numeric;
    Type result=unknown;
    if((lhs&integer_type)&&(rhs&integer_type))result|=integer_type;
    if(((lhs&float_type)&&(rhs&native_real))||((rhs&float_type)&&(lhs&native_real)))result|=float_type;
    // Bigint arithmetic uses box() and retains the BigInt value type.
    constexpr Type exact=integer_type|bigint_type;
    if(((lhs&bigint_type)&&(rhs&exact))||((rhs&bigint_type)&&(lhs&exact)))result|=bigint_type;
    return result;
}

class LiveInspector : public editor_inspection_detail::Inspector {
    using Binding=editor_binding_detail::Binding;
    using Source=editor_binding_detail::Source;
    struct Expr {
        const Source* source;
        Value value;
    };
    struct Callable {
        Expr final_expression;
        std::string name;
        std::vector<Type> parameters;
        Type result;
    };
    struct Application {
        Expr expression;
        Binding binding;
    };
    const Environment& stock_;
    std::unordered_map<Key,Binding> references_;
    std::unordered_map<Binding,Type> parameters_;
    std::unordered_map<Binding,Expr> initializers_;
    std::unordered_map<Binding,Key> named_;
    std::unordered_map<Key,Callable> functions_;
    std::vector<Key> return_order_;
    std::unordered_set<Binding> reassigned_;
    std::unordered_map<Key,std::size_t> call_indices_;
    std::vector<Application> calls_;
    std::unordered_map<Key,Type> cached_;
    std::unordered_set<Key> resolving_, dead_;
    std::map<std::string,std::optional<editor_inspection_detail::Arity>> builtin_;
    std::map<std::string,Finding> incomplete_;
    std::vector<Finding> findings_;
    std::size_t work_=0;
    bool limit_=false;

    bool tick() {
        if(++work_<=maximum_work)return true;
        limit_=true;
        return false;
    }

    static const Symbol* as_name(const Value& value) {return std::get_if<Symbol>(&value.data);}

    const Callable* callable(Binding binding,const Value& operation) const {
        Key identity=key(operation);
        if(binding){
            if(reassigned_.contains(binding))return nullptr;
            if(const auto named=named_.find(binding);named!=named_.end())identity=named->second;
            else if(const auto initial=initializers_.find(binding);initial!=initializers_.end())
                identity=key(initial->second.value);
            else return nullptr;
        }
        if(const auto found=functions_.find(identity);found!=functions_.end())return &found->second;
        return nullptr;
    }

    const std::optional<editor_inspection_detail::Arity>& arity(const std::string& name){
        auto [it,first]=builtin_.try_emplace(name);
        if(first)it->second=editor_inspection_detail::known_stock_arity(stock_,name);
        return it->second;
    }

    void note(const Source& source,const Value& value) {
        if(!incomplete_.contains(source.path))
            incomplete_.emplace(source.path,Finding{source.path,source.syntax.span(value),"unsupported",
                "Some value types in this file depend on runtime data; only provable mismatches are reported."});
    }

    void finding(const Source& source,const Value& value,std::string message) {
        constexpr auto maximum=editor_inspection_detail::maximum_diagnostics;
        if(findings_.size()==maximum-1)
            findings_.push_back({source.path,source.syntax.span(value),"unsupported",
                "Stopped listing type findings at 256. Fix the listed issues and run the check again."});
        else if(findings_.size()<maximum-1)
            findings_.push_back({source.path,source.syntax.span(value),"error",std::move(message)});
    }

    Type infer(const Value& value,unsigned depth=0) {
        auto id=key(value);
        if(!id||depth>=128||!tick())return unknown;
        if(auto fact=cached_.find(id);fact!=cached_.end())return fact->second;
        if(!resolving_.insert(id).second)return unknown;
        const auto result=infer_inner(value,depth+1);
        resolving_.erase(id);
        cached_.emplace(id,result);
        return result;
    }

    Type infer_inner(const Value& value,unsigned depth) {
        if(as_name(value)){
            const auto found=references_.find(key(value));
            if(found==references_.end()||reassigned_.contains(found->second))return unknown;
            const auto binding=found->second;
            if(!binding||named_.contains(binding))return function_type;
            if(const auto parameter=parameters_.find(binding);parameter!=parameters_.end())return parameter->second;
            if(const auto initial=initializers_.find(binding);initial!=initializers_.end())
                return infer(initial->second.value,depth);
            return unknown;
        }
        if(!std::holds_alternative<Pair>(value.data))return datum(value);
        if(!is_list(value))return unknown;
        const auto fields=list(value);
        const auto* op=as_name(fields[0]);
        if(op){
            const auto& name=op->name();
            if(name=="quote"&&fields.size()==2)return datum(fields[1]);
            if(name=="if"&&fields.size()==4){
                if(const auto* chosen=std::get_if<bool>(&fields[1].data))
                    return infer(fields[*chosen?2:3],depth);
                if(std::holds_alternative<Nil>(fields[1].data))return infer(fields[3],depth);
                const auto on_true=infer(fields[2],depth),on_false=infer(fields[3],depth);
                return on_true&&on_false?static_cast<Type>(on_true|on_false):unknown;
            }
            if(name=="do")return fields.size()==1?unit_type:infer(fields.back(),depth);
            if(name=="let"||name=="let-values"||name=="set")return infer(fields.back(),depth);
            if(name=="fn")return function_type;
        }
        const auto applied=call_indices_.find(key(value));
        if(applied==call_indices_.end())return unknown;
        const auto binding=calls_[applied->second].binding;
        if(const auto fn=callable(binding,fields[0])){
            if(fn->parameters.size()!=fields.size()-1)return unknown;
            for(std::size_t i=1;i<fields.size();++i)
                if(fn->parameters[i-1]&&impossible(infer(fields[i],depth),fn->parameters[i-1]))return unknown;
            return fn->result;
        }
        if(binding||!op)return unknown;
        const auto& name=op->name();
        const auto& count=arity(name);
        if(!count||!count->accepts(fields.size()-1))return unknown;
        const auto rule=primitive(name);
        const auto lhs=fields.size()>1&&rule.first?infer(fields[1],depth):unknown;
        const auto rhs=fields.size()>2&&rule.second?infer(fields[2],depth):unknown;
        if(impossible(lhs,rule.first)||impossible(rhs,rule.second))return unknown;
        if(rule.each)
            for(std::size_t i=1;i<fields.size();++i)
                if(impossible(infer(fields[i],depth),rule.each))return unknown;
        if(rule.arithmetic||rule.comparable) {
            const auto a=lhs?lhs:infer(fields[1],depth),b=rhs?rhs:infer(fields[2],depth);
            if(unsupported_mix(a,b))return unknown;
            if(rule.arithmetic)return arithmetic_result(a,b);
        }
        if(name=="list"||name=="values")return fields.size()==1?nil_type:list_type;
        if(name=="print")return infer(fields[1],depth);
        if(name=="cons"){
            const auto tail=infer(fields[2],depth);
            if(tail&&(tail&~proper_list)==0)return list_type;
            if(tail&&(tail&proper_list)==0)return dotted_type;
            return list_type|dotted_type;
        }
        return rule.result;
    }

    bool argument(const Source& source,const Value& value,Type expected,std::string_view name,std::size_t index) {
        if(!expected)return false;
        const auto actual=infer(value);
        if(!actual){note(source,value);return false;}
        if(!impossible(actual,expected)){
            if(actual&~expected)note(source,value);
            return false;
        }
        finding(source,value,std::string(name)+" argument "+std::to_string(index)+" expects "+
            type_label(expected)+"; this expression has type "+type_label(actual)+".");
        return true;
    }

    void check(const Application& call) {
        if(dead_.contains(key(call.expression.value))||!tick())return;
        const auto fields=list(call.expression.value);
        const auto& source=*call.expression.source;
        const auto binding=call.binding;
        const auto* op=as_name(fields[0]);
        if(const auto fn=callable(binding,fields[0])) {
            if(fn->parameters.size()!=fields.size()-1)return; // existing arity check
            const auto& name=op?op->name():fn->name;
            for(std::size_t i=1;i<fields.size();++i)argument(source,fields[i],fn->parameters[i-1],name,i);
            return;
        }
        if(binding||!op)return;
        const auto& name=op->name();
        const auto& count=arity(name);
        if(!count||!count->accepts(fields.size()-1))return;
        const auto rule=primitive(name);
        if(!rule.first&&!rule.second&&!rule.each&&!rule.result&&!rule.arithmetic&&!rule.comparable&&
           name!="list"&&name!="values"&&name!="print"&&name!="cons")note(source,call.expression.value);
        bool mismatched=false;
        if(rule.first)mismatched|=argument(source,fields[1],rule.first,name,1);
        if(rule.second)mismatched|=argument(source,fields[2],rule.second,name,2);
        if(rule.each)
            for(std::size_t i=1;i<fields.size();++i)mismatched|=argument(source,fields[i],rule.each,name,i);
        if(!mismatched&&(rule.arithmetic||rule.comparable)&&unsupported_mix(infer(fields[1]),infer(fields[2])))
            finding(source,call.expression.value,
                name+" mixes bigint and f64 operands. This requires an explicit conversion.");
    }

public:
    explicit LiveInspector(const Environment& stock):Inspector(stock),stock_(stock){}

    bool observes_types() const override {return true;}
    void bound_reference(const Source&,const Value& token,Binding binding) override {
        references_.emplace(key(token),binding);
    }
    void initializer(const Source& source,Binding binding,const Value& value) override {
        initializers_.emplace(binding,Expr{&source,value});
    }
    void assignment(Binding binding) override {
        Inspector::assignment(binding);
        reassigned_.insert(binding);
    }
    void function_shape(const Source& source,const Value& form,Binding named,
        const std::vector<std::pair<Binding,std::string_view>>& parameters,
        std::string_view return_type,const Value& final_expression) override {
        Callable function{{&source,final_expression},"Anonymous function",{},annotation(return_type)};
        if(named){
            named_.emplace(named,key(form));
            function.name=symbol(list(form)[1]);
        }
        for(const auto& [binding,type_name]:parameters){
            const auto type=annotation(type_name);
            function.parameters.push_back(type);
            if(type)parameters_.emplace(binding,type);
        }
        if(function.result)return_order_.push_back(key(form));
        functions_.emplace(key(form),std::move(function));
    }
    void application(const Source& source,const Value& form,Binding binding) override {
        call_indices_.emplace(key(form),calls_.size());
        calls_.push_back({{&source,form},binding});
    }

    void pruned_type_branch(const Value& branch) override {
        std::vector<const Value*> pending{&branch};
        while(!pending.empty()){
            const auto* node=pending.back();
            pending.pop_back();
            if(const auto id=key(*node);id&&!dead_.insert(id).second)continue;
            if(const auto* pair=std::get_if<Pair>(&node->data)){
                pending.push_back(&(*pair)->head);
                pending.push_back(&(*pair)->tail);
            }
        }
    }

    std::vector<Finding> type_findings(const std::string& active) {
        for(const auto& call:calls_){
            check(call);
            if(limit_)break;
        }
        if(!limit_)
            for(const auto id:return_order_){
                if(dead_.contains(id))continue;
                if(!tick())break;
                const auto& callable=functions_.at(id);
                const auto& result=callable.final_expression;
                const auto actual=infer(result.value);
                if(!actual)note(*result.source,result.value);
                else if(impossible(actual,callable.result))
                    finding(*result.source,result.value,callable.name+" must return "+type_label(callable.result)+
                        "; this expression has type "+type_label(actual)+".");
                else if(actual&~callable.result)note(*result.source,result.value);
            }
        for(auto& [_,finding]:incomplete_)findings_.push_back(std::move(finding));
        if(limit_)findings_.push_back({active,{0,0},"unsupported","Live type analysis reached its work limit."});
        return std::move(findings_);
    }
};
} // namespace editor_live_detail

// Input is an immutable ordered project snapshot. Bytes in findings refer to
// this exact revision, so the caller must discard results after any editor
// or scope change. Without enough context for a complete project, only Reader
// checks are returned. No module, macro or project function is executed.
inline List editor_live_diagnostics(const List& files,std::string_view active_path,
        const Environment& stock,bool complete_project=true) {
    using namespace editor_live_detail;
    using namespace editor_inspection_detail;
    if(files.empty()||files.size()>8)throw Error("Live diagnostics expect one to eight source snapshots.");
    const auto active=std::string(active_path);
    bool active_seen=false;
    std::vector<Finding> findings;
    for(const auto& file:files){
        if(!is_list(file))throw Error("Invalid live diagnostics source snapshot.");
        const auto record=list(file);
        if(record.size()!=2&&record.size()!=3)throw Error("Invalid live diagnostics source row.");
        const auto* path=std::get_if<Text>(&record[0].data);
        const auto* bytes=std::get_if<Text>(&record[1].data);
        if(!path||path->storage->empty()||path->storage->size()>2048||!bytes||bytes->storage->size()>65536)
            throw Error("Invalid or oversized live diagnostics source snapshot.");
        active_seen|=*path->storage==active;
        if(const auto span=oversized_token(*bytes->storage))
            findings.push_back({*path->storage,*span,"unsupported",
                "Live diagnostics skip tokens longer than 4096 bytes."});
    }
    if(!active_seen)throw Error("The active source is not in this diagnostics snapshot.");
    if(!findings.empty())return rows(std::move(findings));
    auto sources=editor_binding_detail::Index::read_project(files,
        [&](const std::string& path,std::string_view bytes,const Error& problem){
            findings.push_back(parse_issue(path,bytes,problem.what()));
        });
    if(!findings.empty())return rows(std::move(findings));
    if(!complete_project)return rows({{active,{0,0},"unsupported",
        "Syntax only: a complete project snapshot is needed to check bindings and types."}});

    LiveInspector inspector(stock);
    try {
        (void)editor_binding_detail::Index(stock,{},0,0,&inspector).project_sources(sources);
    } catch(const editor_binding_detail::InspectionStop& problem) {
        const std::string_view why=problem.what();
        const auto severity=why.find("malformed ")!=std::string_view::npos?"error":"unsupported";
        return rows({{problem.path,problem.extent,severity,problem.what()}});
    }
    auto typed=inspector.type_findings(active);
    for(const auto& value:inspector.finish()){
        const auto row=list(value);
        typed.push_back({*std::get<Text>(row[0].data).storage,
            {static_cast<std::size_t>(integer(row[1])),static_cast<std::size_t>(integer(row[2]))},
            *std::get<Text>(row[3].data).storage,*std::get<Text>(row[4].data).storage});
    }
    std::stable_sort(typed.begin(),typed.end(),[](const Finding& lhs,const Finding& rhs){
        return std::tie(lhs.path,lhs.span.begin,lhs.span.end)<std::tie(rhs.path,rhs.span.begin,rhs.span.end);
    });
    if(typed.size()>maximum_diagnostics){
        typed.resize(maximum_diagnostics-1);
        typed.push_back({active,{0,0},"unsupported","Only the first 255 live diagnostics are shown."});
    }
    return rows(std::move(typed));
}
} // namespace lisp

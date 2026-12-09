#pragma once

// Read-only editor diagnostics. Project files are data: the stock Reader and
// the same lexical resolver used for Rename inspect them without evaluation.
#include "editor_binding_index.hpp"
#include "native-pair-bindings.hpp"

#include <algorithm>
#include <charconv>
#include <optional>
#include <tuple>

namespace lisp {
namespace editor_inspection_detail {

constexpr std::size_t maximum_diagnostics=256;
constexpr std::size_t maximum_calls=16000;

struct Finding {
    std::string path;
    EditorRefactorSpan span;
    std::string severity, message;

    Value row() const {
        return List{path,std::int64_t(span.begin),std::int64_t(span.end),severity,message};
    }
};

inline List rows(std::vector<Finding> findings) {
    std::stable_sort(findings.begin(),findings.end(),[](const Finding& lhs,const Finding& rhs){
        return std::tie(lhs.path,lhs.span.begin,lhs.span.end)<std::tie(rhs.path,rhs.span.begin,rhs.span.end);
    });
    List result;
    result.reserve(findings.size());
    for(const auto& finding:findings)result.push_back(finding.row());
    return result;
}

inline bool read_positive(std::string_view& input,std::size_t& out) {
    const auto colon=input.find(':');
    if(colon==std::string_view::npos||colon==0)return false;
    const auto* delimiter=input.data()+colon;
    const auto [end,error]=std::from_chars(input.data(),delimiter,out);
    if(error!=std::errc{}||end!=delimiter||out==0)return false;
    input.remove_prefix(colon+1);
    return true;
}

inline Finding parse_issue(const std::string& path,std::string_view bytes,std::string_view problem) {
    constexpr std::string_view prefix="<editor-refactor>:";
    EditorRefactorSpan span{0,0};
    std::string_view message=problem;
    std::string severity="unsupported";
    if(message.starts_with(prefix)){
        message.remove_prefix(prefix.size());
        std::size_t line=0,column=0;
        if(!read_positive(message,line)||!read_positive(message,column))message=problem;
        else {
            if(message.starts_with(' '))message.remove_prefix(1);
            severity="error";
            std::size_t line_start=0;
            for(std::size_t n=1;n<line;++n){
                const auto lf=bytes.find('\n',line_start);
                if(lf==std::string_view::npos){line_start=bytes.size();break;}
                line_start=lf+1;
            }
            const auto nl=bytes.find('\n',line_start);
            const auto line_end=nl==std::string_view::npos?bytes.size():nl;
            auto at=line_start+std::min(column-1,line_end-line_start);
            // Reader messages describe its cursor, usually after the
            // offending delimiter. Always navigate on a UTF-8 boundary.
            while(at>line_start&&at<bytes.size()&&(static_cast<unsigned char>(bytes[at])&0xc0)==0x80)--at;
            span={at,at};
            if(at>line_start&&(message.starts_with("unexpected )")||message.starts_with("unexpected ]")||
               message.find("mismatched")!=std::string_view::npos)&&(bytes[at-1]==')'||bytes[at-1]==']'))
                span={at-1,at};
            constexpr std::string_view reader_extension="reader extension unavailable: ";
            if(message.starts_with(reader_extension)){
                severity="unsupported";
                const auto token=message.substr(reader_extension.size());
                if(token.size()<=at&&bytes.substr(at-token.size(),token.size())==token)span={at-token.size(),at};
                return {path,span,severity,"Reader extensions are not executed by Inspect Code."};
            }
        }
    }
    return {path,span,severity,std::string(message)};
}

struct Arity {
    std::size_t minimum;
    std::optional<std::size_t> maximum;

    bool accepts(std::size_t actual) const {return actual>=minimum&&(!maximum||actual<=*maximum);}
    std::string message(std::string_view name,std::size_t actual) const {
        auto expected=std::to_string(minimum);
        if(!maximum)expected="at least "+expected;
        else if(*maximum!=minimum)expected+=" to "+std::to_string(*maximum);
        return std::string(name)+" expects "+expected+(minimum==1&&(!maximum||maximum==1)?" argument":" arguments")+
            "; this call supplies "+std::to_string(actual)+".";
    }
};

inline std::optional<Arity> known_stock_arity(const Environment& stock,const std::string& name){
    using namespace native_pair;
    using P=Primitive;
    // Fingerprint exact stock bindings before using fixed arities. Future
    // rebound or expanded primitives must not inherit these diagnostics.
    static const std::map<std::string,std::pair<P,Arity>> signatures{
        {"cons",{P::Cons,{2,2}}},{"car",{P::Car,{1,1}}},{"cdr",{P::Cdr,{1,1}}},
        {"first",{P::First,{1,1}}},{"rest",{P::Rest,{1,1}}},{"list",{P::List,{0,std::nullopt}}},
        {"list?",{P::IsList,{1,1}}},{"cons?",{P::IsCons,{1,1}}},{"length",{P::Length,{1,1}}},
        {"reverse",{P::Reverse,{1,1}}},{"append",{P::Append,{0,std::nullopt}}},
        {"eq?",{P::IdentityEqual,{2,2}}},{"bigint",{P::ToBigInt,{1,1}}},
        {"string?",{P::IsString,{1,1}}},{"bigint?",{P::IsBigInt,{1,1}}},
        {"symbol?",{P::IsSymbol,{1,1}}},{"number?",{P::IsNumber,{1,1}}},
        {"float?",{P::IsFloat,{1,1}}},{"integer?",{P::IsInteger,{1,1}}},
        {"boolean?",{P::IsBoolean,{1,1}}},{"not",{P::LogicalNot,{1,1}}},{"null?",{P::IsNull,{1,1}}},
        {"=",{P::NumericEqual,{2,2}}},{"<",{P::Less,{2,2}}},{">",{P::Greater,{2,2}}},
        {"/",{P::Divide,{2,2}}},{"%",{P::Remainder,{2,2}}},{"+",{P::Add,{2,2}}},
        {"-",{P::Subtract,{2,2}}},{"*",{P::Multiply,{2,2}}},{"sqrt",{P::Sqrt,{1,1}}},
        {"real-pow",{P::RealPow,{2,2}}}
    };
    if(const auto found=signatures.find(name);found!=signatures.end())
        return bindings_match(stock,mask(found->second.first))?std::optional<Arity>(found->second.second):std::nullopt;
    if(name=="print"&&canonical_runtime_observation(stock,RuntimeObservation::Print))return Arity{1,1};
    if(name=="assert-equal"&&canonical_runtime_observation(stock,RuntimeObservation::AssertEqual))return Arity{2,2};
    if(name=="type-of"&&canonical_type_of(stock))return Arity{1,1};
    if(name=="values"&&canonical_values(stock))return Arity{0,std::nullopt};
    if(name=="at"&&canonical_at(stock))return Arity{2,2};
    if(name=="map"&&canonical_map(stock))return Arity{2,std::nullopt};
    if(name=="filter"&&canonical_filter(stock))return Arity{2,2};
    if(name=="text-length"&&canonical_text_length(stock))return Arity{1,1};
    if(name=="text+"&&canonical_text_plus(stock))return Arity{0,std::nullopt};
    if(name=="unit?"&&canonical_unit_predicate(stock))return Arity{1,1};
    if(name=="apply"&&canonical_forwarding_call(stock,ForwardingCall::Apply))return Arity{2,std::nullopt};
    if(name=="funcall"&&canonical_forwarding_call(stock,ForwardingCall::Funcall))return Arity{1,std::nullopt};
    return std::nullopt;
}

class Inspector : public editor_binding_detail::InspectionObserver {
    using Binding=editor_binding_detail::Binding;
    using Source=editor_binding_detail::Source;
    struct Call {
        std::string path, name;
        EditorRefactorSpan span;
        Binding binding;
        std::size_t arguments;
        std::optional<Arity> immediate;
    };
    const Environment& stock_;
    std::map<Binding,std::size_t> signatures_;
    std::set<Binding> reassigned_;
    std::set<std::string> unverified_calls_;
    std::vector<Finding> findings_;
    std::vector<Call> calls_;

    void finding(const std::string& path,EditorRefactorSpan span,std::string severity,std::string message) {
        if(findings_.size()==maximum_diagnostics-1){
            findings_.push_back({path,span,"unsupported",
                "Stopped listing findings at 256. Fix the listed issues and run Inspect Code again."});
        } else if(findings_.size()<maximum_diagnostics-1)
            findings_.push_back({path,span,std::move(severity),std::move(message)});
    }

    void unknown_call(const Call& call) {
        if(unverified_calls_.insert(call.path).second)
            finding(call.path,call.span,"unsupported",
                "Some calls in this file do not have a verified static argument count.");
    }

public:
    explicit Inspector(const Environment& stock):stock_(stock){}

    void unresolved(const Source& source,const Value& token,const std::string& name,bool assignment) override {
        finding(source.path,source.syntax.span(token),"error",
            assignment?"Cannot set unbound symbol "+name+".":"Unbound symbol: "+name+".");
    }
    void signature(Binding binding,std::size_t arity) override {signatures_.emplace(binding,arity);}
    void assignment(Binding binding) override {reassigned_.insert(binding);}

    void invocation(const Source& source,const Value& operation,Binding binding,std::size_t arguments) override {
        if(calls_.size()>=maximum_calls)throw Error("Too many calls for the static argument-count analysis.");
        const auto span=source.syntax.span(operation);
        std::optional<Arity> lambda;
        std::string name="computed call";
        if(const auto* key=std::get_if<Symbol>(&operation.data))name=key->name();
        else if(std::holds_alternative<Pair>(operation.data)&&is_list(operation)){
            const auto fields=list(operation);
            const auto* key=std::get_if<Symbol>(&fields[0].data);
            if(key&&key->name()=="fn"&&fields.size()>=3&&is_list(fields[1])){
                const auto count=list(fields[1]).size();
                lambda=Arity{count,count};
                name="Anonymous function";
            }
        }
        calls_.push_back({source.path,std::move(name),span,binding,arguments,lambda});
    }

    List finish() {
        std::map<std::string,std::optional<Arity>> stock_signatures;
        for(const auto& call:calls_){
            auto arity=call.immediate;
            if(!arity&&call.binding){
                const auto signature=signatures_.find(call.binding);
                if(!reassigned_.contains(call.binding)&&signature!=signatures_.end())
                    arity=Arity{signature->second,signature->second};
            } else if(!arity){
                auto [it,new_name]=stock_signatures.try_emplace(call.name);
                if(new_name)it->second=known_stock_arity(stock_,call.name);
                arity=it->second;
            }
            if(!arity)unknown_call(call);
            else if(!arity->accepts(call.arguments))
                finding(call.path,call.span,"error",arity->message(call.name,call.arguments));
            else if(!call.binding&&(call.name=="apply"||call.name=="funcall"))
                unknown_call(call); // The wrapper arity does not prove its target's.
        }
        return rows(std::move(findings_));
    }
};

} // namespace editor_inspection_detail

// The fifth column is the user-facing diagnostic. A zero-width byte range
// represents a position or EOF. No edits are ever offered. An unsupported
// construct that could change name resolution suppresses all semantic
// conclusions until the project scope is sound again.
inline List editor_inspect(const List& files,const Environment& stock) {
    using namespace editor_inspection_detail;
    if(files.empty()||files.size()>8)throw Error("Inspect Code expects one to eight checked source snapshots.");
    std::vector<Finding> parse_findings;
    for(const auto& file:files){
        if(!is_list(file))throw Error("Invalid Inspect Code source snapshot.");
        const auto record=list(file);
        if(record.size()!=2&&record.size()!=3)throw Error("Invalid Inspect Code source row.");
        const auto* path=std::get_if<Text>(&record[0].data);
        const auto* bytes=std::get_if<Text>(&record[1].data);
        if(!path||path->storage->empty()||!bytes||bytes->storage->size()>65536)
            throw Error("Invalid or oversized Inspect Code source snapshot.");
        try {(void)EditorRefactorSyntax(*bytes->storage);}
        catch(const Error& e){parse_findings.push_back(parse_issue(*path->storage,*bytes->storage,e.what()));}
    }
    if(!parse_findings.empty())return rows(std::move(parse_findings));

    Inspector reporter(stock);
    try {
        (void)editor_binding_detail::Index(stock,{},0,0,&reporter).project(files);
        return reporter.finish();
    } catch(const editor_binding_detail::InspectionStop& problem) {
        // Malformed supported syntax is a real error; unknown constructs
        // and legal-but-unmodelled binding shapes are coverage gaps.
        const std::string_view why=problem.what();
        const auto severity=why.find("malformed ")!=std::string_view::npos?"error":"unsupported";
        return rows({{problem.path,problem.extent,severity,problem.what()}});
    }
}
} // namespace lisp

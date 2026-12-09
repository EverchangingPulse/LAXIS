#pragma once

// Resolve first with the shared project binding index. Never evaluate editor
// source: even the arithmetic body is inspected as ordinary reader data.
#include "editor_binding_index.hpp"
#include "editor_refactor_method_authority.hpp"
#include <algorithm>
#include <map>
#include <set>

namespace lisp {
namespace editor_inline_detail {
inline const std::string& text(const Value& value) {
    const auto* string=std::get_if<Text>(&value.data);
    if(!string)throw Error("Invalid text snapshot for Inline");
    return *string->storage;
}

struct File {
    std::string path;
    EditorRefactorSyntax syntax;
    File(const List& row) : path(text(row.at(0))), syntax(text(row.at(1))) {}
};

inline const Symbol* name(const Value& v) {
    const auto* s=std::get_if<Symbol>(&v.data);
    return s && !s->lexical_context?s:nullptr;
}
inline bool is(const Value& v,std::string_view expected) {
    const auto* s=name(v);
    return s&&s->name()==expected;
}
inline bool scalar(const Value& value) {
    return std::holds_alternative<std::int64_t>(value.data)||std::holds_alternative<double>(value.data)||
        std::holds_alternative<bool>(value.data)||std::holds_alternative<Nil>(value.data)||
        std::holds_alternative<Unit>(value.data)||std::holds_alternative<Text>(value.data);
}
inline bool bracketed(std::string_view s) {
    return !s.empty()&&(s.front()=='('||s.front()=='[');
}

// Recursively walk stock reader forms. Quoted data is deliberately opaque.
template<class Callback>
void visit(const EditorRefactorSyntax& syntax,const Value& value,Callback&& cb,unsigned depth=0) {
    if(depth>128)throw Error("Inline: the source is nested too deeply");
    if(!std::holds_alternative<Pair>(value.data)||!is_list(value))return;
    const auto row=list(value);
    if(row.empty()||is(row[0],"quote"))return;
    cb(row,syntax.span(value));
    for(const auto& item:row)visit(syntax,item,cb,depth+1);
}

inline bool matching(const EditorRefactorSyntax& s,const Value& v,EditorRefactorSpan wanted) {
    return name(v)&&v.origin&&s.span(v)==wanted;
}
inline void whitespace(std::string_view s) {
    if(std::any_of(s.begin(),s.end(),[](char c){return c!=' '&&c!='\t'&&c!='\r'&&c!='\n'&&c!='\v'&&c!='\f';}))
        throw Error("Inline would discard commentary between call elements. Move the comments outside the call first.");
}
inline void require_operator(const Environment& stock,const std::string& op) {
    using namespace native_pair;
    using editor_refactor_method_detail::require_stock;
    if(op=="+")require_stock<AddEntry>(stock,op.c_str());
    else if(op=="-")require_stock<SubtractEntry>(stock,op.c_str());
    else if(op=="*")require_stock<MultiplyEntry>(stock,op.c_str());
    else if(op=="/")require_stock<DivideEntry>(stock,op.c_str());
    else if(op=="=")require_stock<NumericEqualEntry>(stock,op.c_str());
    else if(op=="<")require_stock<LessEntry>(stock,op.c_str());
    else if(op==">")require_stock<GreaterEntry>(stock,op.c_str());
    else throw Error("Inline requires a function body without free or dynamic references.");
}

// Alpha-convert only actual parameter reads in this deliberately restricted
// body (no setters, nested binders, dynamic calls or quoted symbols).
inline void body_tokens(const EditorRefactorSyntax& syntax,const Value& v,const Environment& stock,
        const std::map<std::string,std::string>& fresh,const std::set<std::string>& rebound,
        std::vector<std::pair<EditorRefactorSpan,std::string>>& tokens,unsigned depth=0) {
    if(depth>128)throw Error("Inline: the function body is nested too deeply");
    if(scalar(v))return;
    if(const auto* sym=name(v)) {
        const auto found=fresh.find(sym->name());
        if(found==fresh.end())throw Error("Inline requires a function body without free or dynamic references.");
        const auto span=syntax.span(v);
        if(syntax.text(span)!=sym->name())throw Error("Inline requires plain parameter references.");
        tokens.emplace_back(span,found->second);
        return;
    }
    if(!std::holds_alternative<Pair>(v.data)||!is_list(v))throw Error("Inline requires a plain scalar expression.");
    const auto xs=list(v);
    const auto* op=xs.empty()?nullptr:name(xs[0]);
    if(!op||!bracketed(syntax.text(syntax.span(v))))
        throw Error("Inline requires a plain scalar expression.");
    if(op->name()=="if") {
        if(xs.size()!=4)throw Error("Inline requires a complete conditional.");
    } else {
        if(fresh.contains(op->name())||rebound.contains(op->name()))
            throw Error("Inline cannot prove the same arithmetic binding at the use site.");
        require_operator(stock,op->name());
    }
    for(std::size_t i=1;i<xs.size();++i)body_tokens(syntax,xs[i],stock,fresh,rebound,tokens,depth+1);
}

inline void generated_name(std::string& out,std::set<std::string>& unavailable,std::size_t& next) {
    do {
        if(next>100000)throw Error("Inline ran out of fresh parameter names");
        out="inline-argument-"+std::to_string(++next);
    } while(!unavailable.insert(out).second);
}
} // namespace editor_inline_detail

inline List editor_inline(const List& records,std::string_view active,std::size_t begin,std::size_t end,
                          const Environment& stock) {
    using namespace editor_inline_detail;
    if(records.empty()||records.size()>8)throw Error("Inline needs a closed project of up to eight sources");
    std::vector<File> files;
    files.reserve(records.size());
    const File* source=nullptr;
    for(const auto& entry:records){
        const auto row=list(entry);
        if(row.size()<2||row.size()>3||text(row[1]).size()>64*1024)throw Error("Invalid source snapshot for Inline");
        files.emplace_back(row);
        if(files.back().path==active)source=&files.back();
    }
    if(!source)throw Error("The selected source is not in the project graph.");
    const auto selected=source->syntax.selection(begin,end);
    List call;
    auto call_span=selected;
    auto token=selected;
    for(const auto& root:source->syntax.forms()){
        visit(source->syntax,root,[&](const List& xs,EditorRefactorSpan region){
            if(!name(xs[0])||!xs[0].origin)return;
            const auto head=source->syntax.span(xs[0]);
            if((selected==region||selected==head)&&bracketed(source->syntax.text(region))){
                token=head;
                call=xs;
                call_span=region;
            }
        });
    }
    const auto facts=editor_binding_index(records,active,token.begin,token.end,stock);
    const auto id=std::get<std::int64_t>(facts.at(0).data);
    const File* declared_file=nullptr;
    EditorRefactorSpan declaration{};
    bool selected_declaration=false;
    std::set<std::string> unavailable,rebound;
    for(const auto& word:list(facts.at(2)))unavailable.insert(text(word));
    std::map<std::string,std::set<std::size_t>> targets;
    for(const auto& item:list(facts.at(1))){
        const auto row=list(item);
        const auto path=text(row.at(1));
        const auto first=static_cast<std::size_t>(std::get<std::int64_t>(row.at(2).data));
        const auto last=static_cast<std::size_t>(std::get<std::int64_t>(row.at(3).data));
        const auto prop=text(row.at(4));
        const auto is_definition=std::get<bool>(row.at(5).data);
        if(is_definition)rebound.insert(prop);
        if(std::get<std::int64_t>(row.at(0).data)!=id)continue;
        if(!is_definition)targets[path].insert(first);
        else {
            for(const auto& candidate:files)if(candidate.path==path)declared_file=&candidate;
            declaration={first,last};
            selected_declaration=path==active&&declaration==token;
        }
    }
    if(!declared_file||selected_declaration)throw Error("Select the use of a local binding or a call to a project function.");

    // Even a write after the selected use may run before it via a loop or
    // closure. Suppress the operation if any actual use resolves as a write.
    for(const auto& file:files){
        const auto refs=targets.find(file.path);
        if(refs==targets.end())continue;
        for(const auto& root:file.syntax.forms()){
            visit(file.syntax,root,[&](const List& xs,EditorRefactorSpan){
                if(is(xs[0],"set")&&xs.size()>=2&&name(xs[1])&&xs[1].origin&&
                   refs->second.contains(file.syntax.span(xs[1]).begin))
                    throw Error("Inline is unavailable for bindings that can be reassigned.");
            });
        }
    }

    auto edit=[&](EditorRefactorSpan region,std::string inserted){
        const std::string before(source->syntax.text(region));
        if(before==inserted)throw Error("No Inline change is needed.");
        return List{Value(List{std::string(active),static_cast<std::int64_t>(region.begin),
                               static_cast<std::int64_t>(region.end),before,std::move(inserted)})};
    };

    const auto& def=declared_file->syntax;
    // Look up an actual let declaration (never an identically spelled binder).
    if(call.empty()){
        for(const auto& root:def.forms()){
            std::string literal;
            visit(def,root,[&](const List& xs,EditorRefactorSpan){
                if(!is(xs[0],"let")||xs.size()<3||!is_list(xs[1]))return;
                for(const auto& binding:list(xs[1])){
                    if(!is_list(binding))continue;
                    const auto fields=list(binding);
                    if(fields.size()!=2||!matching(def,fields[0],declaration))continue;
                    if(!scalar(fields[1]))
                        throw Error("Inline Binding currently needs a let binding initialized with a scalar literal.");
                    literal=def.text(def.span(fields[1]));
                }
            });
            if(!literal.empty())return edit(selected,std::move(literal));
        }
        throw Error("Select an immutable literal let reference or a direct function call.");
    }

    // Substituting at an earlier occurrence could otherwise remove a
    // not-yet-defined error. This also excludes self-inlining.
    if(declared_file>source||(declared_file==source&&declaration.begin>=call_span.begin))
        throw Error("Inline Function requires the declaration to precede the selected call.");
    for(const auto& root:def.forms()){
        if(!std::holds_alternative<Pair>(root.data)||!is_list(root))continue;
        const auto fields=list(root);
        if(fields.size()<4||!is(fields[0],"defn")||!matching(def,fields[1],declaration))continue;
        if(fields.size()!=4||!is_list(fields[2])||(declared_file==source&&def.span(root).end>call_span.begin))
            throw Error("Inline Function requires a prior plain defn with one body expression.");
        const auto params=list(fields[2]);
        if(params.size()+1!=call.size())throw Error("The selected call has a different number of arguments.");
        if(!bracketed(def.text(def.span(fields[2]))))throw Error("A plain parameter list is required.");
        std::map<std::string,std::string> fresh;
        std::vector<std::string> argument_names;
        std::size_t next=0;
        for(const auto& param:params){
            const auto* s=name(param);
            if(!s||s->name().empty()||s->name().front()==':'||s->name().front()=='&')
                throw Error("Inline Function requires plain untyped parameters.");
            std::string generated;
            generated_name(generated,unavailable,next);
            if(!fresh.emplace(s->name(),generated).second)throw Error("Duplicate function parameter.");
            argument_names.push_back(std::move(generated));
        }
        std::vector<std::pair<EditorRefactorSpan,std::string>> tokens;
        body_tokens(def,fields[3],stock,fresh,rebound,tokens);
        auto body_span=def.span(fields[3]);
        std::string body(def.text(body_span));
        std::sort(tokens.begin(),tokens.end(),[](const auto& a,const auto& b){return a.first.begin>b.first.begin;});
        for(const auto& [span,after]:tokens)body.replace(span.begin-body_span.begin,span.end-span.begin,after);
        auto previous=call_span.begin+1;
        std::string wrap="(let (";
        for(std::size_t i=0;i<call.size();++i){
            const auto arg=source->syntax.span(call[i]);
            whitespace(source->syntax.text({previous,arg.begin}));
            previous=arg.end;
            if(i!=0){
                if(i!=1)wrap+=' ';
                wrap+="("+argument_names[i-1]+" "+std::string(source->syntax.text(arg))+")";
            }
        }
        whitespace(source->syntax.text({previous,call_span.end-1}));
        wrap+=") "+body+")";
        return edit(call_span,std::move(wrap));
    }
    throw Error("Inline Function requires a plain, project-defined function.");
}
} // namespace lisp

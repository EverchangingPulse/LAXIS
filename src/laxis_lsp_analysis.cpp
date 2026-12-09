// Private subprocess bridge for scripts/laxis-lsp.py. Authenticated tooling
// passes bounded UTF-8 editor snapshots, never an executable command or a
// path to open. Language analysis uses the stock Reader and binding index.
#include "editor_binding_index.hpp"
#include "editor_delimiters.hpp"
#include "editor_live_diagnostics.hpp"
#include "ide_host.hpp"
#include "native-pair-trace.hpp"
#include <charconv>
#include <cctype>
#include <iostream>
#include <map>
#include <optional>
#include <sstream>
#include <set>
#include <vector>

namespace {
using namespace lisp;
constexpr std::size_t source_limit=65536, document_limit=8, uri_limit=2048,
    candidates_limit=256, syntax_nodes_limit=65536;
constexpr int function_kind=3, field_kind=5, variable_kind=6, class_kind=7, keyword_kind=14;

struct Document {
    std::string uri,source;
};
struct Request {
    std::string operation;
    std::size_t active,offset;
    bool declarations;
    std::vector<Document> documents;
};

std::string line(std::istream& input) {
    std::string result;
    for(std::size_t count=0;count<64;++count) {
        const auto ch=input.get();
        if(ch=='\n')return result;
        if(ch==EOF)throw Error("Truncated analysis control field");
        result.push_back(static_cast<char>(ch));
    }
    throw Error("Oversized analysis control field");
}

std::size_t number(std::istream& input,std::size_t maximum) {
    const auto value=line(input);
    std::size_t result=0;
    const auto [end,error]=std::from_chars(value.data(),value.data()+value.size(),result);
    if(error!=std::errc{}||end!=value.data()+value.size()||result>maximum)
        throw Error("Invalid analysis control number");
    return result;
}

std::string bytes(std::istream& input,std::size_t size) {
    std::string result(size,'\0');
    if(!input.read(result.data(),static_cast<std::streamsize>(size))||!unicode::valid(result))
        throw Error("Invalid UTF-8 analysis payload");
    return result;
}

Request parse(std::istream& input) {
    if(line(input)!="LAXIS-LSP-ANALYSIS-1")throw Error("Unsupported analysis protocol");
    auto operation=line(input);
    if(operation!="diagnostics"&&operation!="completion"&&operation!="definition"&&operation!="references")
        throw Error("Unknown analysis operation");
    const auto count=number(input,document_limit);
    if(!count)throw Error("No source snapshots");
    const auto active=number(input,count-1);
    const auto offset=number(input,source_limit);
    const bool include=number(input,1)!=0;
    Request result{std::move(operation),active,offset,include,{}};
    std::set<std::string> seen;
    for(std::size_t i=0;i<count;++i) {
        const auto uri_size=number(input,uri_limit),text_size=number(input,source_limit);
        auto uri=bytes(input,uri_size),source=bytes(input,text_size);
        if(uri.empty()||uri.find(':')==std::string::npos||!seen.insert(uri).second||
           std::any_of(uri.begin(),uri.end(),[](unsigned char ch){return ch<33||ch==127;}))
            throw Error("Invalid or repeated snapshot URI");
        result.documents.push_back({std::move(uri),std::move(source)});
    }
    if(input.peek()!=EOF)throw Error("Trailing analysis bytes");
    const auto& active_source=result.documents[active].source;
    if(offset>active_source.size()||(offset<active_source.size()&&
         (static_cast<unsigned char>(active_source[offset])&0xc0)==0x80))
        throw Error("Invalid UTF-8 target offset");
    return result;
}

List sources(const Request& request) {
    List result;
    for(const auto& item:request.documents)result.emplace_back(List{item.uri,item.source});
    return result;
}

bool delimiter(char c) {
    return std::isspace(static_cast<unsigned char>(c))||
        c=='('||c==')'||c=='['||c==']'||c=='\''||c=='`'||c==','||c=='"'||c==';';
}

bool comment_or_string(std::string_view source,std::size_t byte) {
    std::int64_t code_units=0;
    for(std::size_t i=0;i<byte;)
        code_units+=unicode::next(source,i)>0xffff?2:1;
    const auto lexical=scan_editor_delimiters(source,code_units,0);
    return !lexical.valid_caret||lexical.inside_comment||lexical.inside_string;
}

std::string_view identifier(const Value& value) {
    const auto* name=std::get_if<Symbol>(&value.data);
    return name&&!name->lexical_context?std::string_view(name->name()):std::string_view{};
}

bool typed(const Value& value) {return identifier(value).starts_with(':');}

struct Candidate {
    int kind;
    std::string detail;
};
using Suggestions=std::map<std::string,Candidate>;

void offer(Suggestions& out,std::string_view word,std::string_view prefix,int kind,const char* detail) {
    if(!word.empty()&&word.size()<=256&&word.starts_with(prefix))
        out.insert_or_assign(std::string(word),Candidate{kind,detail});
}

void top_level(Suggestions& out,const Document& document,std::string_view prefix) {
    // A previous complete declaration remains a useful completion while the
    // next declaration is still being typed. Neither is evaluated.
    Reader reader(document.source,"<lsp-completion>");
    try {
        for(std::size_t count=0;count<4096;++count) {
            const auto node=reader.next();
            if(!node)break;
            if(!std::holds_alternative<Pair>(node->data)||!is_list(*node))continue;
            const auto fields=list(*node);
            const auto op=identifier(fields.front());
            if(fields.size()<2)continue;
            const auto name=identifier(fields[1]);
            if(op=="defn"||op=="defmacro"||op=="defgeneric"||op=="defmethod")
                offer(out,name,prefix,function_kind,"open LAXIS source");
            else if(op=="defclass")offer(out,name,prefix,class_kind,"open LAXIS source");
            else if(op=="def")offer(out,name,prefix,variable_kind,"open LAXIS source");
        }
    } catch(const Error&) {} // another partially typed form is not a declaration
}

using Scope=std::vector<std::string_view>;

// A modest scope hint for completion, not a refactor proof. Uses exact Reader
// spans and adds parameters/let names only when the cursor is in their body.
// Matching inner declarations replace outer suggestions with the same label.
bool local_hints(Suggestions& preferred,const EditorRefactorSyntax& syntax,const Value& value,
                 std::size_t offset,std::string_view prefix,Scope enclosing,unsigned depth,unsigned& nodes) {
    if(!value.origin||depth>128||++nodes>syntax_nodes_limit)return false;
    const auto span=syntax.span(value);
    if(offset<span.begin||offset>=span.end)return false;
    if(std::holds_alternative<Pair>(value.data)&&is_list(value)) {
        const auto fields=list(value);
        const auto head=identifier(fields.front());
        if(head=="quote"||head=="quasiquote"||head=="syntax-quote")return true;
        const auto binders=head=="defn"?2u:1u;
        const bool fn=head=="defn"||head=="fn";
        const bool bindings=head=="let"||head=="let-values";
        if((fn||bindings)&&fields.size()>binders+1&&is_list(fields[binders])) {
            auto body=binders+1;
            if(fn&&typed(fields[body]))++body;
            if(body<fields.size()) {
                auto from=syntax.span(fields[binders]).end;
                if(body>binders+1)from=syntax.span(fields[body-1]).end;
                if(offset>=from) {
                    for(const auto& binding:list(fields[binders])) {
                        if(fn) {
                            if(std::holds_alternative<Pair>(binding.data)&&is_list(binding))
                                enclosing.push_back(identifier(list(binding).front()));
                            else enclosing.push_back(identifier(binding));
                        } else if(std::holds_alternative<Pair>(binding.data)&&is_list(binding)) {
                            const auto pair=list(binding);
                            if(pair.size()!=2)continue;
                            if(head=="let-values"&&is_list(pair[0])) {
                                for(const auto& token:list(pair[0]))enclosing.push_back(identifier(token));
                            } else enclosing.push_back(identifier(pair[0]));
                        }
                    }
                    for(auto i=body;i<fields.size();++i)
                        if(local_hints(preferred,syntax,fields[i],offset,prefix,enclosing,depth+1,nodes))return true;
                } else if(bindings) {
                    // A let initializer sees the outer context only.
                    for(const auto& binding:list(fields[1])) {
                        if(std::holds_alternative<Pair>(binding.data)&&is_list(binding)) {
                            const auto pair=list(binding);
                            if(pair.size()==2&&local_hints(preferred,syntax,pair[1],offset,prefix,enclosing,
                                                          depth+1,nodes))return true;
                        }
                    }
                }
            }
        } else {
            for(const auto& item:fields)
                if(local_hints(preferred,syntax,item,offset,prefix,enclosing,depth+1,nodes))return true;
        }
    }
    for(const auto name:enclosing)offer(preferred,name,prefix,variable_kind,"lexical binding");
    return true;
}

List complete(const Request& request,const Environment& stock) {
    const auto& active=request.documents[request.active];
    if(comment_or_string(active.source,request.offset))return {};
    auto begin=request.offset;
    while(begin&&!delimiter(active.source[begin-1]))--begin;
    if(request.offset-begin>256)return {};
    const auto prefix=std::string_view(active.source).substr(begin,request.offset-begin);
    Suggestions root,local;
    for(const auto& name:editor_binding_detail::syntax_names)
        offer(root,name,prefix,keyword_kind,"LAXIS syntax");
    for(const auto* env=&stock;env;env=env->parent)
        for(const auto& [name,value]:env->bindings)
            offer(root,name,prefix,std::holds_alternative<std::shared_ptr<Function>>(value.data)?
                  function_kind:field_kind,"LAXIS runtime");
    for(const auto& document:request.documents)top_level(root,document,prefix);
    try {
        const EditorRefactorSyntax syntax(active.source);
        unsigned visited=0;
        for(const auto& value:syntax.forms())
            if(local_hints(local,syntax,value,request.offset,prefix,{},0,visited))break;
    } catch(const Error&) {} // complete file not yet available; stock/global suggestions remain useful
    List result;
    auto append=[&](const Suggestions& suggestions,bool preferred) {
        for(const auto& [name,item]:suggestions)
            if(result.size()<candidates_limit&&(preferred||!local.contains(name)))
                result.emplace_back(List{name,static_cast<std::int64_t>(item.kind),item.detail});
    };
    append(local,true);
    append(root,false);
    return result;
}

std::optional<EditorRefactorSpan> token_at(const EditorRefactorSyntax& syntax,std::size_t offset) {
    std::optional<EditorRefactorSpan> result;
    std::size_t visited=0;
    auto walk=[&](auto&& recurse,const Value& value,unsigned depth) -> void {
        if(depth>128||++visited>syntax_nodes_limit||!value.origin)return;
        const auto range=syntax.span(value);
        if(offset<range.begin||offset>range.end)return;
        const auto name=identifier(value);
        if(!name.empty()&&syntax.text(range)==name) {
            if(!result||offset==range.begin)result=range;
            return;
        }
        // Do not traverse synthetic reader nodes without origins or quoted data.
        if(!std::holds_alternative<Pair>(value.data)||!is_list(value))return;
        const auto fields=list(value);
        const auto head=identifier(fields.front());
        if(head=="quote"||head=="quasiquote"||head=="syntax-quote")return;
        for(const auto& child:fields)recurse(recurse,child,depth+1);
    };
    for(const auto& form:syntax.forms())walk(walk,form,0);
    return result;
}

List navigate(const Request& request,const Environment& stock) {
    try {
        const auto& active=request.documents[request.active];
        const EditorRefactorSyntax syntax(active.source);
        auto token=token_at(syntax,request.offset);
        if(!token)return {};
        const auto index=editor_binding_index(sources(request),active.uri,token->begin,token->end,stock);
        List result;
        for(const auto& item:list(index[1])) {
            const auto row=list(item);
            if(row[0]!=index[0])continue;
            const bool declaration=std::get<bool>(row[5].data);
            if(request.operation=="definition"&&!declaration)continue;
            if(request.operation=="references"&&!request.declarations&&declaration)continue;
            result.emplace_back(List{row[1],row[2],row[3]});
        }
        return result;
    } catch(const Error&) {
        // An unknown module, opaque transformer, unresolved source or broken
        // working buffer is not evidence that a same-spelled token matches.
        return {};
    }
}

List diagnose(const Request& request,const Environment& stock) {
    return editor_live_diagnostics(sources(request),request.documents[request.active].uri,
                                   stock,request.declarations);
}
} // namespace

int main() {
    try {
        const auto request=parse(std::cin);
        std::istringstream input;
        std::ostringstream sink;
        lisp::Runtime runtime(input,sink);
        const auto& stock=lisp::NativePairTraceAccess::top_level(runtime);
        lisp::List result;
        if(request.operation=="completion") result=complete(request,stock);
        else if(request.operation=="diagnostics") result=diagnose(request,stock);
        else result=navigate(request,stock);
        std::cout<<lisp::IdeHost::json(lisp::Value(std::move(result)))<<'\n';
        return 0;
    } catch(const std::exception&) {
        // stdout is machine framing only. Do not copy document bytes to logs.
        std::cerr<<"LAXIS analyzer could not read or analyze the request\n";
        return 1;
    }
}

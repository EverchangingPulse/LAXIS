#pragma once

// A bounded, read-only suggestion engine for unfinished stock LAXIS source.
// No interpreter, project execution, model calls, filesystem or transport.
#include "unicode.hpp"

#include <algorithm>
#include <cstddef>
#include <initializer_list>
#include <optional>
#include <set>
#include <string>
#include <string_view>
#include <utility>
#include <vector>

namespace lisp {

struct EditorInlineOptions {
    bool enabled = false; // explicitly opt in at the editor
    std::string indent = "  ";
};

struct EditorInlineSuggestion {
    enum class Kind { lexical, scaffold };
    Kind kind;
    std::size_t caret_byte;
    std::string insertion;
    std::size_t selection_from_byte; // relative to insertion
    std::size_t selection_to_byte;
    std::string label;
};

namespace editor_inline_completion_detail {

constexpr std::size_t document_limit = 65536, node_limit = 8192, depth_limit = 128;

inline bool space(char c) { return c == ' ' || (c >= '\t' && c <= '\r'); }
inline bool horizontal(char c) { return c == ' ' || c == '\t'; }
inline bool open(char c) { return c == '(' || c == '['; }
inline bool close(char c) { return c == ')' || c == ']'; }
inline char closer(char c) { return c == '(' ? ')' : ']'; }
inline bool prefix(char c) { return c == '\'' || c == '`' || c == ','; }
inline bool boundary(char c) { return space(c) || open(c) || close(c) || prefix(c) || c == ';' || c == '"'; }
inline bool lower(char c) { return c >= 'a' && c <= 'z'; }
inline bool identifier(std::string_view word) {
    return !word.empty() && word.size() <= 64 && lower(word.front())
        && std::all_of(word.begin()+1,word.end(),[](char c) {
            return lower(c) || (c >= '0' && c <= '9') || c == '-' || c == '?' || c == '!';
        });
}
inline bool among(std::string_view word, std::initializer_list<std::string_view> names) {
    return std::find(names.begin(),names.end(),word)!=names.end();
}
inline bool value_name(std::string_view word) {
    return identifier(word) && !among(word,{"nil","unit","true","false","def","defn","defmacro",
        "defclass","defgeneric","defmethod","lambda","fn","let","let*","if","do","quote","quasiquote"});
}

struct Node {
    enum class Type { sequence, list, token, literal };
    Type type;
    std::size_t start, end, parent, index;
    char mark = 0;
    bool closed = false, opaque = false, prefix_pending = false;
    std::vector<std::size_t> children;
};

struct Scan {
    std::string_view source;
    std::vector<Node> nodes;
    std::size_t leaf = 0;
    std::set<std::string_view> tokens;

    std::string_view token(std::size_t id) const {
        const auto& node=nodes[id];
        return node.type==Node::Type::token && !node.opaque ?
            source.substr(node.start,node.end-node.start) : std::string_view{};
    }

    std::string_view head(std::size_t id) const {
        return nodes[id].children.empty() ? std::string_view{} : token(nodes[id].children.front());
    }

    bool parse(std::size_t caret) {
        nodes.push_back({Node::Type::sequence,0,source.size(),0,0,0,true,false,false,{}});
        std::vector<std::size_t> stack{0};
        const auto append=[&](Node::Type kind,std::size_t from,std::size_t through,char mark,bool closed) {
            const auto parent=stack.back(), at=nodes.size();
            const auto index=nodes[parent].children.size();
            const bool opaque=nodes[parent].opaque||nodes[parent].prefix_pending;
            nodes[parent].prefix_pending=false;
            nodes[parent].children.push_back(at);
            nodes.push_back({kind,from,through,parent,index,mark,closed,opaque,false,{}});
            if(kind==Node::Type::token) {
                tokens.insert(source.substr(from,through-from));
                if(through==caret)leaf=at;
            }
            return at;
        };
        for(std::size_t at=0;at<source.size();) {
            const char ch=source[at];
            if (space(ch)) { ++at; continue; }
            if (ch==';') {
                const auto next=source.find('\n',at);
                const auto end=next==std::string_view::npos ? source.size() : next;
                if(at<=caret&&caret<=end)return false;
                at=end;
                continue;
            }
            if(prefix(ch)) {
                nodes[stack.back()].prefix_pending=true;
                ++at;
                if(ch==','&&at<source.size()&&source[at]=='@')++at;
                continue;
            }
            if(close(ch)) {
                if(stack.size()==1||nodes[stack.back()].mark!=ch||nodes[stack.back()].prefix_pending)
                    return false;
                nodes[stack.back()].closed=true;
                nodes[stack.back()].end=++at;
                stack.pop_back();
                continue;
            }
            if(nodes.size()>=node_limit)return false;
            if(open(ch)) {
                if(stack.size()>=depth_limit)return false;
                const auto id=append(Node::Type::list,at,source.size(),closer(ch),false);
                ++at;stack.push_back(id);
                continue;
            }
            const auto from=at++;
            if(ch=='"') {
                bool ended=false;
                while(at<source.size()) {
                    if(source[at]=='"') { ++at;ended=true;break; }
                    if(source[at]=='\\') { if(++at==source.size())break; }
                    ++at;
                }
                if(!ended || (from<caret&&caret<at))return false;
                append(Node::Type::literal,from,at,0,true);
                continue;
            }
            while(at<source.size()&&!boundary(source[at]))++at;
            const auto word=source.substr(from,at-from);
            if(word.starts_with("#@")) {
                if(word.size()<3)return false;
                nodes[stack.back()].prefix_pending=true; // never invoke a reader extension
                continue;
            }
            append(Node::Type::token,from,at,0,true);
        }
        for(const auto id:stack)if(nodes[id].prefix_pending)return false;
        return leaf!=0&&!nodes[leaf].opaque;
    }
};

inline bool declaration_names(const Scan& scan,std::size_t id,bool bindings,
                              std::set<std::string_view>& local) {
    const auto& node=scan.nodes[id];
    if(node.type!=Node::Type::list||!node.closed||node.opaque)return false;
    std::set<std::string_view> fresh;
    for(const auto child:node.children) {
        auto slot=child;
        if(bindings) {
            const auto& row=scan.nodes[child];
            if(row.type!=Node::Type::list||!row.closed||row.opaque||row.children.size()!=2)return false;
            slot=row.children.front();
        }
        const auto word=scan.token(slot);
        if(!value_name(word)||!fresh.insert(word).second)return false;
    }
    local.insert(fresh.begin(),fresh.end());
    return true;
}

inline bool ordinary(std::string_view head) {
    return among(head,{"+","-","*","/","=","<",">","list","cons","car","cdr","at","text+",
                      "text-length","length","number?","symbol?","string?","not"});
}

inline bool shadowed_stock(const Scan& scan,std::string_view name) {
    for(const auto item:scan.nodes[0].children) {
        const auto& node=scan.nodes[item];
        if(node.type!=Node::Type::list||node.opaque||node.children.size()<2)continue;
        if(!among(scan.head(item),{"def","set","defn","defmacro","defoperative","defgeneric","defsymbol"}))
            continue;
        if(scan.token(node.children[1])==name)return true;
    }
    return false;
}

inline bool declared_function(const Scan& scan,std::string_view name) {
    std::size_t matches=0;
    for(const auto root:scan.nodes[0].children) {
        const auto& definition=scan.nodes[root];
        if(definition.type!=Node::Type::list||definition.opaque||definition.children.size()<2)continue;
        if(scan.token(definition.children[1])!=name)continue;
        if(scan.head(root)!="defn")return false;
        if(!definition.closed || definition.children.size()<4)return false;
        if(++matches>1)return false;
    }
    return matches==1;
}

// Cursor path is root-to-leaf. Only known lexical code positions may offer
// completions. Unknown wrappers may be binding macros: refuse, never guess.
inline bool scope(const Scan& scan,std::size_t item,std::set<std::string_view>& names,bool scaffold) {
    std::vector<std::size_t> path;
    for(auto at=item;at!=0;at=scan.nodes[at].parent)path.push_back(at);
    std::reverse(path.begin(),path.end());
    for(std::size_t i=0;i+1<path.size();++i) {
        const auto id=path[i];
        const auto& node=scan.nodes[id];
        const auto index=scan.nodes[path[i+1]].index;
        const auto head=scan.head(id);
        if(node.type!=Node::Type::list||node.opaque||head.empty()
           ||among(head,{"quote","quasiquote","unquote","unquote-splicing","syntax-quote",
                         "hygienic-quote","defmacro","defreader","defmethod","defgeneric",
                         "defclass","macro","defoperative","let*","let-values"}))return false;
        if(head=="defn") {
            if(i!=0||index<3||!value_name(scan.token(node.children[1]))
               ||!declaration_names(scan,node.children[2],false,names))return false;
        } else if(head=="fn"||head=="lambda"||head=="let") {
            if(index<2||!declaration_names(scan,node.children[1],head=="let",names))return false;
        } else if(head=="if"||head=="do") {
            if(index==0||(head=="if"&&index>3))return false;
        } else {
            if(scaffold||index==0||names.contains(head)
               ||(ordinary(head)?shadowed_stock(scan,head):!declared_function(scan,head)))return false;
        }
    }
    return true;
}

inline std::string fresh(std::string_view suggested,const Scan& scan) {
    if(!scan.tokens.contains(suggested))return std::string(suggested);
    for(unsigned n=2;n<=128;++n) {
        auto candidate=std::string(suggested)+"-"+std::to_string(n);
        if(!scan.tokens.contains(candidate))return candidate;
    }
    return {};
}

inline std::optional<EditorInlineSuggestion> scaffold(const Scan& scan,std::size_t caret,
                                                       const EditorInlineOptions& options) {
    const auto head=scan.token(scan.leaf);
    const auto id=scan.nodes[scan.leaf].parent;
    if(id==0||!among(head,{"defn","defmacro","defclass","let","if"}))return std::nullopt;
    const auto& form=scan.nodes[id];
    if(form.opaque||form.children.size()!=1||form.children.front()!=scan.leaf)return std::nullopt;
    const bool declaration=among(head,{"defn","defmacro","defclass"});
    if (declaration&&form.parent!=0)return std::nullopt;
    if(form.closed ? form.end!=caret+1 : caret!=scan.source.size())return std::nullopt;
    if(options.indent.empty()||options.indent.size()>8
       ||!std::all_of(options.indent.begin(),options.indent.end(),horizontal))return std::nullopt;
    std::set<std::string_view> local;
    if(!scope(scan,id,local,true))return std::nullopt;
    const auto last=form.start==0 ? std::string_view::npos : scan.source.rfind('\n',form.start-1);
    const auto initial=last==std::string_view::npos ? 0 : last+1;
    const auto base=scan.source.substr(initial,form.start-initial);
    if(base.size()>64||!std::all_of(base.begin(),base.end(),horizontal))return std::nullopt;
    const auto first=scan.source.find('\n');
    const bool crlf=last!=std::string_view::npos ? last!=0&&scan.source[last-1]=='\r'
        : first!=std::string_view::npos&&first!=0&&scan.source[first-1]=='\r';
    const std::string row=std::string(crlf?"\r\n":"\n")+std::string(base)+options.indent;
    const bool brackets=form.mark==']';
    const std::string a=brackets?"[":"(", b=brackets?"]":")";
    EditorInlineSuggestion result{EditorInlineSuggestion::Kind::scaffold,caret," ",1,1,std::string(head)+" scaffold"};
    auto& out=result.insertion;
    if(head=="defn"||head=="defmacro") {
        const auto name=fresh(head=="defn"?"function-name":"macro-name",scan);
        const auto argument=fresh(head=="defn"?"value":"form",scan);
        if(name.empty()||argument.empty())return std::nullopt;
        out+=name;
        result.selection_to_byte=out.size();
        out+=" "+a+argument+b+row+argument;
    } else if (head=="defclass") {
        const auto name=fresh("class-name",scan);
        if(name.empty())return std::nullopt;
        out+=name;
        result.selection_to_byte=out.size();
        out+=" "+a+b+row+a+"value"+b;
    } else if (head=="let") {
        const auto name=fresh("value",scan);
        if(name.empty())return std::nullopt;
        out+=a+a+name+" ";
        result.selection_from_byte=out.size();
        out+="nil";
        result.selection_to_byte=out.size();
        out+=b+b+row+name;
    } else {
        out+="true";
        result.selection_to_byte=out.size();
        out+=row+"nil"+row+"nil";
    }
    if(!form.closed)out+=b;
    return result;
}

inline std::optional<EditorInlineSuggestion> lexical(const Scan& scan,std::size_t caret) {
    const auto input=scan.token(scan.leaf);
    if(!value_name(input)||input.size()<2||scan.nodes[scan.leaf].parent==0)return std::nullopt;
    std::set<std::string_view> local;
    if(!scope(scan,scan.leaf,local,false)||local.contains(input))return std::nullopt;
    std::string_view choice;
    for(const auto word:local)if(word.starts_with(input)) {
        if(!choice.empty())return std::nullopt;
        choice=word;
    }
    if(choice.empty()||choice.size()<=input.size())return std::nullopt;
    std::string suffix(choice.substr(input.size()));
    const auto distance=suffix.size();
    return EditorInlineSuggestion{EditorInlineSuggestion::Kind::lexical,caret,
                                  std::move(suffix),distance,distance,"local name"};
}

} // namespace editor_inline_completion_detail

inline std::optional<EditorInlineSuggestion> editor_inline_suggestion(std::string_view source,
                    std::size_t caret_byte,const EditorInlineOptions& options) {
    using namespace editor_inline_completion_detail;
    if(!options.enabled||source.size()>document_limit||caret_byte==0||caret_byte>source.size()
       ||(caret_byte<source.size()&&(static_cast<unsigned char>(source[caret_byte])&0xc0)==0x80)
       ||!unicode::valid(source))return std::nullopt;
    Scan scan{source,{},0,{}};
    if(!scan.parse(caret_byte))return std::nullopt;
    if(auto suggestion=scaffold(scan,caret_byte,options))return suggestion;
    return lexical(scan,caret_byte);
}

} // namespace lisp

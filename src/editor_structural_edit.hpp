#pragma once

#include "editor_refactor_syntax.hpp"
#include <algorithm>
#include <limits>
#include <optional>
#include <utility>

namespace lisp {
namespace editor_structural_edit_detail {

constexpr std::size_t missing=std::numeric_limits<std::size_t>::max();
constexpr std::size_t maximum_nodes=65536;
constexpr std::size_t maximum_source=256*1024;
constexpr std::size_t maximum_token=4096;

enum class Slot { Root, Expression, Data, Bindings, Binding };

[[nodiscard]] inline bool space(char c){return std::isspace(static_cast<unsigned char>(c))!=0;}
[[nodiscard]] inline bool horizontal(char c){return c==' '||c=='\t';}
[[nodiscard]] inline bool one_of(std::string_view word,std::initializer_list<std::string_view> names){
    return std::find(names.begin(),names.end(),word)!=names.end();
}
[[nodiscard]] inline const Pair* pair(const Value& value){return std::get_if<Pair>(&value.data);}
[[nodiscard]] inline std::string_view name(const Value& value){
    const auto* id=std::get_if<Symbol>(&value.data);
    return id&&!id->lexical_context?std::string_view(id->name()):std::string_view{};
}
[[nodiscard]] inline std::string_view head(const Value& value){
    const auto* p=pair(value);
    return p?name((*p)->head):std::string_view{};
}
[[nodiscard]] inline bool uses_typed_result(std::string_view word){
    return one_of(word,{"defn","defmethod","fn"});
}

inline void bound_tokens(std::string_view source){
    bool string=false,escaped=false,comment=false;
    std::size_t token=0;
    for(char ch:source){
        if(comment){if(ch=='\n')comment=false;}
        else if(string){
            if(escaped)escaped=false;
            else if(ch=='\\')escaped=true;
            else if(ch=='"')string=false;
        }else if(ch=='"'||ch==';'){
            token=0;string=ch=='"';comment=ch==';';
        }else if(space(ch)||ch=='('||ch==')'||ch=='['||ch==']'||ch=='\''||ch=='`'||ch==','){
            token=0;
        }else if(++token>maximum_token){
            throw Error("Structural editing found a token over 4096 bytes");
        }
    }
}

inline bool in_comment(std::string_view source,std::size_t offset){
    bool string=false,escaped=false,comment=false;
    for(std::size_t i=0;i<offset;++i){
        const char ch=source[i];
        if(comment){if(ch=='\n')comment=false;}
        else if(string){
            if(escaped)escaped=false;
            else if(ch=='\\')escaped=true;
            else if(ch=='"')string=false;
        }else if(ch=='"')string=true;
        else if(ch==';')comment=true;
    }
    return comment||(offset<source.size()&&source[offset]==';'&&!string);
}

struct Node {
    const Value* value{};
    EditorRefactorSpan span{};
    std::size_t parent=missing;
    std::size_t slot=0;
    Slot role=Slot::Data;
    std::vector<std::size_t> children;
    bool dotted=false;
};

struct Range {
    std::size_t parent,first,last; // positions in the parent's original child forms
    EditorRefactorSpan span;
};

class Snapshot {
    std::string_view bytes_;
    EditorRefactorSyntax syntax_;
    std::vector<Node> nodes_;
    std::set<std::string_view> local_functions_;
    std::set<std::string_view> local_transformers_;

    static std::string_view check_source(std::string_view source){
        if(source.size()>maximum_source)throw Error("Structural editing is limited to 256 KiB source files");
        bound_tokens(source);
        return source;
    }

    static std::size_t body_start(std::string_view word,const Value& value,std::size_t base){
        if(!uses_typed_result(word))return base;
        const auto* tail=&value;
        for(std::size_t i=0;i<base;++i){
            const auto* cursor=pair(*tail);
            if(!cursor)return base;
            tail=&(*cursor)->tail;
        }
        const auto* cursor=pair(*tail);
        return cursor&&name((*cursor)->head).starts_with(':')?base+1:base;
    }

    [[nodiscard]] bool ordinary(std::string_view word)const {
        return !word.empty()&&!local_transformers_.contains(word)&&
            (local_functions_.contains(word)||one_of(word,{
                "+","-","*","/","=","<",">","<=",">=","eq?","not","abs","min","max","mod",
                "list","cons","car","cdr","at","length","append","reverse","range","take","drop",
                "array","array-ref","text+","text-length","print","assert-equal","call","apply"
            }));
    }

    [[nodiscard]] Slot child_role(const Node& parent,std::size_t slot)const{
        if(parent.role==Slot::Root)return Slot::Expression;
        if(parent.role==Slot::Bindings)return Slot::Binding;
        if(parent.role==Slot::Binding)return slot==1?Slot::Expression:Slot::Data;
        if(parent.role!=Slot::Expression||parent.dotted)return Slot::Data;
        const auto& value=*parent.value;
        const auto word=head(value);
        if(one_of(word,{"let","let-values"}))
            return slot==1?Slot::Bindings:slot>=2?Slot::Expression:Slot::Data;
        if(one_of(word,{"defn","defmethod","defmacro"}))
            return slot>=body_start(word,value,3)?Slot::Expression:Slot::Data;
        if(one_of(word,{"fn","macro"}))
            return slot>=body_start(word,value,2)?Slot::Expression:Slot::Data;
        if(one_of(word,{"def","set"}))return slot==2?Slot::Expression:Slot::Data;
        if(one_of(word,{"do","if","loop","unwind-protect"})||ordinary(word))
            return slot>=1?Slot::Expression:Slot::Data;
        return Slot::Data;
    }

    [[nodiscard]] std::size_t sequence_start(const Node& parent)const{
        if(parent.role==Slot::Root)return 0;
        if(parent.role!=Slot::Expression||parent.dotted)return missing;
        const auto& value=*parent.value;
        const auto word=head(value);
        if(one_of(word,{"defn","defmethod","defmacro"}))return body_start(word,value,3);
        if(one_of(word,{"fn","macro"}))return body_start(word,value,2);
        if(one_of(word,{"let","let-values","loop","unwind-protect"}))return 2;
        if(word=="do"||ordinary(word))return 1;
        return missing;
    }

    void collect(const Value& value,std::size_t parent,std::size_t slot,Slot role){
        if(nodes_.size()>=maximum_nodes)throw Error("Structural editing reached its syntax limit");
        const auto extent=syntax_.span(value);
        const auto id=nodes_.size();
        nodes_.push_back(Node{&value,extent,parent,slot,role,{},false});
        nodes_[parent].children.push_back(id);
        bool has_source_tail=false;
        auto* current=&value;
        for(;pair(*current);current=&(*pair(*current))->tail){
            const auto& raw_tail=(*pair(*current))->tail;
            if(raw_tail.origin){has_source_tail=true;break;}
        }
        if(has_source_tail||(!std::holds_alternative<Nil>(current->data)&&current!=&value))
            nodes_[id].dotted=true;
        current=&value;
        for(std::size_t position=0;pair(*current);++position){
            const auto& cell=**pair(*current);
            if(cell.head.origin)collect(cell.head,id,position,child_role(nodes_[id],position));
            current=&cell.tail;
            if(current->origin){
                collect(*current,id,position+1,Slot::Data);
                break;
            }
        }
    }

    [[nodiscard]] bool contains(EditorRefactorSpan outer,EditorRefactorSpan inner)const{
        if(inner.begin==inner.end)
            return outer.begin<=inner.begin&&(inner.begin<outer.end||
                   (inner.begin==outer.end&&inner.begin==bytes_.size()));
        return outer.begin<=inner.begin&&inner.end<=outer.end;
    }

    [[nodiscard]] std::size_t smallest(EditorRefactorSpan selected)const{
        std::size_t parent=0;
        for(;;){
            auto next=missing;
            const auto& children=nodes_[parent].children;
            const auto it=std::lower_bound(children.begin(),children.end(),selected.begin,[&](auto child,auto offset){
                const auto end=nodes_[child].span.end;
                return selected.begin==selected.end&&end==bytes_.size()?end<offset:end<=offset;
            });
            if(it!=children.end()&&contains(nodes_[*it].span,selected))next=*it;
            if(next==missing)return parent;
            parent=next;
        }
    }

    [[nodiscard]] Range as_range(std::size_t node)const{
        if(node==0)throw Error("Place the cursor on a form or select complete forms");
        const auto parent=nodes_[node].parent;
        const auto& children=nodes_[parent].children;
        const auto position=std::find(children.begin(),children.end(),node)-children.begin();
        return {parent,std::size_t(position),std::size_t(position),nodes_[node].span};
    }

    [[nodiscard]] Range selected_forms(EditorRefactorSpan selected)const{
        const auto node=smallest(selected);
        if(selected.begin==selected.end||(node!=0&&nodes_[node].span==selected))return as_range(node);
        const auto& children=nodes_[node].children;
        const auto first=std::find_if(children.begin(),children.end(),[&](auto id){
            return nodes_[id].span.begin==selected.begin;
        });
        if(first!=children.end()){
            const auto last=std::find_if(first,children.end(),[&](auto id){
                return nodes_[id].span.end==selected.end;
            });
            if(last!=children.end())return {node,std::size_t(first-children.begin()),
                                          std::size_t(last-children.begin()),selected};
        }
        throw Error("Select complete sibling forms, not part of a token, a string, or a comment");
    }

    void require_proper_ancestors(std::size_t parent)const{
        for(auto node=parent;node!=0;node=nodes_[node].parent)
            if(nodes_[node].dotted)throw Error("Edit dotted-list contents manually; their tail has a separate role");
    }

    [[nodiscard]] std::size_t line_start(std::size_t offset)const{
        if(offset==0)return 0;
        const auto pos=bytes_.rfind('\n',offset-1);
        return pos==std::string_view::npos?0:pos+1;
    }

    [[nodiscard]] bool line_indent(std::size_t offset)const{
        auto cursor=line_start(offset);
        while(cursor<offset&&horizontal(bytes_[cursor]))++cursor;
        return cursor==offset;
    }

    [[nodiscard]] EditorRefactorSpan with_comments(EditorRefactorSpan form,std::size_t lower,
                                                   std::size_t upper)const{
        auto out=form;
        if(line_indent(form.begin)){
            auto line=line_start(form.begin);
            const auto form_indent=bytes_.substr(line,form.begin-line);
            while(line>lower){
                const auto prev=line_start(line-1);
                if(prev<lower)break;
                auto first=prev;
                while(first<line-1&&horizontal(bytes_[first]))++first;
                if(first>=line-1||bytes_[first]!=';')break;
                if(bytes_.substr(prev,first-prev)!=form_indent)
                    throw Error("Comment ownership is ambiguous; align the leading comment with its form");
                out.begin=first;line=prev;
            }
        }
        auto after=form.end;
        while(after<upper&&horizontal(bytes_[after]))++after;
        if(after<upper&&bytes_[after]==';'){
            while(after<upper&&bytes_[after]!='\n')++after;
            if(after<upper&&after>form.end&&bytes_[after-1]=='\r')--after;
            out.end=after;
        }
        return out;
    }

    [[nodiscard]] List expected_parent(const Range& range,bool wrapping)const{
        const auto& parent=nodes_[range.parent];
        auto fields=range.parent==0?syntax_.forms():list(*parent.value);
        const auto first=nodes_[parent.children[range.first]].slot;
        const auto last=nodes_[parent.children[range.last]].slot;
        if(!wrapping){
            std::swap(fields[first],fields[last]);
        }else{
            Value wrapper(List(fields.begin()+first,fields.begin()+last+1));
            fields.erase(fields.begin()+first,fields.begin()+last+1);
            fields.insert(fields.begin()+first,std::move(wrapper));
        }
        auto at=range.parent;
        while(at!=0){
            const auto& node=nodes_[at];
            auto outer=node.parent==0?syntax_.forms():list(*nodes_[node.parent].value);
            outer[node.slot]=Value(std::move(fields));
            fields=std::move(outer);
            at=node.parent;
        }
        return fields;
    }

    [[nodiscard]] bool same_syntax(const List& expected,const List& actual)const{
        if(expected.size()!=actual.size())return false;
        std::vector<std::pair<const Value*,const Value*>> pending;
        for(std::size_t i=0;i<expected.size();++i)pending.emplace_back(&expected[i],&actual[i]);
        std::size_t work=0;
        while(!pending.empty()){
            if(++work>3*maximum_nodes)throw Error("Structural edit reached its verification limit");
            const auto [left,right]=pending.back();
            pending.pop_back();
            const auto* a=pair(*left);const auto* b=pair(*right);
            if(bool(a)!=bool(b))return false;
            if(a){
                pending.emplace_back(&(*a)->head,&(*b)->head);
                pending.emplace_back(&(*a)->tail,&(*b)->tail);
            }else if(left->data!=right->data)return false;
        }
        return true;
    }

    [[nodiscard]] List reply(EditorRefactorSpan selection,List edits={})const{
        return {Symbol{"ok"},std::int64_t(selection.begin),std::int64_t(selection.end),std::move(edits)};
    }

    [[nodiscard]] List verify_edit(const Range& range,EditorRefactorSpan replacement_range,
                                   std::string replacement,EditorRefactorSpan selection,bool wrap)const{
        require_proper_ancestors(range.parent);
        if(bytes_.size()-(replacement_range.end-replacement_range.begin)+replacement.size()>maximum_source)
            throw Error("Structural edit would exceed the 256 KiB source limit");
        const auto original=syntax_.text(replacement_range);
        if(original==replacement)return reply(selection);
        std::string updated(bytes_);
        updated.replace(replacement_range.begin,replacement_range.end-replacement_range.begin,replacement);
        const auto expected=expected_parent(range,wrap);
        bool matches=false;
        try{matches=same_syntax(expected,EditorRefactorSyntax(updated).forms());}
        catch(const Error&){}
        if(!matches)throw Error("This edit would also change neighboring tokens or syntax");
        List edits;
        edits.emplace_back(List{std::int64_t(replacement_range.begin),std::int64_t(replacement_range.end),
            std::string(original),std::move(replacement)});
        return reply(selection,std::move(edits));
    }

public:
    explicit Snapshot(std::string_view source):bytes_(source),syntax_(check_source(source)){
        nodes_.push_back(Node{nullptr,{0,source.size()},missing,0,Slot::Root,{},false});
        for(const auto& ast:syntax_.forms()){
            const auto word=head(ast);
            if(const auto* fields=pair(ast)){
                if(const auto* target=pair((*fields)->tail)){
                    const auto identifier=name((*target)->head);
                    if(identifier.empty())continue;
                    if(word=="defn")local_functions_.insert(identifier);
                    if(one_of(word,{"defmacro","defoperative","defreader","defcompiler-macro","defsymbol"}))
                        local_transformers_.insert(identifier);
                }
            }
        }
        for(std::size_t i=0;i<syntax_.forms().size();++i)
            collect(syntax_.forms()[i],0,i,Slot::Expression);
    }

    [[nodiscard]] List run(std::size_t begin,std::size_t end,std::string_view action)const{
        (void)syntax_.text({begin,end}); // check both UTF-8 endpoints, including caret
        auto selected=EditorRefactorSpan{begin,end};
        if(begin!=end)selected=syntax_.selection(begin,end);
        if(action=="identify-action-target"){
            if(begin==end&&in_comment(bytes_,begin))throw Error("No code at this cursor");
            const auto admitted=smallest(selected);
            if(admitted==0||(begin!=end&&nodes_[admitted].span!=selected))
                throw Error("Select one complete form or symbol");
            return reply(nodes_[admitted].span);
        }
        if(action=="select-enclosing"){
            auto found=smallest(selected);
            if(found!=0&&nodes_[found].span==selected)found=nodes_[found].parent;
            if(found==0)throw Error("No larger enclosing form");
            return reply(nodes_[found].span);
        }
        if(!one_of(action,{"wrap-round","wrap-square","move-up","move-down"}))
            throw Error("Unknown structural editor action");
        if(begin==end&&in_comment(bytes_,begin))
            throw Error("Place the cursor on code, not in a comment");
        auto range=selected_forms(selected);
        const auto& parent=nodes_[range.parent];
        if(action=="wrap-round"||action=="wrap-square"){
            const auto left=action=="wrap-round"?'(':'[';
            const auto right=action=="wrap-round"?')':']';
            if(range.first!=range.last&&nodes_[parent.children[range.first]].slot<sequence_start(parent))
                throw Error("Wrap sibling forms only inside an argument or expression sequence");
            auto wrapped=std::string(1,left)+std::string(syntax_.text(range.span))+right;
            return verify_edit(range,range.span,std::move(wrapped),
                               {range.span.begin,range.span.end+2},true);
        }

        if(range.first!=range.last)throw Error("Move one complete form at a time");
        const auto original=range.first;
        const auto slot=nodes_[parent.children[original]].slot;
        const auto sequence=sequence_start(parent);
        const bool forward=action=="move-down";
        if(slot<sequence)throw Error("This syntax position is fixed; only sibling expressions can move");
        if(forward?original+1>=parent.children.size():original==0)
            throw Error(forward?"No following sibling form":"No preceding sibling form");
        const auto neighbor=forward?original+1:original-1;
        if(nodes_[parent.children[neighbor]].slot<sequence)
            throw Error("The operator or binding position cannot be moved");
        range.first=std::min(original,neighbor);
        range.last=std::max(original,neighbor);
        const auto a=nodes_[parent.children[range.first]].span;
        const auto b=nodes_[parent.children[range.last]].span;
        const auto lower=range.first>0?nodes_[parent.children[range.first-1]].span.end:parent.span.begin;
        const auto upper=range.last+1<parent.children.size()?
            nodes_[parent.children[range.last+1]].span.begin:parent.span.end;
        const auto old_first=with_comments(a,lower,b.begin);
        const auto old_second=with_comments(b,old_first.end,upper);
        const auto gap=syntax_.text({old_first.end,old_second.begin});
        if(!std::all_of(gap.begin(),gap.end(),space))
            throw Error("Comment ownership between the sibling forms is ambiguous");
        const auto first=syntax_.text(old_first);
        const auto second=syntax_.text(old_second);
        if(old_second.begin!=b.begin||old_first.begin!=a.begin){
            const auto first_indent=line_start(old_first.begin);
            const auto second_indent=line_start(old_second.begin);
            if(!line_indent(old_first.begin)||!line_indent(old_second.begin)||
               bytes_.substr(first_indent,old_first.begin-first_indent)!=
               bytes_.substr(second_indent,old_second.begin-second_indent))
                throw Error("Move attached comments only between equivalently indented lines");
        }
        const auto replacement=std::string(second)+std::string(gap)+std::string(first);
        const auto destination=forward?old_first.begin+second.size()+gap.size()+a.begin-old_first.begin:
                                        old_first.begin+b.begin-old_second.begin;
        const auto length=forward?a.end-a.begin:b.end-b.begin;
        return verify_edit(range,{old_first.begin,old_second.end},replacement,
                           {destination,destination+length},false);
    }
};

} // namespace editor_structural_edit_detail

inline List editor_structural_edit(std::string_view source,std::size_t begin,std::size_t end,std::string_view action){
    using namespace editor_structural_edit_detail;
    return Snapshot(source).run(begin,end,action);
}

} // namespace lisp

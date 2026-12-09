#pragma once

#include "editor_refactor_syntax.hpp"
#include <cctype>
#include <cstddef>
#include <set>
#include <string>
#include <string_view>
#include <utility>
#include <vector>

namespace lisp {
namespace editor_structural_search_detail {

constexpr std::size_t maximum_files=64;
constexpr std::size_t maximum_project_bytes=2*1024*1024;
constexpr std::size_t maximum_pattern_bytes=4096;
constexpr std::size_t maximum_token_bytes=4096;
constexpr std::size_t maximum_results=1024;
constexpr std::size_t maximum_work=2'000'000;

// Bound tokens before reading. In particular a multi-megabyte bignum must
// not reach the arithmetic parser before the search's work limit can apply.
inline void check_tokens(std::string_view input) {
    std::size_t length=0;
    bool quoted=false, escaped=false, comment=false;
    for(const unsigned char c:input) {
        if(comment) {
            if(c=='\n')comment=false;
        } else if(quoted) {
            if(escaped)escaped=false;
            else if(c=='\\')escaped=true;
            else if(c=='"')quoted=false;
        } else if(c=='"'||c==';') {
            quoted=c=='"';
            comment=c==';';
            length=0;
        } else if(std::isspace(c)||c=='('||c==')'||c=='['||c==']'||c=='\''||c=='`'||c==',') {
            length=0;
        } else if(++length>maximum_token_bytes) {
            throw Error("Structural Search found a token over 4096 bytes");
        }
    }
}

inline bool wildcard(const Value& value) {
    if(const auto* name=std::get_if<Symbol>(&value.data))return name->name()=="_";
    return false;
}

inline bool quote_form(const Value& value) {
    if(const auto* pair=std::get_if<Pair>(&value.data))
        if(const auto* name=std::get_if<Symbol>(&(*pair)->head.data))
            return name->name()=="quote"||name->name()=="quasiquote"||name->name()=="syntax-quote"||
                   name->name()=="hygienic-quote";
    return false;
}

class Search {
    struct Comparison {
        const Value* pattern;
        const Value* candidate;
        bool literal;
        bool form;
    };

    const Value& pattern_;
    std::size_t work_=0;
    List matches_;
    std::vector<Comparison> comparisons_;
    std::vector<const Value*> pending_;
    std::vector<const Value*> children_;

    void tick(){
        if(++work_>maximum_work)throw Error("Structural Search reached its work limit; narrow the pattern or scope");
    }

    bool matches(const Value& root) {
        comparisons_.clear();
        comparisons_.push_back({&pattern_,&root,false,true});
        while(!comparisons_.empty()) {
            tick();
            const auto [pattern,candidate,literal,form]=comparisons_.back();
            comparisons_.pop_back();
            if(!literal&&wildcard(*pattern))continue;
            if(pattern->data.index()!=candidate->data.index())return false;
            if(const auto* pair=std::get_if<Pair>(&pattern->data)) {
                const auto& matched=std::get<Pair>(candidate->data);
                // Only real forms, not synthetic cons tails, can introduce a
                // quotation boundary. This keeps (list quote _) searchable.
                const bool pattern_quote=form&&quote_form(*pattern);
                if(!literal&&pattern_quote!=(form&&quote_form(*candidate)))return false;
                const bool quoted=literal||pattern_quote;
                comparisons_.push_back({&(*pair)->tail,&matched->tail,quoted,
                                        bool((*pair)->tail.origin)||bool(matched->tail.origin)});
                comparisons_.push_back({&(*pair)->head,&matched->head,quoted,true});
            } else if(pattern->data!=candidate->data)return false;
        }
        return true;
    }

public:
    explicit Search(const Value& pattern):pattern_(pattern){}

    void source(const std::string& path, const EditorRefactorSyntax& syntax) {
        for(const auto& form:syntax.forms()) {
            pending_.push_back(&form);
            while(!pending_.empty()) {
                tick();
                const Value& candidate=*pending_.back();
                pending_.pop_back();
                if(matches(candidate)) {
                    if(matches_.size()>=maximum_results)
                        throw Error("Structural Search found more than 1024 matches; narrow the pattern or scope");
                    const auto span=syntax.span(candidate);
                    matches_.emplace_back(List{path,std::int64_t(span.begin),std::int64_t(span.end)});
                }
                if(quote_form(candidate))continue;
                children_.clear();
                auto* cell=&candidate;
                while(const auto* pair=std::get_if<Pair>(&cell->data)) {
                    tick();
                    if((*pair)->head.origin)children_.push_back(&(*pair)->head);
                    cell=&(*pair)->tail;
                    if(cell->origin){
                        children_.push_back(cell); // Explicit dotted tail, not a synthetic list suffix.
                        break;
                    }
                }
                pending_.insert(pending_.end(),children_.rbegin(),children_.rend());
            }
        }
    }

    List finish(){return std::move(matches_);}
};

} // namespace editor_structural_search_detail

// Read-only stock syntax search. Input ((workspace-path UTF-8-text) ...).
// '_' matches one subtree; quoted forms are opaque literals and brackets are
// list delimiters. Result rows are (path start-byte end-byte) in source order.
inline List editor_structural_search(const List& files,std::string_view pattern) {
    using namespace editor_structural_search_detail;
    if(pattern.empty()||pattern.size()>maximum_pattern_bytes)
        throw Error("Structural Search requires a pattern of at most 4096 UTF-8 bytes");
    const EditorRefactorSyntax query(pattern);
    if(query.forms().size()!=1)throw Error("Structural Search requires exactly one pattern form");
    if(files.size()>maximum_files)throw Error("Structural Search accepts at most 64 source files");
    std::size_t total_bytes=0;
    std::set<std::string> seen;
    Search search(query.forms().front());
    for(const auto& entry:files) {
        if(!is_list(entry))throw Error("Invalid Structural Search source snapshot");
        const auto row=list(entry);
        if(row.size()!=2)throw Error("Invalid Structural Search source row");
        const auto* path=std::get_if<Text>(&row[0].data);
        const auto* source=std::get_if<Text>(&row[1].data);
        if(!path||path->storage->empty()||path->storage->size()>2048||
           path->storage->find('\0')!=std::string::npos||!unicode::valid(*path->storage)||
           !seen.insert(*path->storage).second||!source)
            throw Error("Invalid or duplicate Structural Search source path");
        if(source->storage->size()>maximum_project_bytes-total_bytes)
            throw Error("Structural Search source snapshots exceed 2 MiB");
        total_bytes+=source->storage->size();
        try {
            check_tokens(*source->storage);
            search.source(*path->storage,EditorRefactorSyntax(*source->storage));
        } catch(const Error& e) {
            throw Error(*path->storage+": "+e.what());
        }
    }
    return search.finish();
}

} // namespace lisp

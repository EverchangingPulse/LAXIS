#pragma once

// Safe Delete uses the same symbol identity proof as Rename. This planner
// never evaluates user code and returns immutable preview rows, not disk edits.
#include "editor_binding_index.hpp"
#include <algorithm>
#include <map>

namespace lisp {
namespace editor_safe_delete_detail {
inline const std::string& text(const Value& value) {
    const auto* string=std::get_if<Text>(&value.data);
    if(!string)throw Error("Invalid Safe Delete snapshot");
    return *string->storage;
}

// IdeHost calls these names from outside the source graph. The packaged
// app bundle shares a root frame, so a library definition can be the hook
// just as an entry-file definition can. The manifest's exports are checked
// separately by the host; explicit event handlers have ordinary references.
inline bool application_hook(std::string_view name) {
    return name=="dispatch"||name=="view"||name=="ide-live-restore";
}

inline bool horizontal(char c) { return c==' '||c=='\t'||c=='\r'; }

struct Snapshot {
    std::string_view path, bytes;
    editor_binding_detail::SourceRole role;
    std::vector<std::size_t> lines{0};

    Snapshot(const List& row) : role(editor_binding_detail::SourceRole::library) {
        if(row.size()<2||row.size()>3)throw Error("Invalid Safe Delete snapshot");
        path=text(row[0]);bytes=text(row[1]);
        if(bytes.size()>65536)throw Error("Safe Delete requires bounded project snapshots");
        if(row.size()==3) {
            const auto& tag=text(row[2]);
            if(tag=="entry")role=editor_binding_detail::SourceRole::entry;
            else if(tag=="test")role=editor_binding_detail::SourceRole::test;
            else throw Error("Invalid Safe Delete project scope");
        }
        for(std::size_t i=0;i<bytes.size();++i)if(bytes[i]=='\n')lines.push_back(i+1);
    }

    std::size_t line_index(std::size_t at) const {
        return static_cast<std::size_t>(std::upper_bound(lines.begin(),lines.end(),at)-lines.begin()-1);
    }

    std::pair<std::size_t,std::size_t> position(std::size_t at) const {
        const auto line=line_index(at);
        auto column=std::size_t{1};
        for(auto i=lines[line];i<at;++i)
            if((static_cast<unsigned char>(bytes[i])&0xc0)!=0x80)++column;
        return {line+1,column};
    }
};

inline bool definition(const Value& value) {
    if(!std::holds_alternative<Pair>(value.data)||!is_list(value))return false;
    const auto fields=list(value);
    const auto* op=std::get_if<Symbol>(&fields[0].data);
    return fields.size()>=4&&op&&!op->lexical_context&&op->name()=="defn"&&
        std::holds_alternative<Symbol>(fields[1].data);
}

inline bool contains_comment(std::string_view region) {
    bool quoted=false, escaped=false;
    for(const char c:region) {
        if(quoted) {
            if(escaped)escaped=false;
            else if(c=='\\')escaped=true;
            else if(c=='"')quoted=false;
        } else if(c=='"')quoted=true;
        else if(c==';')return true;
    }
    return false;
}

inline EditorRefactorSpan deletion_range(const Snapshot& file,EditorRefactorSpan form) {
    const auto line=file.line_index(form.begin);
    const auto start=file.lines[line];
    auto through=file.bytes.find('\n',form.end);
    if(through==std::string_view::npos)through=file.bytes.size();
    const auto plain=[&](std::size_t first,std::size_t last) {
        const auto range=file.bytes.substr(first,last-first);
        return std::all_of(range.begin(),range.end(),horizontal);
    };
    if(!plain(start,form.begin)||!plain(form.end,through))
        throw Error("Safe Delete requires a definition on its own lines, without a trailing comment");
    if(line!=0) {
        auto previous=file.lines[line-1];
        while(previous<start&&horizontal(file.bytes[previous]))++previous;
        if(previous<start&&file.bytes[previous]==';')
            throw Error("A comment immediately precedes this definition. Review it separately; nothing was deleted.");
    }
    if(contains_comment(file.bytes.substr(form.begin,form.end-form.begin)))
        throw Error("This definition contains comments. Review them separately; nothing was deleted.");
    return {start,through+(through<file.bytes.size()?1:0)};
}

// A function definition evaluates to a value. Removing the last executed
// form could change Run Project's or a configured test's reported result even
// when no call refers to the function. Require an actual subsequent form in
// each applicable execution shape (the library prelude is shared by tests).
inline bool following_result(const std::vector<Snapshot>& files,const Snapshot& target) {
    using Role=editor_binding_detail::SourceRole;
    if(target.role!=Role::library)return false;
    bool later_library=false, later_entry=false, all_tests_nonempty=true, after=false;
    for(const auto& file:files) {
        if(&file==&target){after=true;continue;}
        if(file.role==Role::test) {
            all_tests_nonempty=all_tests_nonempty&&!EditorRefactorSyntax(file.bytes).forms().empty();
        } else if(after||(file.role==Role::entry)) {
            const bool nonempty=!EditorRefactorSyntax(file.bytes).forms().empty();
            if(file.role==Role::entry)later_entry=nonempty;
            else later_library|=nonempty;
        }
    }
    return (later_entry||later_library)&&(later_library||all_tests_nonempty);
}
} // namespace editor_safe_delete_detail

// Success: ("ok", ((path byte-start byte-end before after))).
// Blocking resolved uses: ("blocked", description, ((path byte-start byte-end line column) ...)).
inline List editor_safe_delete(const List& records,std::string_view active,std::size_t begin,std::size_t end,
                                const Environment& stock) {
    using namespace editor_safe_delete_detail;
    if(records.empty()||records.size()>8)throw Error("Safe Delete needs a closed project of one to eight files");
    std::vector<Snapshot> files;
    files.reserve(records.size());
    std::map<std::string_view,const Snapshot*> by_path;
    for(const auto& record:records) {
        files.emplace_back(list(record));
        if(!by_path.emplace(files.back().path,&files.back()).second)
            throw Error("Duplicate source path in Safe Delete snapshot");
    }
    const auto selected_file=by_path.find(active);
    if(selected_file==by_path.end())throw Error("The selected source is not in the project graph");
    const auto active_syntax=EditorRefactorSyntax(selected_file->second->bytes);
    auto selected=active_syntax.selection(begin,end);
    for(const auto& form:active_syntax.forms())
        if(definition(form)&&active_syntax.span(form)==selected) {
            selected=active_syntax.span(list(form)[1]);
            break;
        }

    const auto facts=editor_binding_index(records,active,selected.begin,selected.end,stock);
    const auto target=std::get<std::int64_t>(facts.at(0).data);
    const Snapshot* declared_file=nullptr;
    EditorRefactorSpan declaration{};
    std::string target_name;
    std::vector<std::pair<std::string_view,EditorRefactorSpan>> uses;
    for(const auto& item:list(facts.at(1))) {
        const auto row=list(item);
        if(std::get<std::int64_t>(row.at(0).data)!=target)continue;
        const auto path=by_path.at(text(row.at(1)));
        const EditorRefactorSpan span{static_cast<std::size_t>(integer(row.at(2))),
                                      static_cast<std::size_t>(integer(row.at(3)))};
        if(std::get<bool>(row.at(5).data)) {
            if(declared_file)throw Error("Safe Delete could not verify a unique declaration");
            declared_file=path;
            declaration=span;
            target_name=text(row.at(4));
        } else uses.emplace_back(path->path,span);
    }
    if(!declared_file)throw Error("Safe Delete requires a project declaration");
    const auto syntax=EditorRefactorSyntax(declared_file->bytes);
    const auto& forms=syntax.forms();
    const auto match=std::find_if(forms.begin(),forms.end(),[&](const Value& form) {
        return definition(form)&&syntax.span(list(form)[1])==declaration;
    });
    if(match==forms.end())
        throw Error("Safe Delete currently supports only complete top-level project functions");

    if(application_hook(target_name))
        throw Error("Cannot safely delete "+target_name+": Studio can call this application hook by name");

    if(!uses.empty()) {
        constexpr std::size_t display_limit=100;
        std::sort(uses.begin(),uses.end(),[](const auto& a,const auto& b) {
            return a.first==b.first?a.second.begin<b.second.begin:a.first<b.first;
        });
        List places;
        std::string message="Cannot delete "+target_name+": "+std::to_string(uses.size())+
            (uses.size()==1?" reference remains.":" references remain.");
        for(std::size_t i=0;i<std::min(uses.size(),display_limit);++i) {
            const auto& [path,span]=uses[i];
            const auto [line,column]=by_path.at(path)->position(span.begin);
            places.emplace_back(List{std::string(path),std::int64_t(span.begin),std::int64_t(span.end),
                                     std::int64_t(line),std::int64_t(column)});
            message+="\n"+std::string(path)+":"+std::to_string(line)+":"+std::to_string(column);
        }
        if(uses.size()>display_limit)
            message+="\n…and "+std::to_string(uses.size()-display_limit)+" more.";
        return {std::string("blocked"),std::move(message),Value(std::move(places))};
    }

    if(std::next(match)==forms.end()&&!following_result(files,*declared_file))
        throw Error("Safe Delete cannot remove the project's final executed form");
    const auto region=deletion_range(*declared_file,syntax.span(*match));
    const auto before=syntax.text(region);
    return {std::string("ok"),List{Value(List{std::string(declared_file->path),std::int64_t(region.begin),
                                 std::int64_t(region.end),std::string(before),std::string()})}};
}

} // namespace lisp

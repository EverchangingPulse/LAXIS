#pragma once

#include "editor_refactor_method_authority.hpp"

namespace lisp {

inline List editor_refactor_move_inputs(const Value& scope,std::string_view current,
                                        std::size_t start,std::size_t end,std::string_view new_name,
                                        const Environment& stock) {
    using namespace editor_refactor_method_detail;
    const auto text=[](const Value& value)->const std::string& {
        const auto* p=std::get_if<Text>(&value.data);
        if(!p)throw Error("Expected text in the checked move snapshot");
        return *p->storage;
    };
    if(!identifier(new_name))throw Error("Use a lowercase file name with letters, digits or hyphens");
    const auto fields=list(scope);
    if(fields.size()!=6)throw Error("A complete project snapshot is required for Move");
    const auto& manifest_path=text(fields[0]);
    const auto& manifest=text(fields[1]);
    const auto& entry=text(fields[2]);
    const auto& origin=text(fields[3]);
    const auto files=list(fields[4]), occupied=list(fields[5]);
    const auto prefix=manifest_path.substr(0,manifest_path.rfind('/')+1);
    const auto target="src/"+std::string(new_name)+".lxs";
    if(!origin.starts_with(prefix)||!entry.starts_with(prefix)||prefix.find('/')==std::string::npos||
       files.size()<2||files.size()>8)
        throw Error("Move requires a private named project with an explicit Sources list");
    for(const auto& item:occupied)if(std::string_view(text(item))==prefix+target)
        throw Error("The new file already exists or is open");
    const auto origin_relative=origin.substr(prefix.size());

    const EditorRefactorSyntax manifest_syntax(manifest);
    if(manifest_syntax.forms().size()!=1)throw Error("Choose one checked project manifest");
    const auto doc=list(manifest_syntax.forms().front());
    if(doc.empty()||symbol(doc.front())!="project")
        throw Error("Move requires a project manifest");
    std::map<std::string,Value> properties;
    for(std::size_t i=1;i<doc.size();++i) {
        const auto row=list(doc[i]);
        if(row.size()!=2||!std::holds_alternative<Symbol>(row[0].data)||
           !properties.emplace(symbol(row[0]),row[1]).second)
            throw Error("Malformed or duplicate project manifest field");
    }
    const auto get=[&](const std::string& key){
        auto it=properties.find(key);
        return it==properties.end()?Value(List{}):it->second;
    };
    const auto project_name=text(get("name"));
    if(!identifier(project_name)||project_name.size()>40||prefix!="projects/"+project_name+"/"||
       manifest_path!=prefix+project_name+".lxp"||prefix+text(get("entry"))!=entry||origin==entry)
        throw Error("The selected source and manifest must belong to one flat named project");
    for(const auto* field:{"modules","dependencies","tests","exports"})
        if(!list(get(field)).empty())throw Error("Move is not available for projects with modules, dependencies, tests or exports");
    const auto profiles=get("profiles");
    if(profiles!=read_one("((Debug interpreted) (Release interpreted))")&&
       profiles!=read_one("((Release interpreted) (Debug interpreted))"))
        throw Error("Move currently requires interpreted Debug and Release profiles");
    const auto ordered=list(get("sources"));
    if(ordered.size()!=files.size())throw Error("Move requires a complete explicit Sources order");
    std::set<std::string> paths;
    EditorRefactorSpan anchor{0,0};
    for(std::size_t i=0;i<ordered.size();++i) {
        const auto& rel=text(ordered[i]);
        const auto row=list(files[i]);
        if(!rel.starts_with("src/")||!rel.ends_with(".lxs")||rel.size()<=8||
           !identifier(std::string_view(rel).substr(4,rel.size()-8))||
           !paths.insert(rel).second||row.size()!=2||text(row[0])!=prefix+rel)
            throw Error("Sources must be explicit, duplicate-free and in the checked order");
        if(rel==origin_relative)anchor=manifest_syntax.span(ordered[i]);
    }
    if(anchor.begin==anchor.end||paths.contains(target))
        throw Error("The original Sources entry or destination could not be verified");

    native_pair::require_unshadowed_managed_syntax(stock,"defn","Move requires unshadowed stock definitions");
    native_pair::require_unshadowed_managed_syntax(stock,"if","Move requires unshadowed stock conditionals");
    require_stock<native_pair::AddEntry>(stock,"+");
    require_stock<native_pair::SubtractEntry>(stock,"-");
    require_stock<native_pair::MultiplyEntry>(stock,"*");
    require_stock<native_pair::NumericEqualEntry>(stock,"=");
    require_stock<native_pair::LessEntry>(stock,"<");
    require_stock<native_pair::GreaterEntry>(stock,">");
    List stable{Symbol{"+"},Symbol{"-"},Symbol{"*"},Symbol{"="},Symbol{"<"},Symbol{">"}};
    std::set<std::string> used{"defn","def","if","let","quote","true","false","nil","unit","load","require","eval"};
    for(auto* env=&stock;env;env=env->parent)
        for(const auto& [name,_]:env->bindings)used.insert(name);

    List signatures, checks, leases;
    EditorRefactorSpan selected{0,0};
    std::size_t previous_end=0;
    for(const auto& file:files) {
        const auto row=list(file);
        const auto& path=text(row[0]);
        const auto& contents=text(row[1]);
        const EditorRefactorSyntax syntax(contents);
        const auto& forms=syntax.forms();
        if(forms.empty()||forms.size()>32)
            throw Error("Each source must contain between one and 32 program forms");
        leases.emplace_back(List{path,contents});
        if(path==entry) {
            if(forms.size()!=1)throw Error("The entry needs one closed expression");
            checks.emplace_back(List{forms.front(),Value(List{})});
            continue;
        }
        for(const auto& form:forms) {
            if(!is_list(form))throw Error("Non-entry files may contain only plain functions");
            const auto body=list(form);
            if(body.size()<4||symbol(body[0])!="defn"||!identifier(symbol(body[1]))||
               !used.insert(symbol(body[1])).second||!is_list(body[2]))
                throw Error("A declaration is unsupported or shadows another binding");
            const auto params=list(body[2]);
            std::set<std::string> names;
            for(const auto& param:params)
                if(!identifier(symbol(param))||!names.insert(symbol(param)).second)
                    throw Error("Move requires plain distinct parameter names");
            signatures.emplace_back(List{body[1],static_cast<std::int64_t>(params.size())});
            for(std::size_t j=3;j<body.size();++j)
                checks.emplace_back(List{body[j],Value(params)});
        }
        if(path==origin) {
            if(contents!=current)throw Error("Save the current source before moving a definition");
            if(forms.size()<2||contents.find('\r')!=std::string::npos)
                throw Error("The source must retain another function and use LF line endings");
            selected=syntax.top_level_selection(start,end).extent;
            if(selected!=syntax.span(forms.back()))throw Error("Select the final complete function in the source");
            previous_end=syntax.span(forms[forms.size()-2]).end;
        }
    }
    if(selected.begin==selected.end)throw Error("The selected source was not in the project snapshot");
    List facts{true,std::string{},prefix,origin_relative,target,manifest_path,std::string(current),manifest,
               static_cast<std::int64_t>(selected.begin),static_cast<std::int64_t>(selected.end),
               static_cast<std::int64_t>(previous_end),static_cast<std::int64_t>(anchor.begin),
               static_cast<std::int64_t>(anchor.end)};
    return {Value(std::move(facts)),Value(std::move(signatures)),Value(std::move(checks)),
            Value(std::move(stable)),Value(std::move(leases))};
}

} // namespace lisp

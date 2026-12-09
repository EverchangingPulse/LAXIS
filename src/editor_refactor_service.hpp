#pragma once

// The Android bridge and ARM64 qualification fixture use this same gateway.
#include "editor_refactor_authority.hpp"
#include "native-pair-trace.hpp"
#include "port-files.hpp"
#include <sstream>

namespace lisp {

inline bool editor_refactor_identifier(std::string_view name) {
    if(name.empty()||name.size()>64||name.front()<'a'||name.front()>'z')return false;
    return std::all_of(name.begin(),name.end(),[](char ch){
        return (ch>='a'&&ch<='z')||(ch>='0'&&ch<='9')||ch=='-';
    });
}

inline bool editor_refactor_symbol_used(const Value& form,std::string_view name) {
    if(const auto* symbol=std::get_if<Symbol>(&form.data))return symbol->name()==name;
    if(!is_list(form))return false;
    const auto fields=list(form);
    return std::any_of(fields.begin(),fields.end(),[&](const Value& field){
        return editor_refactor_symbol_used(field,name);
    });
}

class EditorRefactorService {
    std::istringstream input_;
    std::ostringstream output_;
    Runtime runtime_{input_,output_};
    // Snapshot stock binding identities before loading the checked implementation.
    Environment stock_=NativePairTraceAccess::top_level(runtime_);

public:
    EditorRefactorService(std::string_view source,std::string_view image) {
        const auto no_deps=[](const std::string&) -> HostLoadSource {
            throw Error("Unpackaged refactoring service dependency");
        };
        (void)laxis::aot::load_file(runtime_,"<entry>",{std::string(source),"editor-refactor-native.lxs"},no_deps,image);
    }

    Value preview(std::string_view source,std::size_t begin,std::size_t end,const std::string& name){
        if(!editor_refactor_identifier(name))
            throw Error("Use a lowercase function name with letters, digits or hyphens");
        auto facts=editor_refactor_function_facts(source,begin,end,stock_);
        if(std::any_of(facts.reserved.begin(),facts.reserved.end(),[&](const Value& word){
               return symbol(word)==name;
           })||std::any_of(facts.forms.begin(),facts.forms.end(),[&](const Value& form){
               return editor_refactor_symbol_used(form,name);
           }))
            throw Error("That name is already in scope or appears in the source");
        List parameters;
        for(const auto& param:facts.selected.parameters) {
            if(!editor_refactor_identifier(param))
                throw Error("This refactor requires plain lowercase parameter names");
            parameters.emplace_back(Symbol{param});
        }
        const auto range=facts.selected.expression_span;
        const auto selected=source.substr(range.begin,range.end-range.begin);
        List record{true,Value(std::string{}),name,Value(List{}),std::string(selected),
                    selected.starts_with("["),std::string(source.find("\r\n")!=std::string_view::npos?"\r\n":"\n"),
                    static_cast<std::int64_t>(range.begin),static_cast<std::int64_t>(range.end),
                    static_cast<std::int64_t>(facts.insertion)};
        auto& root=NativePairTraceAccess::top_level(runtime_);
        const auto target=root.get("rf-native-extract-preview");
        const auto* function=std::get_if<std::shared_ptr<Function>>(&target.data);
        if(!function||!*function||!is_verified_pair_callable(**function,root))
            throw Error("The Extract Function planner is not authenticated");
        List inputs{Value(std::move(record)),facts.selected.expression,Value(std::move(parameters)),Value(std::move(facts.stable))};
        List call{Symbol{"rf-native-extract-preview"}};
        for(const auto& input:inputs)call.emplace_back(List{Symbol{"quote"},input});
        const Value site(call);
        return NativePairTraceAccess::invoke_native_multicall(runtime_,root,{&site,1},**function,std::move(inputs));
    }
};

} // namespace lisp

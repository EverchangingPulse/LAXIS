#pragma once

// The Android bridge and ARM64 qualification fixture use this same gateway.
#include "editor_refactor_authority.hpp"
#include "editor_refactor_method_authority.hpp"
#include "editor_refactor_move_authority.hpp"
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

    Value invoke(const std::string& entry,List inputs) {
        auto& root=NativePairTraceAccess::top_level(runtime_);
        const auto target=root.get(entry);
        const auto* function=std::get_if<std::shared_ptr<Function>>(&target.data);
        if(!function||!*function||!is_verified_pair_callable(**function,root))
            throw Error("The requested refactor planner is not authenticated");
        List call{Symbol{entry}};
        for(const auto& input:inputs)call.emplace_back(List{Symbol{"quote"},input});
        const Value site(call);
        return NativePairTraceAccess::invoke_native_multicall(runtime_,root,{&site,1},**function,std::move(inputs));
    }

    static void fresh_name(const EditorRefactorFunctionFacts& facts,const std::string& name){
        if(!editor_refactor_identifier(name))
            throw Error("Use a lowercase name with letters, digits or hyphens");
        if(std::any_of(facts.reserved.begin(),facts.reserved.end(),[&](const Value& word){return symbol(word)==name;})||
           std::any_of(facts.forms.begin(),facts.forms.end(),[&](const Value& form){return editor_refactor_symbol_used(form,name);}))
            throw Error("That name is already in scope or appears in the source");
    }

    static List checked_parameters(const EditorRefactorFunctionFacts& facts){
        List parameters;
        for(const auto& param:facts.selected.parameters) {
            if(!editor_refactor_identifier(param))
                throw Error("This refactor requires plain lowercase parameter names");
            parameters.emplace_back(Symbol{param});
        }
        return parameters;
    }

    static std::string newline(std::string_view source) {
        return source.find("\r\n")!=std::string_view::npos?"\r\n":"\n";
    }

public:
    EditorRefactorService(std::string_view source,std::string_view image,
                          std::string unit="editor-refactor-native.lxs") {
        const auto no_deps=[](const std::string&) -> HostLoadSource {
            throw Error("Unpackaged refactoring service dependency");
        };
        (void)laxis::aot::load_file(runtime_,"<entry>",{std::string(source),std::move(unit)},no_deps,image);
    }

    Value voice_code_facts(List facts) {
        return invoke("rf-native-voice-code",{Value(std::move(facts))});
    }

    Value failed_test_ids(const List& rows,const List& reports) {
        return invoke("rf-native-test-failed-ids",{rows,reports});
    }

    Value preview_symbol(std::int64_t route,List index,const std::string& new_name) {
        return invoke("es-native-preview",{route,std::move(index),new_name});
    }

    Value preview(std::string_view source,std::size_t begin,std::size_t end,const std::string& name){
        auto facts=editor_refactor_function_facts(source,begin,end,stock_);
        fresh_name(facts,name);
        auto parameters=checked_parameters(facts);
        const auto range=facts.selected.expression_span;
        const auto selected=source.substr(range.begin,range.end-range.begin);
        List record{true,Value(std::string{}),name,Value(List{}),std::string(selected),
                    selected.starts_with("["),std::string(source.find("\r\n")!=std::string_view::npos?"\r\n":"\n"),
                    static_cast<std::int64_t>(range.begin),static_cast<std::int64_t>(range.end),
                    static_cast<std::int64_t>(facts.insertion)};
        return invoke("rf-native-extract-preview",{Value(std::move(record)),facts.selected.expression,
                      Value(std::move(parameters)),Value(std::move(facts.stable))});
    }

    Value preview_method(std::string_view source,std::size_t begin,std::size_t end,const std::string& name) {
        auto facts=editor_refactor_method_facts(source,begin,end,name,stock_);
        const auto range=facts.selected.expression_span;
        const auto pattern=facts.selected.parameter_span;
        const auto selected=source.substr(range.begin,range.end-range.begin);
        List record{true,Value(std::string{}),name,Value(List{}),std::string(selected),
                    selected.starts_with("["),newline(source),static_cast<std::int64_t>(range.begin),
                    static_cast<std::int64_t>(range.end),static_cast<std::int64_t>(facts.selected.insertion_offset),
                    std::string(source.substr(pattern.begin,pattern.end-pattern.begin))};
        return invoke("rf-native-extract-method-preview",{Value(std::move(record)),facts.selected.expression,
                      Value(std::move(facts.ordered_parameters)),Value(std::move(facts.stable))});
    }

    Value preview_move(const Value& scope,std::string_view source,std::size_t begin,std::size_t end,
                       std::string_view target_name) {
        return invoke("rf-native-move-preview",
                      editor_refactor_move_inputs(scope,source,begin,end,target_name,stock_));
    }

    Value preview_class(std::string_view source,std::size_t begin,std::size_t end,
                        const std::string& class_name,const std::string& operation_name){
        auto facts=editor_refactor_function_facts(source,begin,end,stock_);
        fresh_name(facts,class_name);
        fresh_name(facts,operation_name);
        fresh_name(facts,"extract-class-receiver");
        if(class_name==operation_name||class_name=="extract-class-receiver"||operation_name=="extract-class-receiver")
            throw Error("Choose separate unused names for the class and its operation");
        if(list(facts.selected.definition).size()!=4||facts.selected.body_index!=3)
            throw Error("Extract Class currently requires a function with one complete body expression");
        using editor_refactor_method_detail::require_stock;
        require_stock<native_pair::ObjectClassEntry>(stock_,"class");
        require_stock<native_pair::ObjectNewEntry>(stock_,"new");
        require_stock<native_pair::GenericEntry>(stock_,"generic");
        require_stock<native_pair::AddMethodEntry>(stock_,"add-method");
        require_stock<native_pair::ObjectRawSlotReadEntry>(stock_,"raw-slot");
        for(const auto* syntax:{"defclass","defgeneric","defmethod","let","quote"})
            native_pair::require_unshadowed_managed_syntax(stock_,syntax,"Extract Class requires unshadowed stock syntax");
        for(const auto* name:{"class","new","generic","add-method","raw-slot"})facts.stable.emplace_back(Symbol{name});
        const auto range=facts.selected.expression_span;
        const auto selected=source.substr(range.begin,range.end-range.begin);
        auto parameters=checked_parameters(facts);
        List record{true,Value(std::string{}),class_name,operation_name,std::string(selected),
                    selected.starts_with("["),newline(source),static_cast<std::int64_t>(range.begin),
                    static_cast<std::int64_t>(range.end),static_cast<std::int64_t>(facts.insertion)};
        return invoke("rf-native-extract-class-preview",{Value(std::move(record)),facts.selected.expression,
                      Value(std::move(parameters)),Value(std::move(facts.stable))});
    }
};

} // namespace lisp

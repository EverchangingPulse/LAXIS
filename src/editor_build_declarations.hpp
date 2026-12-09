#pragma once

// An inert catalogue of source declarations. This deliberately does not
// expand macros, resolve classes, install a reader extension, or run source.
#include "lisp.hpp"
#include "unicode.hpp"

#include <optional>
#include <set>
#include <string>
#include <string_view>
#include <vector>

namespace lisp {

struct EditorBuildDeclaration {
    std::string kind;
    std::string name;
    // Methods identify a dispatch signature by its specializers, in argument
    // order. "nil" denotes an unspecialized slot. Other kinds have no signature.
    std::string signature;
    // One-based Reader locations: columns count original UTF-8 bytes.
    unsigned line, column;
    unsigned definition_line, definition_column;
    unsigned definition_end_line, definition_end_column; // half-open
};

namespace editor_build_detail {
inline constexpr std::size_t maximum_source_bytes=1024*1024;
inline constexpr std::size_t maximum_source_forms=4096;
inline constexpr std::size_t maximum_name_bytes=256;
inline constexpr std::size_t maximum_signature_bytes=768;
inline constexpr std::size_t maximum_method_parameters=64;

inline const Symbol* name(const Value& token) {
    const auto* key=std::get_if<Symbol>(&token.data);
    if(!key||key->lexical_context||key->name().empty()||key->name().size()>maximum_name_bytes||
        key->name().front()==':'||key->name().front()=='&')
        return nullptr;
    return key;
}

inline std::optional<std::string> method_signature(const Value& parameters) {
    if(!is_list(parameters))return std::nullopt;
    const auto params=list(parameters);
    if(params.size()>maximum_method_parameters)return std::nullopt;
    std::set<std::string> names;
    std::string signature="(";
    for(const auto& item:params) {
        std::string specializer="nil";
        if(const auto* parameter=name(item)) {
            if(!names.insert(parameter->name()).second)return std::nullopt;
        } else {
            if(!is_list(item))return std::nullopt;
            const auto spec=list(item);
            if(spec.size()!=2)return std::nullopt;
            const auto* typed_parameter=name(spec[0]);
            if(!typed_parameter||!names.insert(typed_parameter->name()).second)return std::nullopt;
            if(const auto* type=name(spec[1]))specializer=type->name();
            else if(!std::holds_alternative<Nil>(spec[1].data))return std::nullopt;
        }
        if(signature.size()>1)signature+=' ';
        if(signature.size()+specializer.size()+1>maximum_signature_bytes)return std::nullopt;
        signature+=specializer;
    }
    signature+=')';
    return signature;
}

inline std::optional<EditorBuildDeclaration> declaration(const Value& ast) {
    const auto* pair=std::get_if<Pair>(&ast.data);
    if(!pair||!*pair)return std::nullopt;
    const auto* head=std::get_if<Symbol>(&(*pair)->head.data);
    if(!head||head->lexical_context)return std::nullopt;
    const auto& operation=head->name();
    std::string_view kind;
    if(operation=="defn")kind="function";
    else if(operation=="defclass")kind="class";
    else if(operation=="defmethod")kind="method";
    else if(operation=="defmacro")kind="macro";
    else if(operation=="defgeneric")kind="generic";
    else return std::nullopt;
    if(!is_list(ast))return std::nullopt;
    const auto form=list(ast);
    if(kind=="generic"?form.size()!=3:kind=="class"?form.size()!=4:form.size()<4)return std::nullopt;
    const auto* label=name(form[1]);
    if(!label||!is_list(form[2])||(kind=="class"&&!is_list(form[3])))return std::nullopt;
    if(!form[1].origin||!ast.origin)throw Error("Missing declaration source origin");
    std::string signature;
    if(kind=="method") {
        auto typed=method_signature(form[2]);
        if(!typed)return std::nullopt;
        signature=std::move(*typed);
    }
    return EditorBuildDeclaration{
        std::string(kind),label->name(),std::move(signature),
        form[1].origin->line,form[1].origin->column,
        ast.origin->line,ast.origin->column,ast.origin->end_line,ast.origin->end_column
    };
}
} // namespace editor_build_detail

inline std::vector<EditorBuildDeclaration> editor_build_declarations(
    std::string_view source,std::string_view logical_path) {
    using namespace editor_build_detail;
    if(logical_path.empty()||logical_path.size()>768||
        logical_path.find_first_of("\r\n")!=std::string_view::npos||
        logical_path.find('\0')!=std::string_view::npos||!unicode::valid(logical_path))
        throw Error("Build declaration scan requires a valid logical path");
    const auto origin=std::string(logical_path);
    if(source.size()>maximum_source_bytes)
        throw Error(origin+": build declaration scan exceeds 1 MiB");
    if(source.find('\0')!=std::string_view::npos||!unicode::valid(source))
        throw Error(origin+": build declaration scan requires valid UTF-8 source");
    Reader reader{source,origin};
    std::vector<EditorBuildDeclaration> rows;
    std::size_t forms=0;
    while(auto form=reader.next()) {
        if(++forms>maximum_source_forms)
            throw Error(origin+": build declaration scan exceeds 4096 forms");
        if(auto item=declaration(*form))rows.push_back(std::move(*item));
    }
    return rows;
}
} // namespace lisp

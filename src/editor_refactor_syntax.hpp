#pragma once

#include "lisp.hpp"
#include "unicode.hpp"

#include <cctype>
#include <cstddef>
#include <set>
#include <string>
#include <string_view>
#include <vector>

namespace lisp {

// Half-open byte offsets into the original UTF-8 snapshot. In particular these
// are not Android UTF-16 indices, nor positions in a reprinted Lisp value.
struct EditorRefactorSpan {
    std::size_t begin, end;
    bool operator==(const EditorRefactorSpan&) const = default;
};

struct EditorRefactorSelection {
    Value definition;
    Value expression;
    EditorRefactorSpan definition_span;
    EditorRefactorSpan expression_span;
    std::size_t body_index; // index in (defn name parameters first-body ...)
    std::vector<std::string> parameters;
    std::size_t insertion_offset; // before definition and any directly attached doc comments

    List region() const {
        return {std::int64_t(definition_span.begin),std::int64_t(definition_span.end),
                std::int64_t(expression_span.begin),std::int64_t(expression_span.end),
                std::int64_t(body_index),std::int64_t(insertion_offset)};
    }
};

struct EditorRefactorMethodSelection {
    Value definition;
    Value expression;
    EditorRefactorSpan definition_span;
    EditorRefactorSpan expression_span;
    EditorRefactorSpan parameter_span;
    std::size_t body_index;
    std::size_t insertion_offset; // after original method

    List region() const {
        return {std::int64_t(definition_span.begin),std::int64_t(definition_span.end),
                std::int64_t(expression_span.begin),std::int64_t(expression_span.end),
                std::int64_t(body_index),std::int64_t(insertion_offset),
                std::int64_t(parameter_span.begin),std::int64_t(parameter_span.end)};
    }
};

struct EditorRefactorTopLevel {
    EditorRefactorSpan extent;
    Value ast;
};

// Parse with the stock reader and preserve the original bytes. There is no
// Runtime or reader dispatch: user read extensions cannot run in a refactor.
class EditorRefactorSyntax {
    static constexpr std::string_view origin_name = "<editor-refactor>";
    static constexpr std::size_t maximum_bytes = 1024 * 1024;
    static constexpr std::size_t maximum_forms = 4096;
    std::string bytes_;
    std::vector<std::size_t> line_starts_{0};
    std::vector<Value> forms_;

    std::size_t byte_at(unsigned line, unsigned column) const {
        if (line==0 || line>line_starts_.size() || column==0)
            throw Error("Invalid editor syntax source position");
        const auto start=line_starts_[line-1];
        const auto limit=line<line_starts_.size()?line_starts_[line]-1:bytes_.size();
        if (column-1>limit-start)
            throw Error("Invalid editor syntax source column");
        return start+column-1;
    }

    bool utf8_boundary(std::size_t offset) const {
        return offset==bytes_.size() ||
            (offset<bytes_.size() && (static_cast<unsigned char>(bytes_[offset])&0xc0)!=0x80);
    }

    static bool horizontal(char c) { return c==' ' || c=='\t'; }
    std::size_t line_start_at(std::size_t offset) const {
        if (offset==0) return 0;
        const auto newline=bytes_.rfind('\n',offset-1);
        return newline==std::string::npos?0:newline+1;
    }

    std::size_t before_with_doc_comments(std::size_t begin,std::size_t previous_end) const {
        auto insertion=line_start_at(begin);
        auto at=insertion;
        while (at<begin && horizontal(bytes_[at])) ++at;
        // Two definitions may share one line. Do not cross previous code.
        if (at!=begin || insertion<previous_end) return begin;
        while (insertion>previous_end) {
            const auto prior=line_start_at(insertion-1);
            if (prior<previous_end) break;
            auto marker=prior;
            while (marker<insertion-1 && horizontal(bytes_[marker])) ++marker;
            if (marker>=insertion-1 || bytes_[marker]!=';') break;
            insertion=prior;
        }
        return insertion;
    }

    bool ends_line(std::size_t end) const {
        while (end<bytes_.size() && (horizontal(bytes_[end]) || bytes_[end]=='\r')) ++end;
        return end==bytes_.size() || bytes_[end]=='\n';
    }

    static const Symbol* ordinary_parameter(const Value& value) {
        const auto* name=std::get_if<Symbol>(&value.data);
        if (!name || name->lexical_context || name->name().empty() ||
            name->name().starts_with('&') || name->name().starts_with(':')) return nullptr;
        return name;
    }

public:
    explicit EditorRefactorSyntax(std::string_view source) {
        if (source.size()>maximum_bytes)
            throw Error("Editor refactor source exceeds 1 MiB");
        if (!unicode::valid(source))
            throw Error("Editor refactor requires a valid UTF-8 snapshot");
        bytes_=source;
        for (std::size_t i=0;i<bytes_.size();++i)
            if (bytes_[i]=='\n') line_starts_.push_back(i+1);
        Reader reader{std::string_view(bytes_),std::string(origin_name)};
        while (auto form=reader.next()) {
            if (forms_.size()>=maximum_forms)
                throw Error("Editor refactor source exceeds the form limit");
            forms_.push_back(std::move(*form));
        }
    }

    const std::vector<Value>& forms() const { return forms_; }

    // Move consumes the whole ordered project snapshot, not only the selected
    // declaration. Do not drop comments, executable entry forms, or raw bytes
    // by reprinting: the caller passes the original snapshot separately.
    List top_level_span_rows() const {
        List rows;
        rows.reserve(forms_.size());
        for (const auto& ast:forms_) {
            const auto extent=span(ast);
            rows.emplace_back(List{std::int64_t(extent.begin),std::int64_t(extent.end),ast});
        }
        return rows;
    }

    EditorRefactorSpan span(const Value& value) const {
        const auto& origin=value.origin;
        if (!origin || origin->source!=origin_name || origin->previous ||
            origin->definition || !origin->transformer.empty())
            throw Error("Editor refactor requires an original source form");
        const auto begin=byte_at(origin->line,origin->column);
        const auto end=byte_at(origin->end_line,origin->end_column);
        if (begin>=end || !utf8_boundary(begin) || !utf8_boundary(end))
            throw Error("Invalid editor syntax source span");
        return {begin,end};
    }

    std::string_view text(EditorRefactorSpan extent) const {
        if (extent.begin>extent.end || !utf8_boundary(extent.begin) || !utf8_boundary(extent.end))
            throw Error("Invalid editor source range");
        return std::string_view(bytes_).substr(extent.begin,extent.end-extent.begin);
    }

    // Only the edge whitespace of a selection is ignored. Comments and
    // prefixes are source, not trivia that may be silently dropped.
    EditorRefactorSpan selection(std::size_t begin,std::size_t end) const {
        if (begin>=end || !utf8_boundary(begin) || !utf8_boundary(end))
            throw Error("Choose a nonempty editor selection at UTF-8 character boundaries");
        while (begin<end && std::isspace(static_cast<unsigned char>(bytes_[begin]))) ++begin;
        while (begin<end && std::isspace(static_cast<unsigned char>(bytes_[end-1]))) --end;
        if (begin==end) throw Error("Select an expression, not whitespace");
        return {begin,end};
    }

    EditorRefactorTopLevel top_level_selection(std::size_t begin,std::size_t end) const {
        const auto selected=selection(begin,end);
        for (const auto& ast:forms_) {
            if (span(ast)==selected) return {selected,ast};
        }
        throw Error("Select exactly one complete top-level source form");
    }

    EditorRefactorSelection defn_body_selection(std::size_t begin,std::size_t end) const {
        const auto selected=selection(begin,end);
        std::size_t previous_end=0;
        for (const auto& candidate:forms_) {
            const auto definition_span=span(candidate);
            if (selected.begin>=definition_span.end) {
                previous_end=definition_span.end;
                continue;
            }
            if (selected.begin<definition_span.begin || selected.end>definition_span.end) break;
            if (!is_list(candidate))
                throw Error("Select one complete expression in a top-level defn body");
            const auto fields=list(candidate);
            if (fields.size()<4 || !std::holds_alternative<Symbol>(fields[0].data) ||
                symbol(fields[0])!="defn" || !std::holds_alternative<Symbol>(fields[1].data) ||
                !is_list(fields[2]))
                throw Error("Select one complete expression in a plain top-level defn body");
            // Prefix return types and typed/destructured parameters require
            // preservation of inference and evaluation contracts, not hoisting.
            if (const auto* first=std::get_if<Symbol>(&fields[3].data);
                first && first->name().starts_with(':'))
                throw Error("Refactoring typed function declarations is not supported");
            std::vector<std::string> parameters;
            std::set<std::string> seen;
            for (const auto& parameter:list(fields[2])) {
                const auto* name=ordinary_parameter(parameter);
                if (!name || !seen.insert(name->name()).second)
                    throw Error("Refactoring requires plain distinct parameter names");
                parameters.push_back(name->name());
            }
            for (std::size_t i=3;i<fields.size();++i) {
                if (span(fields[i])==selected)
                    return {candidate,fields[i],definition_span,selected,i,std::move(parameters),
                            before_with_doc_comments(definition_span.begin,previous_end)};
            }
            throw Error("Selection must match one complete direct defn body expression");
        }
        throw Error("Select one complete expression in a top-level defn body");
    }

    EditorRefactorMethodSelection defmethod_body_selection(std::size_t begin,std::size_t end) const {
        const auto selected=selection(begin,end);
        for (const auto& candidate:forms_) {
            const auto definition_span=span(candidate);
            if (selected.begin<definition_span.begin || selected.end>definition_span.end) continue;
            if (!is_list(candidate))
                throw Error("Select one complete expression in a top-level defmethod body");
            const auto fields=list(candidate);
            if (fields.size()<4 || !std::holds_alternative<Symbol>(fields[0].data) ||
                symbol(fields[0])!="defmethod" || !std::holds_alternative<Symbol>(fields[1].data) ||
                !is_list(fields[2]))
                throw Error("Select one complete expression in a plain top-level defmethod body");
            if (const auto* first=std::get_if<Symbol>(&fields[3].data);
                first && first->name().starts_with(':'))
                throw Error("Refactoring typed method declarations is not supported");
            const auto parameter_span=span(fields[2]);
            const auto surface=text(parameter_span);
            if (surface.front()!='(' && surface.front()!='[')
                throw Error("Select a defmethod with an explicit parameter pattern");
            std::set<std::string> seen;
            for (const auto& parameter:list(fields[2])) {
                const auto* plain=ordinary_parameter(parameter);
                std::string name;
                if (plain) name=plain->name();
                else if (is_list(parameter)) {
                    const auto pattern=list(parameter);
                    if (const auto raw=text(span(parameter)); (raw.front()=='(' || raw.front()=='[') &&
                        pattern.size()==2 && std::holds_alternative<Symbol>(pattern[1].data)) {
                        if (const auto* specialized=ordinary_parameter(pattern[0]))
                            name=specialized->name();
                    }
                }
                if (name.empty() || !seen.insert(name).second)
                    throw Error("Use distinct plain method parameters or named class specializers");
            }
            if (!ends_line(definition_span.end))
                throw Error("Refactoring a method requires its declaration to end the line");
            for (std::size_t i=3;i<fields.size();++i) {
                if (span(fields[i])==selected)
                    return {candidate,fields[i],definition_span,selected,parameter_span,
                            i,definition_span.end};
            }
            throw Error("Selection must match one complete direct defmethod body expression");
        }
        throw Error("Select one complete expression in a top-level defmethod body");
    }
};

inline EditorRefactorSelection editor_refactor_selection(std::string_view source,
                    std::size_t selection_begin,std::size_t selection_end) {
    return EditorRefactorSyntax(source).defn_body_selection(selection_begin,selection_end);
}

} // namespace lisp

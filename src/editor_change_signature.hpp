#pragma once

// Checked argument and declaration source ranges for Change Signature. No user
// code, readers, macros or compiler extensions are evaluated during a preview.
#include "editor_binding_index.hpp"
#include "editor_refactor_syntax.hpp"
#include <algorithm>
#include <map>
#include <set>
#include <iterator>

namespace lisp {
namespace editor_signature_detail {
using Byte = std::size_t;
using Id = std::int64_t;
struct Occurrence {
    Id id;
    std::string path;
    EditorRefactorSpan range;
    std::string word;
    bool declaration;
};
struct Parameter {
    std::string old_name, new_name;
};
struct Patch {
    Byte end;
    std::string replacement;
};
inline bool ascii_space(char ch) {
    return ch == ' ' || ch == '\t' || ch == '\r' || ch == '\n' || ch == '\f' || ch == '\v';
}

struct File {
    std::string source;
    EditorRefactorSyntax syntax;
    std::map<Byte, Patch> patches;
    std::map<Byte, Occurrence> occurrences;
    explicit File(std::string bytes) : source(std::move(bytes)), syntax(source) {}

    void patch(EditorRefactorSpan range, std::string replacement) {
        if (syntax.text(range) == replacement) return;
        auto at = patches.lower_bound(range.begin);
        if ((at != patches.end() && at->first < range.end) ||
            (at != patches.begin() && std::prev(at)->second.end > range.begin))
            throw Error("Overlapping signature edits could not be verified");
        patches.emplace(range.begin, Patch{range.end, std::move(replacement)});
    }

    std::string amended(EditorRefactorSpan range) const {
        std::string result;
        auto at = patches.lower_bound(range.begin);
        if (at != patches.begin() && std::prev(at)->second.end > range.begin)
            throw Error("An edit crosses an argument boundary");
        auto cursor = range.begin;
        while (at != patches.end() && at->first < range.end) {
            if (at->second.end > range.end) throw Error("An edit crosses an argument boundary");
            result += syntax.text({cursor, at->first});
            result += at->second.replacement;
            cursor = at++->second.end;
        }
        result += syntax.text({cursor, range.end});
        return result;
    }

    void reorder(const std::vector<EditorRefactorSpan>& ranges,
                 const std::vector<std::size_t>& order) {
        if (ranges.size() != order.size() || ranges.empty())
            throw Error("Malformed signature permutation");
        std::string result;
        for (std::size_t i = 0; i < order.size(); ++i) {
            if (i != 0) {
                const auto separator = syntax.text({ranges[i - 1].end, ranges[i].begin});
                if (separator.empty() || !std::all_of(separator.begin(),separator.end(),ascii_space))
                    throw Error("Separate reordered parameters or arguments with whitespace, without comments");
                result += separator;
            }
            result += amended(ranges[order[i]]);
        }
        const EditorRefactorSpan range{ranges.front().begin, ranges.back().end};
        patches.erase(patches.lower_bound(range.begin), patches.lower_bound(range.end));
        patch(range,std::move(result));
    }

    void check_boundaries(EditorRefactorSpan group,Byte prefix,
                          const std::vector<EditorRefactorSpan>& ranges,bool call) const {
        const auto leading = syntax.text({prefix,ranges.front().begin});
        const auto trailing = syntax.text({ranges.back().end,group.end - 1});
        if ((call && leading.empty()) ||
            !std::all_of(leading.begin(),leading.end(),ascii_space) ||
            !std::all_of(trailing.begin(),trailing.end(),ascii_space))
            throw Error("Reordering requires a plainly delimited list without comments on its arguments");
    }

    const Occurrence* original_token(const Value& value) const {
        if (!value.origin || !std::holds_alternative<Symbol>(value.data)) return nullptr;
        const auto range = syntax.span(value);
        const auto at = occurrences.find(range.begin);
        return at != occurrences.end() && at->second.range == range ? &at->second : nullptr;
    }
};

inline std::string get_text(const Value& value) {
    const auto* text = std::get_if<Text>(&value.data);
    if (!text) throw Error("Expected source text in the checked binding index");
    return *text->storage;
}

inline bool identifier(std::string_view word) {
    if (word.empty() || word.size() > 64 || word.front() < 'a' || word.front() > 'z') return false;
    return std::all_of(word.begin(), word.end(), [](unsigned char ch) {
        return (ch >= 'a' && ch <= 'z') || (ch >= '0' && ch <= '9') || ch == '-';
    });
}

inline std::vector<Parameter> parse(std::string_view request) {
    if (request.size() > 4096) throw Error("The requested signature is too long");
    auto at = request.begin(), end = request.end();
    auto spaces = [&] { while (at != end && ascii_space(*at)) ++at; };
    auto word = [&]() {
        const auto start = at;
        while (at != end && !ascii_space(*at) && *at != '=' && *at != ',') ++at;
        return std::string(start, at);
    };

    std::vector<Parameter> result;
    spaces();
    while (at != end) {
        if (result.size() >= 64) throw Error("Change Signature supports up to 64 fixed parameters");
        auto old_name = word();
        if (old_name.empty())
            throw Error("List each old parameter in the new order, using old=new for a rename");
        auto new_name = old_name;
        spaces();
        if (at != end && *at == '=') {
            ++at;
            spaces();
            new_name = word();
            if (!identifier(new_name))
                throw Error("Use a lowercase new parameter name with letters, digits or hyphens");
            if (at != end && !ascii_space(*at) && *at != ',')
                throw Error("Use only one '=' in a parameter rename");
            spaces();
        }
        result.push_back({std::move(old_name),std::move(new_name)});
        if (at != end && *at == ',') {
            ++at;
            spaces();
            if (at == end || *at == ',') throw Error("Missing parameter after comma");
        }
    }
    return result;
}

inline bool named(const Value& value, std::string_view name) {
    const auto* key = std::get_if<Symbol>(&value.data);
    return key && !key->lexical_context && key->name() == name;
}

inline bool literal(const Value& value) {
    // All non-Pair non-Symbol expressions allowed by the index are stock
    // immutable literals. In particular no reader dispatch is available.
    return std::holds_alternative<Nil>(value.data) || std::holds_alternative<Unit>(value.data) ||
        std::holds_alternative<bool>(value.data) || std::holds_alternative<std::int64_t>(value.data) ||
        std::holds_alternative<double>(value.data) || std::holds_alternative<BigInt>(value.data) ||
        std::holds_alternative<Text>(value.data);
}

inline bool local_read(const File& file, const Value& value, const std::set<Id>& global_ids) {
    const auto* occurrence = file.original_token(value);
    return occurrence && !occurrence->declaration && !global_ids.contains(occurrence->id);
}

inline bool ordinary_list_surface(const File& file, const Value& node) {
    if (!is_list(node) || !node.origin) return false;
    const auto bytes = file.syntax.text(file.syntax.span(node));
    return bytes.size() >= 2 && (bytes.front() == '(' || bytes.front() == '[');
}

} // namespace editor_signature_detail

// The caller authenticates the complete ordered source graph. The returns are
// (file, byte start, byte end, expected old text, replacement), non-overlapping
// and ordered in each source. File leases and applying edits are separate.
inline List editor_change_signature(const List& files, std::string_view active,
        std::size_t begin, std::size_t end, std::string_view request, const Environment& stock) {
    using namespace editor_signature_detail;
    const auto desired = parse(request);
    const auto analysis = editor_binding_index(files, active, begin, end, stock);
    const auto target = std::get<Id>(analysis[0].data);
    std::set<std::string> reserved;
    for (const auto& value : list(analysis[2])) {
        if (const auto* key = std::get_if<Symbol>(&value.data)) reserved.insert(key->name());
        else reserved.insert(get_text(value));
    }
    std::map<std::string, File> project;
    for (const auto& source : files) {
        const auto row = list(source);
        if (!project.try_emplace(get_text(row[0]),get_text(row[1])).second)
            throw Error("Duplicate source path in signature scope");
    }
    for (const auto& entry : list(analysis[1])) {
        const auto row = list(entry);
        Occurrence use{std::get<Id>(row[0].data),get_text(row[1]),
            {static_cast<Byte>(std::get<Id>(row[2].data)),static_cast<Byte>(std::get<Id>(row[3].data))},
            get_text(row[4]),std::get<bool>(row[5].data)};
        auto& file = project.at(use.path);
        if (file.syntax.text(use.range) != use.word ||
            !file.occurrences.emplace(use.range.begin,std::move(use)).second)
            throw Error("A checked binding no longer matches its source token");
    }

    File* declaration_file = nullptr;
    List definition;
    std::set<Id> global_ids;
    for (auto& [path,file] : project) for (const auto& ast : file.syntax.forms()) {
        if (!ordinary_list_surface(file,ast)) continue;
        const auto row = list(ast);
        if (row.size() < 3 || (!named(row[0],"defn") && !named(row[0],"def"))) continue;
        const auto* binding = file.original_token(row[1]);
        if (!binding || !binding->declaration)
            throw Error("A top-level declaration is not in the binding index");
        global_ids.insert(binding->id);
        if (binding->id != target) continue;
        if (declaration_file || row.size() < 4 || !named(row[0],"defn") ||
            !ordinary_list_surface(file,row[2]))
            throw Error("Select the name of a top-level function with a plain defn signature");
        if (const auto* annotation = std::get_if<Symbol>(&row[3].data);
            annotation && annotation->name().starts_with(':'))
            throw Error("Change Signature does not yet support typed functions");
        declaration_file = &file;
        definition = row;
    }
    if (!declaration_file) throw Error("Select a top-level defn name or one of its resolved call sites");

    const auto parameters = list(definition[2]);
    if (parameters.size() != desired.size())
        throw Error("List every existing parameter exactly once; adding or removing parameters is not supported");
    std::map<std::string,std::size_t> old_positions;
    std::vector<EditorRefactorSpan> parameter_ranges;
    std::vector<Id> parameter_ids;
    for (const auto& parameter : parameters) {
        const auto* binding = declaration_file->original_token(parameter);
        if (!binding || !binding->declaration || binding->word.empty() ||
            binding->word.front() == ':' || binding->word.front() == '&' ||
            !old_positions.emplace(binding->word,parameter_ids.size()).second)
            throw Error("Change Signature requires distinct plain parameter names");
        parameter_ids.push_back(binding->id);
        parameter_ranges.push_back(binding->range);
    }

    std::vector<std::size_t> order;
    std::set<std::string> seen_old, seen_new;
    std::map<Id,std::string> renames;
    bool reordered = false;
    for (const auto& parameter : desired) {
        const auto pos = old_positions.find(parameter.old_name);
        if (pos == old_positions.end() || !seen_old.insert(parameter.old_name).second)
            throw Error("Unknown or repeated current parameter in the requested signature");
        if (!seen_new.insert(parameter.new_name).second)
            throw Error("The requested signature repeats a parameter name");
        if (parameter.old_name != parameter.new_name) {
            if (reserved.contains(parameter.new_name))
                throw Error("A proposed parameter name already exists in this project or the language");
            renames.emplace(parameter_ids[pos->second],parameter.new_name);
        }
        reordered |= pos->second != order.size();
        order.push_back(pos->second);
    }
    const auto& function_name=symbol(definition[1]);
    if (reordered && (function_name=="dispatch" || function_name=="view" || function_name=="ide-live-restore"))
        throw Error("This platform callback has a fixed parameter order");
    if (!reordered && renames.empty()) throw Error("The signature is unchanged");
    for (auto& [path,file] : project) for (const auto& [offset,use] : file.occurrences) {
        if (const auto name = renames.find(use.id); name != renames.end())
            file.patch(use.range,name->second);
    }

    if (reordered) {
        const auto pattern = declaration_file->syntax.span(definition[2]);
        declaration_file->check_boundaries(pattern,pattern.begin + 1,parameter_ranges,false);
        declaration_file->reorder(parameter_ranges,order);
        for (auto& [path,file] : project) {
            std::set<Byte> calls;
            // Visit children before the call so an inner rename/permutation is
            // merged into the new outer argument's exact UTF-8 bytes.
            auto visit = [&](auto&& recurse,const Value& value) -> void {
                if (!ordinary_list_surface(file,value)) return;
                const auto fields = list(value);
                if (fields.empty() || named(fields[0],"quote")) return;
                for (const auto& child : fields) recurse(recurse,child);
                const auto* head = file.original_token(fields[0]);
                if (!head || head->declaration || head->id != target) return;
                if (fields.size() != order.size() + 1)
                    throw Error("A call does not match the existing function arity");
                std::vector<EditorRefactorSpan> spans;
                for (std::size_t i = 1; i < fields.size(); ++i) spans.push_back(file.syntax.span(fields[i]));
                for (std::size_t i = 0; i < order.size(); ++i)
                    for (std::size_t j = i + 1; j < order.size(); ++j) {
                        if (order[i] <= order[j]) continue;
                        const auto& left = fields[order[i] + 1];
                        const auto& right = fields[order[j] + 1];
                        if (literal(left) || literal(right) ||
                            (local_read(file,left,global_ids) && local_read(file,right,global_ids))) continue;
                        throw Error("Changing this signature would reorder arguments whose effects cannot be proven safe");
                    }
                file.check_boundaries(file.syntax.span(value),head->range.end,spans,true);
                file.reorder(spans,order);
                calls.insert(head->range.begin);
            };
            for (const auto& form : file.syntax.forms()) visit(visit,form);
            for (const auto& [offset,use] : file.occurrences)
                if (use.id == target && !use.declaration && !calls.contains(offset))
                    throw Error("The function is also used as a value; not every invocation can be updated");
        }
    }

    List edits;
    for (const auto& [path,file] : project) for (const auto& [first,patch] : file.patches) {
        edits.emplace_back(List{path,static_cast<Id>(first),static_cast<Id>(patch.end),
                            std::string(file.syntax.text({first,patch.end})),patch.replacement});
    }
    if (edits.empty()) throw Error("No verified signature edits");
    return edits;
}
} // namespace lisp

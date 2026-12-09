#pragma once

#include "lisp.hpp"
#include "unicode.hpp"

#include <cstdint>
#include <string_view>
#include <utility>
#include <vector>

namespace lisp {

// Reader-compatible lexical facts for a potentially unfinished editor
// snapshot. Text/selection offsets use UTF-16 code units, not UTF-8 bytes.
struct EditorDelimiterContext {
    std::vector<std::pair<std::int64_t, std::int64_t>> spans;
    std::int64_t depth = 0;
    std::uint32_t expected = 0;
    std::uint32_t next = 0;
    bool valid_caret = false;
    bool inside_string = false;
    bool inside_comment = false;
};

inline EditorDelimiterContext scan_editor_delimiters(std::string_view source, std::int64_t caret,
                                                     std::size_t span_limit = 65536) {
    enum class Mode { code, string, escaped, comment };
    auto mode = Mode::code;
    std::vector<char> closers;
    EditorDelimiterContext result;
    std::int64_t offset = 0;
    std::size_t byte = 0;
    const auto emit = [&](std::int64_t depth) {
        if (result.spans.size() < span_limit) result.spans.emplace_back(offset, depth);
    };
    const auto sample = [&] {
        if (offset != caret) return;
        result.valid_caret = true;
        result.depth = static_cast<std::int64_t>(closers.size());
        result.expected = closers.empty() ? 0 : static_cast<unsigned char>(closers.back());
        result.inside_string = mode == Mode::string || mode == Mode::escaped;
        result.inside_comment = mode == Mode::comment;
        auto at = byte;
        while (at < source.size() && (source[at] == ' ' || source[at] == '\t')) ++at;
        result.next = at == source.size() ? 0 : unicode::next(source, at);
    };
    while (byte < source.size()) {
        sample();
        const auto ch = unicode::next(source, byte);
        if (mode == Mode::comment) {
            if (ch == '\n') mode = Mode::code;
        } else if (mode == Mode::escaped) {
            mode = Mode::string;
        } else if (mode == Mode::string) {
            if (ch == '"') mode = Mode::code;
            else if (ch == '\\') mode = Mode::escaped;
        } else {
            switch (ch) {
            case ';': mode = Mode::comment; break;
            case '"': mode = Mode::string; break;
            case '(':
            case '[':
                emit(static_cast<std::int64_t>(closers.size()));
                closers.push_back(ch == '(' ? ')' : ']');
                break;
            case ')':
            case ']':
                if (!closers.empty() && static_cast<unsigned char>(closers.back()) == ch) {
                    closers.pop_back();
                    emit(static_cast<std::int64_t>(closers.size()));
                } else {
                    // Do not discard an unrelated opener after a typo.
                    emit(-1);
                }
                break;
            default: break;
            }
        }
        offset += ch > 0xffff ? 2 : 1;
    }
    sample();
    return result;
}

inline Value editor_delimiter_context(std::string_view source, std::int64_t caret) {
    const auto context = scan_editor_delimiters(source, caret);
    List spans;
    spans.reserve(context.spans.size());
    for (const auto& [offset, depth] : context.spans)
        spans.emplace_back(List{Value(offset), Value(depth)});
    return List{Value(std::move(spans)), Value(context.valid_caret), Value(context.depth),
                Value(context.inside_string), Value(context.inside_comment),
                Value(static_cast<std::int64_t>(context.expected)),
                Value(static_cast<std::int64_t>(context.next))};
}

} // namespace lisp

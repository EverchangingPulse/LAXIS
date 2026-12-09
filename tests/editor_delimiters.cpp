#include "editor_delimiters.hpp"

#include <iostream>
#include <stdexcept>
#include <string>

namespace {
void require(bool condition, const char* message) {
    if (!condition) throw std::runtime_error(message);
}
} // namespace

int main() try {
    using lisp::scan_editor_delimiters;
    using Spans = decltype(scan_editor_delimiters("", -1).spans);
    require(scan_editor_delimiters("([()])", -1).spans ==
            Spans{{0,0},{1,1},{2,2},{3,2},{4,1},{5,0}}, "depths and matching pairs");
    require(scan_editor_delimiters("([)]))", -1).spans ==
            Spans{{0,0},{1,1},{2,-1},{3,1},{4,0},{5,-1}}, "non-destructive typo recovery");
    require(scan_editor_delimiters("(\")]\\\"([\"; ][\n[])", -1).spans ==
            Spans{{0,0},{14,1},{15,1},{16,0}}, "escaped string and line comment");
    require(scan_editor_delimiters("(;\r[])\n)", -1).spans ==
            Spans{{0,0},{7,0}}, "comment ignores lone carriage return");
    require(scan_editor_delimiters("😀()é[]", -1).spans ==
            Spans{{2,0},{3,0},{5,0},{6,0}}, "UTF-16 offsets");
    const auto closer = scan_editor_delimiters("([a \t])", 3);
    require(closer.valid_caret && closer.depth == 2 && closer.expected == ']' &&
            closer.next == ']' && !closer.inside_string && !closer.inside_comment,
            "matching closer after whitespace");
    const auto comment = scan_editor_delimiters("([; ])", 4);
    require(comment.valid_caret && comment.depth == 2 && comment.inside_comment &&
            comment.expected == ']' && comment.next == ']', "comment mode at caret");
    const auto escaped = scan_editor_delimiters("(\"\\\")[", 3);
    require(escaped.valid_caret && escaped.inside_string && escaped.depth == 1,
            "caret after a string escape");
    require(!scan_editor_delimiters("(😀", 2).valid_caret, "split surrogate rejected");
    require(scan_editor_delimiters("(😀", 3).valid_caret, "supplementary glyph boundary");
    require(!scan_editor_delimiters("()", 4).valid_caret, "out-of-range selection");
    require(scan_editor_delimiters("", 0).valid_caret, "empty document selection");
    const auto capped = scan_editor_delimiters(std::string(65540, '('), 65540);
    require(capped.spans.size() == 65536 && capped.depth == 65540 && capped.expected == ')',
            "output-cap preserves lexical context for indentation");
    const auto indentOnly = scan_editor_delimiters("([x]", 3, 0);
    require(indentOnly.spans.empty() && indentOnly.depth == 2 && indentOnly.expected == ']',
            "indentation scan skips span allocation");
    std::cout << "PASS editor lexical context, UTF-16 offsets and resource cap\n";
} catch (const std::exception& e) {
    std::cerr << e.what() << '\n';
    return 1;
}

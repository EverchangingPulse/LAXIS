#include "editor_refactor_syntax.hpp"
#include <iostream>
#include <stdexcept>
#include <string>
#include <string_view>

using namespace lisp;
namespace {
int checked=0;
void expect(bool condition) {
    if (!condition) throw std::runtime_error("Editor syntax case "+std::to_string(checked+1));
    ++checked;
}
template<class Check> void rejects(Check check) {
    bool rejected=false;
    try { check(); }
    catch (const Error&) { rejected=true; }
    expect(rejected);
}
}

int main() try {
    constexpr std::string_view body="(+ price ; ) [ ignored\r\n     rate)";
    const auto source=std::string("; 🇮🇹 header\r\n(defn example (price rate) \"😀\"\r\n  ")+std::string(body)+
        "\r\n  42)\r\n(other)";
    const auto begin=source.find(body), end=begin+body.size();
    const auto defining=source.find("(defn");
    EditorRefactorSyntax syntax(source);
    expect(syntax.forms().size()==2);
    const auto result=syntax.defn_body_selection(begin-2,end+2);
    expect(result.expression_span==(EditorRefactorSpan{begin,end}));
    expect(result.definition_span.begin==defining);
    expect(syntax.text(result.definition_span).ends_with("42)"));
    expect(syntax.text(result.expression_span)==body);
    expect(result.body_index==4);
    expect(result.parameters==std::vector<std::string>{"price","rate"});
    expect(symbol(list(result.expression)[0])=="+");
    expect(syntax.text(syntax.span(list(result.expression)[1]))=="price");
    expect(syntax.text(syntax.span(list(result.expression)[2]))=="rate");
    rejects([&]{syntax.defn_body_selection(begin+3,begin+8);}); // child, not whole body
    rejects([&]{syntax.defn_body_selection(begin,end+6);}); // multiple forms
    rejects([&]{syntax.defn_body_selection(begin-2,begin);});
    rejects([&]{syntax.defn_body_selection(end,begin);});
    rejects([&]{syntax.defn_body_selection(begin,source.size()+3);});
    rejects([&]{syntax.defn_body_selection(source.find("😀")+1,end);});
    rejects([&]{syntax.defn_body_selection(begin+10,end);}); // comment within subtree cannot be dropped
    rejects([&]{syntax.defn_body_selection(source.find("(other)"),source.size());});
    rejects([]{EditorRefactorSyntax broken("(defn demo () (");});
    rejects([]{EditorRefactorSyntax extended("(defn demo () #@custom 42)");});
    rejects([]{EditorRefactorSyntax invalid(std::string("; \xff"));});
    for (const std::string_view unsupported:{"(defn f (x x) (+ x 1))",
            "(defn f (&rest x) (+ x 1))","(defn f ((x :i64)) (+ x 1))",
            "(defn f () :i64 (+ x 1))","(defmacro f (x) (+ x 1))"}) {
        const auto at=unsupported.find("(+");
        rejects([&]{editor_refactor_selection(unsupported,at,at+7);});
    }
    const auto bracket="[defn mémo [a] [+ a 1]]";
    const auto b=std::string_view(bracket).find("[+");
    expect(editor_refactor_selection(bracket,b,b+7).expression_span==(EditorRefactorSpan{b,b+7}));
    expect(result.insertion_offset==0); // Keep the header attached to the function.
    expect(integer(result.region()[5])==0);
    constexpr std::string_view documented=
        "(defn p () \"line one\n; not documentation\nend\")\n\n"
        "  ; documentation 😀\r\n\t; second line\r\n  (defn q () (+ 3 4))";
    const auto doc_body=documented.find("(+");
    const auto doc=editor_refactor_selection(documented,doc_body,doc_body+7);
    expect(doc.insertion_offset==documented.find("  ; documentation"));
    constexpr std::string_view same_line="(defn p () 0) (defn q () (+ 3 4))";
    const auto inline_body=same_line.find("(+");
    expect(editor_refactor_selection(same_line,inline_body,inline_body+7).insertion_offset==
           same_line.find("(defn q"));

    const std::string method_source=
        "; greeting 😀\r\n(defgeneric talk (a b))\r\n"
        "[defmethod talk [(a Dog) ; parameter docs [ ]\r\n [b Cat]]\r\n"
        "  0\r\n  [raw-slot a 'name]] \t\r\n(other)";
    constexpr std::string_view method_expr="[raw-slot a 'name]";
    const auto method_start=method_source.find("[defmethod");
    const auto method_at=method_source.find(method_expr);
    const auto method_end=method_at+method_expr.size();
    EditorRefactorSyntax method_syntax(method_source);
    const auto method=method_syntax.defmethod_body_selection(method_at-2,method_end);
    expect(method.definition_span.begin==method_start);
    expect(method.definition_span.end==method_end+1);
    expect(method.insertion_offset==method_end+1);
    expect(method.body_index==4);
    expect(method.expression_span==(EditorRefactorSpan{method_at,method_end}));
    expect(method_syntax.text(method.parameter_span)=="[(a Dog) ; parameter docs [ ]\r\n [b Cat]]");
    expect(integer(method.region()[6])==std::int64_t(method_source.find("[(a Dog)")));
    expect(integer(method.region()[7])==std::int64_t(method_source.find("[b Cat]]")+8));
    expect(method_syntax.top_level_selection(method_start,method_end+1).extent==method.definition_span);
    rejects([&]{method_syntax.defmethod_body_selection(method_at+10,method_end);});
    rejects([&]{method_syntax.top_level_selection(method_at,method_end);});
    for (const std::string_view unsupported:{"(defmethod f ((x Dog) x) (+ x 1))",
            "(defmethod f (&rest x) (+ x 1))","(defmethod f ('dog) (+ x 1))",
            "(defmethod f ((x Dog)) :i64 (+ x 1))",
            "(defmethod f ((x Dog)) (+ x 1)) ; belongs to the method",
            "(defmethod f ((x Dog)) (+ x 1)) (next)"}) {
        const auto at=unsupported.find("(+");
        rejects([&]{EditorRefactorSyntax(unsupported).defmethod_body_selection(at,at+7);});
    }
    const auto rows=method_syntax.top_level_span_rows();
    expect(rows.size()==3);
    const auto first_row=list(rows[0]), method_row=list(rows[1]), entry_row=list(rows[2]);
    expect(integer(first_row[0])==std::int64_t(method_source.find("(defgeneric")));
    expect(integer(method_row[0])==std::int64_t(method_start));
    expect(integer(method_row[1])==std::int64_t(method_end+1));
    expect(symbol(list(method_row[2])[0])=="defmethod");
    expect(integer(entry_row[0])==std::int64_t(method_source.find("(other)")));
    expect(integer(entry_row[1])==std::int64_t(method_source.size()));
    expect(symbol(list(entry_row[2])[0])=="other");
    expect(EditorRefactorSyntax("; only comment").top_level_span_rows().empty());
    std::cout << "PASS: " << checked << " editor source span, AST, and rejection cases\n";
} catch (const std::exception& e) {
    std::cerr << e.what() << '\n';
    return 1;
}

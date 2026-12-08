#include "ide_host.hpp"
#include "studio-plain-forms.hpp"
#include <filesystem>
#include <iostream>

int main(int argc,char** argv) try {
    using namespace lisp;
    using namespace std::string_literals;
    namespace fs=std::filesystem;
    if (argc!=2) throw Error("pass a disposable workspace");
    const auto root=fs::path(argv[1]);
    if (!fs::create_directory(root)) throw Error("workspace already exists");
    IdeHost original(root,R"LAXIS(
        (defn dispatch (event argument edited)
            (host-compile-forms (read edited))))LAXIS");
    using laxis::aot::detail::preview_plain_studio_forms;
    const auto stream=[](std::string prelude,std::string last) {
        return Value(List{List{"prelude.lxs"s,std::move(prelude)},List{"main.lxs"s,std::move(last)}});
    };
    const auto check=[&](const Value& input,const Value& expected) {
        const auto before=original.dispatch("preview","",repr(input));
        const auto after=preview_plain_studio_forms(input);
        if (before!=after || after!=expected)
            throw Error("preview differs: "+repr(before)+" vs "+repr(after)+" vs "+repr(expected));
    };
    check(stream("99","; ignored\n(+ 6 7)\n11"),
          Value(List{true,List{"(+ 6 7)"s,"11"s},std::int64_t{0}}));
    check(Value{"\"a\\n\\\"b\" true false unit '(key . \"value\")"s},
          Value(List{true,List{"\"a\\n\\\"b\""s,"true"s,"false"s,"unit"s,"(quote (key . \"value\"))"s},std::int64_t{0}}));
    check(stream("99","; empty final stream"),Value(List{true,List{},std::int64_t{0}}));
    check(Value{""s},Value(List{true,List{},std::int64_t{0}}));
    check(Value(Nil{}),Value(List{false,"compiler source required"s}));
    for (const auto& bad:{std::string("(+ 6 7"),std::string("(+ 6 7))"),std::string("\"unclosed")}) {
        const auto input=stream("99",bad);
        const auto stock=original.dispatch("preview","",repr(input));
        if (truth(car(stock)) || list(stock).size()!=2) throw Error("stock reader accepted malformed input");
        check(input,stock);
    }
    const auto unsupported=Value(List{false,"Unsupported independent Studio preview form"s});
    for (const auto& bad:{std::string("(load \"outside.lxs\")"),std::string("(compile-time (error \"phase activated\"))"),
                          std::string("(defmacro twice (x) `(+ ,x ,x))"),std::string("(twice 21)")}) {
        if (preview_plain_studio_forms(stream(bad,"(+ 6 7)"))!=unsupported ||
            preview_plain_studio_forms(stream("99","(+ 6 7)\n"+bad))!=unsupported)
            throw Error("unsupported source was not refused atomically");
    }
    const auto reader_hook=preview_plain_studio_forms(stream("99","#@unknown 7"));
    if (truth(car(reader_hook)) || !fs::is_empty(root)) throw Error("preview invoked a reader or workspace effect");
    std::cout << "PASS: private streaming preview matches plain stock tuples and refuses active inputs\n";
} catch (const std::exception& e) {
    std::cerr << e.what() << '\n';
    return 1;
}

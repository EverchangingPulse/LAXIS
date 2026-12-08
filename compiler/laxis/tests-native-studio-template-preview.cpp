#include "ide_host.hpp"
#include "studio-template-preview.hpp"
#include <filesystem>
#include <fstream>
#include <iostream>

int main(int argc,char** argv) try {
    using namespace lisp;
    using namespace std::string_literals;
    namespace fs=std::filesystem;
    if (argc!=3) throw Error("pass original studio.lxs and disposable workspace");
    const auto read=[](const fs::path& path) {
        std::ifstream input(path,std::ios::binary);
        if (!input) throw Error("cannot read "+path.string());
        return std::string(std::istreambuf_iterator<char>{input},{});
    };
    const auto root=fs::path(argv[2]);
    if (!fs::create_directory(root)) throw Error("workspace already exists");
    IdeHost studio(root/"studio",read(argv[1]));
    IdeHost stock(root/"stock",R"LAXIS(
        (defn dispatch (event argument edited)
            (host-compile-forms (read edited))))LAXIS");
    using laxis::aot::detail::preview_studio_templates;
    using Sources=std::vector<std::pair<std::string,std::string>>;
    const auto input_rows=[](const Sources& files) {
        List rows;
        for (const auto& [name,source]:files) rows.emplace_back(List{name,source});
        return Value(rows);
    };
    const auto compare=[&](const Value& input,const Sources& files) {
        const auto candidate=preview_studio_templates(input);
        const auto answer=stock.dispatch("preview","",repr(input));
        if (candidate.tuple!=answer || !truth(car(answer)))
            throw Error("template preview differs: "+repr(candidate.tuple)+" vs "+repr(answer));
        List ordinary;
        for (const auto& form:expand_macro_sources(files,true,true))
            if (!laxis::aot::detail::studio_template_preview::headed(form,"defmacro")) ordinary.push_back(form);
        if (ordinary.size()!=candidate.expanded.size()) throw Error("preview body count differs");
        for (std::size_t i=0;i<ordinary.size();++i)
            if (syntax_source_map(ordinary[i])!=syntax_source_map(candidate.expanded[i]))
                throw Error("preview source map differs: "+repr(syntax_source_map(candidate.expanded[i])));
    };

    // The unmodified Studio creates these inputs, rather than a test mocking
    // the shape of an Android editor buffer or project file.
    const auto main=read(root/"studio/src/main.lxs");
    const auto arithmetic=read(root/"studio/src/native.lxs");
    compare(Value(main),{{"source",main}});
    compare(Value(arithmetic),{{"source",arithmetic}});
    const auto model=IdeHost::json(studio.dispatch("compile",arithmetic,main));
    if (model.find("ARM64 assembly generated")==std::string::npos ||
        model.find("lisp_entry:")==std::string::npos)
        throw Error("original Studio selection did not reach actual assembly generation");
    Sources file_compile{{"src/main.lxs",main}};
    compare(input_rows(file_compile),file_compile);
    Sources dependent_compile{{"src/native.lxs",arithmetic},{"src/main.lxs",main}};
    compare(input_rows(dependent_compile),dependent_compile);

    const Sources renamed{
        {"provider.lxs","(defmacro add-value (x) `(+ ,x 2))\n(error \"runtime initializer executed\")"},
        {"next.lxs","; second dependency\n(defmacro advance (item) `(+ ,item 9))"},
        {"consumer.lxs","(defn calc ((times :i64)) :i64 (advance (add-value times)))"}};
    compare(input_rows(renamed),renamed);
    const Sources shadow{
        renamed.front(),{"consumer.lxs","(defn calc ((add-value :i64)) :i64 (add-value add-value))"}};
    compare(input_rows(shadow),shadow);
    const auto editor_form="(defmacro shift (n) `(+ ,n 6))\n(shift 11)"s;
    compare(Value(editor_form),{{"source",editor_form}});
    const auto actual_library=read(root/"studio/src/lib/ui.lxs");
    for (const auto& unsupported:{actual_library,"(load \"src/lib/ui.lxs\")"s,
             "(compile-time (error \"phase activated\"))"s,
             "(defmacro wrong (x) `(- ,x 2))\n(wrong 7)"s,"(advance 9)"s,
             "(defmacro import-phase (x) `(+ ,x 2))\n(import-phase 7)"s})
        if (truth(car(preview_studio_templates(Value(unsupported)).tuple)))
            throw Error("unsupported macro or phase was silently accepted");
    if (!fs::is_empty(root/"stock")) throw Error("preview wrote unexpected files");
    std::cout << "PASS: real Studio seeds, reusable template preludes, source spans, shadowing, and bounded refusal\n";
} catch (const std::exception& error) {
    std::cerr << error.what() << '\n';
    return 1;
}

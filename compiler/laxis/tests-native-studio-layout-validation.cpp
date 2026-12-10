#include "artifact.hpp"
#include "ide_host.hpp"
#include "managed-sink.hpp"
#include "port-files.hpp"
#include <filesystem>
#include <fstream>
#include <iostream>

int main(int argc,char** argv) try {
    using namespace lisp;
    namespace fs=std::filesystem;
    if (argc!=5) throw Error("pass studio.lxs, sequence.lxs, layout.lxd, and a new scratch directory");
    const auto root=fs::path(argv[4]);
    if (!fs::create_directory(root)) throw Error("scratch directory already exists");
    const auto read=[](const char* path) {
        std::ifstream input(path,std::ios::binary);
        if (!input) throw Error("cannot open original LAXIS source");
        return std::string{std::istreambuf_iterator<char>{input},{}};
    };
    const auto studio=read(argv[1]);
    const auto sequence=read(argv[2]);
    const auto exact=[](const std::string& input,std::string_view begin,std::string_view end) {
        const auto first=input.find(begin);
        const auto last=input.find(end,first);
        if (first==std::string::npos || last==std::string::npos)
            throw Error("missing original Studio declaration");
        return input.substr(first,last-first);
    };
    const auto function=[&](std::string_view begin) {return exact(studio,begin,"\n(def")+"\n";};
    using laxis::native::PairThunk;
    const auto node_source=function("(defn layout-node? ");
    const auto compiled_node=laxis::native::compile_pair_program(read_one(node_source));
    bool widened_operand=false;
    const auto& words=compiled_node.words;
    for (std::size_t n=0;n+2<words.size();++n) {
        const auto imm=[](std::uint32_t op,unsigned reg) -> unsigned {
            return (op&0xffe0001fU)==(0xd2800000U|reg) ? (op>>5)&0xffffU : 0;
        };
        const auto target=imm(words[n],1), source=imm(words[n+1],2);
        // ldr x16, [x20, #8*Copy] immediately follows the two immediates.
        const auto copy=0xf9400290U | (static_cast<unsigned>(PairThunk::Copy)<<10);
        if (target>=3 && target<11 && source>255 && words[n+2]==copy)
            widened_operand=true;
    }
    if (!widened_operand || compiled_node.slots<257)
        throw Error("wide native layout did not copy an operand above 255");
    const auto program=";"+std::string(70000,'x')+"\n"+
        exact(sequence,"(defn sequence-all? ","(defn enumerate-step ")+
        function("(defn member? ")+function("(defn lxd-read ")+
        exact(studio,"(def layout-keys ","(defn layout-size? ")+
        function("(def layout-style-limits ")+function("(defn layout-size? ")+
        function("(defn layout-part? ")+node_source+
        function("(defn layout-section ")+function("(defn layout-style-entry? ")+
        function("(defn layout-styles-valid? ")+function("(defn layout-section? ")+
        function("(defn layout-editor-count ")+function("(defn layout-variant-keys ")+
        function("(defn layout-required-keys ")+function("(defn layout-valid-editors? ")+
        function("(defn %layout-lxd-read ")+function("(defn layout-validate ")+R"STUDIO(
(defn dispatch (event argument edited)
  (layout-part? 'editor 'root)
  (list (layout-validate edited)
        (layout-section? '(styles ((gap 3))))
        (layout-styles-valid? '((gap 3) (gap 4)))
        (layout-style-entry? '(gap 7))
        (layout-variant-keys '(layout (compact node) (wide node) (expanded node)))
        (layout-valid-editors? '(layout (root (row 1 (part 2 editor)))))))
)STUDIO";
    const auto no_deps=[](const std::string&) -> HostLoadSource {throw Error("unexpected dependency");};
    const auto image=laxis::aot::compile_file("<entry>",{program,"ide/studio.lxs"},no_deps);
    IdeHost original(root/"legacy",program);
    IdeHost candidate(root/"native",program,{},{},{},image);
    for (const auto* input:{
        "(",
        "(lxd (kind source) (name \"wrong\") (payload (layout)))",
        "(lxd (kind layout) (name \"bad\") (payload 42))",
        "(lxd (kind layout) (name \"bad\") (payload ()))",
        "(lxd (kind layout) (name \"bad\") (payload (layout (styles ((gap 7)))))",
        "(lxd (kind layout) (name \"bad\") (payload (layout (styles ((gap 3)))))"}) {
        const auto interpreted=original.dispatch("validate","",input);
        const auto compiled=candidate.dispatch("validate","",input);
        if (compiled!=interpreted || list(compiled).size()!=6 ||
            car(car(compiled))!=Value(false))
            throw Error("layout diagnostics or predicate result differs: "+repr(compiled));
    }
    const auto actual_layout=read(argv[3]);
    const auto interpreted=original.dispatch("validate","",actual_layout);
    const auto compiled=candidate.dispatch("validate","",actual_layout);
    if (compiled!=interpreted || car(car(compiled))!=Value(true))
        throw Error("original production layout failed native validation");
    auto invalid_button=actual_layout;
    const auto action=invalid_button.find("\"run-mode\"");
    if (action==std::string::npos) throw Error("missing original run button");
    invalid_button.replace(action,10,"\"invalid-run-action\"");
    const auto invalid_interpreted=original.dispatch("validate","",invalid_button);
    const auto invalid_compiled=candidate.dispatch("validate","",invalid_button);
    if (invalid_compiled!=invalid_interpreted ||
        car(car(invalid_compiled))!=Value(false) ||
        list(car(invalid_compiled)).at(1)!=Value(std::string("Invalid node, command, size or section; see layout schema")))
        throw Error("late wide button argument did not reach the original diagnosis");
    std::cout << "PASS: exact native validation diagnostics and layout style/editor predicates\n";
} catch (const std::exception& e) {
    std::cerr << e.what() << '\n';
    return 1;
}

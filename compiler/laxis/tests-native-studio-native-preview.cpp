#include "ide_host.hpp"
#include "port-files.hpp"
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
    const auto studio=read(argv[1]);
    std::string program;
    for (const auto* name:{"kit-line","bootstrap-compile","assembly-form"}) {
        const auto begin=studio.find("(defn "+std::string(name)+" ");
        const auto end=studio.find("\n(def",begin);
        if (begin==std::string::npos || end==std::string::npos)
            throw Error("missing original Studio function: "+std::string(name));
        program+=studio.substr(begin,end-begin)+"\n";
    }
    program+=R"LAXIS(
(defn dispatch (event argument edited)
    unit
    (let ((sources (read edited)))
        (let ((preview (host-compile-forms sources)))
            (if (eq? event "write")
                (if (car preview) (assembly-form argument (car (at preview 1)) 7) preview)
                preview))))
)LAXIS";
    const auto no_deps=[](const std::string&) -> HostLoadSource {throw Error("unexpected dependency");};
    const auto image=laxis::aot::compile_file("<entry>",{program,"ide/studio.lxs"},no_deps);
    if (image.find("!laxis-prepared-ir!")!=std::string::npos)
        throw Error("native preview test unexpectedly captured prepared assembly literals");

    const auto root=fs::path(argv[2]);
    if (!fs::create_directory(root)) throw Error("workspace already exists");
    IdeHost original_studio(root/"full-studio",studio);
    std::vector<std::string> reference_progress,native_progress;
    IdeHost reference(root/"reference",program,{},[&](const std::string& line){reference_progress.push_back(line);});
    IdeHost native(root/"candidate",program,{},[&](const std::string& line){native_progress.push_back(line);},{},image);
    const auto compare=[&](const Value& input) {
        const auto text=repr(input);
        const auto before=reference.dispatch("preview","",text);
        const auto after=native.dispatch("preview","",text);
        if (before!=after || !truth(car(after)))
            throw Error("preview binding differs: "+repr(before)+" vs "+repr(after));
    };
    const auto main=read(root/"full-studio/src/main.lxs");
    const auto arithmetic=read(root/"full-studio/src/native.lxs");
    compare(Value(main));
    compare(Value(arithmetic));
    compare(Value(List{List{"src/native.lxs"s,arithmetic},List{"src/main.lxs"s,main}}));

    const auto macro=Value(List{
        List{"provider.lxs"s,"(defmacro shift (n) `(+ ,n 6))\n(error \"runtime initializer executed\")"s},
        List{"consumer.lxs"s,"(shift 11)"s}});
    compare(macro);
    if (native.dispatch("preview","",repr(macro))!=Value(List{true,List{"(+ 11 6)"s},std::int64_t{0}}))
        throw Error("native binding did not apply the original pure template");

    for (const auto& source:{"(load \"src/lib/ui.lxs\")"s,"(compile-time (+ 5 8))"s,
             "(defmacro bad (x) `(- ,x 2))\n(bad 7)"s,"#@unregistered 7"s}) {
        const auto after=native.dispatch("preview","",repr(Value(source)));
        if (truth(car(after))) throw Error("native binding allowed an unsupported phase");
    }
    // A pure compile-time form is valid in the old expander, demonstrating
    // that the opt-in binding is not merely the legacy implementation.
    if (!truth(car(reference.dispatch("preview","",repr(Value("(compile-time (+ 5 8))"s))))))
        throw Error("stock expansion was inadvertently restricted");
    if (!fs::is_empty(root/"candidate") || !native_progress.empty())
        throw Error("plain preview invoked a file or progress operation");

    const auto path="projects/demo/src/example.lxs"s;
    const auto output="build-asm/"+path+"/form-7.lxc";
    const auto expected=Value(List{true,output});
    if (reference.dispatch("write",path,repr(macro))!=expected ||
        native.dispatch("write",path,repr(macro))!=expected)
        throw Error("preview-to-assembly write route failed");
    const auto before=read(root/"reference"/output),after=read(root/"candidate"/output);
    if (before!=after || after.find("lisp_entry:\n")==std::string::npos ||
        after.find("#17")==std::string::npos || native_progress!=reference_progress ||
        native_progress!=std::vector<std::string>{"LIVE PHASE ASSEMBLY "+path+" form 7\n"})
        throw Error("generated assembly or progress differs");
    std::cout << "PASS: actual opt-in native preview binding, real seeds, safe macro and guarded assembly write\n";
} catch (const std::exception& error) {
    std::cerr << error.what() << '\n';
    return 1;
}

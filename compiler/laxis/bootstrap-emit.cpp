#include "artifact.hpp"

#include <filesystem>
#include <fstream>
#include <iostream>
#include <iterator>

int main(int argc, char** argv) {
    try {
        const bool diagnose=argc==3 && std::string_view(argv[1])=="--diagnose";
        if (argc<2) throw lisp::Error("usage: bootstrap-emit [--diagnose] UNIT.lxs");
        const auto path=std::filesystem::path(argv[diagnose ? 2 : 1]);
        if ((!diagnose && argc != 2) || path.extension() != ".lxs")
            throw lisp::Error("usage: bootstrap-emit [--diagnose] UNIT.lxs");
        std::ifstream input(path, std::ios::binary);
        if (!input) throw lisp::Error("cannot read bootstrap source");
        const std::string source(std::istreambuf_iterator<char>(input), {});
        if (diagnose) {
            for (const auto& unit:laxis::native::artifact::module_source(source)) {
                try { (void)laxis::native::artifact::module_program(unit); }
                catch (const lisp::Error& problem) {
                    const auto name=lisp::symbol(lisp::list(unit.source)[1]);
                    std::cout << name << ": " << problem.what();
                    try {
                        (void)laxis::native::compile_ordinary_lexical_function(unit.source);
                        std::cout << "; explicit ordinary lexical lowering accepts it";
                    } catch (const lisp::Error& ordinary) {
                        std::cout << "; " << ordinary.what();
                    }
                    std::cout << '\n';
                }
            }
            return 0;
        }
        // Use the preserved compiler's native module emission directly, not
        // the CLI's phase-source transport and never Runtime::execute.
        const auto declarations=laxis::native::artifact::module_source(source);
        const auto artifact=declarations.size()==1 && !declarations.front().initializer ?
            laxis::native::encode_single_pair_artifact(source,declarations.front().source) :
            laxis::native::make_pair_file_artifact(source);
        auto output_path = path;
        output_path.replace_extension(".lxc");
        std::ofstream output(output_path, std::ios::binary | std::ios::trunc);
        if (!output.write(reinterpret_cast<const char*>(artifact.data()), artifact.size()))
            throw lisp::Error("cannot write native bootstrap artifact");
    } catch (const std::exception& error) {
        std::cerr << "error: " << error.what() << '\n';
        return 1;
    }
}

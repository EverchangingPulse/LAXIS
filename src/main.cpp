#ifdef LAXIS_PORT_AOT
#include "port-files.hpp"
#endif
#include "lisp.hpp"
#include "native-activation.hpp"
#include "ide_host.hpp"
#ifndef LAXIS_NATIVE_LIBRARY_CLI
#include "library_image.hpp"
#endif
#include <fstream>
#include <sstream>
#include <cstdlib>
#include <unistd.h>
#include <filesystem>
#include <cerrno>

namespace {
using namespace lisp;
namespace fs=std::filesystem;
std::string file_name(const List& a) {
    if(a.size()!=1)throw Error("exactly one file path is required");
    auto text=std::get_if<Text>(&a[0].data);
    if(!text || text->storage->empty() || text->storage->find('\0')!=std::string::npos)
        throw Error("expected a file path");
    return *text->storage;
}
std::string read_native_file(const fs::path& path,std::size_t limit=1024*1024) {
    if(!fs::is_regular_file(path)||fs::file_size(path)>limit)throw Error("missing or oversized file");
    std::ifstream input(path,std::ios::binary);
    if(!input)throw Error("cannot open file");
    std::string bytes(limit+1,'\0');
    input.read(bytes.data(),static_cast<std::streamsize>(bytes.size()));
    if(input.bad()||!input.eof()||static_cast<std::size_t>(input.gcount())>limit)throw Error("invalid file size");
    bytes.resize(input.gcount());
    return bytes;
}
void save_native_file(const fs::path& path,const std::string& bytes) {
    auto temporary=path.string()+".tmp.XXXXXX";
    const auto fd=mkstemp(temporary.data());
    if(fd<0)throw Error("cannot create temporary native artifact");
    struct Staging {
        int fd;
        std::string& path;
        ~Staging(){if(fd>=0)close(fd);if(!path.empty())unlink(path.c_str());}
    } staging{fd,temporary};
    std::size_t offset=0;
    while(offset<bytes.size()) {
        auto n=write(fd,bytes.data()+offset,bytes.size()-offset);
        if(n<0 && errno==EINTR)continue;
        if(n<=0)throw Error("cannot write native artifact");
        offset+=static_cast<std::size_t>(n);
    }
    staging.fd=-1;
    if(close(fd)!=0)throw Error("cannot close native artifact");
    fs::rename(temporary,path);
    temporary.clear();
}
void install_cli_text_reader(Runtime& runtime) {
    runtime.set_text_reader([](const std::string& name) {
        namespace fs = std::filesystem;
        if (name.empty() || name.find('\0') != std::string::npos || !fs::is_regular_file(name)) throw lisp::Error("not a regular file");
        constexpr std::size_t limit = 1024 * 1024;
        std::ifstream input(name, std::ios::binary);
        if (!input) throw lisp::Error("cannot read text file");
        std::string result(limit + 1, '\0');
        input.read(result.data(), static_cast<std::streamsize>(result.size()));
        if (input.bad() || (!input.eof() && input.fail())) throw lisp::Error("text file read failed");
        if (static_cast<std::size_t>(input.gcount()) > limit) throw lisp::Error("text file exceeds 1 MiB");
        result.resize(static_cast<std::size_t>(input.gcount()));
        return result;
    });
}
HostLoadSource cli_source(const std::string& name) {
    const auto path=fs::path(name);
    return {read_native_file(path),path.string()};
}
void install_native_cli_files(Runtime& runtime) {
    constexpr auto source_reader=cli_source;
    runtime.bind_host("compile-file",[source_reader](Runtime& rt,Environment&,const List& a)->Value {
        require_pair_compiler_context(rt);
        auto source=fs::path(file_name(a));
        if(source.extension()!=".lxs")throw Error("expected .lxs native source");
#ifdef LAXIS_PORT_AOT
        const auto artifact=laxis::aot::compile_file("<entry>",source_reader(source.string()),source_reader);
#else
        const auto artifact=compile_pair_file_source(rt,read_native_file(source));
#endif
        auto target=source;
        target.replace_extension(".lxc");
        save_native_file(target,artifact);
        return target.string();
    });
    runtime.bind_host("load",HostLoadEntry{[source_reader](Runtime& rt,Environment&,const List& a)->Value {
        const auto name=file_name(a);
        const auto path=fs::path(name);
        const auto ext=path.extension();
        require_pair_compiler_context(rt);
        if(ext==".lxc") {
            auto source=path;
            source.replace_extension(".lxs");
#ifdef LAXIS_PORT_AOT
            return laxis::aot::load_file(rt,"<entry>",source_reader(source.string()),source_reader,
                read_native_file(path,laxis::aot::saved_image_size_limit));
#else
            return load_pair_compiler_artifact(rt,read_native_file(path),source.string());
#endif
        }
        if(ext!=".lxs")throw Error("expected .lxs source or .lxc native artifact");
        auto source=source_reader(name);
        std::istringstream input(std::move(source.bytes));
        return rt.execute(input,source.origin);
    },source_reader});
}
}
int main(int argc, char** argv) {
    try {
        if (argc == 4 && std::string(argv[1]) == "ide-check") {
            namespace fs = std::filesystem;
            std::ifstream input(argv[3], std::ios::binary);
            if (!input) throw lisp::Error("cannot read IDE source");
            std::string program{std::istreambuf_iterator<char>(input), {}};
            if (program.size()>1024*1024) throw lisp::Error("IDE source exceeds limit");
            auto base=fs::absolute(argv[2]);
            auto pattern=(base/".ide-check-XXXXXX").string();
            auto created=mkdtemp(pattern.data());
            if(!created)throw lisp::Error("cannot create scratch workspace");
            struct Scratch {fs::path path; ~Scratch(){std::error_code ec;fs::remove_all(path,ec);}} scratch{created};
            std::cout << "PHASE Initialize candidate IDE in isolated scratch workspace\n";
            lisp::IdeHost host(scratch.path,program);
            auto result=lisp::list(host.dispatch("init","",""));
            if(result.size()<3||!std::holds_alternative<bool>(result[0].data)||!lisp::is_list(result[1]))throw lisp::Error("candidate returned invalid initial view");
            auto view=lisp::list(result[1]);
            if(view.size()!=7)throw lisp::Error("candidate returned invalid root node");
            std::cout << "PASS IDE startup and root view\nPROGRESS 1/1\nPASS IDE SMOKE CHECK\n";
            return 0;
        }
        if (argc == 8 && std::string(argv[1]) == "ide-task") {
            std::ifstream source(argv[3], std::ios::binary);
            if (!source) throw lisp::Error("cannot read IDE program");
            std::string program{std::istreambuf_iterator<char>(source), {}};
            lisp::IdeHost host(argv[2], program,{},[](const std::string& event){std::cout<<event<<std::flush;});
            auto args = lisp::repr(lisp::List{std::string(argv[4]),std::string(argv[5]),std::string(argv[6]),std::string(argv[7])});
            auto result = lisp::list(host.dispatch("agent-task",args,""));
            if (result.size() != 2 || !std::holds_alternative<bool>(result[0].data)) throw lisp::Error("invalid task result");
            auto message = std::get_if<lisp::Text>(&result[1].data);
            if (!message) throw lisp::Error("invalid task report");
            std::cout << *message->storage << '\n';
            return std::get<bool>(result[0].data) ? 0 : 1;
        }
        if (argc == 8 && std::string(argv[1]) == "ide-export-plan") {
            std::ifstream input(argv[3], std::ios::binary);
            if(!input)throw lisp::Error("cannot read IDE program");
            std::string program{std::istreambuf_iterator<char>(input), {}};
            lisp::IdeHost host(argv[2],program);
            auto args=lisp::repr(lisp::List{std::string(argv[4]),std::string(argv[5]),std::string(argv[6]),std::string(argv[7])});
            auto result=host.dispatch("agent-export-plan",args,"");
            auto values=lisp::list(result);
            if(values.size()!=3||!std::holds_alternative<bool>(values[0].data))throw lisp::Error("invalid export plan");
            std::cout<<lisp::IdeHost::json(result)<<'\n';
            return std::get<bool>(values[0].data)?0:1;
        }
        lisp::Runtime runtime(std::cin, std::cout);
        install_cli_text_reader(runtime);
        install_native_cli_files(runtime);
        if(argc>=4 && std::string(argv[1])=="call-task") {
            std::ifstream input(argv[2],std::ios::binary);
            if(!input)throw lisp::Error("cannot read task library");
            runtime.execute(input,argv[2]);
            lisp::List call{lisp::Symbol{argv[3]}};
            for(int i=4;i<argc;++i)call.emplace_back(std::string(argv[i]));
            auto result=lisp::list(runtime.eval(call));
            if(result.size()!=2||!std::holds_alternative<bool>(result[0].data)||!std::holds_alternative<lisp::Text>(result[1].data))throw lisp::Error("invalid task result");
            std::cout<<*std::get<lisp::Text>(result[1].data).storage<<'\n';
            return std::get<bool>(result[0].data)?0:1;
        }

        if (argc == 4 && std::string(argv[1]) == "compile-library") {
#ifdef LAXIS_NATIVE_LIBRARY_CLI
            const fs::path source=argv[2], artifact=argv[3];
            if(source.extension()!=".lxs" || artifact.extension()!=".lxc")
                throw lisp::Error("native library expects .lxs source and .lxc output");
            std::error_code status;
            if(fs::equivalent(source,artifact,status))
                throw lisp::Error("native library output cannot replace its own source");
            const auto image=laxis::aot::compile_file("<entry>",cli_source(source.string()),cli_source);
            save_native_file(artifact,image);
#else
            std::ifstream input(argv[2], std::ios::binary);
            if (!input) throw lisp::Error("cannot read library source");
            std::string source{std::istreambuf_iterator<char>(input), {}};
            auto image = lisp::compile_library(source);
            std::ofstream output(argv[3], std::ios::binary | std::ios::trunc);
            output.write(image.data(), image.size());
            if (!output) throw lisp::Error("cannot write library image");
#endif
            return 0;
        }
        if (argc >= 4 && std::string(argv[1]) == "run-compiled") {
#ifdef LAXIS_NATIVE_LIBRARY_CLI
            const fs::path source=argv[2], artifact=argv[3];
            if(source.extension()!=".lxs" || artifact.extension()!=".lxc")
                throw lisp::Error("native library expects .lxs source and .lxc image");
            require_pair_compiler_context(runtime);
            (void)laxis::aot::load_file(runtime,"<entry>",cli_source(source.string()),cli_source,
                read_native_file(artifact,laxis::aot::saved_image_size_limit));
#else
            std::ifstream input(argv[2], std::ios::binary), artifact(argv[3], std::ios::binary);
            if (!input || !artifact) throw lisp::Error("cannot read source or library image");
            std::string source{std::istreambuf_iterator<char>(input), {}}, image{std::istreambuf_iterator<char>(artifact), {}};
            for (auto& form : lisp::decode_library(source,image)) runtime.eval(form);
#endif
            for (int i=4;i<argc;++i) {std::ifstream next(argv[i]);if(!next)throw lisp::Error("cannot read test source");runtime.execute(next,argv[i]);}
            return 0;
        }
        if (argc == 4 && (std::string(argv[1]) == "git-compile" || std::string(argv[1]) == "git-run")) {
            std::ifstream library(argv[2], std::ios::binary);
            if (!library) throw lisp::Error("cannot open Git library");
            runtime.execute(library,argv[2]);
            auto form = lisp::read_one(argv[3]);
            auto compiled = runtime.eval(lisp::List{lisp::Symbol{"git-argv"},lisp::List{lisp::Symbol{"quote"},form}});
            std::vector<std::string> arguments;
            for (const auto& arg : lisp::list(compiled)) {
                auto text = std::get_if<lisp::Text>(&arg.data);
                if (!text || text->storage->find_first_of("\r\n\0", 0, 3) != std::string::npos) throw lisp::Error("invalid Git argument");
                arguments.push_back(*text->storage);
            }
            if (std::string(argv[1]) == "git-compile") {
                for (const auto& arg : arguments) std::cout << arg << '\n';
                return 0;
            }
            const char* configured = std::getenv("NATIVE_GIT");
            std::string executable = configured && *configured ? configured : "git";
            if (arguments.size() == 1 && arguments[0] == "version") arguments[0] = "--version";
            arguments.insert(arguments.begin(), "--no-pager");
            arguments.insert(arguments.begin(), executable);
            std::vector<char*> nativeArguments;
            for (auto& arg : arguments) nativeArguments.push_back(arg.data());
            nativeArguments.push_back(nullptr);
            execvp(executable.c_str(), nativeArguments.data());
            throw lisp::Error("cannot launch Git executable");
        }
        if (argc == 1 || (argc == 2 && std::string(argv[1]) == "repl")) { runtime.repl(); return 0; }
        if (argc == 3 && std::string(argv[1]) == "eval") {
            std::cout << lisp::repr(runtime.eval(lisp::read_one(argv[2]))) << '\n'; return 0;
        }
        if (argc >= 3 && std::string(argv[1]) == "run") {
            for(int i=2;i<argc;++i){std::ifstream input(argv[i]);if(!input)throw lisp::Error(std::string("cannot open source file: ")+argv[i]);runtime.execute(input,argv[i]);}return 0;
        }
        if (argc >= 3 && (std::string(argv[1]) == "expand-macros" || std::string(argv[1]) == "emit-arm64-macros" || std::string(argv[1]) == "native-ir" || std::string(argv[1]) == "expand-origins")) {
            std::vector<std::pair<std::string,std::string>> sources;
            for(int i=2;i<argc;++i) {
                std::ifstream input(argv[i],std::ios::binary);
                if(!input)throw lisp::Error(std::string("cannot read macro source: ")+argv[i]);
                sources.emplace_back(argv[i],std::string{std::istreambuf_iterator<char>(input),{}});
            }
            const auto operation=std::string_view(argv[1]);
            auto forms=operation=="native-ir" || operation=="emit-arm64-macros"
                ? lisp::expand_native_preview_sources(sources) : lisp::expand_macro_sources(sources);
            if(std::string(argv[1])=="expand-macros") {for(auto& form:forms)std::cout<<lisp::repr(form)<<'\n';}
            else if(std::string(argv[1])=="expand-origins") {for(auto& form:forms)std::cout<<lisp::repr(lisp::List{form,lisp::syntax_source_map(form)})<<'\n';}
            else if(std::string(argv[1])=="native-ir") {for(auto& form:forms)std::cout<<lisp::repr(lisp::native_ir(form))<<'\n';}
            else { if(forms.size()!=1)throw lisp::Error("native macro compilation requires one final expression (use do)"); lisp::emit_arm64(forms[0],std::cout); }
            return 0;
        }
        if(argc==3 && std::string(argv[1])=="emit-native-ir") {
            std::ifstream input(argv[2]);if(!input)throw lisp::Error("cannot read IR file");lisp::Reader reader(input);auto ir=reader.next();if(!ir || reader.next())throw lisp::Error("expected one IR form");lisp::emit_arm64_ir(*ir,std::cout);return 0;
        }
        if (argc == 3 && std::string(argv[1]) == "emit-arm64") {
            lisp::emit_arm64(lisp::read_one(argv[2]), std::cout); return 0;
        }
        std::cerr << "Usage: lisp [repl | eval EXPR | run FILE [FILE ...] | compile-library SOURCE IMAGE | run-compiled SOURCE IMAGE [FILE ...] | expand-macros FILE [FILE ...] | emit-arm64-macros FILE [FILE ...] | native-ir FILE [FILE ...] | expand-origins FILE [FILE ...] | emit-native-ir FILE | emit-arm64 EXPR | git-compile LIB FORM | git-run LIB FORM | call-task LIB FUNCTION [ARGS ...] | ide-export-plan WORKSPACE IDE_SOURCE PROJECT ENTRY PROFILE SUFFIX | ide-check WORKSPACE IDE_SOURCE | ide-task WORKSPACE IDE_SOURCE PROJECT ACTION TARGET PROFILE]\n";
        std::cerr << "compile-library writes an NLIR2 serialized Lisp parse-tree cache, not native assembly or machine code.\n";
        return 2;
    } catch (const std::exception& e) { std::cerr << "error: " << e.what() << '\n'; return 1; }
}

#pragma once
#include "lisp.hpp"
#include <array>
#include <filesystem>
#include <sstream>
namespace lisp {
#if defined(LAXIS_PORT_AOT) && defined(__aarch64__)
class StudioNativeTier;
#endif
class IdeHost {
    std::filesystem::path root_;
    std::string program_, project_;
    Function::Native network_, device_;
    std::function<void(const std::string&)> progress_;
    std::istringstream input_, user_input_, debug_input_;
    std::ostringstream output_, user_output_, debug_output_;
    std::unique_ptr<Runtime> ide_, pending_;
    struct StudioBytecode {
        struct Entry {
            std::shared_ptr<Function> definition;
            Value program;
            unsigned operators;
            std::vector<std::string> argument_types;
#if defined(LAXIS_PORT_AOT) && defined(__aarch64__)
            std::string native_source, native_name;
#endif
        };
        std::array<std::shared_ptr<Function>, 6> primitives{};
        std::unordered_map<const Function*, Entry> entries;
        std::size_t hits = 0;
    };
    bool studio_bytecode_enabled_;
    StudioBytecode studio_bytecode_, pending_bytecode_;
#if defined(LAXIS_PORT_AOT) && defined(__aarch64__)
    std::shared_ptr<StudioNativeTier> studio_native_;
    std::size_t studio_native_hits_=0;
    void queue_studio_native();
#endif
    static StudioBytecode capture_studio_bytecode(Runtime& runtime);
    static void prepare_studio_bytecode(Runtime& runtime, StudioBytecode& cache);
    std::optional<Value> run_studio_bytecode(const std::shared_ptr<Function>& fn, const List& args);
    std::string pending_source_;
    bool staging_ = false;
    void require_live() const;
    Value stage_program(const std::string& source, const std::string& state);
    std::unique_ptr<Runtime> user_, debug_;
    bool user_mixed_ = false;
    std::optional<std::pair<std::string, bool>> wiki_request_;
#ifdef LAXIS_PORT_AOT
    std::optional<std::string> compiled_wiki_payload_;
#endif
    Environment* console_compiler_ = nullptr;
    struct ConsoleCandidate {
        std::shared_ptr<Function> definition;
        Value source, compiled;
        unsigned calls = 0;
        bool compile_attempted = false;
        char arithmetic_op = '\0';
    };
    std::unordered_map<std::string, ConsoleCandidate> console_candidates_;
    std::filesystem::path path(const std::string& name) const;
    std::string read(const std::string& name) const;
    Value write(const std::string& name, const std::string& source);
    Value files() const;
    std::filesystem::path artifact_path(const std::string& kind, const std::string& source, std::int64_t index) const;
    Value write_artifact(const std::string& kind, const std::string& source, std::int64_t index, const std::string& content);
    Value clear_artifact(const std::string& kind, const std::string& source);
    Value run(const std::string& source, bool reset, bool mixed = false);
    Value execute_source(Runtime& runtime, const std::string& source, bool mixed, const std::string& name = "<editor>");
    void install(Runtime& runtime);
    void install_project(Runtime& runtime, bool mixed = false);
public:
    IdeHost(const std::filesystem::path& root, const std::string& program, Function::Native network = {}, std::function<void(const std::string&)> progress = {}, Function::Native device = {}, bool studio_bytecode = true);
    std::size_t studio_bytecode_hits() const { return studio_bytecode_.hits; }
#if defined(LAXIS_PORT_AOT) && defined(__aarch64__)
    std::size_t studio_native_hits() const { return studio_native_hits_; }
#endif
    std::size_t studio_bytecode_functions() const { return studio_bytecode_.entries.size(); }
    Value dispatch(const std::string& event, const std::string& argument, const std::string& buffer);
    static std::string json(const Value& value);
};
}

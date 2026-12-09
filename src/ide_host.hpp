#pragma once
#include "lisp.hpp"
#include <filesystem>
#include <sstream>
#ifdef LAXIS_PORT_AOT
namespace laxis::aot { class VerifiedCompileCache; }
#endif
namespace lisp {
struct HostLoadSource;
class IdeHost {
    std::filesystem::path root_;
    std::string program_, project_;
    Function::Native network_, device_;
    std::function<void(const std::string&)> progress_;
    std::istringstream input_, user_input_, debug_input_;
    std::ostringstream output_, user_output_, debug_output_;
    std::unique_ptr<Runtime> ide_, pending_;
    std::string pending_source_;
    bool staging_ = false;
    const bool native_preview_;
#ifdef LAXIS_PORT_AOT
    friend struct NativeStudioModuleTestAccess;
    std::shared_ptr<laxis::aot::VerifiedCompileCache> project_compile_cache_;
    struct NativeCompanion {
        std::string source, origin, previous;
        std::optional<Value> rollback;
    };
    std::unordered_map<std::string,NativeCompanion> native_companions_;
    std::optional<List> pending_native_functions_;
    bool native_live_user_request_=false;
    List editor_refactor_project(const std::string& active_file, bool symbols=false);
    Value stage_native_functions(Runtime&,const std::string& source);
    void publish_native_functions();
#endif
    void require_live() const;
    Value stage_program(const std::string& source, const std::string& state);
    std::unique_ptr<Runtime> user_, debug_;
    bool user_mixed_ = false;
    std::optional<std::pair<std::string, bool>> wiki_request_;
    std::optional<std::string> wiki_render_payload_;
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
    HostLoadSource project_source(const std::string& name) const;
    Value write(const std::string& name, const std::string& source);
    Value files() const;
    std::filesystem::path artifact_path(const std::string& kind, const std::string& source, std::int64_t index) const;
    Value write_artifact(const std::string& kind, const std::string& source, std::int64_t index, const std::string& content);
    Value clear_artifact(const std::string& kind, const std::string& source);
    Value run(const std::string& source, bool reset, bool mixed = false);
    Value execute_source(Runtime& runtime, const std::string& source, bool mixed, const std::string& name = "<editor>");
    void install(Runtime& runtime);
    void install_project(Runtime& runtime, bool mixed = false, bool prefer_native_loads = false);
public:
    using StartupCompanions = std::unordered_map<std::string,std::string>;

    IdeHost(const std::filesystem::path& root, const std::string& program,
            Function::Native network = {}, std::function<void(const std::string&)> progress = {},
            Function::Native device = {});
    // A supplied startup image must authenticate against program and the
    // workspace dependencies. These bytes need only live through construction.
    // Packaged companions are independently trusted pre-authentication bytes;
    // replay still requires matching files in the live workspace.
    IdeHost(const std::filesystem::path& root, const std::string& program,
            Function::Native network, std::function<void(const std::string&)> progress,
            Function::Native device, std::optional<std::string_view> startup_image,
            const StartupCompanions& startup_companions = {});
    Value dispatch(const std::string& event, const std::string& argument, const std::string& buffer);
#ifdef LAXIS_PORT_AOT
    // Applies an ide/modules/ draft to an already authenticated Studio library.
    // These edits are in-memory until a separately built startup image exists.
    Value reload_native_companion(const std::string& path, bool rollback=false);
    // Read-only lease for conservative refactors of one closed editor file.
    Value editor_refactor_scope(const std::string& active_file);
    Value editor_move_scope(const std::string& active_file);
    Value editor_symbol_scope(const std::string& active_file);
    Value editor_test_scope();
    Value standalone_export_scope();
    Value standalone_new_project(const std::string& project,const std::string& descriptor,
        const std::string& entry,const std::string& test,const std::string& edited);

    Value editor_test_run(const Value& scope,const std::string& id);
    Value editor_refresh_refactor(const std::string& focus,const std::string& removed);

#endif
    static std::string json(const Value& value);
};
}

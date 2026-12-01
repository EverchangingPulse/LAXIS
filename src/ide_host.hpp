#pragma once
#include "lisp.hpp"
#include <filesystem>
#include <sstream>
namespace lisp {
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
    void require_live() const;
    Value stage_program(const std::string& source, const std::string& state);
    std::unique_ptr<Runtime> user_, debug_;
    bool user_mixed_ = false;
    std::filesystem::path path(const std::string& name) const;
    std::string read(const std::string& name) const;
    Value write(const std::string& name, const std::string& source);
    Value files() const;
    std::filesystem::path artifact_path(const std::string& kind, const std::string& source, std::int64_t index) const;
    Value write_artifact(const std::string& kind, const std::string& source, std::int64_t index, const std::string& content);
    Value clear_artifact(const std::string& kind, const std::string& source);
    Value run(const std::string& source, bool reset, bool mixed = false);
    Value execute_source(Runtime& runtime, const std::string& source, bool mixed, const std::string& name = "<editor>");
    std::string mixed_report(Runtime& runtime);
    void install(Runtime& runtime);
    void install_project(Runtime& runtime, bool mixed = false);
public:
    IdeHost(const std::filesystem::path& root, const std::string& program, Function::Native network = {}, std::function<void(const std::string&)> progress = {}, Function::Native device = {});
    Value dispatch(const std::string& event, const std::string& argument, const std::string& buffer);
    static std::string json(const Value& value);
};
}

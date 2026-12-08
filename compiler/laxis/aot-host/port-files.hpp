#pragma once
#include "module-set.hpp"

namespace laxis::aot {
// LAXAOT1 and individual fields retain the historical 1 MiB bound.
inline constexpr std::size_t saved_image_size_limit=4*1024*1024;
using ResolveSource = std::function<lisp::HostLoadSource(const std::string&)>;
Sources collect_sources(const std::string& entry,lisp::HostLoadSource source,const ResolveSource& resolve);
std::string compile_file(const std::string& entry,lisp::HostLoadSource source,const ResolveSource& resolve);
lisp::Value load_file(lisp::Runtime& target,const std::string& entry,lisp::HostLoadSource source,
                      const ResolveSource& resolve,std::string_view bytes);
// Authenticated replacements, ready for the runtime's atomic reload protocol.
lisp::List prepare_live_functions(lisp::Runtime& target,lisp::HostLoadSource source);
namespace detail {
enum class StudioPreviewQuery { Template, Definition, Call, Lexical };
class StudioPreviewPolicy {
    struct Compiler;
    std::unique_ptr<Compiler> compiler_;
public:
    StudioPreviewPolicy();
    ~StudioPreviewPolicy();
    lisp::Value decide(StudioPreviewQuery,const lisp::Value& data);
};

// One private compiler per authenticated Studio bootstrap-compile activation.
// No language-level binding or mutable module lookup is exposed.
class StudioStageScope {
    struct Compiler;
    std::unique_ptr<Compiler> compiler_;
    lisp::Runtime& caller_;
    StudioStageScope* previous_;
    static thread_local StudioStageScope* active_;
public:
    explicit StudioStageScope(lisp::Runtime& caller);
    ~StudioStageScope();
    StudioStageScope(const StudioStageScope&)=delete;
    StudioStageScope& operator=(const StudioStageScope&)=delete;
    static lisp::Value call(lisp::Runtime& caller,bool emit_assembly,const lisp::Value& operand);
};
}

}

#pragma once
#include "native-activation.hpp"
#include <map>
#include <memory>
#include <span>

namespace laxis::aot {
using Sources = std::map<std::string,lisp::HostLoadSource>;

// The caller owns the compiler runtime populated with the port. No compiled
// module is installed into this runtime by the linker.
lisp::Value emit(lisp::Runtime& compiler,const std::string& entry,const Sources& sources);

// Verify every physical artifact, then link all compiled bootstrap units
// transactionally so ordinary recursive references and private members share
// one checked native scope.
void install_native_bootstrap(lisp::Runtime& compiler,std::span<const std::string_view> units);

namespace detail {
std::vector<std::uint8_t> artifact_octets(const lisp::Value& payload, std::size_t limit);
void install_independent_ir_compiler(lisp::Runtime& compiler,std::span<const std::string_view> units);
void install_studio_preview_policy(lisp::Runtime&,std::span<const std::string_view> units);
lisp::Value invoke_studio_preview_policy(lisp::Runtime&,const lisp::Value& query,const lisp::Value& data);
lisp::Value invoke_studio_stage_entry(lisp::Runtime& compiler,bool emit_assembly,const lisp::Value& operand);
}

// Compare complete source units without evaluating them. Return only
// changed, already-declared independent definitions in their original order.
lisp::HostLoadSource live_definition_changes(const lisp::HostLoadSource& previous,
                                             const lisp::HostLoadSource& updated);

class PreparedSet {
    struct Plan;
    std::shared_ptr<const Plan> plan_;
    explicit PreparedSet(std::shared_ptr<const Plan> plan) : plan_(std::move(plan)) {}
public:
    // Sources are the embedding host's trusted snapshot, independent of image.
    static PreparedSet authenticate(lisp::Runtime& reference,const std::string& entry,
        const Sources& sources,const lisp::Value& image);
    lisp::Value activate(lisp::Runtime& target) const;
    // Prepare distinct named native replacements without changing the live root.
    lisp::List live_function_candidates(lisp::Runtime& target) const;
};
}

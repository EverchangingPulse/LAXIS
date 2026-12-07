#pragma once
#include "lisp.hpp"
#include <cstdint>
#include <string>
#include <vector>

namespace laxis::native {
// A single authenticated unary lambda child, entirely inside serialized outer words.
struct OwnedCodeSite {
    unsigned slot, word_offset, word_count, slots, result_slot, dependencies;
};
struct OwnedPredicateSite : OwnedCodeSite {
    std::optional<unsigned> quoted_slot{};
};
// Position-independent ARM64 code and metadata. No runtime addresses.
struct SharedFinallyCode {
    unsigned body_offset;
    unsigned cleanup_offset;
    unsigned second_body_offset=0;
    unsigned second_cleanup_offset=0;
};
// Closed phase operations have checked immutable operands and stay
// separate from ordinary runtime calls or interpreter dispatch.
enum class SavedPhase : unsigned {
    Defsymbol, CompilerMacro, Setter, Operative, Reader,
    HandlerRestart, SyntaxQuote, InertMacroexpand, ThrowCatch,
    MacroInspect, ActiveMacro, RawMacro, MacroAdd, VariadicMacro, RestartInspect, RestartTransfer,
    SyntaxScope, IdentityFunctionKind, LazyBuilder, PhaseModule,
    CompileTime, ForListIdentity, WarningSignal, LoadSource
};
struct PairProgram {
    std::vector<std::uint32_t> words;
    unsigned arity = 0;
    unsigned slots = 0;
    unsigned result_slot = 0;
    unsigned dependencies = 0;
    // Derived only by verified source lowering; never serialized in .lxc.
    std::uint64_t retained_bigint_slots = 0;
    std::optional<OwnedPredicateSite> owned_predicate, owned_predicate_sibling;
    std::optional<OwnedCodeSite> owned_iterator;
    std::optional<OwnedCodeSite> owned_captured_call;
    std::optional<SharedFinallyCode> shared_finally;
    std::vector<unsigned> outlined_offsets;
    bool ordinary_lexical_entry=false;
    bool saved_phase_entry=false;
    bool dynamic_result_call=false;
    bool semaphore_operand=false;

};

// Internal compiler entry. It takes source, never arbitrary machine code.
PairProgram compile_pair_program(const lisp::Value& source);
PairProgram compile_isolated_self_tail(const lisp::Value& source);
PairProgram compile_ordinary_lexical_function(const lisp::Value& source);
std::optional<PairProgram> compile_closed_pair_expression(const lisp::Value& source);
PairProgram compile_owned_native_predicate(const lisp::Value& source);
}

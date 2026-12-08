#pragma once
#include "native-pair-bindings.hpp"

namespace laxis::native { class PairMachineSink; }
namespace lisp::native_pair {

// The entry receives a frame pointer, not one register per parameter.
#ifdef LAXIS_PORT_AOT
inline constexpr unsigned ordinary_entry_parameter_limit=16;
#else
inline constexpr unsigned ordinary_entry_parameter_limit=8;
#endif

inline constexpr std::array<std::pair<std::string_view,Primitive>,6> symbolic_integer_operators{{
    {"+",Primitive::Add},{"-",Primitive::Subtract},{"*",Primitive::Multiply},
    {"<",Primitive::Less},{">",Primitive::Greater},{"=",Primitive::NumericEqual}
}};

#ifdef LAXIS_PORT_AOT
// Studio's original cold-start call transports raw data, never executable forms.
inline bool literal_wiki_startup_call(const Value& source) {
    if (!std::holds_alternative<Pair>(source.data) || !is_list(source)) return false;
    const auto terms=list(source);
    if (terms.size()!=3 || terms.front()!=Value(Symbol{"%wiki-load!"})) return false;
    const auto* entries=std::get_if<Text>(&terms[1].data);
    const auto* index=std::get_if<Text>(&terms[2].data);
    return entries && index &&
        entries->storage->starts_with("(lxd (kind wiki-entries) (name \"wiki-entries\")") &&
        index->storage->starts_with("(lxd (kind wiki-terms) (name \"wiki-terms\")");
}
#endif

struct LexicalControlSite {
    enum class Kind { None, Primitive, Syntax, LocalRead, Invoke, PrivateCapture, PrivateInvoke, RawReadGuard, RawReadInvoke, RawWriteGuard, RawWriteInvoke, ErrorGuard, ErrorInvoke, Protected, PendingGuard, NullaryAction, GlobalRead, ObjectGuard, ObjectInvoke, SharedLazyGuard, SharedLazyInvoke, WikiDictionaryGuard, WikiTextLengthGuard, WikiTableAtGuard, WikiInputGuard, WikiInputInvoke, WikiBuiltinGuard, WikiBuiltinInvoke, WikiPublish, SelfCapture, SelfTailInvoke, BindValues, ParallelInvoke, SequenceSelfCapture, SequenceSelfInvoke, SequencePartitionCapture, SequencePartitionInvoke, SequenceEntryCapture, SequenceEntryInvoke, SequenceClosure, SequenceCallbackInvoke, ScopedPrimitive, ScopedTextInvoke, ScopedNamedCapture, ScopedNamedInvoke, ScopedSelfInvoke, ScopedTailInvoke, ScopedForwardInvoke, ScopedNumericLookup, ScopedNumericForwardInvoke, ScopedEvalInvoke, ScopedStageInvoke, ScopedCatchInvoke, ScopedApplyInvoke, OwnedClosure, ScopedBuiltinCapture, ScopedBuiltinInvoke, BindLexicalCell, ReadLexicalCell, WriteLexicalCell, TemplatePair, GlobalAssignmentGuard, GlobalAssignment, TemplateForm, TemplateSpliceHead, TemplateSplice, StudioGitTabRead, StudioGitTabWrite };
    Kind kind=Kind::None;
    Primitive primitive{};
    std::string name;
    unsigned slot=0;
    std::vector<Value> path;
    unsigned width=0;
};

struct LexicalControlPlan {
    unsigned arity=0;
    unsigned result=0;
    std::string private_member;
    std::string recursive_name;
    bool public_force=false;
    bool wiki_root=false;
    bool wiki_payload=false;
    bool ordered_body=false;
    bool sequence_part=false;
    bool sequence_entry=false;
    bool indirect_collection=false;
    bool scoped_text=false;
    bool scoped_eval=false;
    bool scoped_catch=false;
    bool scoped_forward=false;
    bool owned_closures=false;
    bool scoped_recursion=false;
#ifdef LAXIS_PORT_AOT
    bool segmented_tail_trace=false;
#endif
    bool sequence_filter=false;
    bool reads_wiki_tables=false;
    bool wiki_loader=false;
    bool wiki_publish=false;
    struct Callback {
        Value source;
        std::vector<unsigned> parameters;
        unsigned result;
        std::vector<std::pair<std::string,unsigned>> captures{};
        std::vector<unsigned> cell_captures{};
        unsigned body_count=1;
    };
    struct ParallelGroup {
        unsigned first_branch;
        std::vector<unsigned> captures;
    };
    std::vector<Callback> callbacks;
    std::vector<ParallelGroup> parallel_groups;
    std::vector<std::vector<std::pair<std::string,unsigned>>> syntax_scopes;
    std::vector<LexicalControlSite> sites;
    std::vector<std::pair<unsigned,Value>> literals;
    std::vector<unsigned> protected_sites;
};

struct LexicalControlSections {
    std::array<std::vector<std::uint32_t>,2> bodies,cleanups;
    std::vector<std::vector<std::uint32_t>> callbacks;
};
inline constexpr std::array<std::pair<std::string_view,unsigned>,18> wiki_root_members{{
    {"%wiki-require",2},{"%wiki-lower",1},{"%wiki-words",1},{"%wiki-join",2},{"%wiki-intersect",3},
    {"%wiki-field?",2},{"%wiki-key-set",1},{"%wiki-word-code?",1},{"%wiki-payload",3},
    {"%wiki-check-entry",1},{"%wiki-check-keys",4},{"%wiki-check-term",2},{"%wiki-load!",2},
    {"%wiki-root-keys",4},{"%wiki-bounded-keys",3},{"%wiki-visit",4},{"%wiki-unique",3},{"%wiki-result",1}
}};
std::optional<LexicalControlPlan> wiki_loader_control_plan(
    std::string_view name,const Value& signature,std::span<const Value> body,
    laxis::native::PairMachineSink* =nullptr,LexicalControlSections* =nullptr);
std::optional<LexicalControlPlan> wiki_entry_control_plan(
    const Value& signature,std::span<const Value> body,laxis::native::PairMachineSink* =nullptr);
std::optional<LexicalControlPlan> wiki_payload_control_plan(
    const Value& signature,const Value& source,laxis::native::PairMachineSink* =nullptr);
const Value& original_cond_expander();
std::optional<LexicalControlPlan> cond_expander_control_plan(
    std::string_view name,const Value& signature,std::span<const Value> body,
    laxis::native::PairMachineSink* =nullptr);
#ifdef LAXIS_PORT_AOT
unsigned assistant_tail_sites(std::string_view name,const Value& signature,std::span<const Value> body);
#endif
std::optional<LexicalControlPlan> scoped_recursive_control_plan(
    std::string_view name,const Value& signature,std::span<const Value> body,
    laxis::native::PairMachineSink* =nullptr,LexicalControlSections* =nullptr);
std::optional<LexicalControlPlan> mixed_self_control_plan(
    std::string_view name,const Value& signature,std::span<const Value> body,
    laxis::native::PairMachineSink* =nullptr);
std::optional<LexicalControlPlan> sequence_part_control_plan(
    std::string_view name,const Value& signature,std::span<const Value> body,
    laxis::native::PairMachineSink* =nullptr,LexicalControlSections* =nullptr);
std::optional<LexicalControlPlan> typed_observation_control_plan(
    const Value& signature,std::span<const Value> body,laxis::native::PairMachineSink* =nullptr,
    LexicalControlSections* =nullptr);
#ifdef LAXIS_PORT_AOT
bool original_meta_equal_frame(std::string_view name,const Value& signature,std::span<const Value> body);
#endif
bool closed_local_call_form(const Value&);
std::optional<LexicalControlPlan> ordinary_lexical_control_plan(
    const Value&,std::span<const Value>,laxis::native::PairMachineSink* =nullptr,
    LexicalControlSections* =nullptr);
std::optional<LexicalControlPlan> ordered_body_control_plan(
    const Value& signature,std::span<const Value> body,laxis::native::PairMachineSink* =nullptr,
    LexicalControlSections* =nullptr);
std::optional<LexicalControlPlan> wiki_root_control_plan(
    const Value& signature,const Value& source,laxis::native::PairMachineSink* =nullptr);
std::optional<LexicalControlPlan> lexical_control_plan(
    const Value& signature,const Value& source,laxis::native::PairMachineSink* =nullptr,
    LexicalControlSections* =nullptr);

}

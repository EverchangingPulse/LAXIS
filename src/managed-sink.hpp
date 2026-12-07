#pragma once
#include "managed-code.hpp"
#include <array>
#include <bit>
#include <string_view>
#include <utility>
namespace laxis::native {

inline constexpr std::size_t managed_payload_limit = 4096;
// A module descriptor carries checked declarations plus their source spans.
// Give it a separate bound without increasing the literal or phase budgets.
inline constexpr std::size_t checked_module_payload_limit = 16 * 1024;
inline constexpr unsigned named_codepoints_guard_source=~0u;
inline constexpr unsigned tail_let_guard_site=~0u;
inline constexpr unsigned no_dictionary_fallback=~0u;
inline constexpr unsigned dictionary_contains_mode=~1u;
inline constexpr unsigned dictionary_lookup_guard_map=~0u;
inline constexpr unsigned text_plus_apply_mode=~0u;
inline constexpr unsigned guard_at_source=~0u;
inline constexpr unsigned dictionary_constructor_guard_source=~0u;

enum class PairThunk : unsigned { Cons, Car, Cdr, Scalar, Symbol, List, IsList, IsCons, Length, Reverse, Append, IdentityEqual, ToBigInt, IsString, IsBigInt, Text, IsSymbol, IsNumber, IsFloat, IsInteger, Truth, Copy, IsBoolean, LogicalNot, IsNull, NumericEqual, Less, Greater, Divide, Remainder, Add, Subtract, Multiply, Sqrt, RealPow, AtConstant, TailGuard, TailRebind, InvokeVerified, RaiseLiteralError, CaptureVerifiedArgs, InvokeVerifiedArgs, GuardedAtConstant, MapListPair, OwnedPredicate, OwnedIterator, LiveClassTest, GuardedRawSlot, LiveClassConstruct, GuardedRawSetSlot, GuardedNamedCodepointsToText, GuardedTextMap, GuardedNamedTextContains, GuardedNamedSortedSet, GuardedNamedDictionaryGet, GuardedNamedDictionaryFromPairs, GuardedPairAccessor, GuardedNamedTextPlus, GuardedNamedTextLength, Count };
static_assert(static_cast<unsigned>(PairThunk::GuardedRawSlot)==47 &&
              static_cast<unsigned>(PairThunk::LiveClassConstruct)==48 &&
              static_cast<unsigned>(PairThunk::GuardedNamedCodepointsToText)==50 &&
              static_cast<unsigned>(PairThunk::GuardedTextMap)==51 &&
              static_cast<unsigned>(PairThunk::GuardedNamedTextContains)==52 &&
              static_cast<unsigned>(PairThunk::GuardedNamedSortedSet)==53 &&
              static_cast<unsigned>(PairThunk::GuardedNamedDictionaryGet)==54 &&
              static_cast<unsigned>(PairThunk::GuardedNamedDictionaryFromPairs)==55 &&
              static_cast<unsigned>(PairThunk::GuardedPairAccessor)==56 &&
              static_cast<unsigned>(PairThunk::GuardedNamedTextPlus)==57 &&
              static_cast<unsigned>(PairThunk::GuardedNamedTextLength)==58);


enum class TextMapStep : unsigned { Capture, Decode, Map };

enum class OwnedChildRole : unsigned { Iterator=0, Predicate=1, CapturedCall=2 };

class PairMachineSink {
    PairProgram program_;
    std::vector<std::uint32_t> owned_words_;
    std::vector<std::size_t> exits_;
    std::vector<std::pair<std::size_t,std::string>> symbols_;

    std::vector<std::uint32_t>& words() { return program_.words; }
    void word(std::uint32_t instruction) { words().push_back(instruction); }
    void patch_relative(std::size_t site,std::size_t destination,std::uint32_t instruction,
                        unsigned bits,bool scaled) {
        const auto delta=static_cast<std::int64_t>(destination)-static_cast<std::int64_t>(site);
        auto distance=scaled ? delta : delta*4;
        const auto limit=(std::int64_t{1}<<(bits-1));
        if (distance < -limit || distance >= limit) throw lisp::Error("managed native displacement limit");
        const auto encoded=static_cast<std::uint32_t>(distance)&((1u<<bits)-1);
        words()[site]=instruction|(scaled ? encoded<<5 : ((encoded&3)<<29)|((encoded>>2)<<5));
    }
public:
    void native_module_call(std::string_view payload,unsigned result) {
        if (payload.size()>checked_module_payload_limit) throw lisp::Error("checked native module call payload limit");
        frame();
        argument(1,result);
        data(std::string(payload),checked_module_payload_limit);
        argument(3,payload.size());
        call(PairThunk::TailRebind);
    }

    void saved_phase(SavedPhase operation,std::string_view payload,unsigned result) {
        if (payload.size()>4096) throw lisp::Error("saved native phase payload limit");
        program_.saved_phase_entry=true;
        frame();
        argument(1,result);
        data(std::string(payload));
        argument(3,payload.size());
        argument(4,static_cast<unsigned>(operation));
        call(PairThunk::TailRebind);
    }

    PairMachineSink() {
        word(0xd503245f); // bti c
        word(0xa9be53f3); // stp x19, x20, [sp, #-32]!
        word(0xf9000bfe); // str x30, [sp, #16]
        word(0xaa0003f3); // mov x19, x0 (frame)
        word(0xaa0103f4); // mov x20, x1 (thunk table)
    }
    void own_child(unsigned slot,PairProgram child,OwnedChildRole role) {
        const auto valid_arity=role==OwnedChildRole::CapturedCall
            ? child.arity==1 || child.arity==2
            : role==OwnedChildRole::Predicate ? child.arity<=1 : child.arity==static_cast<unsigned>(role);
        const bool sibling=role==OwnedChildRole::Predicate && program_.owned_predicate &&
            !program_.owned_predicate_sibling && !program_.owned_predicate->quoted_slot &&
            slot==program_.owned_predicate->slot+1;
        if ((program_.owned_predicate && !sibling) || program_.owned_iterator || program_.owned_captured_call ||
            child.owned_predicate || child.owned_iterator || child.owned_captured_call || !valid_arity ||
            child.retained_bigint_slots || child.words.empty())
            throw lisp::Error("invalid owned native child");
        const auto site=OwnedCodeSite{slot,0,static_cast<unsigned>(child.words.size()),
                                      child.slots,child.result_slot,child.dependencies};
        switch (role) {
        case OwnedChildRole::Predicate:
            (sibling ? program_.owned_predicate_sibling : program_.owned_predicate)=OwnedPredicateSite{site};
            break;
        case OwnedChildRole::Iterator: program_.owned_iterator=site; break;
        case OwnedChildRole::CapturedCall: program_.owned_captured_call=site; break;
        }
        if (sibling) owned_words_.insert(owned_words_.end(),child.words.begin(),child.words.end());
        else owned_words_=std::move(child.words);
    }
    void retain_predicate_quote(unsigned slot) {
        if (!program_.owned_predicate || program_.owned_predicate->quoted_slot ||
            slot!=program_.owned_predicate->slot+1)
            throw lisp::Error("invalid owned predicate quote slot");
        program_.owned_predicate->quoted_slot=slot;
    }
    void require_dynamic_result_call() { program_.dynamic_result_call=true; }
    void require_semaphore_operand() { program_.semaphore_operand=true; }
    void retain_bigint(unsigned slot) {
        if (slot>=64) throw lisp::Error("invalid native BigInt source slot");
        program_.retained_bigint_slots |= std::uint64_t{1}<<slot;
    }
    void frame() { word(0xaa1303e0); } // mov x0, x19
    void argument(unsigned reg,std::uint64_t value) {
        word(0xd2800000u|(static_cast<unsigned>(value&65535)<<5)|reg);
        for (unsigned shift=16;shift<64;shift+=16) {
            const auto part=static_cast<unsigned>((value>>shift)&65535);
            if (part) word(0xf2800000u|((shift/16)<<21)|(part<<5)|reg);
        }
    }
    void data(const std::string& value, std::size_t limit=managed_payload_limit) {
        // Payload bytes are immutable and referenced by a PC-relative instruction.
        if (value.size()>limit) throw lisp::Error("managed native payload size limit");
        symbols_.emplace_back(words().size(),value);
        word(0); // adr x2, symbol bytes, resolved once the code size is known
    }
    void call(PairThunk thunk) {
        word(0xf9400290u|(static_cast<unsigned>(thunk)<<10)); // ldr x16, [x20, #index*8]
        word(0xd63f0200); // blr x16
        exits_.push_back(words().size());
        word(0); // cbnz w0, exit
    }
    std::size_t false_branch(unsigned source) {
        frame();
        argument(1,source);
        word(0xf9400290u|(static_cast<unsigned>(PairThunk::Truth)<<10));
        word(0xd63f0200); // blr x16
        const auto site=words().size();
        word(0x34000000u); // cbz w0, false arm
        return site;
    }
    std::size_t jump() {
        const auto site=words().size();
        word(0x14000000u); // b, conditional join
        return site;
    }
    void bind(std::size_t site) {
        const auto opcode=words()[site];
        const auto delta=words().size()-site;
        if (opcode==0x34000000u) patch_relative(site,words().size(),opcode,19,true);
        else {
            if (delta>=(1u<<25)) throw lisp::Error("managed native displacement limit");
            words()[site]=opcode|static_cast<std::uint32_t>(delta);
        }
    }
    unsigned tail_entry() { return static_cast<unsigned>(words().size()); }
    void backedge(unsigned entry) {
        const auto displacement=static_cast<std::int64_t>(entry)-static_cast<std::int64_t>(words().size());
        if (displacement>=0 || displacement<-(std::int64_t{1}<<25))
            throw lisp::Error("managed native tail backedge displacement");
        word(0x14000000u|(static_cast<std::uint32_t>(displacement)&0x03ffffffu));
    }
    PairProgram finish(unsigned slots,unsigned result,unsigned dependencies,unsigned arity) {
        const auto exit=words().size();
        word(0xf9400bfe); // ldr x30, [sp, #16]
        word(0xa8c253f3); // ldp x19, x20, [sp], #32
        word(0xd65f03c0); // ret
        for (const auto site:exits_) patch_relative(site,exit,0x35000000u,19,true);
        for (const auto& [site,text]:symbols_) {
            patch_relative(site,words().size(),0x10000002u,21,false);
            std::uint32_t packed=0;
            unsigned shift=0;
            for (const unsigned char byte:text) {
                packed|=std::uint32_t{byte}<<shift;
                shift+=8;
                if (shift==32) {word(packed); packed=0; shift=0;}
            }
            word(packed);
        }
        if (auto* site=program_.owned_predicate ? static_cast<OwnedCodeSite*>(&*program_.owned_predicate)
                      : program_.owned_iterator ? &*program_.owned_iterator
                      : program_.owned_captured_call ? &*program_.owned_captured_call : nullptr) {
            site->word_offset=static_cast<unsigned>(words().size());
            if (program_.owned_predicate_sibling)
                program_.owned_predicate_sibling->word_offset=site->word_offset+site->word_count;
            words().insert(words().end(),owned_words_.begin(),owned_words_.end());
        }
        program_.arity=arity;
        program_.slots=slots;
        program_.result_slot=result;
        program_.dependencies=dependencies;
        return std::move(program_);
    }
};
}

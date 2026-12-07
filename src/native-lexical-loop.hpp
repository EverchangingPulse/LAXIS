#pragma once
#include "lisp.hpp"

namespace lisp::native_pair {

struct LexicalPairLoop {
    Value lexical, loop, test, test_primitive, assignment, advance;
    bool stop_at_non_pair;
    bool take_cdr;
};

enum LexicalPairLoopSlot : unsigned {
    LoopInput, LoopCursor, LoopTest, LoopContinue, LoopNext,
    LoopSyntax, LoopTestGuard, LoopPredicateGuard, LoopAdvanceGuard, LoopSlots
};

std::optional<LexicalPairLoop> lexical_pair_loop(const Value& signature,const Value& body);

}

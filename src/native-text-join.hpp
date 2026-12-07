#pragma once
#include "lisp.hpp"

namespace lisp::native_pair {

struct WikiJoinSource {
    Value lambda;
    std::string separator;
};
std::optional<WikiJoinSource> wiki_join_source(const List& params,const Value& body);

// The saved nested lambda owns its own machine words. Its three source
// sites remain in the outer postorder source map but are not evaluated there.
enum WikiJoinSlot : unsigned {
    JoinItems, JoinSeparator, JoinEmptyTest, JoinEmptyText, JoinHead,
    JoinLambdaSignature, JoinLambdaBody, JoinLambda, JoinTail,
    JoinMapped, JoinApplied, JoinText, JoinResult, JoinSlots
};
enum class WikiJoinStep : unsigned { CheckText, CheckApply, CaptureMap, RunMap };

}

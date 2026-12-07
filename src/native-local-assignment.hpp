#pragma once
#include "lisp.hpp"
#include <optional>

namespace lisp::native_pair {
struct LocalAssignment {
    Value lexical;
    Symbol local;
    Value initializer;
    Value assignment;
    Value rhs;
    Value result;
};
std::optional<LocalAssignment> local_assignment_form(const Value&);
}

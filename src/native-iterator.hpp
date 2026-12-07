#pragma once
#include "lisp.hpp"
namespace lisp::native_pair {
struct IteratorBodyCode;
// Private native closure prerequisite. The body is always re-derived from
// the authenticated source; never interpret it or accept supplied words.
std::shared_ptr<const IteratorBodyCode> verify_iterator_body(const Value& source);
Value activate_iterator_body(Runtime&,const std::shared_ptr<const IteratorBodyCode>&,const Value& input);
}
namespace lisp::native_pair {
struct IteratorCollectorSites {
    Value lexical;
    Value call;
    Value tail;
    Value cons;
    Value reverse;
};
std::optional<IteratorCollectorSites> iterator_collector_sites(const Value& body,std::string_view self);
enum IteratorCollectorSlot : unsigned {
    CollectorIterator, CollectorAccumulator, CollectorValues, CollectorHas, CollectorItem,
    CollectorCons, CollectorTail, CollectorResult, CollectorSlots
};
}

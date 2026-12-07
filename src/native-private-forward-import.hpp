#pragma once
#include "lisp.hpp"

namespace lisp::native_pair {

struct PrivateForwardImport {
    std::string name;
    Value outer;
    Value inner;
    std::optional<std::pair<Value,Value>> predicate_branches;
};

enum PrivateForwardSlot : unsigned {
    PrivateForwardArgument, PrivateForwardInner, PrivateForwardOuter, PrivateForwardSlots
};

std::optional<PrivateForwardImport> private_forward_import(const Value& signature,const Value& source);
enum class PrivateDictionaryOrder { LookupThenKeySet, NormalizeThenLookup };
struct PrivateDictionaryImport {
    Value call;
    Value lookup;
    PrivateDictionaryOrder order=PrivateDictionaryOrder::LookupThenKeySet;
};
std::optional<PrivateDictionaryImport> private_dictionary_import(std::string_view self,const Value& signature,const Value& source);
struct PrivateScannerImport {
    std::string name;
    Value call,decode;
};
enum PrivateScannerSlot : unsigned {
    PrivateScannerArgument, PrivateScannerDecoded, PrivateScannerNilA, PrivateScannerNilB,
    PrivateScannerResult, PrivateScannerSlots
};
std::optional<PrivateScannerImport> private_scanner_import(std::string_view self,const Value& signature,const Value& source);

}

#pragma once
#include <algorithm>
#include "lisp.hpp"

#include <array>
#include <span>

namespace lisp::native_pair {
inline constexpr unsigned char template_splice_flag=0x80;
enum class Primitive : unsigned { Cons = 1, Car = 2, Cdr = 4, First = 8, Rest = 16, List = 32, IsList = 64, IsCons = 128, Length = 256, Reverse = 512, Append = 1024, IdentityEqual = 2048, ToBigInt = 4096, IsString = 8192, IsBigInt = 16384, IsSymbol = 32768, IsNumber = 65536, IsFloat = 131072, IsInteger = 262144, IsBoolean = 524288, LogicalNot = 1048576, IsNull = 2097152, NumericEqual = 4194304, Less = 8388608, Greater = 16777216, Divide = 33554432, Remainder = 67108864, Add = 134217728, Subtract = 268435456, Multiply = 536870912, Sqrt = 1073741824u, RealPow = 2147483648u };
constexpr unsigned mask(Primitive op) { return static_cast<unsigned>(op); }
constexpr unsigned all = mask(Primitive::Cons) | mask(Primitive::Car) | mask(Primitive::Cdr)
                       | mask(Primitive::First) | mask(Primitive::Rest) | mask(Primitive::List) | mask(Primitive::IsList) | mask(Primitive::IsCons) | mask(Primitive::Length) | mask(Primitive::Reverse) | mask(Primitive::Append) | mask(Primitive::IdentityEqual) | mask(Primitive::ToBigInt) | mask(Primitive::IsString) | mask(Primitive::IsBigInt) | mask(Primitive::IsSymbol) | mask(Primitive::IsNumber) | mask(Primitive::IsFloat) | mask(Primitive::IsInteger) | mask(Primitive::IsBoolean) | mask(Primitive::LogicalNot) | mask(Primitive::IsNull) | mask(Primitive::NumericEqual) | mask(Primitive::Less) | mask(Primitive::Greater) | mask(Primitive::Divide) | mask(Primitive::Remainder) | mask(Primitive::Add) | mask(Primitive::Subtract) | mask(Primitive::Multiply) | mask(Primitive::Sqrt) | mask(Primitive::RealPow);

std::int64_t list_length(const Value& value);
Value list_reverse(const Value& value);
inline bool identity_equal(const Value& lhs,const Value& rhs) {
    if (const auto* pair = std::get_if<Pair>(&lhs.data)) {
        const auto* other = std::get_if<Pair>(&rhs.data);
        return other && *pair == *other;
    }
    return lhs == rhs;
}
inline bool is_cons(const Value& value) noexcept { return std::holds_alternative<Pair>(value.data); }

inline constexpr auto to_bigint_entry = [](Runtime&, Environment&, const List& args) -> Value {
    if (args.size() != 1)
        throw TypedError(":arity-error", "incorrect argument count", List{Symbol{"expected"}, std::int64_t{1}, Symbol{"actual"}, std::int64_t(args.size())});
    return to_bigint(args[0]);
};

inline bool is_string(const Value& value) noexcept { return std::holds_alternative<Text>(value.data); }
struct StringEntry {
    Value operator()(Runtime&, Environment&, const List& args) const;
};
inline bool is_bigint(const Value& value) noexcept { return std::holds_alternative<BigInt>(value.data); }
struct BigIntEntry {
    Value operator()(Runtime&, Environment&, const List& args) const;
};
inline bool is_symbol(const Value& value) noexcept { return std::holds_alternative<Symbol>(value.data); }
struct SymbolEntry {
    Value operator()(Runtime&, Environment&, const List& args) const;
};
struct NumberEntry {
    Value operator()(Runtime&, Environment&, const List& args) const;
};
inline bool is_float(const Value& value) noexcept { return std::holds_alternative<double>(value.data); }
struct FloatEntry {
    Value operator()(Runtime&, Environment&, const List& args) const;
};
inline bool is_integer(const Value& value) noexcept { return std::holds_alternative<std::int64_t>(value.data); }
struct IntegerEntry {
    Value operator()(Runtime&, Environment&, const List& args) const;
};
inline bool is_null(const Value& value) noexcept { return std::holds_alternative<Nil>(value.data); }
inline bool is_boolean(const Value& value) noexcept { return std::holds_alternative<bool>(value.data); }
struct BooleanEntry {
    Value operator()(Runtime&, Environment&, const List& args) const;
};
inline bool logical_not(const Value& value) noexcept { return !truth(value); }
struct LogicalNotEntry {
    Value operator()(Runtime&, Environment&, const List& args) const;
};
struct NumericEqualEntry {
    Value operator()(Runtime&, Environment&, const List& args) const;
};
struct LessEntry {
    Value operator()(Runtime&, Environment&, const List& args) const;
};
struct GreaterEntry {
    Value operator()(Runtime&, Environment&, const List& args) const;
};
struct DivideEntry {
    Value operator()(Runtime&, Environment&, const List& args) const;
};
struct RemainderEntry {
    Value operator()(Runtime&, Environment&, const List& args) const;
};
struct AddEntry {
    Value operator()(Runtime&, Environment&, const List& args) const;
};
struct SubtractEntry {
    Value operator()(Runtime&, Environment&, const List& args) const;
};
struct MultiplyEntry {
    Value operator()(Runtime&, Environment&, const List& args) const;
};
double numeric_sqrt(const Value& value);
struct SqrtEntry {
    Value operator()(Runtime&, Environment&, const List& args) const;
};
double real_power(const Value& base, const Value& exponent);
struct RealPowEntry {
    Value operator()(Runtime&, Environment&, const List& args) const;
};
inline constexpr auto list_entry = [](Runtime&, Environment&, const List& args) -> Value { return args; };

// A failed guard declines this specialization before generated code executes.
struct ValuesEntry {
    Value operator()(Runtime&, Environment&, const List& values) const { return values; }
};
bool canonical_values(const Environment&);
enum class ForwardingCall : unsigned { Apply, Funcall };
template<ForwardingCall Call>
struct ForwardingEntry {
    Value operator()(Runtime&, Environment&, const List&) const {
        if constexpr (Call==ForwardingCall::Apply) throw Error("invalid apply dispatch");
        else throw Error("invalid funcall dispatch");
    }
};
bool canonical_forwarding_call(const Environment&, ForwardingCall);
std::string value_type_name(const Value&);
struct TypeOfEntry {
    Value operator()(Runtime&, Environment&, const List& args) const;
};
bool canonical_type_of(const Environment&);
std::int64_t text_byte_length(const Value&);
struct TextLengthEntry {
    Value operator()(Runtime&, Environment&, const List&) const;
};
bool canonical_text_length(const Environment&);
bool named_text_length_form(const Value&);
std::int64_t text_codepoint_length(const Value&);
struct TextCodepointLengthEntry {
    Value operator()(Runtime&, Environment&, const List&) const;
};
bool canonical_text_codepoint_length(const Environment&);
std::int64_t text_grapheme_length(const Value&);
std::string text_grapheme_slice(const Value&,const Value&,const Value&);
std::vector<std::uint32_t> text_to_codepoints(const Value&);
Value text_codepoint_list(const Value&);
bool canonical_map(const Environment&);
bool named_text_map_form(const Value&);
bool named_managed_cond_form(const Value&);
bool bounded_codepoint_callback(const Function&);
Value map_using(const List&,const std::function<Value(const List&)>&);
Value reduce_using(const List&,const std::function<Value(const List&)>&);
bool is_canonical_append(const Function&);
bool is_canonical_collection_callback(const Function&,unsigned arity);
std::string codepoints_to_text(const Value&);
struct TextGraphemeLengthEntry {
    Value operator()(Runtime&, Environment&, const List&) const;
};
bool canonical_text_grapheme_length(const Environment&);
struct TextGraphemeSliceEntry {
    Value operator()(Runtime&, Environment&, const List&) const;
};
bool canonical_text_grapheme_slice(const Environment&);
struct TextToCodepointsEntry {
    Value operator()(Runtime&, Environment&, const List&) const;
};
bool canonical_text_to_codepoints(const Environment&);
struct CodepointsToTextEntry {
    Value operator()(Runtime&, Environment&, const List&) const;
};
bool canonical_codepoints_to_text(const Environment&);
enum class TextSliceKind { Bytes, Utf8 };
std::string_view text_slice(TextSliceKind, const Value&, const Value&, const Value&);
struct TextSliceEntry {
    Value operator()(Runtime&, Environment&, const List&) const;
};
struct TextUtf8SliceEntry {
    Value operator()(Runtime&, Environment&, const List&) const;
};
bool canonical_text_slice(const Environment&, TextSliceKind);
bool text_valid_utf8(const Value&);
std::int64_t text_codepoint_ref(const Value&,const Value&);
std::string text_codepoint_slice(const Value&,const Value&,const Value&);
struct TextValidUtf8Entry {
    Value operator()(Runtime&, Environment&, const List&) const;
};
bool canonical_text_valid_utf8(const Environment&);
struct TextCodepointRefEntry {
    Value operator()(Runtime&, Environment&, const List&) const;
};
bool canonical_text_codepoint_ref(const Environment&);
struct TextCodepointSliceEntry {
    Value operator()(Runtime&, Environment&, const List&) const;
};
bool canonical_text_codepoint_slice(const Environment&);
struct NativeIrEntry {
    Value operator()(Runtime&,Environment&,const List&) const;
};
struct NativeEmitIrEntry {
    Value operator()(Runtime&,Environment&,const List&) const;
};
std::string native_ir_assembly(const Value&);
bool canonical_native_ir(const Environment&,bool emit);
struct TextPlusEntry {
    Value operator()(Runtime&, Environment&, const List&) const;
};
bool canonical_text_plus(const Environment&);
Value text_plus_pair(const Value& left,const Value& right);
bool named_text_plus_form(const Value&);
bool named_text_apply_form(const Value&);
Value text_plus_values(std::span<const Value> args);
enum class TextSearch : unsigned { Find, Contains, Prefix };
std::optional<TextSearch> text_search_operation(std::string_view);
const char* text_search_name(TextSearch);
std::int64_t text_search_result(TextSearch, std::string_view, std::string_view);
template<TextSearch Operation, bool Host = false>
struct TextSearchEntry {
    Value operator()(Runtime&, Environment&, const List&) const;
};
bool canonical_text_search(const Environment&, TextSearch);
inline bool is_unit(const Value& value) { return std::holds_alternative<Unit>(value.data); }
struct UnitEntry {
    Value operator()(Runtime&, Environment&, const List&) const;
};
bool canonical_unit_predicate(const Environment&);
const Value& list_at(const Value&, const Value&);
enum class LiteralSequenceCall : unsigned { WithAt, Range, Map, Mapcar, Filter, RemoveIfNot, Reduce, ForList };
const char* literal_sequence_name(LiteralSequenceCall);
bool canonical_literal_sequence(const Environment&, LiteralSequenceCall);
List with_at_values(const List&);
List range_values(const List&,std::size_t limit=1000000);
struct WithAtEntry {
    Value operator()(Runtime&,Environment&,const List&) const;
};
struct RangeEntry {
    Value operator()(Runtime&,Environment&,const List&) const;
};
struct AtEntry {
    Value operator()(Runtime&, Environment&, const List&) const;
};
bool canonical_at(const Environment&);
struct ArrayEntry {
    Value operator()(Runtime&, Environment&, const List&) const;
};
struct ArraySizeEntry {
    Value operator()(Runtime&, Environment&, const List&) const;
};
std::int64_t literal_i64_array_size(std::size_t);
bool canonical_array(const Environment&);
bool canonical_array_size(const Environment&);
enum class ProjectedSequence : unsigned { Array, Vector };
enum class SequenceBinding : unsigned { Construct, FromList, ToList, Predicate, Size };
template<ProjectedSequence Kind, SequenceBinding Operation>
struct ProjectedSequenceEntry {
    Value operator()(Runtime&, Environment&, const List&) const;
};
enum class SequenceProjection : unsigned { List, EmptyList, Predicate, Size };
bool canonical_sequence_projection(const Environment&, ProjectedSequence, SequenceBinding);
enum class TupleBinding : unsigned { Constructor, FromList, ToList, IsTuple, Size };
template<TupleBinding Binding> struct TupleEntry {
    Value operator()(Runtime&, Environment&, const List&) const;
};
enum class LiteralTuple : unsigned { ToList, QuotedToList, Predicate, Size };
bool canonical_literal_tuple(const Environment&, LiteralTuple);
enum class DequeCall : unsigned { Make, FromList, ToList, IsDeque, Size, Empty, Back };
template<DequeCall Call> struct DequeEntry {
    Value operator()(Runtime&, Environment&, const List&) const;
};
const char* deque_call_name(DequeCall);
bool canonical_deque_call(const Environment&, DequeCall);
std::int64_t literal_i64_deque_size(std::size_t);
enum class QueueOperation { Make, FromList, ToList, Predicate, Size, Empty, Enqueue, Dequeue, Peek };
template<QueueOperation Operation>
struct QueueEntry {
    Value operator()(Runtime&, Environment&, const List&) const;
};
std::int64_t literal_i64_queue_size(std::size_t);
bool canonical_queue(const Environment&, QueueOperation);
enum class StackBinding : unsigned { Make, FromList, ToList, Predicate, Size, Push, Pop, Peek };
template<StackBinding Operation> struct StackEntry {
    Value operator()(Runtime&, Environment&, const List&) const;
};
bool canonical_stack_binding(const Environment&, StackBinding);
enum class SortedDictionary : unsigned { Make, FromPairs, Get, Contains, Set, Remove, Items, Min, Max, Valid, Predicate, Size, Empty, Keys, Values, Count };
template<SortedDictionary Operation>
struct SortedDictionaryEntry {
    Value operator()(Runtime&, Environment&, const List&) const;
};
inline constexpr const char* sorted_dictionary_names[]{"sorted-dictionary","sorted-dictionary-from-pairs","sorted-dictionary-get","sorted-dictionary-contains?","sorted-dictionary-set","sorted-dictionary-remove","sorted-dictionary-items","sorted-dictionary-min","sorted-dictionary-max","sorted-dictionary-valid?","sorted-dictionary?","sorted-dictionary-size","sorted-dictionary-empty?","sorted-dictionary-keys","sorted-dictionary-values"};
constexpr unsigned sorted_dictionary_bit(SortedDictionary operation) {
    return 1u<<static_cast<unsigned>(operation);
}
Value fold_sorted_dictionary(SortedDictionary, const List&);
inline constexpr const char* red_black_tree_names[]{
    "red-black-tree", "red-black-tree-from-pairs", "red-black-tree-get", "red-black-tree-contains?", "red-black-tree-set", "red-black-tree-remove", "red-black-tree-items", "red-black-tree-min", "red-black-tree-max", "red-black-tree-valid?", "red-black-tree?", "red-black-tree-size", "red-black-tree-empty?", "red-black-tree-keys", "red-black-tree-values"
};
static_assert(std::size(red_black_tree_names)==std::size(sorted_dictionary_names));
bool canonical_sorted_dictionary(const Environment&, SortedDictionary, bool red_black_alias=false);
struct ArrayRefEntry {
    using Force = std::function<Value(const Value&,const List&)>;
    Value operator()(Runtime&, Environment&, const List&) const;
    Value read(Runtime&, Environment&, const List&, const Force&) const;
};
std::size_t literal_i64_array_index(const Value&, std::size_t);
struct SharedLazyArrayEntry {
    Value operator()(Runtime&,Environment&,const List&) const;
};
bool canonical_shared_lazy_array(const Environment&);
struct SharedLazyArrayPredicateEntry {
    Value operator()(Runtime&,Environment&,const List&) const;
};
bool canonical_shared_lazy_array_predicate(const Environment&);
bool is_shared_lazy_array(const Value&);
Value make_literal_shared_lazy_array(const Value&);
Value read_shared_lazy_array(const Value&,const Value&);
enum class LazyBuilderCall : unsigned { Make, Contribute, Seal };
template<LazyBuilderCall Operation> struct LazyBuilderEntry {
    Value operator()(Runtime&,Environment&,const List&) const;
};
template<> Value LazyBuilderEntry<LazyBuilderCall::Make>::operator()(Runtime&,Environment&,const List&) const;
template<> Value LazyBuilderEntry<LazyBuilderCall::Contribute>::operator()(Runtime&,Environment&,const List&) const;
template<> Value LazyBuilderEntry<LazyBuilderCall::Seal>::operator()(Runtime&,Environment&,const List&) const;
Value make_checked_lazy_builder(Runtime&,Environment&,const List&);
bool canonical_lazy_builder_call(const Environment&,LazyBuilderCall);
bool canonical_array_ref(const Environment&);
enum class LazyIndexedKind { Vector,Tuple };
template<LazyIndexedKind Kind> struct LazyIndexedConstructor {
    Value operator()(Runtime&,Environment&,const List&) const;
};
bool canonical_lazy_indexed_constructor(const Environment&,LazyIndexedKind);
using LazyIndexedCallback=std::function<Value(const Value&,const List&)>;
Value construct_lazy_indexed(Runtime&,Environment&,const List&,LazyIndexedKind,const LazyIndexedCallback&);
Value read_lazy_indexed(Environment&,const List&,LazyI
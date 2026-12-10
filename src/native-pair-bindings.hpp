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
Value read_lazy_indexed(Environment&,const List&,LazyIndexedKind,const LazyIndexedCallback&);
enum class EmptySequence : unsigned { Vector, Tuple };
const Environment* canonical_empty_predicate(const Environment&, const char* predicate, const char* size);
bool canonical_empty_sequence(const Environment&, EmptySequence);
enum class LiteralIndexed : unsigned { VectorRef, TupleRef, DequeRef, DequeFront, VectorSet, ArraySet, DequeSet, ArrayInsert, ArrayRemove, ArrayAppend, ArrayPop, DequeAppend, DequePrepend, DequePop, DequePopFront, DequeRotate, MakeVector };
template<LiteralIndexed Operation> struct LiteralIndexedEntry {
    Value operator()(Runtime&, Environment&, const List&) const;
};
const char* literal_indexed_name(LiteralIndexed);
bool canonical_literal_indexed(const Environment&, LiteralIndexed);
bool canonical_literal_indexed_constructor(const Environment&, LiteralIndexed, bool filled);
bool canonical_literal_indexed_observer(const Environment&, LiteralIndexed);
std::optional<LiteralIndexed> literal_indexed_operation(std::string_view);
const char* literal_indexed_kind(LiteralIndexed);
unsigned literal_indexed_arity(LiteralIndexed);
bool literal_indexed_is_scalar(LiteralIndexed);
List fold_literal_indexed(LiteralIndexed, List values, const List& operands);
std::int64_t fold_filled_vector_ref(const Value& size,const Value& fill,const Value& at);
struct CollectionEntry {
    Value operator()(Runtime&, Environment&, const List&) const;
};
enum class LinearOperation : unsigned { DequeBack, QueueEnqueue, QueueDequeue, QueuePeek,
    StackPush, StackPop, StackPeek, StackEmpty, CollectionPredicate, VectorLength };
bool canonical_linear(const Environment&, LinearOperation);
enum class DictionaryCall : unsigned { Make = 1, FromPairs, Predicate, Get, Contains, Size, Items, Set, Remove, Keys, Values };
Value literal_dictionary_call(DictionaryCall, const List&);
bool canonical_dictionary_call(const Environment&, DictionaryCall);
Value dictionary_get(const Value& map,const Value& key,const Value* fallback=nullptr);
bool dictionary_contains(const Value& map,const Value& key);
bool literal_named_dictionary_lookup_form(const Value&);
bool literal_named_dictionary_at_form(const Value&);
Value dictionary_from_pairs(const Value& pairs);
bool named_dictionary_from_pairs_form(const Value&);
bool named_dictionary_map_pairs_form(const Value&, std::string_view parameter);
struct DictionaryFilterSource { Value lambda; std::string captured; unsigned collection_slot; };
std::optional<DictionaryFilterSource> named_dictionary_filter_form(const Value&,const List& params);
bool canonical_filter(const Environment&);
Value filter_using(const List&,const std::function<Value(const List&)>&);
enum class CircularCall : unsigned { None, Make, FromList, ToList, Predicate, Size, Empty, Ref, Set, Append, Prepend, PopBack, PopFront, Insert, Remove, Reverse, Rotate, Front, Back };
template<CircularCall Operation> struct CircularEntry {
    Value operator()(Runtime&, Environment&, const List&) const;
};
inline constexpr const char* circular_call_name(CircularCall op) {
    switch (op) {
        case CircularCall::Make: return "circular-list";
        case CircularCall::FromList: return "list->circular-list";
        case CircularCall::ToList: return "circular-list->list";
        case CircularCall::Predicate: return "circular-list?";
        case CircularCall::Size: return "circular-list-size";
        case CircularCall::Empty: return "circular-list-empty?";
        case CircularCall::Ref: return "circular-list-ref";
        case CircularCall::Set: return "circular-list-set";
        case CircularCall::Append: return "circular-list-append";
        case CircularCall::Prepend: return "circular-list-prepend";
        case CircularCall::PopBack: return "circular-list-pop-back";
        case CircularCall::PopFront: return "circular-list-pop-front";
        case CircularCall::Insert: return "circular-list-insert";
        case CircularCall::Remove: return "circular-list-remove";
        case CircularCall::Reverse: return "circular-list-reverse";
        case CircularCall::Rotate: return "circular-list-rotate";
        case CircularCall::Front: return "circular-list-front";
        case CircularCall::Back: return "circular-list-back";
        default: return nullptr;
    }
}
const Environment* canonical_linked_reverse(const Environment&, const char* name, const char* to_list, const char* from_list);
bool canonical_circular_call(const Environment&, CircularCall);
Value circular_literal_result(CircularCall outer, CircularCall edit, const List& values, const List& arguments);
enum class DoublyListCall : unsigned {
    None, Make, FromList, ToList, Predicate, Size, Empty,
    Ref, Set, Append, Prepend, PopBack, PopFront, Insert, Remove, Reverse, Front, Back
};
template<DoublyListCall Call> struct DoublyListEntry {
    Value operator()(Runtime&, Environment&, const List&) const;
};
const char* doubly_list_name(DoublyListCall);
bool canonical_doubly_list(const Environment&, DoublyListCall);
Value project_literal_doubly_list(DoublyListCall outer, DoublyListCall edit, const List& values, const List& arguments);
enum class SortedSetOperation : unsigned { Make, FromList, ToList, Contains, Add, Remove,
    Min, Max, Valid, Predicate, Size, Empty, None };
template<SortedSetOperation Operation> struct SortedSetEntry {
    Value operator()(Runtime&, Environment&, const List&) const;
};
List literal_i64_sorted_set(SortedSetOperation projection, SortedSetOperation constructor,
                            SortedSetOperation modifier, const List& values, const Value& key);
bool canonical_sorted_set(const Environment&, SortedSetOperation);
Value sorted_set_contains(const Value& set,const Value& key);
Value sorted_set_add(const Value& set,const Value& key);
bool literal_named_sorted_set_form(const Value&);
enum class LiteralHeap : unsigned { Make, Push, Peek, Pop, ToList, Predicate, Size, Empty, Count };
inline constexpr const char* literal_heap_names[]{"priority-queue","priority-queue-push","priority-queue-peek","priority-queue-pop",
                                                  "priority-queue->list","priority-queue?","priority-queue-size","priority-queue-empty?"};
constexpr unsigned heap_mask(LiteralHeap operation) {return 1u<<static_cast<unsigned>(operation);}
template<LiteralHeap Operation> struct LiteralHeapEntry {
    Value operator()(Runtime&, Environment&, const List&) const;
};
bool canonical_literal_heap(const Environment&, LiteralHeap);
Value fold_literal_heap(LiteralHeap observer,LiteralHeap edit,const List& input,const List& operands);
enum class LiteralTrie : unsigned { Make, Insert, Lookup, Prefix, Collection, Count };
inline constexpr const char* literal_trie_names[]{"trie","trie-insert","trie-lookup","trie-prefix","collection?"};
constexpr unsigned trie_mask(LiteralTrie operation) {return 1u<<static_cast<unsigned>(operation);}
template<LiteralTrie Operation> struct LiteralTrieEntry {
    Value operator()(Runtime&, Environment&, const List&) const;
};
bool canonical_literal_trie(const Environment&, LiteralTrie);
Value fold_literal_trie(LiteralTrie observer,const Value& stored_key,const Value& stored_value,const List& query);
enum class TextLineOperation : unsigned { Make, Predicate, Count, At };
Value literal_text_line(TextLineOperation, const Value& source, const Value& line);
bool canonical_text_line(const Environment&, TextLineOperation);
enum class LayoutScalar : unsigned { Anchor, Center, Rgb, CanvasPredicate, WindowPredicate, SocketPredicate };
template<LayoutScalar Operation> struct LayoutNumberEntry {
    Value operator()(Runtime&,Environment&,const List&) const;
};
template<LayoutScalar Operation> struct ResourceTypeEntry {
    Value operator()(Runtime&,Environment&,const List&) const;
};
std::int64_t layout_number(LayoutScalar,const List&);
bool resource_type(LayoutScalar,const Value&);
bool canonical_layout_scalar(const Environment&,LayoutScalar);
enum class OrdinarySetCall : unsigned {
    None, Make, FromList, ToList, Add, Contains, Remove, Predicate, Size, Empty,
    Union, Intersection, Difference, SymmetricDifference, Subset, SubsetStep
};
template<OrdinarySetCall Call> struct OrdinarySetEntry {
    Value operator()(Runtime&, Environment&, const List&) const;
};
const char* ordinary_set_name(OrdinarySetCall);
bool canonical_ordinary_set(const Environment&, OrdinarySetCall);
List project_literal_ordinary_set(OrdinarySetCall outer, OrdinarySetCall edit, const List& values,
                                  const Value& edit_key, const Value& query, const List& right);
enum class ArrayListCall : unsigned { Make, FromList, ToList, Ref, Predicate, Size, Set, Add, Pop, Reserve };
template<ArrayListCall> struct ArrayListEntry {
    Value operator()(Runtime&, Environment&, const List&) const;
};
std::size_t literal_array_list_index(const Value&, std::size_t);
bool canonical_array_list_call(const Environment&,ArrayListCall);
Value native_array_list_call(ArrayListCall,const List&);
enum class GraphCall : unsigned { Make, AddVertex, AddEdge, Neighbors, Collection, Count };
template<GraphCall Operation> struct GraphEntry {
    Value operator()(Runtime&, Environment&, const List&) const;
};
inline constexpr const char* graph_call_names[]{"graph","graph-add-vertex","graph-add-edge","graph-neighbors","collection?"};
constexpr unsigned graph_call_bit(GraphCall operation) { return 1u<<static_cast<unsigned>(operation); }
Value fold_graph_call(GraphCall, const List&);
bool canonical_graph_call(const Environment&, GraphCall);
enum class HeadlessCanvas : unsigned { Make, Size, Clear, DrawPixel, Pixel, Rectangle, Line, Circle, Image, Predicate, LoadImage, SaveImage, Count };
inline constexpr const char* headless_canvas_names[]{"canvas","canvas-size","clear","draw-pixel","pixel",
                                                   "draw-rect","draw-line","draw-circle","draw-image","canvas?","load-image","save-image"};
inline constexpr unsigned headless_canvas_arity[]{2,1,2,4,3,6,6,5,4,1,1,2};
template<HeadlessCanvas Operation> struct HeadlessCanvasEntry {
    Value operator()(Runtime&, Environment&, const List&) const;
};
template<> Value HeadlessCanvasEntry<HeadlessCanvas::Predicate>::operator()(Runtime&,Environment&,const List&) const;
bool canonical_headless_canvas(const Environment&, HeadlessCanvas);
Value call_headless_canvas(Runtime&,Environment&,HeadlessCanvas,const List&);
enum class ConditionCall : unsigned char { Make, ExInfo, Predicate, Type, Message, Data, Cause, Trace, Count };
template<ConditionCall Call> struct ConditionEntry {
    Value operator()(Runtime&, Environment&, const List&) const;
};
const char* condition_call_name(ConditionCall);
bool canonical_condition_call(const Environment&, ConditionCall);
bool canonical_throw(const Environment&);
Value native_condition_call(ConditionCall, std::span<const Value* const> args);
struct ClockEntry {
    static std::int64_t read(const Runtime&);
    Value operator()(Runtime&, Environment&, const List&) const;
};
struct AdvanceTimeEntry {
    static Value advance_checked(Runtime&,std::int64_t,bool);
    static void advance_without_timers(Runtime&, std::int64_t duration);
    Value operator()(Runtime&, Environment&, const List&) const;
};
struct RunForTimeEntry {
    static void run_checked(Runtime&,std::int64_t duration);
    Value operator()(Runtime&,Environment&,const List&) const;
};
enum class VirtualClock : unsigned { Read, Equal, AdvanceRead, RunRead };
bool canonical_virtual_clock(const Environment&, VirtualClock);
enum class LiteralMeta : unsigned { Read, SyntaxPredicate, Datum, Contextual, NotContextual, FunctionPredicate,
    Location, SourceMap, ListLocation, ListSourceMap, SyntaxContext };
struct SyntaxContextEntry { Value operator()(Runtime&,Environment&,const List&) const; };
Value syntax_metadata(LiteralMeta,const Value&);
struct ReadEntry { Value operator()(Runtime&,Environment&,const List&) const; };
bool canonical_reader(const Environment&);
template<LiteralMeta Operation> struct SyntaxEntry {
    Value operator()(Runtime&,Environment&,const List&) const;
};
bool safe_literal_read_source(std::string_view);
Value read_literal_syntax(std::string_view);
bool canonical_literal_meta(const Environment&,LiteralMeta);
bool function_value(const Value&);
enum class ObjectCall : unsigned {
    Class, New, ClassPredicate, ObjectPredicate, Info, Of, Instance, Identity,
    Slot, RawSlot, SetSlot, RawSetSlot
};
struct ObjectClassEntry { Value operator()(Runtime&,Environment&,const List&) const; };
struct ObjectNewEntry { Value operator()(Runtime&,Environment&,const List&) const; };
struct ClassPredicateEntry { Value operator()(Runtime&,Environment&,const List&) const; };
struct ObjectPredicateEntry { Value operator()(Runtime&,Environment&,const List&) const; };
struct ObjectInfoEntry { Value operator()(Runtime&,Environment&,const List&) const; };
struct ObjectOfEntry { Value operator()(Runtime&,Environment&,const List&) const; };
struct ObjectInstanceEntry { Value operator()(Runtime&,Environment&,const List&) const; };
struct ObjectSlotReadEntry { Value operator()(Runtime&,Environment&,const List&) const; };
struct ObjectRawSlotReadEntry { Value operator()(Runtime&,Environment&,const List&) const; };
struct ObjectSlotWriteEntry { Value operator()(Runtime&,Environment&,const List&) const; };
struct ObjectRawSlotWriteEntry { Value operator()(Runtime&,Environment&,const List&) const; };
const char* object_call_name(ObjectCall);
bool canonical_object_call(const Environment&,ObjectCall);
Value native_object_call(Runtime&,Environment&,ObjectCall,const List&);
enum class FreshSyncCall : unsigned { Collection, QueueMake, QueueEnqueue, QueueDequeue, SemaphoreMake, SemaphoreAcquire, SemaphoreRelease, CheckpointMake, CheckpointArrive, CheckpointAwait };
template<FreshSyncCall> struct FreshSyncEntry {
    Value operator()(Runtime&,Environment&,const List&) const;
};
bool canonical_fresh_sync_call(const Environment&,FreshSyncCall);
Value native_fresh_sync_call(FreshSyncCall,Runtime&,Environment&,const List&);
[[noreturn]] void rethrow_cleanup_condition(Runtime&,const ConditionError&,const std::exception_ptr& pending);
inline Value keep_original() { return Symbol{":keep-original"}; }
struct KeepOriginalEntry { Value operator()(Runtime&,Environment&,const List&) const; };
bool canonical_keep_original(const Environment&);
enum class RuntimeObservation : unsigned { GraphicsCapabilities, ValueSize, AssertEqual, Print, ReadTextFile, StackTrace, Count };
inline constexpr const char* runtime_observation_names[]{"graphics-capabilities","value-size","assert-equal","print","read-text-file","stack-trace"};
template<RuntimeObservation Operation> struct RuntimeObservationEntry {
    Value operator()(Runtime&,Environment&,const List&) const;
};
template<> Value RuntimeObservationEntry<RuntimeObservation::GraphicsCapabilities>::operator()(Runtime&,Environment&,const List&) const;
template<> Value RuntimeObservationEntry<RuntimeObservation::StackTrace>::operator()(Runtime&,Environment&,const List&) const;
bool canonical_runtime_observation(const Environment&,RuntimeObservation);
struct WikiReadDataEntry { Value operator()(Runtime&,Environment&,const List&) const; };
bool canonical_wiki_input(const Environment&,std::string_view);

Value call_runtime_observation(Runtime&,Environment&,RuntimeObservation,const List&);
enum class ContextCall : unsigned { Gensym, Worker, HeapObjects, HeapScopes, Random };
struct GensymEntry { Value operator()(Runtime&,Environment&,const List&) const; };
struct WorkerIdEntry { Value operator()(Runtime&,Environment&,const List&) const; };
struct HeapObjectsEntry { Value operator()(Runtime&,Environment&,const List&) const; };
struct HeapScopesEntry { Value operator()(Runtime&,Environment&,const List&) const; };
struct RandomEntry { Value operator()(Runtime&,Environment&,const List&) const; };
struct ScopedRandomEntry {
    Value operator()(Runtime&,Environment&,const std::string&,std::int64_t,std::int64_t) const;
};
const char* context_call_name(ContextCall);
bool canonical_context_call(const Environment&,ContextCall);
Value native_context_observation(Runtime&,Environment&,ContextCall);
std::optional<std::pair<std::string,unsigned>> literal_named_native_initializer(std::string_view self,const Value& body);
bool managed_lexical_let_form(const Value&);
bool managed_lexical_write_form(const Value&);
inline void require_unshadowed_managed_syntax(const Environment& root,const char* name,const char* message) {
    for (auto scope=&root; scope; scope=scope->parent) {
        const auto found=scope->bindings.find(name);
        if (found==scope->bindings.end()) continue;
        const auto* fn=std::get_if<std::shared_ptr<Function>>(&found->second.data);
        if (fn && *fn && ((*fn)->macro || (*fn)->operative) && !(*fn)->symbol_macro)
            throw Error(message);
        break;
    }
}
inline void require_managed_let_syntax(const Environment& root) {
    require_unshadowed_managed_syntax(root,"let","compiled let requires unshadowed lexical syntax");
}
inline void require_managed_cond_syntax(const Environment& root) {
    require_unshadowed_managed_syntax(root,"cond","compiled cond requires unshadowed lexical syntax");
}
inline void require_managed_do_syntax(const Environment& root) {
    require_unshadowed_managed_syntax(root,"do","compiled do requires unshadowed lexical syntax");
}
enum class RuntimeMetadata : unsigned { CollectThen, ParallelLimit, ParallelStatsLength, PoolStatsLength };
struct CollectEntry { Value operator()(Runtime&,Environment&,const List&) const; };
struct ParallelLimitEntry {
    Value operator()(Runtime&,Environment&,const List&) const;
    static bool idle(const Runtime&);
};
struct ParallelStatsEntry { Value operator()(Runtime&,Environment&,const List&) const; };
struct PoolStatsEntry { Value operator()(Runtime&,Environment&,const List&) const; };
const char* runtime_metadata_name(RuntimeMetadata);
bool canonical_runtime_metadata(const Environment&,RuntimeMetadata);
Value run_runtime_metadata(Runtime&,Environment&,RuntimeMetadata,std::int64_t);
struct FunctionInfoEntry {
    Value operator()(Runtime&,Environment&,const List&) const;
};
struct GenericEntry {
    Value operator()(Runtime&,Environment&,const List&) const;
};
struct AddMethodEntry {
    Value operator()(Runtime&,Environment&,const List&) const;
};
bool canonical_generic_binding(const Environment&);
bool canonical_add_method_binding(const Environment&);
// Host primitives keep their original implementation and runtime guard.
// The name in this descriptor authenticates the binding captured before
// operand evaluation; it is not a second primitive implementation.
struct CheckedHostPrimitive {
    std::string_view name;
    Function::Native execute;
    Value operator()(Runtime& runtime,Environment& env,const List& args) const {
        return execute(runtime,env,args);
    }
};
#ifdef LAXIS_PORT_AOT
inline const Value& original_studio_run_tests_definition() {
    static const auto definition=read_one(R"LAXIS((defn run-tests-mode (mixed)
    (let ((files (filter (fn (p) (text-prefix? p (project-path "tests/"))) (project-files))))
        (let ((results (map (fn (p) (list p (host-test (list (list p (host-read p))) mixed))) files)))
            (set test-output (reduce (fn (acc r) (text+ acc (if (at (at r 1) 0) "PASS  " "FAIL  ") (at r 0) " (" (at (at r 1) 2) " ms)\n" (at (at r 1) 1) "\n")) results ""))
            (set status (text+ (length (filter (fn (r) (at (at r 1) 0)) results)) "/" (length results) " test files passed"))
            (set panel "Tests")))))LAXIS");
    return definition;
}
#endif
inline constexpr std::pair<std::string_view,unsigned> checked_host_operations[]{
    {"device-capabilities",0},{"device-call",1},{"device-call",2},{"device-call",3},{"device-call",4},{"device-call",6},{"device-call",7},
    {"tcp-connect",2},{"tcp-send",2},{"tcp-set-timeout",2},{"tcp-read-line",1},
    {"tcp-read-all",1},{"socket-close",1},{"udp-exchange",3},
    {"window",2},{"window-render",1},{"window-button",7},{"window-poll",1},
    {"window-wait",1},{"window-size",1},{"window-close",1},
    {"reload-functions",1},{"rollback-functions",1},
    {"register-dispatch-policy",2},{"register-slot-policy",3},{"net-request",4},
#ifdef LAXIS_PORT_AOT
    {"host-files",0},{"host-write",2},{"host-read",1},{"host-progress",1},{"host-test",1},{"host-test",2},{"host-clear-assembly",1},{"host-compile-forms",1},{"host-content-id",1},{"host-forms",1},{"host-write-assembly",3},{"host-layout-read",1},{"host-layout-document-read",1},{"host-symbols",1},{"host-text?",1},{"host-ide-source",0},{"host-staging?",0},
    {"host-debug-reset",0},{"host-debug-eval",1},{"host-debug-index",1},{"host-debug-watch",1},{"host-check-source",1},{"host-package-id?",1},{"host-run",2},{"host-run-mixed",1},{"host-take-wiki-request",0},
    {"host-path-parts",1},{"host-project-from-manifest",1},{"host-project-name?",1},{"host-set-project",1},
    {"host-relative",2},{"text-suffix?",2},{"file-name",1},{"host-version?",1},{"host-safe-path?",1},
#endif
    {"after-ms",2},{"every-ms",2},{"run-for-ms",1},
    {"on-event",2},{"off-event",1},{"emit-event",2},
};
// These are direct entries installed by Runtime, not callbacks or
// operations that run a user expression inside their implementation.
inline constexpr std::pair<std::string_view,unsigned> closed_core_operations[]{
    {"first",1},{"rest",1},{"consp",1},{"pair?",1},{"listp",1},{"null",1},{"nil?",1},
    {"bool?",1},{"i64?",1},{"f64?",1},{"text?",1},{"boolean?",1},{"integer?",1},
    {"float?",1},{"bigint?",1},{"bigint",1},{"class?",1},{"object?",1},{"function?",1},
    {"anchor",4},{"center",2},{"graphics-capabilities",0},{"range",1},{"range",2},
    {"reverse",1},{"append",2},{"unit?",1},{">=",2},{"<=",2},
};
inline bool closed_collection_primitive(std::string_view name) {
    constexpr std::string_view direct[]{
        "bit-and","bit-or","bit-xor","bit-not","type-of","value-size","real-pow","collection?",
        "text-line-index","text-line-index?","text-line-count","text-line-at",
        "dictionary","dictionary?","dictionary-get","dictionary-from-pairs","dictionary-contains?",
        "dictionary-size","dictionary-items","dictionary-set","dictionary-remove","set-size","sorted-set-size",
        "make-set","list->set","set->list","set-add","set-contains?","set-remove",
        "sorted-set","list->sorted-set","sorted-set->list","sorted-set-contains?","sorted-set-add",
        "sorted-set-remove","sorted-set-min","sorted-set-max","sorted-set-valid?",
        "sorted-dictionary","sorted-dictionary-get","sorted-dictionary-from-pairs",
        "sorted-dictionary-contains?","sorted-dictionary-set","sorted-dictionary-remove",
        "sorted-dictionary-items","sorted-dictionary-min","sorted-dictionary-max","sorted-dictionary-valid?",
        "make-vector","array-insert","array-remove","array-list","list->array-list","array-list->list",
        "array-list-ref","array-list-set!","array-list-add!","array-list-pop!","array-list-reserve!",
        "bounded-queue","bounded-queue-enqueue!","bounded-queue-dequeue!",
        "trie","trie-insert","trie-lookup","trie-prefix","graph","graph-add-vertex","graph-add-edge",
        "graph-neighbors","priority-queue","priority-queue-push","priority-queue-peek",
        "priority-queue-pop","priority-queue->list","checkpoint","checkpoint-arrive!","checkpoint-await",
        "semaphore","semaphore-acquire!","semaphore-release!","assert-equal","random","collect",
        "heap-objects","heap-scopes","clock-ms","advance-time-ms","cancel-timer",
        "raw-slot","raw-set-slot","class-of","object?","class?",
        "deque-ref","doubly-linked-list-ref","circular-list-ref",
        "vector-set","array-set","deque-set","doubly-linked-list-set","circular-list-set",
        "array-append","array-pop","deque-append","deque-appendleft","deque-pop","deque-popleft",
        "deque-rotate","queue-enqueue","queue-dequeue","stack-push","stack-pop",
        "doubly-linked-list-append","doubly-linked-list-prepend","doubly-linked-list-pop-back",
        "doubly-linked-list-pop-front","doubly-linked-list-insert","doubly-linked-list-remove",
        "doubly-linked-list-reverse","circular-list-append","circular-list-prepend",
        "circular-list-pop-back","circular-list-pop-front","circular-list-insert","circular-list-remove",
        "circular-list-rotate","deque-front","deque-back","doubly-linked-list-front","doubly-linked-list-back",
        "circular-list-front","circular-list-back","queue-peek","stack-peek","vector-length","set?",
        "sorted-dictionary?","sorted-dictionary-size","sorted-set?","priority-queue?","priority-queue-size",
        "array-list?","array-list-size","red-black-tree","red-black-tree?","red-black-tree-size",
        "red-black-tree-from-pairs","red-black-tree-get","red-black-tree-contains?","red-black-tree-set",
        "red-black-tree-remove","red-black-tree-items","red-black-tree-min","red-black-tree-max",
        "red-black-tree-valid?","canvas?","worker-id","keep-original","function-info","class-info",
        "parallel-stats","pool-stats","condition?","condition-type","ex-info","ex-data","ex-cause",
        "condition-trace","condition","ex-message","stack-trace","shared-lazy-array","window?","socket?","vector-length","print","generic",
        "class","class-info","parallel-limit","syntax?","syntax-location","syntax-map","syntax-contextual?",
        "rgb","canvas-size","clear","draw-pixel","pixel","draw-rect","draw-line","draw-circle",
        "draw-image","load-image","save-image","read-text-file","text-length","text-slice",
        "text-utf8-slice","text-valid-utf8?","text-codepoint-length","text-codepoint-ref",
        "text-codepoint-slice","text-grapheme-length","text-grapheme-slice","text->codepoints",
        "codepoints->text","text-find","text-contains?","text-prefix?"
    };
    if (std::find(std::begin(direct),std::end(direct),name)!=std::end(direct)) return true;
    constexpr std::string_view sequences[]{"vector","tuple","array","deque","queue","stack","doubly-linked-list","circular-list"};
    return std::any_of(std::begin(sequences),std::end(sequences),[&](auto kind) {
        if (name==kind) return true;
        constexpr std::string_view operations[]{"?","-size","->list"};
        for (auto op:operations)
            if (name.starts_with(kind) && name.substr(kind.size())==op) return true;
        constexpr std::string_view prefix="list->";
        return name.starts_with(prefix) && name.substr(prefix.size())==kind;
    });
}
inline constexpr std::string_view closed_bundle_members[]{
    "vector-empty?","tuple-empty?","array-empty?","deque-empty?","queue-empty?","stack-empty?",
    "doubly-linked-list-empty?","circular-list-empty?","set-empty?","sorted-set-empty?",
    "sorted-dictionary-empty?","priority-queue-empty?","red-black-tree-empty?",
    "dictionary-keys","dictionary-values","sorted-dictionary-keys","sorted-dictionary-values",
    "red-black-tree-keys","red-black-tree-values",
    "doubly-linked-list-reverse","circular-list-reverse",
    "set-union","set-intersection","set-difference","set-symmetric-difference","set-subset?","set-subset-step?"
};
inline bool checked_closed_bundle(std::string_view name) {
    return std::find(std::begin(closed_bundle_members),std::end(closed_bundle_members),name)!=
        std::end(closed_bundle_members);
}
// A scoped text join uses a byte-indexed operand table, not a C argument
// register per operand. Keep the extension bounded and text-specific.
inline constexpr unsigned scoped_text_operand_limit=32;
#ifdef LAXIS_PORT_AOT
inline const Value& original_assistant_diagnostics() {
    static const Value declaration=read_one(R"LAXIS((defn agent-diagnostic-summary (checkpoint)
    (text+ "LAXIS assistant diagnostics (content excluded)\n"
        "State: " agent-phase "\n"
        "Operation: " (if (text-prefix? agent-inflight "tool:") "tool" (if (text-prefix? agent-inflight "response:") "response" "none")) "\n"
        "Requests: " agent-task-requests "\n"
        "Tool calls: " agent-global-tools "\n"
        "Reported tokens: " agent-task-reported "\n"
        "Cached input tokens: " (if (= agent-task-cache-samples 0) "unknown" agent-task-cached) "\n"
        "Last reported context tokens: " agent-last-context "\n"
        "Checkpoint text length: " (text-length checkpoint) "\n"
        "Structured items: " (length agent-context-items) "\n"
        "Task pending: " (not (eq? agent-pending "")) "\n"
        "Uncertain operation: " (not (eq? agent-inflight "")) "\n"
        "Stalled retries: " agent-stall-retries "\n"
        "Repeated operation detected: " (not (eq? agent-progress-blocked "")) "\n"
        "Provider failure: " (not (eq? agent-provider-blocked "")) "\n")))LAXIS");
    return declaration;
}
inline constexpr unsigned assistant_diagnostic_text_operands=43;
inline bool checked_assistant_diagnostic_text(const Value& expression,std::size_t arity) {
    if (arity!=assistant_diagnostic_text_operands) return false;
    static const Value original=list(original_assistant_diagnostics())[3];
    return expression==original;
}
#endif
inline bool checked_wide_text_arity(std::string_view name, std::size_t arity) {
#ifdef LAXIS_PORT_AOT
    return name=="text+" && arity>8 && arity<=scoped_text_operand_limit;
#else
    return false;
#endif
}
inline bool checked_closed_core(std::string_view name,std::size_t arity) {
    return checked_wide_text_arity(name,arity) || (arity<=8 && closed_collection_primitive(name)) ||
        std::any_of(std::begin(closed_core_operations),std::end(closed_core_operations),
            [&](const auto& operation){ return operation.first==name && operation.second==arity; });
}
#ifdef LAXIS_PORT_AOT
inline bool checked_studio_ui_inspection(std::string_view name,std::size_t arity) {
    return (arity==3 && name=="host-meta-inspect") ||
        (arity==1 && (name=="host-expand-macros" || name=="host-debug-expand"));
}
#endif
inline bool checked_host_call(std::string_view name,std::size_t arity) {
    return std::any_of(std::begin(checked_host_operations),std::end(checked_host_operations),
        [&](const auto& operation){ return operation.first==name && operation.second==arity; });
}
inline bool canonical_checked_host(const Environment& env,std::string_view name) {
    const auto value=env.get(std::string(name));
    const auto* binding=std::get_if<std::shared_ptr<Function>>(&value.data);
    if (!binding || !*binding || (*binding)->replacement || !(*binding)->body.empty()) return false;
    const auto* operation=(*binding)->native.target<CheckedHostPrimitive>();
    return operation && operation->name==name;
}
enum class LiteralFunctionInspection : unsigned { IdentityKind, GenericPredicate };
bool canonical_function_inspection(const Environment&,LiteralFunctionInspection);
struct EvalEntry {
    Value operator()(Runtime&,Environment&,const List&) const;
};
bool canonical_eval(const Environment&);
enum class LocalEventCall : unsigned { On, Off, Emit };
struct EventOnEntry { Value operator()(Runtime&,Environment&,const List&) const; };
struct EventOffEntry { Value operator()(Runtime&,Environment&,const List&) const; };
struct EventEmitEntry {
    Value operator()(Runtime&,Environment&,const List&) const;
    static Value dispatch(Runtime&,Environment&,const std::string&,const Value&,bool);
};
struct NativeEventEntry {
    Value operator()(Runtime&,Environment&,const Symbol&,const Symbol&,const std::string&,
                     std::optional<std::int64_t>,std::int64_t) const;
    static void validate(const Runtime&,const std::string&);
    static Value invoke(Runtime&,Environment&,const std::shared_ptr<Function>&,const Value&,std::optional<std::int64_t>);
};
const char* local_event_name(LocalEventCall);
bool canonical_local_event(const Environment&,LocalEventCall);
enum class LocalTimerCall : unsigned { After, Every, Cancel, Advance };
enum class NativeTimerKind : unsigned { Once, Periodic, Cancelled };
template<bool Periodic> struct TimerScheduleEntry {
    Value operator()(Runtime&,Environment&,const List&) const;
};
struct TimerCancelEntry { Value operator()(Runtime&,Environment&,const List&) const; };
struct NativeTimerEntry {
    Value operator()(Runtime&,Environment&,NativeTimerKind,const Symbol&,const std::string&,const std::string&,
                     std::int64_t,std::int64_t,std::int64_t,std::int64_t) const;
    static void validate(Runtime&,std::int64_t);
    static void invoke(Runtime&,const std::shared_ptr<Function>&,std::int64_t,const std::string&,std::int64_t);
};
bool canonical_local_timer(const Environment&,LocalTimerCall);
const char* local_timer_name(LocalTimerCall);
inline constexpr const char* literal_lazy_builder_ir_tag="native-literal-lazy-builder-origin-ir-v1";
std::optional<Value> literal_lazy_builder_ir(const Value&,std::optional<std::string_view> source_override={});
bool is_literal_lazy_builder_ir(const Value&);
std::string literal_lazy_builder_ir_bytes(const Value&);
Value materialize_literal_lazy_builder_form(std::string_view);
inline constexpr const char* literal_phase_module_ir_tag="native-literal-phase-module-origin-ir-v1";
std::optional<Value> literal_phase_module_ir(const Value&,std::optional<std::string_view> source_override={});
bool is_literal_phase_module_ir(const Value&);
std::string literal_phase_module_ir_bytes(const Value&);
Value materialize_literal_phase_module_form(std::string_view);
inline constexpr const char* literal_defsymbol_ir_tag="native-defsymbol-origin-ir-v1";
std::optional<Value> literal_defsymbol_ir(const Value&,std::optional<std::string_view> source_override={});
bool is_literal_defsymbol_ir(const Value&);
std::string literal_defsymbol_ir_bytes(const Value&);
Value materialize_defsymbol_form(std::string_view);
inline constexpr const char* literal_compiler_macro_ir_tag="native-compiler-macro-origin-ir-v1";
std::optional<Value> literal_compiler_macro_ir(const Value&,std::optional<std::string_view> source_override={});
bool is_literal_compiler_macro_ir(const Value&);
std::string literal_compiler_macro_ir_bytes(const Value&);
Value materialize_compiler_macro_form(std::string_view);
inline constexpr const char* literal_setter_ir_tag="native-setter-origin-ir-v1";
std::optional<Value> literal_setter_ir(const Value&,std::optional<std::string_view> source_override={});
bool is_literal_setter_ir(const Value&);
std::string literal_setter_ir_bytes(const Value&);
Value materialize_setter_form(std::string_view);
inline constexpr const char* literal_operative_ir_tag="native-operative-origin-ir-v1";
std::optional<Value> literal_operative_ir(const Value&,std::optional<std::string_view> source_override={});
bool is_literal_operative_ir(const Value&);
std::string literal_operative_ir_bytes(const Value&);
Value materialize_operative_form(std::string_view);
inline constexpr const char* literal_reader_dispatch_ir_tag="native-reader-dispatch-origin-ir-v1";
std::optional<Value> literal_reader_dispatch_ir(const Value&,std::optional<std::string_view> source_override={});
bool is_literal_reader_dispatch_ir(const Value&);
std::string literal_reader_dispatch_ir_bytes(const Value&);
Value materialize_reader_dispatch_form(std::string_view);
inline constexpr const char* literal_handler_restart_ir_tag="native-handler-restart-origin-ir-v1";
std::optional<Value> literal_handler_restart_ir(const Value&,std::optional<std::string_view> source_override={});
bool is_literal_handler_restart_ir(const Value&);
std::string literal_handler_restart_ir_bytes(const Value&);
Value materialize_handler_restart_form(std::string_view);
inline constexpr const char* literal_syntax_quote_ir_tag="native-syntax-quote-origin-ir-v1";
std::optional<Value> literal_syntax_quote_ir(const Value&,std::optional<std::string_view> source_override={});
bool is_literal_syntax_quote_ir(const Value&);
std::string literal_syntax_quote_ir_bytes(const Value&);
Value materialize_literal_syntax_quote(std::string_view);
inline constexpr const char* literal_macroexpand_ir_tag="native-inert-macroexpand-origin-ir-v1";
struct MacroexpandAllEntry { Value operator()(Runtime&,Environment&,const List&) const; };
bool canonical_macroexpand_all(const Environment&);
std::optional<Value> literal_macroexpand_ir(const Value&,std::optional<std::string_view> source_override={});
bool is_literal_macroexpand_ir(const Value&);
std::string literal_macroexpand_ir_bytes(const Value&);
Value materialize_literal_macroexpand(std::string_view);
inline constexpr const char* literal_macro_inspect_ir_tag="native-macro-inspect-origin-ir-v1";
struct MacroPredicateEntry { Value operator()(Runtime&,Environment&,const List&) const; };
bool canonical_macro_predicate(const Environment&);
std::optional<Value> literal_macro_inspect_ir(const Value&,std::optional<std::string_view> source_override={});
bool is_literal_macro_inspect_ir(const Value&);
std::string literal_macro_inspect_ir_bytes(const Value&);
Value materialize_macro_inspect_form(std::string_view);
inline constexpr const char* literal_throw_catch_ir_tag="native-throw-catch-origin-ir-v1";
std::optional<Value> literal_throw_catch_ir(const Value&,std::optional<std::string_view> source_override={});
bool is_literal_throw_catch_ir(const Value&);
std::string literal_throw_catch_ir_bytes(const Value&);
Value materialize_throw_catch_form(std::string_view);
inline constexpr const char* literal_active_macro_ir_tag="native-active-macro-origin-ir-v1";
struct MacroexpandOnceEntry { Value operator()(Runtime&,Environment&,const List&) const; };
struct MacroexpandEntry { Value operator()(Runtime&,Environment&,const List&) const; };
bool canonical_active_macroexpand(const Environment&,bool once);
std::optional<Value> literal_active_macro_ir(const Value&,std::optional<std::string_view> source_override={});
bool is_literal_active_macro_ir(const Value&);
std::string literal_active_macro_ir_bytes(const Value&);
Value materialize_active_macro_form(std::string_view);
inline constexpr const char* literal_raw_macro_ir_tag="native-raw-macro-origin-ir-v1";
struct MacroFunctionEntry { Value operator()(Runtime&,Environment&,const List&) const; };
struct MacroTransformEntry { Value operator()(Runtime&,Environment&,const List&) const; };
bool canonical_raw_macro(const Environment&,bool named);
std::optional<Value> literal_raw_macro_ir(const Value&,std::optional<std::string_view> source_override={});
bool is_literal_raw_macro_ir(const Value&);
std::string literal_raw_macro_ir_bytes(const Value&);
Value materialize_raw_macro_form(std::string_view);
inline constexpr const char* literal_macro_add_ir_tag="native-macro-add-origin-ir-v1";
std::optional<Value> literal_macro_add_ir(const Value&,std::optional<std::string_view> source_override={});
bool is_literal_macro_add_ir(const Value&);
std::string literal_macro_add_ir_bytes(const Value&);
Value materialize_macro_add_form(std::string_view);
inline constexpr const char* literal_variadic_macro_ir_tag="native-variadic-macro-origin-ir-v1";
struct VariadicMacroPayload { std::string bytes; bool as_list; };
inline constexpr unsigned variadic_scalar_result_slot=~0u;
std::optional<Value> literal_variadic_macro_ir(const Value&,std::optional<std::string_view> source_override={});
bool is_literal_variadic_macro_ir(const Value&);
VariadicMacroPayload literal_variadic_macro_payload(const Value&);
Value materialize_variadic_macro_form(std::string_view);
inline constexpr const char* literal_restart_inspect_ir_tag="native-restart-inspect-origin-ir-v1";
std::optional<Value> literal_restart_inspect_ir(const Value&,std::optional<std::string_view> source_override={});
bool is_literal_restart_inspect_ir(const Value&);
std::string literal_restart_inspect_ir_bytes(const Value&);
Value materialize_restart_inspect_form(std::string_view);
inline constexpr const char* literal_restart_transfer_ir_tag="native-restart-transfer-origin-ir-v1";
std::optional<Value> literal_restart_transfer_ir(const Value&,std::optional<std::string_view> source_override={});
bool is_literal_restart_transfer_ir(const Value&);
std::string literal_restart_transfer_ir_bytes(const Value&);
Value materialize_restart_transfer_form(std::string_view);
struct VerifiedImportSite {
    unsigned slot;
    std::string name;
    unsigned arity;
    Value source;
};
enum class CapturedCallShape { ReverseBinary, ComposeUnary, CurryBinary, CurryLiveAdd, UncurryBinary };
struct CapturedCallFactorySource {
    Value lambda;
    std::array<std::string,2> bindings;
    CapturedCallShape shape;
    unsigned capture_count() const {
        return shape==CapturedCallShape::CurryLiveAdd ? 0 : shape==CapturedCallShape::ComposeUnary ? 2 : 1;
    }
    bool curry() const { return shape==CapturedCallShape::CurryBinary || shape==CapturedCallShape::CurryLiveAdd; }
    unsigned callback_arity() const { return shape==CapturedCallShape::ReverseBinary || shape==CapturedCallShape::UncurryBinary ? 2 : 1; }
};
std::optional<CapturedCallFactorySource> literal_named_captured_call_factory(const Value& signature,const Value& source);
bool literal_owned_native_predicate(const Value&);
std::optional<Value> literal_owned_predicate_quote(const Value&);
bool closed_literal_quote_call(const Value&);
std::vector<VerifiedImportSite> literal_named_native_import_tree(
    std::string_view self,const Value& signature,const Value& body);
std::optional<std::pair<std::string,unsigned>> literal_named_native_arguments(std::string_view self,const Value& body);
std::optional<Value> literal_named_local_predicate_tail(
    std::string_view self,const Value& signature,const Value& body);
std::optional<std::string> literal_named_native_terminal(std::string_view self,const Value& body);
struct SignalEntry {
    Value operator()(Runtime&,Environment&,const List&) const;
    static Value warning_then(Runtime&,Environment&,const Value&,std::int64_t);
};
bool canonical_signal(const Environment&);
std::optional<Value> literal_named_nested_class_constructor(
    std::string_view self,std::string_view parameter,const Value& body);
bool literal_named_live_class_constructor(std::string_view parameter,const Value& body);
// Two protected machine sections share the same activation-local slot.
enum SharedFinallySlot : unsigned { FinallyLocal, FinallyAction, FinallyCleanup, FinallyResult,
                                     FinallyIgnored, FinallySlots };
enum SharedRawFinallySlot : unsigned { FinallyRawKey=FinallySlots, FinallyRawMatch, FinallyRawReplacement,
                                        FinallyRawRead, FinallyRawEqual, FinallyRawWrite, FinallyRawSlots };
struct SharedRawFinally {
    Value branch, equality, read, write;
    Value key, match, replacement;
};
std::optional<SharedRawFinally> shared_raw_finally(const Value& form,const Value& local);
bool literal_shared_callback_finally(const Value& signature,const Value& body);
enum SemaphoreScopeSlot : unsigned { SemaphoreInput, SemaphoreTimeout, SemaphoreAction, SemaphoreResult, SemaphoreSlots };
bool guarded_semaphore_region(const Value& signature,const Value& body);
bool literal_owned_nullary_action(const Value& source);
bool bundled_force_expression(const Value& source);
struct StandardExpressionCall {
    Value expression;
    Value operand;
    bool text_predicate=false;
};
std::optional<StandardExpressionCall> bundled_wiki_call(const Value& source);
struct WikiTextEntry {
    Value operator()(Runtime&,Environment&,const List&) const;
};
struct WikiWindowEntry {
    Function::Native open;
#ifdef LAXIS_PORT_AOT
    Function::Native open_resolved;
#endif
    Value operator()(Runtime&,Environment&,const List&) const;
};
std::optional<std::int64_t> literal_scoped_semaphore_capacity(const Value& source);
bool literal_scoped_callback_finally(const Value& signature,const Value& body);
bool literal_named_live_class_test(std::string_view parameter,const Value& body);
bool literal_type_of_form(const Value&);
std::optional<Primitive> literal_quoted_tail(const Value& body);
bool literal_named_raw_slot_form(const Value&);
std::optional<Value> literal_named_raw_thunk_call(const Value&,std::string_view parameter);
bool literal_named_raw_set_slot_form(const Value&);
bool literal_named_at_form(const Value& body);
bool literal_named_local_nullary_body(const Value&,std::string_view local);
bool literal_named_force_slot(std::string_view parameter, const Value& body);
bool literal_named_lexical_car(std::string_view parameter, const Value& body);
bool literal_named_map_dynamic(const List& parameters, const Value& body);
bool literal_named_map_car(std::string_view parameter, const Value& body);
bool literal_named_map_list_pair(const Value& body);
bool canonical_map_list_pair(const Environment&);
Value map_list_pair(const Value&,const Value&);
bool literal_named_self_tail(std::string_view name, const Value& body);
bool literal_named_two_site_tail(std::string_view name,const Value& body);
std::vector<VerifiedImportSite> literal_named_lazy_take_imports(const Value& signature,std::string_view self,const Value& body);
bool literal_named_nested_tail(const Value& signature,std::string_view self,const Value& body);
bool literal_named_lexical_tail(std::string_view name,const Value& body);
bool literal_named_single_lexical_tail(std::string_view name,const Value& body);
std::vector<VerifiedImportSite> private_lexical_tail_sites(const Value& signature,std::string_view name,const Value& body);
bool bindings_match(const Environment& definition_environment, unsigned dependencies);
}

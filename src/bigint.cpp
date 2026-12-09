#include "lisp.hpp"
#include <boost/multiprecision/cpp_int.hpp>
#include <array>
#include <mutex>
#include <random>
#include <limits>
#include <cmath>

namespace lisp {
using boost::multiprecision::cpp_int;
struct BigNumber { cpp_int number; };
namespace {
BigInt box(cpp_int value) { return {std::make_shared<const BigNumber>(BigNumber{std::move(value)})}; }
cpp_int number(const Value& value) {
    if (auto p = std::get_if<BigInt>(&value.data)) return p->storage->number;
    return integer(value);
}
}
namespace {
// Workers share the stream, not copies of an engine in their runtime snapshots.
class RandomStream {
    static std::mt19937_64 seeded() {
        std::random_device entropy;
        std::array<std::uint32_t, 8> seed;
        for (auto& word : seed) word = entropy();
        std::seed_seq sequence(seed.begin(), seed.end());
        return std::mt19937_64(sequence);
    }
    std::mutex mutex_;
    std::mt19937_64 engine_ = seeded();
public:
    using result_type = std::mt19937_64::result_type;
    static constexpr result_type min() { return std::mt19937_64::min(); }
    static constexpr result_type max() { return std::mt19937_64::max(); }
    result_type operator()() {
        std::lock_guard lock(mutex_);
        return engine_();
    }
};
RandomStream& random_stream() {
    static RandomStream stream;
    return stream;
}
[[noreturn]] void invalid_random_limit() {
    throw TypedError(":type-error", "random requires a positive integer or finite positive float limit");
}
BigInt random_big_below(const cpp_int& limit) {
    if (limit == 1) return box(0);
    cpp_int highest = limit - 1;
    const auto bits = static_cast<std::size_t>(boost::multiprecision::msb(highest)) + 1;
    std::vector<std::uint64_t> words((bits - 1) / 64 + 1);
    auto& stream = random_stream();
    cpp_int draw;
    do {
        for (auto& word : words) word = stream();
        if (const auto tail_bits = bits % 64) words.back() &= (std::uint64_t{1} << tail_bits) - 1;
        boost::multiprecision::import_bits(draw, words.begin(), words.end(), 64, false);
    } while (draw >= limit);
    return box(std::move(draw));
}
}
Value random_below(const Value& limit) {
    if (const auto* bound = std::get_if<std::int64_t>(&limit.data)) {
        if (*bound <= 0) invalid_random_limit();
        if (*bound == 1) return std::int64_t{0};
        return std::uniform_int_distribution<std::int64_t>(0, *bound - 1)(random_stream());
    }
    if (const auto* bound = std::get_if<double>(&limit.data)) {
        if (!std::isfinite(*bound) || *bound <= 0) invalid_random_limit();
        const auto fraction = static_cast<double>(random_stream()() >> 11) * 0x1.0p-53;
        const auto draw = fraction * *bound;
        // Floating-point rounding can reach the limit for tiny bounds.
        return draw < *bound ? draw : std::nextafter(*bound, 0.0);
    }
    if (const auto* bound = std::get_if<BigInt>(&limit.data)) {
        if (bound->storage->number <= 0) invalid_random_limit();
        return random_big_below(bound->storage->number);
    }
    invalid_random_limit();
}
BigInt parse_big(const std::string& text) {
    if (text.empty()) throw Error("invalid big integer");
    std::size_t i = text[0] == '-' || text[0] == '+' ? 1 : 0;
    if (i == text.size()) throw Error("invalid big integer");
    cpp_int value = 0;
    for (; i < text.size(); ++i) {
        if (text[i] < '0' || text[i] > '9') throw Error("invalid big integer");
        value *= 10;
        value += text[i] - '0';
    }
    if (text[0] == '-') value = -value;
    return box(std::move(value));
}
BigInt to_bigint(const Value& value) {
    if (const auto* text = std::get_if<Text>(&value.data)) return parse_big(*text->storage);
    if (const auto* big = std::get_if<BigInt>(&value.data)) return *big;
    return box(integer(value));
}

std::string repr_big(const BigInt& value) { return value.storage->number.str() + "n"; }
bool BigInt::operator==(const BigInt& other) const { return storage->number == other.storage->number; }
bool numeric(const Value& v) { return std::holds_alternative<std::int64_t>(v.data) || std::holds_alternative<BigInt>(v.data) || std::holds_alternative<double>(v.data); }
namespace {
long double real(const Value& value) {
    if (auto p = std::get_if<double>(&value.data)) return *p;
    if (auto p = std::get_if<std::int64_t>(&value.data)) return *p;
    throw Error("mixing bigint and float requires explicit conversion");
}
}
bool numeric_equal(const Value& a, const Value& b) {
    if (numeric(a) && numeric(b) && (std::holds_alternative<double>(a.data) || std::holds_alternative<double>(b.data))) return real(a) == real(b);
    return (std::holds_alternative<BigInt>(a.data) || std::holds_alternative<BigInt>(b.data)) && numeric(a) && numeric(b) ? number(a) == number(b) : a == b; }
namespace {
bool numeric_inclusive_order(const Value& a,const Value& b,bool descending) {
    const auto compare=[descending](const auto& x,const auto& y) {
        return descending ? x>=y : x<=y;
    };
    if (std::holds_alternative<double>(a.data) || std::holds_alternative<double>(b.data)) {
        const auto x=real(a),y=real(b);
        return compare(x,y);
    }
    if (!std::holds_alternative<BigInt>(a.data) && !std::holds_alternative<BigInt>(b.data)) {
        const auto x=integer(a),y=integer(b);
        return compare(x,y);
    }
    const auto x=number(a),y=number(b);
    return compare(x,y);
}
}
bool numeric_greater_equal(const Value& a,const Value& b) { return numeric_inclusive_order(a,b,true); }
bool numeric_less_equal(const Value& a,const Value& b) { return numeric_inclusive_order(a,b,false); }
Value numeric_binary(char op, const Value& a, const Value& b) {
    if (std::holds_alternative<double>(a.data) || std::holds_alternative<double>(b.data)) {
        auto x = real(a), y = real(b); double result;
        switch (op) {
            case '+': result = static_cast<double>(x+y); break;
            case '-': result = static_cast<double>(x-y); break;
            case '*': result = static_cast<double>(x*y); break;
            case '/': if (y == 0) throw TypedError(":division-by-zero", "division by zero"); result = static_cast<double>(x/y); break;
            case '%': if (y == 0) throw TypedError(":division-by-zero", "division by zero"); result = static_cast<double>(std::fmod(x,y)); break;
            case '<': return x<y;
            case '>': return x>y;
            default: throw Error("unknown numeric operation");
        }
        if (!std::isfinite(result)) throw TypedError(":arithmetic-error", "floating result out of range");
        return result;
    }
    if (!std::holds_alternative<BigInt>(a.data) && !std::holds_alternative<BigInt>(b.data)) {
        auto x = integer(a), y = integer(b);
        switch (op) {
            case '+': return add(x,y);
            case '-': return sub(x,y);
            case '*': return mul(x,y);
            case '<': return x < y;
            case '>': return x > y;
            case '/': case '%':
                if (!y) throw TypedError(":division-by-zero", "division by zero");
                if (x == std::numeric_limits<std::int64_t>::min() && y == -1) return op == '/' ? x : std::int64_t(0);
                return op == '/' ? x/y : x%y;
        }
    }
    auto x = number(a), y = number(b);
    switch (op) {
        case '+': return box(x+y);
        case '-': return box(x-y);
        case '*': return box(x*y);
        case '<': return x<y;
        case '>': return x>y;
        case '/': if (!y) throw TypedError(":division-by-zero", "division by zero"); return box(x/y);
        case '%': if (!y) throw TypedError(":division-by-zero", "division by zero"); return box(x%y);
    }
    throw Error("unknown numeric operation");
}
}

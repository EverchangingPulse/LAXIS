#include "lisp.hpp"
#include <boost/multiprecision/cpp_int.hpp>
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

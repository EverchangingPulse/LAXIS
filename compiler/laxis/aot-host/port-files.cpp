#include "port-files.hpp"
#include "laxis-port-compiler.hpp"
#include <sstream>

namespace laxis::aot {
namespace {
using namespace lisp;
constexpr std::string_view magic="LAXAOT1\n";
constexpr std::size_t limit=1024*1024;

void append_number(std::string& out,std::size_t value) {
    if (value>limit || out.size()>limit-4) throw Error("oversized AOT image");
    for (unsigned shift=0;shift<32;shift+=8) out.push_back(static_cast<char>((value>>shift)&255));
}
void append_field(std::string& out,std::string_view field) {
    append_number(out,field.size());
    if (field.size()>limit-out.size()) throw Error("oversized AOT field");
    out.append(field);
}
const std::string& field_text(const Value& v) {
    const auto text=std::get_if<Text>(&v.data);
    if (!text) throw Error("expected AOT text field");
    return *text->storage;
}
std::string encode(const Value& image) {
    std::string out(magic);
    const auto units=list(image);
    append_number(out,units.size());
    for (const auto& unit:units) {
        const auto record=list(unit);
        if (record.size()!=2) throw Error("invalid AOT unit");
        append_field(out,field_text(record[0]));
        const auto actions=list(record[1]);
        append_number(out,actions.size());
        for (const auto& action:actions) {
            const auto fields=list(action);
            if (fields.size()!=2) throw Error("invalid AOT action");
            if (fields[0]==Value(Symbol{"load"})) {
                append_number(out,0);
                append_field(out,field_text(fields[1]));
            } else {
                if (fields[0]!=Value(Symbol{"artifact"})) throw Error("unknown AOT action");
                append_number(out,1);
                std::string payload;
                for (const auto& v:list(fields[1])) {
                    const auto n=integer(v);
                    if (n<0 || n>255 || payload.size()>=limit) throw Error("invalid AOT byte");
                    payload.push_back(static_cast<char>(n));
                }
                append_field(out,payload);
            }
        }
    }
    return out;
}
struct Cursor {
    std::string_view bytes;
    std::size_t number(std::size_t maximum) {
        if (bytes.size()<4) throw Error("truncated AOT count");
        std::uint32_t n=0;
        for (unsigned i=0;i<4;++i) n|=std::uint32_t(static_cast<unsigned char>(bytes[i]))<<(8*i);
        bytes.remove_prefix(4);
        if (n>maximum) throw Error("invalid AOT count");
        return n;
    }
    std::string_view field() {
        const auto n=number(limit);
        if (n>bytes.size()) throw Error("truncated AOT field");
        const auto value=bytes.substr(0,n);
        bytes.remove_prefix(n);
        return value;
    }
};
Value decode(std::string_view bytes) {
    if (bytes.size()>limit || !bytes.starts_with(magic)) throw Error("expected a saved AOT module set");
    Cursor cursor{bytes.substr(magic.size())};
    List units;
    const auto count=cursor.number(128);
    for (std::size_t i=0;i<count;++i) {
        std::string name(cursor.field());
        List actions;
        const auto size=cursor.number(128);
        for (std::size_t j=0;j<size;++j) {
            const auto tag=cursor.number(1);
            const auto field=cursor.field();
            if (!tag) actions.emplace_back(List{Symbol{"load"},std::string(field)});
            else {
                List octets;
                octets.reserve(field.size());
                for (unsigned char b:field) octets.emplace_back(static_cast<std::int64_t>(b));
                actions.emplace_back(List{Symbol{"artifact"},Value(std::move(octets))});
            }
        }
        units.emplace_back(List{std::move(name),Value(std::move(actions))});
    }
    if (!cursor.bytes.empty()) throw Error("unexpected trailing AOT bytes");
    return Value(std::move(units));
}
}
std::string compile_file(const std::string& entry,lisp::HostLoadSource source,const ResolveSource& resolve) {
    auto catalog=collect_sources(entry,std::move(source),resolve);
    // A runtime without streams is worker-isolated and disallows native calls.
    // The verified bootstrap gets private streams, not the caller’s console.
    std::istringstream compiler_input;
    std::ostringstream compiler_output;
    lisp::Runtime compiler(compiler_input,compiler_output);
    std::vector<std::string_view> units;
    units.reserve(laxis_port_compiled_units.size());
    for (const auto& unit:laxis_port_compiled_units) units.push_back(unit.bytes);
    install_native_bootstrap(compiler,units);
    const auto image=emit(compiler,entry,catalog);
    PreparedSet::authenticate(compiler,entry,catalog,image);
    return encode(image);
}
lisp::Value load_file(lisp::Runtime& target,const std::string& entry,lisp::HostLoadSource source,
                      const ResolveSource& resolve,std::string_view bytes) {
    auto catalog=collect_sources(entry,std::move(source),resolve);
    return PreparedSet::authenticate(target,entry,catalog,decode(bytes)).activate(target);
}
}

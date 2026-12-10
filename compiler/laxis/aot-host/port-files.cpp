#include "port-files.hpp"
#include "laxis-port-compiler.hpp"
#include <algorithm>
#include <exception>
#include <sstream>
#include <utility>

namespace laxis::aot {
namespace {
using namespace lisp;
constexpr std::string_view magic="LAXAOT1\n", compact_magic="LAXAOT2\n";
constexpr std::size_t field_limit=1024*1024;
constexpr std::size_t legacy_image_limit=field_limit;
// v2 has a bounded aggregate budget; neither fields nor unit counts grow.
constexpr std::size_t unit_limit=128;
constexpr std::size_t legacy_action_limit=128;
constexpr std::size_t extended_action_limit=2048;

void append_number(std::string& out,std::size_t value) {
    if (value>field_limit || out.size()>saved_image_size_limit-4) throw Error("oversized AOT image");
    for (unsigned shift=0;shift<32;shift+=8) out.push_back(static_cast<char>((value>>shift)&255));
}
void append_field(std::string& out,std::string_view field) {
    if (field.size()>field_limit) throw Error("oversized AOT field");
    append_number(out,field.size());
    if (field.size()>saved_image_size_limit-out.size()) throw Error("oversized compact AOT image");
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
    if (units.size()>unit_limit) throw Error("too many AOT units");
    append_number(out,units.size());
    for (const auto& unit:units) {
        const auto record=list(unit);
        if (record.size()!=2) throw Error("invalid AOT unit");
        append_field(out,field_text(record[0]));
        const auto actions=list(record[1]);
        if (actions.size()>extended_action_limit) throw Error("AOT unit exceeds the action limit");
        append_number(out,actions.size());
        bool has_compact=false;
        for (const auto& action:actions) {
            const auto fields=list(action);
            if (fields.size()!=2) throw Error("invalid AOT action");
            if (fields[0]==Value(Symbol{"load"})) {
                append_number(out,0);
                append_field(out,field_text(fields[1]));
            } else if (fields[0]==Value(Symbol{"binding-reference"})) {
                append_number(out,2);
                append_field(out,field_text(fields[1]));
            } else {
                const bool seed=fields[0]==Value(Symbol{"compact-seed"});
                const bool declaration=fields[0]==Value(Symbol{"compact-declaration"});
                const bool compact_peer=fields[0]==Value(Symbol{"compact-peer-declaration"});
                const bool peer=fields[0]==Value(Symbol{"peer-artifact"});
                const bool compact=seed || declaration || compact_peer || fields[0]==Value(Symbol{"compact-artifact"});
                if (!(compact || peer) && fields[0]!=Value(Symbol{"artifact"})) throw Error("unknown AOT action");
                std::string payload;
                Value octets;
                if (compact) {
                    const auto parts=list(fields[1]);
                    if (parts.size()!=(seed ? 6u : 5u)) throw Error("invalid compact AOT action");
                    has_compact=true;
                    out.replace(0,magic.size(),compact_magic);
                    append_number(out,compact_peer ? 7 : (declaration ? 5 : (seed ? 4 : 3)));
                    for (std::size_t n=0;n<4;++n) append_number(payload,integer(parts[n]));
                    if (seed) append_field(payload,field_text(parts[4]));
                    octets=parts[seed ? 5 : 4];
                } else {
                    if (peer) out.replace(0,magic.size(),compact_magic);
                    append_number(out,peer ? 6 : 1);
                    octets=fields[1];
                }
                if (payload.size()>field_limit) throw Error("oversized AOT field");
                const auto bytes=detail::artifact_octets(octets,field_limit-payload.size());
                if (!bytes.empty())
                    payload.append(reinterpret_cast<const char*>(bytes.data()),bytes.size());
                append_field(out,payload);
            }
        }
        if (actions.size()>legacy_action_limit && !has_compact)
            throw Error("extended AOT unit requires compact transport");
    }
    if (out.starts_with(magic) && out.size()>legacy_image_limit)
        throw Error("oversized legacy AOT image");
    return out;
}
#ifndef LAXIS_COMPILED_AOT_ENVELOPE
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
        const auto n=number(field_limit);
        if (n>bytes.size()) throw Error("truncated AOT field");
        const auto value=bytes.substr(0,n);
        bytes.remove_prefix(n);
        return value;
    }
};
#endif
Value decode_action(std::size_t tag, std::string_view field, List metadata) {
    if (!tag) return Value(List{Symbol{"load"},std::string(field)});
    else if (tag==2) return Value(List{Symbol{"binding-reference"},std::string(field)});
    else {
        List octets;
        const bool compact=tag>=3 && tag!=6;
        octets.reserve(field.size());
        for (unsigned char b:field) octets.emplace_back(static_cast<std::int64_t>(b));
        if (compact) {
            metadata.emplace_back(std::move(octets));
            return Value(List{Symbol{tag==7 ? "compact-peer-declaration" :
                (tag==5 ? "compact-declaration" : (tag==4 ? "compact-seed" : "compact-artifact"))},std::move(metadata)});
        } else return Value(List{Symbol{tag==6 ? "peer-artifact" : "artifact"},std::move(octets)});
    }
}

#ifdef LAXIS_COMPILED_AOT_ENVELOPE
struct EnvelopeProjection {
    std::string_view bytes;
    List units;
    List actions;
    List metadata;
    std::string unit;
    bool started=false;
    void finish_unit() {
        if (started) units.emplace_back(List{std::move(unit), Value(std::exchange(actions,{}))});
    }
    std::exception_ptr failure;
};
extern "C" int64_t laxis_reader_aot_envelope_project(const char*,int64_t,EnvelopeProjection*);
extern "C" __attribute__((visibility("hidden"))) int64_t laxis_aot_emit_span(
        EnvelopeProjection* out,int64_t tag,int64_t first,int64_t end) noexcept {
    try {
        if (tag==-2) out->metadata.emplace_back(first);
        else {
            const auto field=out->bytes.substr(first,end-first);
            if (tag==-1) {
                out->finish_unit();
                out->unit=field;
                out->started=true;
            } else if (tag==-3) out->metadata.emplace_back(std::string(field));
            else out->actions.emplace_back(decode_action(tag,field,std::exchange(out->metadata,{})));
        }
        return 0;
    } catch (...) {
        out->failure=std::current_exception();
        return -1;
    }
}
Value decode(std::string_view bytes) {
    EnvelopeProjection projection{bytes,{},{},{},{},false,{}};
    const auto status=laxis_reader_aot_envelope_project(bytes.data(),bytes.size(),&projection);
    if (projection.failure) std::rethrow_exception(projection.failure);
    if (status==-1) throw Error("expected a saved AOT module set");
    if (status==-2) throw Error("invalid AOT unit frame");
    if (status==-3) throw Error("invalid AOT action frame");
    if (status==-4) throw Error("unexpected trailing AOT bytes");
    if (status==-6) throw Error("invalid compact AOT payload");
    if (status!=0) throw Error("could not project the AOT envelope");
    projection.finish_unit();
    return Value(std::move(projection.units));
}
#else
Value decode(std::string_view bytes) {
    const bool version2=bytes.starts_with(compact_magic);
    if (bytes.size()>(version2 ? saved_image_size_limit : legacy_image_limit) ||
        (!version2 && !bytes.starts_with(magic)))
        throw Error("expected a saved AOT module set");
    Cursor cursor{bytes.substr(magic.size())};
    List units;
    const auto count=cursor.number(unit_limit);
    for (std::size_t i=0;i<count;++i) {
        std::string name(cursor.field());
        List actions;
        const auto size=cursor.number(version2 ? extended_action_limit : legacy_action_limit);
        for (std::size_t j=0;j<size;++j) {
            const auto tag=cursor.number(version2 ? 7 : 2);
            const auto field=cursor.field();
            Cursor artifact{field};
            List metadata;
            if (tag>=3 && tag!=6)
                for (unsigned k=0;k<4;++k) metadata.emplace_back(std::int64_t(artifact.number(field_limit)));
            if (tag==4) metadata.emplace_back(std::string(artifact.field()));
            actions.emplace_back(decode_action(tag,artifact.bytes,std::move(metadata)));
        }
        units.emplace_back(List{std::move(name),Value(std::move(actions))});
    }
    if (!cursor.bytes.empty()) throw Error("unexpected trailing AOT bytes");
    return Value(std::move(units));
}
#endif
}
namespace {
struct BootstrapCompiler {
    std::istringstream input;
    std::ostringstream output;
    lisp::Runtime runtime{input,output};
    BootstrapCompiler() {
        // Private streams and verified native bootstrap only, with no Studio
        // host bindings, caller lexical environment, or source evaluation.
        std::vector<std::string_view> units;
        units.reserve(laxis_port_compiled_units.size());
        for (const auto& unit:laxis_port_compiled_units) units.push_back(unit.bytes);
        install_native_bootstrap(runtime,units);
    }
};
bool plain_studio_stage_data(const lisp::Value& input) {
    std::size_t visited=0;
    const auto visit=[&](auto&& self,const lisp::Value& value,unsigned depth) -> bool {
        if (++visited>128 || depth>16) return false;
        if (const auto* symbol=std::get_if<lisp::Symbol>(&value.data)) return !symbol->lexical_context;
        if (const auto* pair=std::get_if<lisp::Pair>(&value.data))
            return *pair && self(self,(*pair)->head,depth+1) && self(self,(*pair)->tail,depth+1);
        return std::holds_alternative<lisp::Nil>(value.data) || std::holds_alternative<std::int64_t>(value.data) ||
            std::holds_alternative<bool>(value.data);
    };
    return visit(visit,input,0);
}
}

struct detail::StudioPreviewPolicy::Compiler {
    std::istringstream input;
    std::ostringstream output;
    lisp::Runtime runtime{input,output};
    Compiler() {
        // Load only the policy and its two audited dependency units. Empty
        // or missing native units terminate preview rather than interpreting.
        std::vector<std::string_view> units;
        for (const auto& unit:laxis_port_compiled_units)
            if (unit.origin.ends_with("/arm64-studio-preview-policy.lxs") ||
                unit.origin.ends_with("/arm64-control-name-member?.lxs") ||
                unit.origin.ends_with("/arm64-closed-phase.lxs"))
                units.push_back(unit.bytes);
        install_studio_preview_policy(runtime,units);
    }
};
detail::StudioPreviewPolicy::StudioPreviewPolicy()=default;
detail::StudioPreviewPolicy::~StudioPreviewPolicy()=default;

lisp::Value detail::StudioPreviewPolicy::decide(StudioPreviewQuery query,const lisp::Value& data) {
    static const std::array<lisp::Value,4> names{
        lisp::Symbol{":template"},lisp::Symbol{":definition"},lisp::Symbol{":call"},lisp::Symbol{":lexical"}};
    if (!compiler_) compiler_=std::make_unique<Compiler>();
    return invoke_studio_preview_policy(compiler_->runtime,names.at(static_cast<unsigned>(query)),data);
}

lisp::Value compiler_ir_value(bool emit_assembly,const lisp::Value& operand) {
    if (!plain_studio_stage_data(operand))
        throw lisp::Error("Unsupported independent native IR input");
    // Run only the authenticated LAXIS compiler entries. The requesting
    // evaluator's bindings and the legacy compiler never supply a fallback.
    std::istringstream input;
    std::ostringstream output;
    lisp::Runtime compiler(input,output);
    // Include the complete verified lexical closure of the selected units.
    static constexpr std::string_view modules[]{
        "arm64-append-octets!.lxs", "arm64-append-text!.lxs",
        "arm64-argument!.lxs", "arm64-bits.lxs",
        "arm64-closed-phase.lxs", "arm64-codepoint-octets.lxs",
        "arm64-control-global-name?.lxs", "arm64-control-name-member?.lxs",
        "arm64-control-syntax-name?.lxs", "arm64-finish-data!.lxs",
        "arm64-independent-ir-assembly.lxs", "arm64-independent-ir-program.lxs",
        "arm64-instructions!.lxs", "arm64-lane.lxs",
        "arm64-managed-code.lxs", "arm64-record-site!.lxs",
        "arm64-relative.lxs", "arm64-require.lxs",
        "arm64-resolve-sites!.lxs", "arm64-step!.lxs",
        "arm64-thunk!.lxs", "arm64-u32.lxs",
        "arm64-word!.lxs"};
    std::vector<std::string_view> units;
    for (const auto& unit:laxis_port_compiled_units)
        for (auto name:modules)
            if (unit.origin.ends_with(name)) units.push_back(unit.bytes);
    detail::install_independent_ir_compiler(compiler,units);
    return detail::invoke_studio_stage_entry(compiler,emit_assembly,operand);
}

struct detail::StudioStageScope::Compiler {
    BootstrapCompiler bootstrap;
    std::optional<lisp::Value> ir;
};
thread_local detail::StudioStageScope* detail::StudioStageScope::active_=nullptr;
detail::StudioStageScope::StudioStageScope(lisp::Runtime& caller)
    : caller_(caller),previous_(active_) { active_=this; }
detail::StudioStageScope::~StudioStageScope() { active_=previous_; }

lisp::Value detail::StudioStageScope::call(lisp::Runtime& caller,bool emit_assembly,const lisp::Value& operand) {
    if (!active_ || &active_->caller_!=&caller)
        throw lisp::Error("live Studio compiler requires its authenticated invocation");
    auto& compiler=active_->compiler_;
    if (!emit_assembly) {
        if (!plain_studio_stage_data(operand))
            throw lisp::Error("Unsupported independent native IR source");
        if (compiler) throw lisp::Error("live Studio IR can only be constructed once");
        compiler=std::make_unique<Compiler>();
        compiler->ir=invoke_studio_stage_entry(compiler->bootstrap.runtime,false,operand);
        return *compiler->ir;
    }
    if (!compiler || !compiler->ir || *compiler->ir!=operand)
        throw lisp::Error("live Studio assembly requires the IR from this invocation");
    auto original=std::move(*compiler->ir);
    compiler->ir.reset();
    return invoke_studio_stage_entry(compiler->bootstrap.runtime,true,original);
}

namespace {
std::string compile_catalog(const std::string& entry,const Sources& catalog) {
    BootstrapCompiler compiler;
    const auto image=emit(compiler.runtime,entry,catalog);
    PreparedSet::authenticate(compiler.runtime,entry,catalog,image);
    return encode(image);
}
bool equal_catalogs(const Sources& a,const Sources& b) {
    return a.size()==b.size() && std::equal(a.begin(),a.end(),b.begin(),[](const auto& x,const auto& y) {
        return x.first==y.first && x.second.origin==y.second.origin && x.second.bytes==y.second.bytes;
    });
}
}
std::string compile_file(const std::string& entry,lisp::HostLoadSource source,const ResolveSource& resolve) {
    return compile_catalog(entry,collect_sources(entry,std::move(source),resolve));
}

VerifiedCompileCache::Result VerifiedCompileCache::build(std::string_view context,const std::string& entry,
        lisp::HostLoadSource source,const ResolveSource& resolve,bool force) {
    constexpr std::size_t max_records=16, max_retained_bytes=16*1024*1024;
    if (context.empty() || context.size()>1024) throw lisp::Error("invalid native build context");
    auto catalog=collect_sources(entry,std::move(source),resolve);
    const auto same_slot=[&](const Record& item){return item.context==context && item.entry==entry;};
    const auto found=std::find_if(records_.begin(),records_.end(),same_slot);
    if (!force && found!=records_.end() && equal_catalogs(found->sources,catalog)) {
        auto result=Result{found->artifact,true};
        std::rotate(found,found+1,records_.end());
        return result;
    }
    // Never mark an artifact current before successful compilation and verification.
    // A prior image, if retained after a failure, only matches its old source bytes.
    auto artifact=compile_catalog(entry,catalog);
    std::size_t bytes=context.size()+entry.size()+artifact.size();
    for (const auto& [key,unit]:catalog) bytes+=key.size()+unit.origin.size()+unit.bytes.size();
    if (bytes<=max_retained_bytes) {
        Record replacement{std::string(context),entry,artifact,std::move(catalog),bytes};
        if (found!=records_.end()) {
            retained_bytes_-=found->retained_bytes;
            records_.erase(found);
        }
        while (records_.size()>=max_records || retained_bytes_>max_retained_bytes-bytes) {
            retained_bytes_-=records_.front().retained_bytes;
            records_.erase(records_.begin());
        }
        records_.push_back(std::move(replacement));
        retained_bytes_+=bytes;
    }
    return {std::move(artifact),false};
}

lisp::List prepare_live_functions(lisp::Runtime& target,lisp::HostLoadSource source) {
    constexpr auto entry="<entry>";
    if (source.bytes.size()>64*1024) throw lisp::Error("native reload unit is too large");
    const auto catalog=collect_sources(entry,std::move(source),[](const std::string&) -> lisp::HostLoadSource {
        throw lisp::Error("native reload cannot load other sources");
    });
    BootstrapCompiler compiler;
    const auto image=emit(compiler.runtime,entry,catalog);
    return PreparedSet::authenticate(compiler.runtime,entry,catalog,image).live_function_candidates(target);
}

PreparedSet prepare_file(lisp::Runtime& target,const std::string& entry,lisp::HostLoadSource source,
                         const ResolveSource& resolve,std::string_view bytes) {
    auto image=decode(bytes);
    auto catalog=collect_sources(entry,std::move(source),resolve);
    return PreparedSet::authenticate(target,entry,catalog,image);
}
lisp::Value load_file(lisp::Runtime& target,const std::string& entry,lisp::HostLoadSource source,
                      const ResolveSource& resolve,std::string_view bytes) {
    return prepare_file(target,entry,std::move(source),resolve,bytes).activate(target);
}
}

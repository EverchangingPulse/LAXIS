// Side-by-side runtime translation unit. Use in place of native-activation.cpp
// for this host only, so its private checked operations remain private.
#include "native-activation.cpp"
#include "native-studio-memory-report.hpp"
#include "port-files.hpp"
#include "native-studio-layout-renderer.hpp"
#include <cctype>
#include "promise-intrinsic-sources.inc"

namespace laxis::aot {
namespace {
using Bytes = laxis::native::artifact::Bytes;
using Verified = laxis::native::VerifiedPairArtifact;
using namespace lisp;

Value invoke_compiled_entry(Runtime& compiler,Environment& env,const std::string& name, const List& arguments) {
    const auto binding=env.get(name);
    const auto* function=std::get_if<std::shared_ptr<Function>>(&binding.data);
    if (!function || !*function || !is_verified_pair_callable(**function,env))
        throw Error("missing verified native compiler entry: "+name);
    const std::array path={Value(List{Symbol{name}})};
    return NativePairTraceAccess::invoke_native_multicall(compiler,env,path,**function,arguments);
}

const std::string& as_text(const Value& value) {
    const auto* t=std::get_if<Text>(&value.data);
    if (!t) throw Error("expected AOT text");
    return *t->storage;
}
struct Form {
    Value ast;
    // The catalog owns the original bytes for the lifetime of every Form.
    // begin includes trivia following the preceding form.
    std::string_view source;
    std::size_t begin, end;

    std::size_t expression_begin() const {
        auto offset=begin;
        while (offset<end) {
            const auto next=static_cast<unsigned char>(source[offset]);
            if (std::isspace(next)) ++offset;
            else if (next==';')
                while (offset<end && source[offset++]!='\n') {}
            else break;
        }
        return offset;
    }

    void append_legacy_tail(std::string& output) const {
        auto offset=output.size();
        if (offset>end) throw Error("invalid AOT source extent");
        // Preserve LF and byte columns exactly as LAXAOT1 originally did.
        while (offset<begin) output.push_back(source[offset++]=='\n' ? '\n' : ' ');
        output.append(source.substr(offset,end-offset));
    }
    std::string legacy_padded() const {
        std::string output;
        output.reserve(end);
        append_legacy_tail(output);
        return output;
    }
    bool matches_legacy_padded(std::string_view text) const {
        if (text.size()!=end || text.substr(begin)!=source.substr(begin,end-begin)) return false;
        for (std::size_t i=0;i<begin;++i)
            if (text[i]!=(source[i]=='\n' ? '\n' : ' ')) return false;
        return true;
    }
};
// Source-side bounds mirror the saved-image limits in port-files.cpp.
constexpr std::size_t legacy_action_limit=128;
constexpr std::size_t extended_action_limit=2048;
constexpr std::size_t extended_fragment_limit=1024*1024;
std::vector<Form> split_forms(const HostLoadSource& unit) {
    if (unit.bytes.size()>1024*1024) throw Error("AOT unit source limit");
    std::istringstream in(unit.bytes);
    Reader reader(in,unit.origin);
    std::vector<Form> forms;
    std::size_t begin=0;
    while (auto ast=reader.next()) {
        const auto pos=in.tellg();
        const auto end=pos==std::streampos(-1) ? unit.bytes.size() : static_cast<std::size_t>(pos);
        if (end<=begin || end>unit.bytes.size()) throw Error("invalid AOT source extent");
        if (forms.size()>=extended_action_limit) throw Error("AOT unit exceeds the action limit");
        forms.push_back({std::move(*ast),unit.bytes,begin,end});
        begin=end;
    }
    if (forms.empty()) throw Error("empty AOT unit");
    return forms;
}
Bytes octets(const Value& value) {
    Bytes bytes;
    for (const auto& item:list(value)) {
        const auto n=integer(item);
        if (n<0 || n>255 || bytes.size()>=native::artifact::module_byte_limit)
            throw Error("invalid AOT artifact octets");
        bytes.push_back(static_cast<std::uint8_t>(n));
    }
    return bytes;
}
bool headed(const Value& v,std::string_view name) {
    if (!std::holds_alternative<Pair>(v.data)) return false;
    const auto head=car(v);
    const auto* id=std::get_if<Symbol>(&head.data);
    return id && !id->lexical_context && id->name()==name;
}
constexpr std::string_view inline_declaration_do_magic="LAXAOTD\n";
struct InlineDeclarationDo {
    Form declaration;
    std::string tail_source;
    Value tail;
};
std::optional<InlineDeclarationDo> split_inline_declaration_do(const Form& form) {
    if (!headed(form.ast,"do") || !is_list(form.ast)) return {};
    const auto body=list(form.ast);
    if (body.size()<3 || !body[1].origin) return {};
    const bool constant=headed(body[1],"def");
    const bool class_declaration=headed(body[1],"defclass");
    const bool function=headed(body[1],"defn");
    if (!constant && !class_declaration && !function) return {};
    // Keep distinct saved-phase forms (such as defsymbol) on their existing
    // path; this record contains only one declaration and a native tail.
    for (auto item=body.begin()+2;item!=body.end();++item)
        if (std::holds_alternative<Pair>(item->data)) {
            const auto operation=car(*item);
            if (const auto* name=std::get_if<Symbol>(&operation.data);name && name->name().starts_with("def"))
                return {};
        }
    if (function) {
        if (body.size()!=3 || !is_list(body[1]) || !std::holds_alternative<Pair>(body[2].data) ||
            !is_list(body[2]) || has_lexical_context(form.ast)) return {};
        const auto definition=list(body[1]), call=list(body[2]);
        if ((definition.size()!=4 && definition.size()!=5) || call.size()!=2 ||
            !std::holds_alternative<Symbol>(definition[1].data) || call[0]!=definition[1] ||
            !is_list(definition[2]) || list(definition[2]).size()!=1 ||
            !(std::holds_alternative<std::int64_t>(call[1].data) ||
              std::holds_alternative<bool>(call[1].data) || std::holds_alternative<double>(call[1].data)))
            return {};
    } else {
        const auto initializer=native::artifact::module_initializer(body[1]);
        if (!initializer || (constant && !initializer->literal_binding) ||
            (class_declaration && initializer->class_parent) || initializer->binding.empty() ||
            initializer->binding.starts_with('%') || initializer->binding=="do" ||
            initializer->binding=="def" || initializer->binding=="set")
            return {};
    }

    const auto offset=[&](unsigned line,unsigned column) {
        if (!line || !column) throw Error("invalid inline declaration origin");
        std::size_t start=0;
        for (unsigned next=1;next<line;++next) {
            start=form.source.find('\n',start);
            if (start==std::string_view::npos) throw Error("invalid inline declaration line");
            ++start;
        }
        if (column-1>form.source.size()-start) throw Error("invalid inline declaration column");
        return start+column-1;
    };
    const auto& origin=*body[1].origin;
    const auto begin=offset(origin.line,origin.column);
    const auto end=offset(origin.end_line,origin.end_column);
    if (begin<form.begin || begin>=end || end>=form.end ||
        form.source[begin]!='(' || form.source[end-1]!=')')
        throw Error("invalid inline declaration extent");
    auto tail=form.legacy_padded();
    for (auto index=begin;index<end;++index)
        if (tail[index]!='\n') tail[index]=' ';
    Reader reader(std::string_view(tail),origin.source);
    auto tail_ast=reader.next();
    if (!tail_ast || reader.next()) throw Error("invalid inline declaration tail");
    return InlineDeclarationDo{Form{body[1],form.source,begin,end},std::move(tail),std::move(*tail_ast)};
}
#include "math-admission.hpp"
#include "complex-admission.inc"
#include "closed-phase.inc"
#include "typed-admission.inc"
#include "sequence-admission.inc"
#include "linalg-admission.inc"
#include "editor-admission.inc"
#include "layout-sequence-admission.inc"
#include "project-selection-admission.inc"
#include "layout-migration-admission.inc"
#include "layout-validation-admission.inc"
#include "ui-meta-admission.inc"
#include "ui-request-group.inc"
#include "promise-intrinsic-bundle.inc"
#include "sequence-leaf-bundle.inc"
#include "prepared-ir-bundle.inc"
#include "lazy-sequence-admission.inc"
#include "layout-container-group.inc"
#include "console-bytecode-admission.inc"
#include "lazy-matrix-admission.inc"
#include "egraph-admission.inc"
#include "partial-eval-admission.inc"
#include "meta-attribute-property-admission.inc"
#include "meta-optimizer-admission.inc"
#include "parallel-lazy-admission.inc"
#include "control-admission.inc"
#include "meta-staging-admission.inc"
#include "prepared-phase-child.inc"
bool numeric_leaf(const Value& source,const List& params,unsigned depth=0) {
    if (depth>=24) return false;
    if (std::holds_alternative<std::int64_t>(source.data)) return true;
    if (std::holds_alternative<Symbol>(source.data))
        return std::find(params.begin(),params.end(),source)!=params.end();
    if (!is_list(source) || !std::holds_alternative<Pair>(source.data)) return false;
    const auto f=list(source);
    const auto arity=headed(source,"if") ? 3u : 2u;
    if (f.size()!=1+arity || !(headed(source,"if") || headed(source,"+") || headed(source,"-") ||
            headed(source,"*") || headed(source,"<") || headed(source,">") || headed(source,"="))) return false;
    return std::all_of(f.begin()+1,f.end(),[&](const Value& x){return numeric_leaf(x,params,depth+1);});
}
bool numeric_import(const Value& v) {
    const auto extra=(headed(v,"complex") || headed(v,"rational")) ? 2u : extended_math_import_arity(v);
    if (!extra && !(headed(v,"min") || headed(v,"max") || headed(v,"math-abs"))) return false;
    const auto f=list(v);
    const auto arity=extra ? extra : (headed(v,"math-abs") ? 1u : 2u);
    return f.size()==1u+arity &&
        std::all_of(f.begin()+1,f.end(),[](const Value& x){return std::holds_alternative<std::int64_t>(x.data);});
}
bool numeric_definition(const Value& v) {
    if (!headed(v,"defn")) return false;
    if (extended_math_definition(v)) return true;
    const auto f=list(v);
    if (f.size()!=4 || !std::holds_alternative<Symbol>(f[1].data) || !is_list(f[2])) return false;
    const auto name=symbol(f[1]); const auto params=list(f[2]);
    if (name.empty() || name.front()=='%' || name=="load" || params.size()>8) return false;
    return std::all_of(params.begin(),params.end(),[](const Value& x){return std::holds_alternative<Symbol>(x.data);}) &&
        numeric_leaf(f[3],params);
}
struct Action {
    Value source;
    std::optional<std::string> load;
    std::optional<Verified> artifact;
    bool definition=false;
    std::set<std::string> required_members;
    std::optional<Verified> phase_child;
    std::vector<Verified> declaration_group;
    std::optional<std::pair<std::string,std::string>> binding_reference;
    std::optional<Verified> inline_definition;
    std::optional<std::string> value_definition;
    bool budget_closure=false;
    bool local_wiki_loader=false;
    bool projected_menu=false;
};
struct Unit { HostLoadSource source; std::vector<Action> actions; };
#include "meta-declaration-admission.inc"
// Treat a root definition as a checked publication around its emitted value,
// not as a call to the interpreter and not as a hoist out of nested scope.
std::optional<Form> root_definition_rhs(const Form& form) {
    if (!headed(form.ast,"def") || !is_list(form.ast) || original_pure_initializer(form.ast)) return {};
    const auto parts=list(form.ast);
    if (parts.size()!=3 || !parts[2].origin || !std::holds_alternative<Pair>(parts[2].data)) return {};
    const auto* name=std::get_if<Symbol>(&parts[1].data);
    if (!name || name->lexical_context || name->name().empty() || name->name().size()>256 ||
        native::artifact::module_initializer(form.ast)) return {};
    const auto text=form.source.substr(0,form.end);
    const auto offset=[&](unsigned line,unsigned column) {
        if (!line || !column) throw Error("invalid native definition source position");
        std::size_t start=0;
        for (unsigned next=1;next<line;++next) {
            start=text.find('\n',start);
            if (start==std::string_view::npos) throw Error("invalid native definition source line");
            ++start;
        }
        if (column-1>text.size()-start) throw Error("invalid native definition source column");
        return start+column-1;
    };
    const auto& span=*parts[2].origin;
    const auto begin=offset(span.line,span.column);
    const auto end=offset(span.end_line,span.end_column);
    if (begin<form.begin || begin>=end || end>=form.end)
        throw Error("invalid native definition source extent");
    return Form{parts[2],form.source,begin,end};
}
bool inert_literal_definition(const Value& source) {
    if (!headed(source,"def") && !headed(source,"defclass")) return false;
    const auto initializer=native::artifact::module_initializer(source);
    return initializer && (initializer->literal_binding ||
        (headed(source,"defclass") && !initializer->class_parent));
}

const Value& original_alien_three_way_step() {
    static const auto source=read_one(R"LAXIS(
(defn alien-three-way-step (base ours theirs path)
    (if (alien-equal? ours theirs) (list true ours)
        (if (alien-equal? base ours) (list true theirs)
            (if (alien-equal? base theirs) (list true ours)
                (if (alien-all? alien-declaration? (list base ours theirs))
                    (alien-merge-declaration base ours theirs)
                    (if (alien-three-way-shape? base ours theirs)
                        (alien-three-way-lists base ours theirs path 0)
                        (list false 'structural-conflict path base ours theirs))))))))LAXIS");
    return source;
}

const Value& original_alien_declaration_predicate() {
    static const auto source=read_one(R"LAXIS(
(defn alien-declaration? (form)
    (if (list? form)
        (if (> (length form) 3)
            (if (alien-member? (car form) '(defn defmacro defstatement))
                (if (symbol? (at form 1)) (list? (at form 2)) false) false) false) false)))LAXIS");
    return source;
}

const Value& original_alien_merge_declaration() {
    static const auto source=read_one(R"LAXIS(
(defn alien-merge-declaration (base ours theirs)
    (if (alien-all? alien-declaration? (list base ours theirs))
        (if (if (alien-equal? (alien-declaration-key base) (alien-declaration-key ours)) (alien-equal? (alien-declaration-key base) (alien-declaration-key theirs)) false)
            (let ((params (alien-merge-parameters (at base 2) (at ours 2) (at theirs 2)))
                  (body (alien-three-way (cdr (cdr (cdr base))) (cdr (cdr (cdr ours))) (cdr (cdr (cdr theirs))))))
                (if (car params)
                    (if (car body) (list true (append (alien-declaration-key base) (list (at params 1)) (at body 1))) body)
                    params))
            (list false 'declaration-identity-conflict))
        (list false 'unsupported-declaration))))LAXIS");
    return source;
}

const Value& original_alien_references_many() {
    static const auto source=read_one(R"LAXIS(
(defn alien-references-many (forms bound)
    (reduce (fn (acc form) (append acc (alien-references-in form bound))) forms nil)))LAXIS");
    return source;
}

// Only these original lexical groups have source-defined forward references.
// Their checked named thunks resolve at invocation, not during installation.
const Value& original_assistant_commands_validator() {
    static const Value declaration=read_one(R"LAXIS((defn ag-commands? (cs)
    (if (list? cs) (if (not (> (length cs) 24)) (if (ag-all? ag-command? cs) (ag-unique? (map car cs)) false) false) false)))LAXIS");
    return declaration;
}

const Value& original_assistant_budget_allowance() {
    static const Value declaration=read_one(R"LAXIS((defn agent-budget-allows? (body maximum)
    (if (agent-budget-unlimited?) true (not (> (+ (agent-estimate body) maximum) (- agent-budget agent-spent))))))LAXIS");
    return declaration;
}

const Value& original_assistant_attachment_estimate() {
    static const Value declaration=read_one(R"LAXIS((defn agent-estimate (body)
    (+ (+ 512 (text-length 
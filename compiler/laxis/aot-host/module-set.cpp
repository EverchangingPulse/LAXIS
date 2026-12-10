// Side-by-side runtime translation unit. Use in place of native-activation.cpp
// for this host only, so its private checked operations remain private.
#include "native-activation.cpp"
#include "native-studio-memory-report.hpp"
#include "port-files.hpp"
#include "native-studio-layout-renderer.hpp"
#include <cctype>
#include <cstdlib>
#include <iostream>
#include <filesystem>
#include <fstream>
#include <charconv>
#include "promise-intrinsic-sources.inc"

namespace laxis::aot {
std::vector<std::uint8_t> detail::artifact_octets(const lisp::Value& payload,std::size_t limit) {
    using namespace lisp;
    std::vector<std::uint8_t> bytes;
    const auto append=[&](std::int64_t n) {
        if (n<0 || n>255 || bytes.size()>=limit) throw Error("invalid AOT artifact octets");
        bytes.push_back(static_cast<std::uint8_t>(n));
    };
    if (const auto* packed=std::get_if<Text>(&payload.data)) {
        // The private emitter uses one Latin-1 codepoint per octet. Reject
        // every other encoding instead of normalizing a potentially bad image.
        const std::string_view text=*packed->storage;
        bytes.reserve(std::min(text.size(),limit));
        for (std::size_t i=0;i<text.size();++i) {
            const auto first=static_cast<unsigned char>(text[i]);
            if (first<0x80) { append(first); continue; }
            if ((first!=0xc2 && first!=0xc3) || ++i==text.size())
                throw Error("invalid packed AOT artifact octets");
            const auto second=static_cast<unsigned char>(text[i]);
            if (second<0x80 || second>0xbf) throw Error("invalid packed AOT artifact octets");
            append(((first&0x1f)<<6)|(second&0x3f));
        }
    } else {
        for (const auto& item:list(payload)) append(integer(item));
    }
    return bytes;
}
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
    return detail::artifact_octets(value,native::artifact::module_byte_limit);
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
    if (begin<form.begin || begin>=end || end>=form.end)
        throw Error("invalid inline declaration extent");
    const auto opener=form.source[begin], closer=form.source[end-1];
    if (!((opener=='(' && closer==')') || (opener=='[' && closer==']')))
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
// Only source-derived operands may enter the specialized library frame.
std::optional<native_pair::StandardExpressionCall> standard_library_expression(const Value& source) {
    if (auto wiki=native_pair::bundled_wiki_call(source)) return wiki;
    if (headed(source,"laxis-cond-expand") && native_pair::closed_literal_quote_call(source))
        return native_pair::StandardExpressionCall{source,list(list(source)[1])[1],false};
    return std::nullopt;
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
    bool intra_unit_peer_fallback=false;
    std::set<std::string> required_lexical_data;
    std::map<std::string,std::string,std::less<>> required_literal_imports;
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
    (+ (+ 512 (text-length body)) (if (if (eq? agent-attachment-marker "") false (text-contains? body agent-attachment-marker)) agent-attachment-reserve 0))))LAXIS");
    return declaration;
}

bool original_assistant_attachment_state(const Value& definition) {
    static const auto marker=read_one(R"LAXIS((def agent-attachment-marker ""))LAXIS");
    static const auto reserve=read_one("(def agent-attachment-reserve 0)");
    return definition==marker || definition==reserve;
}

const Value& original_studio_order_deps() {
    static const Value declaration=read_one(R"LAXIS((defn ps-order-deps-in (deps trail done files)
  (if (null? deps) (list true done)
    (let ((d (car deps)))
      (let ((r (ps-visit-in (car d) (at d 1) trail done files)))
        (if (car r) (ps-order-deps-in (cdr deps) trail (at r 1) files) r))))))LAXIS");
    return declaration;
}

const Value& original_studio_visit() {
    static const Value declaration=read_one(R"LAXIS((defn ps-visit-in (path expected trail done files)
  (if (> (length trail) 64) (list false "Dependency graph exceeds 64 levels") (if (member? path trail) (list false (text+ "Circular dependency: " trail " -> " path))
    (let ((r (ps-read-in path files)))
      (if (not (car r)) r
        (let ((doc (at r 1)))
          (if (if (eq? expected "") false (not (eq? expected (ps-field doc 'version "")))) (list false (text+ "Version mismatch: " path " requires " expected " but found " (ps-field doc 'version "")))
            (if (member? path (map car done)) (list true done)
              (let ((record (ps-record-in path doc files)))
                (if (not (sequence-all? (fn (s) (if (host-safe-path? s) (member? s files) false)) (at record 2))) (list false (text+ "Missing or invalid source in " path))
                  (let ((ordered (ps-order-deps-in (at record 3) (cons path trail) done files)))
                    (if (car ordered) (list true (append (at ordered 1) (list record))) ordered)))))))))))))LAXIS");
    return declaration;
}

const Value& original_studio_build_sources() {
    static const Value declaration=read_one(R"LAXIS((defn ps-build-sources (paths key force mode prelude)
  (if (null? paths) nil
    (let ((p (car paths)))
      (let ((result (ps-build-source p key force mode prelude)))
        (cons result (ps-build-sources (cdr paths) key force mode (ps-unique (append prelude (list p))))))))))LAXIS");
    return declaration;
}

const Value& original_studio_unique() {
    static const Value declaration=read_one(R"LAXIS((defn ps-unique (xs) (if (null? xs) nil (cons (car xs) (ps-unique (filter (fn (x) (not (eq? x (car xs)))) (cdr xs)))))))LAXIS");
    return declaration;
}

const Value& original_studio_source_paths() {
    static const Value declaration=read_one(R"LAXIS((defn ps-source-paths-in (path doc files)
  (let ((sources (ps-listed-sources-in path doc files)) (entry (ps-entry-path path doc)))
    (if (if (eq? (ps-field doc 'sources nil) 'auto) (not (eq? entry "")) false)
      (ps-unique (append sources (list entry))) sources))))LAXIS");
    return declaration;
}

const Value& original_studio_plan() {
    static const Value declaration=read_one(R"LAXIS((defn ps-plan (path)
  (let ((r (ps-visit-in path "" nil nil (host-files))))
    (if (car r)
      (let ((records (at r 1)))
        (let ((names (map (fn (x) (ps-field (at x 1) 'name "")) records)))
          (if (= (length names) (length (ps-unique names))) r (list false "Conflicting module/project names; choose one installed version per name")))) r))))LAXIS");
    return declaration;
}

const Value& original_studio_build_prelude() {
    static const Value declaration=read_one(R"LAXIS((defn ps-build-prelude (record stamps)
  (ps-unique (reduce append (map (fn (d) (at (car (filter (fn (s) (eq? (car s) (car d))) stamps)) 2)) (at record 3)) nil))))LAXIS");
    return declaration;
}

const Value& original_studio_build_records() {
    static const Value declaration=read_one(R"LAXIS((defn ps-build-records (records stamps force log total count)
  (if (null? records) (list true log total count)
    (let ((r (car records)))
      (host-progress (kit-line "LIVE PHASE" (text+ "MODULE " (car r))))
      (let ((deps (map (fn (d) (at (car (filter (fn (s) (eq? (car s) (car d))) stamps)) 1)) (at r 3))))
        (host-progress (kit-line "LIVE PHASE" (text+ "FINGERPRINT " (car r))))
        (let ((key (ps-fingerprint r deps)))
          (host-progress (kit-line "LIVE PHASE" (text+ "BUILD SOURCES " (car r))))
          (let ((results (ps-build-sources (at r 2) key force (ps-mode (at r 1)) (ps-build-prelude r stamps))))
            (host-progress (kit-line "LIVE PHASE" (text+ "REPORT " (car r))))
            (let ((next-log (text+ log (kit-line "PHASE" (text+ "MODULE " (car r) " [" profile "/" (ps-mode (at r 1)) "]")) (reduce (fn (a x) (text+ a (at x 1))) results "") (kit-record-result r results) (kit-progress (+ 1 (length stamps)) (+ (length stamps) (length records))))))
              (host-progress (text+ (kit-record-result r results) (kit-progress (+ 1 (length stamps)) (+ (length stamps) (length records)))))
              (if (sequence-all? car results)
                (ps-build-records (cdr records) (append stamps (list (list (car r) key (ps-unique (append (ps-build-prelude r stamps) (at r 2)))))) force next-log (+ total (length results)) (+ count (reduce + (map (fn (x) (at x 2)) results) 0)))
                (list false next-log (+ total (length results)) (+ count (reduce + (map (fn (x) (at x 2)) results) 0))))))))))))LAXIS");
    return declaration;
}

const Value& original_studio_kit_line() {
    static const Value declaration=read_one(R"LAXIS((defn kit-line (kind message)
        (text+ kind " " message "\n")))LAXIS");
    return declaration;
}

const Value& original_studio_bootstrap_compile() {
    static const Value declaration=read_one(R"LAXIS((defn bootstrap-compile (form)
    (try
        (let ((ir (native-ir form)))
            (list true (at ir 3) (native-emit-ir ir)))
        (catch error condition (list false (ex-message condition) "")))))LAXIS");
    return declaration;
}

const Value& original_studio_assembly_form() {
    static const Value declaration=read_one(R"LAXIS((defn assembly-form (path form index)
    (host-progress (kit-line "LIVE PHASE" (text+ "ASSEMBLY " path " form " index)))
    (let ((r (bootstrap-compile (read form))))
        (if (at r 0)
            (list true (host-write-assembly path index (at r 2)))
            (list false (text+ "Native unsupported: form " index " — " (at r 1)))))))LAXIS");
    return declaration;
}

const Value& original_studio_assembly_file_with_prelude() {
    static const Value declaration=read_one(R"LAXIS((defn assembly-file-with-prelude (path prelude)
    (host-progress (kit-line "LIVE PHASE" (text+ "CLEAR ARTIFACTS " path)))
    (host-clear-assembly path)
    (host-progress (kit-line "LIVE PHASE" (text+ "READ COMPILER SOURCES " path)))
    (let ((sources (map (fn (p) (list p (host-read p))) (append prelude (list path)))))
        (host-progress (kit-line "LIVE PHASE" (text+ "EXPAND MACROS " path)))
        (let ((parsed (host-compile-forms sources)))
            (if (not (at parsed 0)) (list path false (at parsed 1))
                (let ((forms (at parsed 1)))
                    (list path true (map (fn (i) (assembly-form path (at forms i) (+ i 1))) (range (length forms))) (at parsed 2))))))))LAXIS");
    return declaration;
}

const Value& original_studio_build_source() {
    static const Value declaration=read_one(R"LAXIS((defn ps-build-source (p key force mode prelude)
  (host-progress (kit-line "LIVE PHASE" (text+ "SOURCE " p)))
  (let ((r (if (eq? mode 'interpreted) (ps-parse-source p) (assembly-file-with-prelude p prelude))))
    (if (at r 1)
      (if (if (null? (at r 2)) (if (eq? mode 'interpreted) false (> (at r 3) 0)) (sequence-all? car (at r 2)))
        (list true (build-report-file r) 1)
        (list false (text+ "Native compilation incomplete
" (build-report-file r)) 1))
      (list false (build-report-file r) 1)))))LAXIS");
    return declaration;
}

const Value& original_assistant_archive_record() {
    static const Value definition=read_one(R"LAXIS((defn agent-archive-record (gateway kind fields)
    (if agent-archive-enabled
        (gateway "archive-append" (text+ (list 1 kind fields))) unit)))LAXIS");
    return definition;
}

const Value& original_assistant_journal_save() {
    static const Value definition=read_one(R"LAXIS((defn agent-save (gateway)
    (let ((checkpoint (text+ (agent-state))))
        (gateway "journal-save" (list checkpoint (text+ (agent-meter-state))))
        (if agent-archive-enabled (gateway "diagnostic-save" (agent-diagnostic-summary checkpoint)) unit))))LAXIS");
    return definition;
}

const Value& original_assistant_goal_update() {
    static const Value definition=read_one(R"LAXIS((defn agent-goal-update (gateway args)
    (let ((fields (gateway "json-string-fields" (list args '("action" "criterion" "evidence")))))
        (if (= (length fields) 3)
            (let ((result (agent-goal-update-fields (car fields) (at fields 1) (at fields 2))))
                (agent-archive-record gateway "goal" (agent-goal-state))
                (agent-save gateway) result)
            "Tool error: invalid goal arguments"))))LAXIS");
    return definition;
}

const Value& original_studio_build_module() {
    static const Value declaration=read_one(R"LAXIS((defn build-module (name)
    (if (host-project-name? name)
        (let ((path (project-path (text+ "src/lib/" name ".lxs"))))
            (if (member? (ps-module-path name) (host-files)) (ps-build (ps-module-path name) false) (if (member? path (host-files)) (build-files (list path)) (set status "Module not found"))))
        (set status "Invalid module name"))))LAXIS");
    return declaration;
}

const Value& original_studio_ps_module_path() {
    static const Value declaration=read_one(R"LAXIS((defn ps-module-path (name) (project-path (ps-module-relative-path name))))LAXIS");
    return declaration;
}

const Value& original_studio_build() {
    static const Value declaration=read_one(R"LAXIS((defn ps-build (path force)
  (set panel "Output") (set bottom-visible true)
  (host-progress (kit-line "LIVE PHASE" "Resolve dependencies"))
  (let ((plan (ps-plan path)))
    (if (not (car plan)) (do (set output (text+ (kit-line "PHASE" "Resolve dependencies") (kit-line "FAIL" (at plan 1)) (kit-line "FAIL" "BUILD"))) (set status "Build rejected") false)
      (do (host-progress (kit-progress 0 (kit-total (at plan 1))))
      (let ((r (ps-build-records (at plan 1) nil force (text+ (kit-line "PHASE" "Resolve dependencies") (kit-line "PASS" "Dependency graph validated") (kit-progress 0 (kit-total (at plan 1))) (kit-line "WARN" "Native assembly is emitted as .lxc when supported; compile-time declarations are handled separately. No native linking or APK is produced.")) 0 0)))
        (set output (text+ (at r 1) (kit-line (if (car r) "PASS" "FAIL") "BUILD"))) (set status (if (car r) (text+ "Processed " (at r 2) " source files; rebuilt " (at r 3)) "Build failed")) (car r)))))))LAXIS");
    return declaration;
}

const Value& original_assistant_model_tier() {
    static const Value definition=read_one(R"LAXIS((defn agent-tier (model)
    (if (text-contains? model "astra") 4
        (if (text-contains? model "sol") 3
            (if (text-contains? model "terra") 2
                (if (text-contains? model "luna") 1 0))))))LAXIS");
    return definition;
}

const Value& original_assistant_model_reasoning() {
    static const Value definition=read_one(R"LAXIS((defn agent-reasoning-effort (model quiet)
    (if (> (agent-context-window model) 0)
        (if (if quiet (not agent-in-child) false) "low"
            (if (= (agent-tier model) 4) "high"
                (if (= (agent-tier model) 1) "low"
                    (if (eq? agent-optimization-profile "quality") "high"
                        (if (if (eq? agent-optimization-profile "economy") (< (agent-tier model) 3) false) "low" "medium"))))) "")))LAXIS");
    return definition;
}

const Value& original_assistant_model_compaction() {
    static const Value definition=read_one(R"LAXIS((defn agent-compaction-threshold (model quiet)
    (let ((window (agent-context-window model)))
        (if (if quiet false
                (if agent-in-child false
                    (if (eq? agent-attachment-marker "")
                        (if (> window 0) (not (agent-member? model agent-compaction-disabled-models)) false) false)))
            (agent-min agent-compaction-token-target (/ (* window 3) 4))
            0))))LAXIS");
    return definition;
}

const Value& original_assistant_archive_request() {
    static const Value definition=read_one(R"LAXIS((defn agent-archive-request (gateway model input tools quiet)
    (if agent-archive-enabled
        (let ((common (agent-archive-prefix-count agent-archive-prior-input input 0)))
            (agent-archive-record gateway "request"
                (list agent-task-requests model quiet (agent-reasoning-effort model quiet)
                    common (agent-list-drop input common) (if (eq? tools agent-archive-prior-tools) nil tools)
                    (agent-compaction-threshold model quiet)))
            (set agent-archive-prior-input input) (set agent-archive-prior-tools tools)) unit)))LAXIS");
    return definition;
}

const Value& original_studio_build_project() {
    static const Value form=read_one(R"LAXIS((defn build-project () (let ((result (agent-task project "build" "" (text+ profile)))) (set output (at result 1)) (car result))))LAXIS");
    return form;
}

const Value& original_studio_project_manifests() {
    static const Value form=read_one(R"LAXIS((defn project-manifests ()
    (filter (fn (path) (car (ps-read path))) (ps-project-paths))))LAXIS");
    return form;
}

// Original project graph/build functions resolve these calls when invoked,
// including entries using the recursive/tail machine-code templates.
bool ordered_studio_project_peer(const Value& owner,std::string_view target) {
    if (target=="ps-visit-in") return owner==original_studio_order_deps();
    if (target=="ps-unique")
        return owner==original_studio_build_sources() || owner==original_studio_source_paths() ||
            owner==original_studio_plan() || owner==original_studio_build_prelude() ||
            owner==original_studio_build_records();
    return (target=="ps-module-path" || target=="ps-build") && owner==original_studio_build_module();
}

bool checked_lexical_peer(const Value& owner,std::string_view target) {
    if (target=="agent-estimate" && owner==original_assistant_budget_allowance()) return true;
    if ((target=="agent-archive-record" || target=="agent-save") && owner==original_assistant_goal_update())
        return true;
    if (target=="agent-tier" && owner==original_assistant_model_reasoning()) return true;
    if ((target=="agent-reasoning-effort" || target=="agent-compaction-threshold") &&
        owner==original_assistant_archive_request()) return true;
    if (!headed(owner,"defn")) return false;
    if (target=="ag-unique?" && owner==original_assistant_commands_validator()) return true;
    const auto name=symbol(list(owner)[1]);
    const auto matcher=[](std::string_view id) {
        return id=="meta-syntax-match" || id=="meta-syntax-match-items" || id=="meta-syntax-match-repeat";
    };
    const auto templater=[](std::string_view id) {
        return id=="meta-syntax-template" || id=="meta-syntax-template-repeat";
    };
    const bool extractor_forward=name=="egraph-extract-node" && target=="egraph-best";
    const bool matcher_forward=name=="egraph-match-children" && target=="egraph-match";
    return (matcher(name) && matcher(target)) || (templater(name) && templater(target)) ||
        extractor_forward || matcher_forward ||
        (name=="partial-residual-let" && target=="partial-residual") ||
        (name=="meta-coroutine-expression" && target=="meta-coroutine-sequence") ||
        ((name=="control-bind" || name=="control-sequence") && target=="control-compile") ||
        (name=="alien-visit" && target=="alien-visit-many") ||
        (name=="alien-order-visit" && target=="alien-order-many") ||
        (name=="alien-ancestor-step?" && target=="alien-any-ancestor?") ||
        (name=="alien-three-way-lists" && target=="alien-three-way-step") ||
        (name=="alien-three-way-step" && (target=="alien-declaration?" || target=="alien-merge-declaration")) ||
        (name=="alien-references-in" && target=="alien-references-many");
}

// Only closed scalar leaves and audited ordinary integer/error operations use
// compact expression records. Extended units can pack these even when their
// padded positions fit the legacy source limit.
bool compact_expression(const Form& form,bool extended=false) {
    if ((!extended && form.end<=native::artifact::source_limit) || !form.ast.origin) return false;
    const auto atom=[](const Value& value) {
        return std::holds_alternative<Nil>(value.data) || std::holds_alternative<bool>(value.data) ||
            std::holds_alternative<std::int64_t>(value.data);
    };
    if (atom(form.ast)) return true;
    if (!std::holds_alternative<Pair>(form.ast.data) || !is_list(form.ast)) return false;
    const auto terms=list(form.ast);
    if (terms.size()==2 && headed(form.ast,"error"))
        return std::holds_alternative<Text>(terms[1].data);
    // Ordinary initialization control can also be emitted with relative
    // positions. Authentication below still rejects saved phases and requires
    // the verifier's ordinary native entry before any workspace effects.
    if (form.end>native::artifact::source_limit &&
        form.end-form.expression_begin()<=native::artifact::source_limit) {
        if (terms.size()==4 && headed(form.ast,"if")) return true;
        if (terms.size()==3 && headed(form.ast,"set")) {
            const auto* name=std::get_if<Symbol>(&terms[1].data);
            return name && !name->lexical_context;
        }
    }
    return terms.size()==3 &&
        (headed(form.ast,"+") || headed(form.ast,"-") || headed(form.ast,"*") || headed(form.ast,"/")) &&
        std::holds_alternative<std::int64_t>(terms[1].data) && std::holds_alternative<std::int64_t>(terms[2].data);
}


Action authenticate_definition_value(const Form& form,const Form& rhs,const Value& encoded,
                                     const std::string& origin) {
    const auto data=octets(encoded);
    const auto magic=native::artifact::expression_magic;
    if (!native::artifact::has_magic(data,magic)) throw Error("expected native definition value");
    auto header=std::span<const std::uint8_t>(data).subspan(magic.size());
    const auto size=native::artifact::take_u32(header);
    constexpr auto rest=4*sizeof(std::uint32_t);
    if (header.size()<rest+size ||
        !rhs.matches_legacy_padded({reinterpret_cast<const char*>(header.data()+rest),size}))
        throw Error("native definition value differs from its authenticated source");
    auto value=native::verify_pair_machine_program(data,magic,true,origin);
    if (value.source!=rhs.ast || value.program.saved_phase_entry || !value.program.ordinary_lexical_entry)
        throw Error("definition value requires ordinary native expression code");
    value.source=rhs.ast;
    Action result{form.ast,{},std::move(value)};
    result.value_definition=symbol(list(form.ast)[1]);
    static const Value assistant_default_graph=read_one("(def agent-graph (ag-default))");
    if (form.ast==assistant_default_graph)
        result.required_members.insert("ag-default");
    return result;
}

bool layout_source_reference(const Value& source) {
    static const auto declaration=read_one("(def layout-embedded-source layout-default-source)");
    return source==declaration;
}
bool layout_text_definition(const Value& source) {
    if (!headed(source,"def")) return false;
    const auto parts=list(source);
    return parts.size()==3 && parts[1]==Value(Symbol{"layout-default-source"}) &&
        std::holds_alternative<Text>(parts[2].data);
}

bool wiki_table_definition(const Value& source) {
    static const auto declaration=read_one("(def %wiki-tables nil)");
    return source==declaration;
}

// Only exact single named definitions, literal root bindings and the original
// Wiki table declaration get this transport. Their existing typed records
// still determine how to verify and publish them.
bool compact_declaration(const Form& form,bool extended=false) {
    const bool late=form.end>native::artifact::source_limit;
    if ((!late && !extended) || !form.ast.origin ||
        form.end-form.expression_begin()>native::artifact::source_limit ||
        !std::holds_alternative<Pair>(form.ast.data) || !is_list(form.ast)) return false;
    const auto parts=list(form.ast);
    if (headed(form.ast,"defn") && form.ast!=original_layout_container_group().front() &&
        parts.size()>=4 && std::holds_alternative<Symbol>(parts[1].data)) return true;
    return (headed(form.ast,"def") && inert_literal_definition(form.ast) &&
        !original_pure_initializer(form.ast)) || wiki_table_definition(form.ast) ||
        root_definition_rhs(form).has_value();
}

struct CatalogLayout {
    std::map<std::string,std::vector<Form>,std::less<>> units;
    bool compact_declarations=false;
};
CatalogLayout catalog_layout(const Sources& sources) {
    // Repeating source-position padding should not consume the majority of
    // the serialized image before any machine code is added.
    auto padding_budget=native::artifact::module_byte_limit/2;
    CatalogLayout layout;
    for (const auto& [key,source]:sources) {
        auto forms=split_forms(source);
        layout.compact_declarations|=forms.size()>legacy_action_limit;
        if (!layout.compact_declarations) {
            for (const auto& form:forms) {
                if (!compact_declaration(form,true)) continue;
                const auto pad=form.expression_begin();
                if (pad>padding_budget) {
                    layout.compact_declarations=true;
                    break;
                }
                padding_budget-=pad;
            }
        }
        layout.units.emplace(key,std::move(forms));
    }
    return layout;
}

bool menu_template(const Value& source) {
    static const auto declaration=read_one(R"LAXIS(
        (defmacro define-menu (name title event &body choices)
            `(defn ,name () (choose-action ,title ,event ',choices))))LAXIS");
    return source==declaration;
}

// Project only the two closed Studio declarations. The sole generated call
// receives inert strings and quoted rows; no macro body executes.
std::optional<Value> project_menu_definition(const Value& source) {
    if (!headed(source,"define-menu") || !is_list(source)) return {};
    const auto parts=list(source);
    if (parts.size()<5 || parts.size()>36 || parts[3]!=Value(std::string("file-command")))
        return {};
    const bool project_file_menu=parts[1]==Value(Symbol{"file-menu"}) &&
        (parts[2]==Value(std::string("File")) || parts[2]==Value(std::string("Project & Files")));
    if (!(project_file_menu ||
          (parts[1]==Value(Symbol{"compile-menu"}) && parts[2]==Value(std::string("Compile")))))
        return {};
    for (auto item=parts.begin()+4;item!=parts.end();++item) {
        if (!is_list(*item)) return {};
        const auto row=list(*item);
        if (row.size()!=2 || !std::holds_alternative<Text>(row[0].data) ||
            !std::holds_alternative<Text>(row[1].data)) return {};
    }
    const auto originated=[&](Value form) {
        if (source.origin) {
            auto origin=*source.origin;
            origin.transformer="define-menu";
            origin.previous=source.origin;
            form.origin=std::make_shared<SourceOrigin>(std::move(origin));
        }
        return form;
    };
    auto quoted=originated(Value(List{Symbol{"quote"},Value(List(parts.begin()+4,parts.end()))}));
    auto body=originated(Value(List{Symbol{"choose-action"},parts[2],parts[3],std::move(quoted)}));
    return originated(Value(List{Symbol{"defn"},parts[1],Nil{},std::move(body)}));
}

constexpr std::array<std::string_view,4> studio_startup_names{"seed","ps-migrate","chat-load-access","layout-start"};
std::string_view compact_studio_startup_target(const Value& source) {
    if (!std::holds_alternative<Pair>(source.data) || !is_list(source)) return {};
    const auto terms=list(source);
    if (terms.size()!=1) return {};
    for (const auto name:studio_startup_names)
        if (terms.front()==Value(Symbol{std::string(name)})) return name;
    return {};
}

// Compact transport preserves exact startup source without carrying a padded
// prefix. The checked verifier still authenticates every generated word.
bool compact_seed(const Form& form) {
    if (!form.ast.origin || form.end-form.expression_begin()>2*native::artifact::source_limit) return false;
    const auto startup=compact_studio_startup_target(form.ast);
    if (startup=="seed") return true; // The original workspace seed is an early startup call.
    if (form.end<=native::artifact::source_limit) return false;
    if (native_pair::literal_wiki_startup_call(form.ast) || project_menu_definition(form.ast) ||
        !startup.empty()) return true;
    if (headed(form.ast,"if")) {
        const auto terms=list(form.ast);
        if (terms.size()!=4 || !std::holds_alternative<lisp::Unit>(terms[2].data) ||
            !headed(terms[3],"host-write")) return false;
        const auto call=list(terms[3]);
        if (call.size()!=3 || terms[1]!=Value(List{Symbol{"member?"},call[1],
                Value(List{Symbol{"host-files"}})})) return false;
        const auto* name=std::get_if<Text>(&call[1].data);
        return name && name->storage->starts_with("src/lib/") &&
            checked_native_module_path(*name->storage) && std::holds_alternative<Text>(call[2].data);
    }
    if (!headed(form.ast,"host-write")) return false;
    const auto call=list(form.ast);
    return call.size()==3 && call[1]==Value(std::string("src/lib/alien-git.lxs")) &&
        std::holds_alternative<Text>(call[2].data);
}

#ifdef LAXIS_COMPILED_AOT_ENVELOPE
extern "C" int64_t laxis_reader_aot_position_equal(int64_t,int64_t,int64_t,int64_t,int64_t,int64_t,int64_t,int64_t);
extern "C" int64_t laxis_reader_aot_words_equal(const std::uint8_t*,const std::uint32_t*,int64_t,int64_t);
#endif
void authenticate_compact_position(const Form& form,const List& fields,std::size_t arity) {
    const auto start=form.expression_begin();
#ifdef LAXIS_COMPILED_AOT_ENVELOPE
    const auto integer_field=[&](std::size_t n) -> int64_t {
        const auto* value=std::get_if<std::int64_t>(&fields[n].data);
        return value?*value:-1;
    };
    constexpr auto max=static_cast<std::uint64_t>(INT64_MAX);
    if (fields.size()!=arity || start>max || form.end>max || form.ast.origin->line>max || form.ast.origin->column>max ||
        !laxis_reader_aot_position_equal(integer_field(0),integer_field(1),integer_field(2),integer_field(3),
            start,form.end,form.ast.origin->line,form.ast.origin->column))
        throw Error("compact AOT source position differs from trusted unit");
#else
    const auto position=[&](std::size_t n,std::size_t actual) {
        const auto* expected=std::get_if<std::int64_t>(&fields[n].data);
        return expected && *expected>=0 && static_cast<std::uint64_t>(*expected)==actual;
    };
    if (fields.size()!=arity || !position(0,start) || !position(1,form.end) ||
        !position(2,form.ast.origin->line) || !position(3,form.ast.origin->column))
        throw Error("compact AOT source position differs from trusted unit");
#endif
}

std::vector<Verified> authenticate_compact_layout_edit_group(const std::vector<Form>& forms,
        const List& code,std::size_t start) {
    const auto count=original_layout_edit_group().size();
    if (!compact_layout_edit_group_at(forms,start) || count>code.size()-start)
        throw Error("missing original compact layout edit group");
    for (std::size_t n=1;n<count;++n)
        if (code[start+n]!=Value(List{Symbol{"artifact"},Nil{}}))
            throw Error("invalid compact layout edit continuation");
    const auto& first=forms[start];
    const auto end=forms[start+count-1].end;
    const auto fields=list(code[start]);
    if (fields.size()!=2 || fields[0]!=Value(Symbol{"compact-declaration"}))
        throw Error("missing prepared compact layout edit group");
    const auto metadata=list(fields[1]);
    authenticate_compact_position(Form{first.ast,first.source,first.begin,end},metadata,5);
    const auto bytes=octets(metadata[4]);
    const auto magic=native::artifact::mixed_module_magic;
    if (!native::artifact::has_magic(bytes,magic)) throw Error("expected native layout edit declarations");
    auto header=std::span<const std::uint8_t>(bytes).subspan(magic.size());
    const auto size=native::artifact::take_u32(header);
    const auto begin=first.expression_begin();
    if (native::artifact::take_u32(header)!=count || size!=end-begin || size>header.size() ||
        std::string_view(reinterpret_cast<const char*>(header.data()),size)!=first.source.substr(begin,size))
        throw Error("layout edit artifact source differs from the original declarations");
    auto checked=native::verify_pair_file_artifact(bytes);
    if (checked.size()!=count) throw Error("invalid verified layout edit declaration count");
    for (std::size_t n=0;n<count;++n) {
        const auto& original=forms[start+n].ast;
        if (checked[n].source!=original) throw Error("verified layout edit declaration differs from source");
        checked[n].source=original;
    }
    return checked;
}

Action authenticate_compact_seed(const Form& form,const Value& encoded) {
    if (!compact_seed(form)) throw Error("compact AOT source is not an audited seed");
    const auto start=form.expression_begin();
    const auto fields=list(encoded);
    authenticate_compact_position(form,fields,6);
    if (as_text(fields[4])!=form.source.substr(start,form.end-start))
        throw Error("compact AOT seed source differs from trusted unit");
    const auto bytes=octets(fields[5]);
    auto record=std::span<const std::uint8_t>(bytes);
    const auto count=native::artifact::take_u32(record);
    const auto slots=native::artifact::take_u32(record);
    const auto result=native::artifact::take_u32(record);
    const auto dependencies=native::artifact::take_u32(record);
    if (!count || count>1024 || record.size()!=4*count)
        throw Error("invalid compact AOT seed code length");
    const auto menu=project_menu_definition(form.ast);
    auto expected=menu ? std::optional(native::compile_pair_program(*menu))
                       : native::compile_closed_pair_expression(form.ast);
    if (!expected || expected->saved_phase_entry || !expected->ordinary_lexical_entry ||
        expected->words.size()!=count || expected->slots!=slots ||
        expected->result_slot!=result || expected->dependencies!=dependencies)
        throw Error("compact AOT seed code metadata does not match verification");
#ifdef LAXIS_COMPILED_AOT_ENVELOPE
    if (!laxis_reader_aot_words_equal(record.data(),expected->words.data(),0,record.size()))
        throw Error("compact AOT seed code does not match verification");
#else
    std::vector<std::uint32_t> emitted;
    emitted.reserve(count);
    for (const auto word:expected->words) {
        const auto candidate=native::artifact::take_u32(record);
        if (candidate!=word) throw Error("compact AOT seed code does not match verification");
        emitted.push_back(candidate);
    }
    expected->words=std::move(emitted);
#endif
    if (menu) {
        Action action{*menu,{},Verified{*menu,std::move(*expected)},true,{"choose-action"}};
        action.projected_menu=true;
        return action;
    }
    Action action{form.ast,{},Verified{form.ast,std::move(*expected)},false};
    if (headed(form.ast,"if")) action.required_members.insert("member?");
    action.local_wiki_loader=native_pair::literal_wiki_startup_call(form.ast);
    if (const auto member=compact_studio_startup_target(form.ast); !member.empty())
        action.required_members.emplace(member);
    return action;
}

Action authenticate_compact_expression(const Form& form,const Value& encoded,bool extended) {
    if (!compact_expression(form,extended)) throw Error("compact AOT source is not an audited expression");
    const auto start=form.expression_begin();
    const auto fields=list(encoded);
    authenticate_compact_position(form,fields,5);
    const auto data=octets(fields[4]);
    const auto magic=native::artifact::expression_magic;
    if (!native::artifact::has_magic(data,magic)) throw Error("wrong compact AOT artifact kind");
    auto header=std::span<const std::uint8_t>(data).subspan(magic.size());
    const auto size=native::artifact::take_u32(header);
    constexpr unsigned rest=4*sizeof(std::uint32_t);
    if (size!=form.end-start || header.size()<rest+size ||
        std::string_view(reinterpret_cast<const char*>(header.data()+rest),size)!=form.source.substr(start,size))
        throw Error("compact AOT artifact source differs from trusted unit");
    auto verified=native::verify_pair_machine_program(data,magic,true);
    if (verified.source!=form.ast || verified.program.saved_phase_entry || !verified.program.ordinary_lexical_entry)
        throw Error("expected verified compact ordinary lexical activation");
    // Code has already been checked. Use the independent physical source tree
    // for diagnostics, including nested operand spans, not the fragment parse.
    verified.source=form.ast;
    return {form.ast,{},std::move(verified),false};
}

bool named_index_leaf(const Value& source) {
    if (!headed(source,"defn") || !is_list(source)) return false;
    const auto forms=list(source);
    if (forms.size()!=4 || !is_list(forms[2]) || !headed(forms[3],"at") || !is_list(forms[3]))
        return false;
    const auto* name=std::get_if<Symbol>(&forms[1].data);
    if (!name || name->lexical_context || name->name()=="at") return false;
    const auto args=list(forms[3]);
    const auto parameters=list(forms[2]);
    return args.size()==3 && parameters.size()<=8 && std::holds_alternative<Symbol>(args[1].data) &&
        std::holds_alternative<std::int64_t>(args[2].data) &&
        std::find(parameters.begin(),parameters.end(),args[1])!=parameters.end() &&
        std::find(parameters.begin(),parameters.end(),Value(Symbol{"at"}))==parameters.end() &&
        std::all_of(parameters.begin(),parameters.end(),[](const Value& parameter) {
            const auto* id=std::get_if<Symbol>(&parameter.data);
            return id && !id->lexical_context && !id->name().starts_with('&');
        });
}

using PeerSignatures=std::map<std::string,int,std::less<>>;
constexpr int unique_unit_data=-2;
PeerSignatures intra_unit_peer_signatures(std::span<const Form> forms) {
    PeerSignatures result;
    for (const auto& form:forms) {
        if (!is_list(form.ast)) continue;
        const auto parts=list(form.ast);
        if (parts.size()<2) continue;
        const auto* op=std::get_if<Symbol>(&parts[0].data);
        const auto* name=std::get_if<Symbol>(&parts[1].data);
        if (!op || !name || op->lexical_context || name->lexical_context) continue;
        static constexpr std::string_view binders[]{
            "defn","def","defmacro","defgeneric","defclass","defsymbol","defoperative"};
        if (std::find(std::begin(binders),std::end(binders),op->name())==std::end(binders)) continue;
        auto [at,first]=result.try_emplace(name->name(),-1);
        if (!first) { at->second=-1; continue; }
        if (op->name()=="def" && parts.size()==3) {
            at->second=unique_unit_data;
            continue;
        }
        if (op->name()!="defn" || parts.size()<4 || !is_list(parts[2])) continue;
        const auto params=list(parts[2]);
        std::set<std::string> seen;
        if (params.size()<=native_pair::ordinary_entry_parameter_limit && std::all_of(params.begin(),params.end(),[&](const Value& v) {
            const auto* p=std::get_if<Symbol>(&v.data);
            return p && !p->lexical_context && !p->name().empty() &&
                !p->name().starts_with("&") && !p->name().starts_with(":") &&
                seen.emplace(p->name()).second;
        })) at->second=static_cast<int>(params.size());
    }
    return result;
}

struct OrdinaryPeersAt {
    PeerSignatures signatures;
    std::map<std::string,std::string,std::less<>> imports;
};
// Deliberately narrow direct imports. An importing source may contain only
// declarations and literal loads; every directly loaded unit must be a
// bounded declaration-only numeric leaf file. Do not admit transitive
// imports, forward loads, or ambiguous names into an ordinary peer plan.
OrdinaryPeersAt ordinary_peers_at(const CatalogLayout& layout,const std::string& unit,
                                 std::size_t index) {
    const auto& forms=layout.units.at(unit);
    OrdinaryPeersAt local{intra_unit_peer_signatures(forms),{}};
    if (forms.size()>legacy_action_limit) return local;
    std::set<std::string,std::less<>> loads;
    struct Import { std::string unit; int arity; std::size_t load_index; };
    std::map<std::string,Import,std::less<>> names;
    for (std::size_t i=0;i<forms.size();++i) {
        const auto& form=forms[i].ast;
        if (headed(form,"defn")) continue;
        if (!headed(form,"load") || !is_list(form)) return local;
        const auto call=list(form);
        if (call.size()!=2) return local;
        const auto* path=std::get_if<Text>(&call[1].data);
        if (!path) return local;
        const auto& key=*path->storage;
        const auto dep=layout.units.find(key);
        if (dep==layout.units.end() || dep->second.empty() || dep->second.size()>32 ||
            !loads.insert(key).second || loads.size()>8) return local;
        const auto signatures=intra_unit_peer_signatures(dep->second);
        if (signatures.size()!=dep->second.size()) return local;
        for (const auto& imported:dep->second) {
            if (!numeric_definition(imported.ast)) return local;
            const auto parts=list(imported.ast);
            if (parts.size()!=4 || !numeric_leaf(parts[3],list(parts[2]))) return local;
            const auto& name=symbol(parts[1]);
            const auto signature=signatures.find(name);
            if (signature==signatures.end() || signature->second<0 ||
                local.signatures.contains(name) || !names.try_emplace(name,Import{key,signature->second,i}).second)
                return local;
        }
    }
    const auto& caller=forms[index].ast;
    if (!is_list(caller)) return local;
    const auto definition=list(caller);
    if (definition.size()!=4 || !is_list(definition[2]) || !is_list(definition[3])) return local;
    const auto call=list(definition[3]);
    if (call.empty()) return local;
    const auto* op=std::get_if<Symbol>(&call.front().data);
    if (!op || op->lexical_context) return local;
    const auto found=names.find(op->name());
    if (found==names.end() || found->second.load_index>=index ||
        call.size()-1!=static_cast<std::size_t>(found->second.arity)) return local;
    const auto params=list(definition[2]);
    if (!std::all_of(call.begin()+1,call.end(),[&](const Value& arg){return numeric_leaf(arg,params);}))
        return local;
    local.signatures.emplace(op->name(),found->second.arity);
    local.imports.emplace(op->name(),found->second.unit);
    return local;
}

struct OrdinaryUnitPlan {
    std::set<std::string> members;
    std::set<std::string> data;
};

OrdinaryUnitPlan checked_ordinary_unit_plan(const Value& source,const PeerSignatures& declarations,
                                           std::string_view failed_operator={}) {
    using Kind=native_pair::LexicalControlSite::Kind;
    if (!headed(source,"defn")) throw Error("ordinary artifact needs a named source-unit declaration");
    const auto def=list(source);
    if (def.size()<4 || !is_list(def[2])) throw Error("malformed named ordinary source");
    const auto owner=symbol(def[1]);
    const auto declared=declarations.find(owner);
    if (declared==declarations.end() || declared->second!=static_cast<int>(list(def[2]).size()))
        throw Error("ambiguous or unsupported ordinary declaration: "+owner);
    const auto control=native_pair::ordinary_lexical_control_plan(def[2],std::span(def).subspan(3));
    if (!control) throw Error("unsupported intra-unit ordinary lexical source");

    OrdinaryUnitPlan result;
    bool matched=failed_operator.empty();
    for (const auto& site:control->sites) {
        if (site.kind==Kind::ScopedNamedCapture) {
            const auto target=declarations.find(site.name);
            if (target==declarations.end() || target->second!=static_cast<int>(site.slot))
                throw Error("missing, ambiguous or non-unit lexical peer: "+site.name);
            if (site.name!=owner) result.members.emplace(site.name);
            matched|=site.name==failed_operator;
        } else if (site.kind==Kind::ScopedBuiltinCapture || site.kind==Kind::ScopedPrimitive ||
                   site.kind==Kind::Primitive || site.kind==Kind::WikiBuiltinGuard) {
            // Alias guards such as sequence-filter retain the original
            // operator symbol as the last source-path element.
            matched|=site.name==failed_operator ||
                (!failed_operator.empty() && !site.path.empty() &&
                 site.path.back()==Value(Symbol{std::string(failed_operator)}));
        }
    }
    if (!matched) throw Error("failed operator has no checked ordinary binding: "+std::string(failed_operator));

    // The old peer transport keeps its checking semantics. A zero-edge
    // declaration is newly admitted only as a closed, read-only lexical leaf:
    // verified direct earlier unit data may flow through the normal global
    // operand guard, never a new unchecked root write or evaluator route.
    if (result.members.empty()) {
        for (const auto& site:control->sites) {
            if (site.kind==Kind::GlobalRead) {
                // In the canonical reduce form, text+ is a first-class
                // operand, not an unchecked replacement for reduce itself.
                // Keep its ordinary live lookup so deliberate rebinding has
                // the same behavior as in the interpreter.
                if (site.name=="text+" && site.path.size()>=2) {
                    const auto& parent=site.path[site.path.size()-2];
                    if (headed(parent,"reduce")) {
                        const auto fold=list(parent);
                        if ((fold.size()==3 || fold.size()==4) && fold[1]==Value(Symbol{"text+"}))
                            continue;
                    }
                }
                const auto binding=declarations.find(site.name);
                if (binding==declarations.end() || binding->second!=unique_unit_data)
                    throw Error("ordinary leaf needs source-declared unit data: "+site.name);
                result.data.emplace(site.name);
            }
            if (site.kind==Kind::GlobalAssignment || site.kind==Kind::GlobalAssignmentGuard ||
                site.kind==Kind::ScopedEvalInvoke || site.kind==Kind::ScopedStageInvoke ||
                (site.kind==Kind::ScopedBuiltinCapture &&
                 (site.name=="eval" || site.name=="native-ir" || site.name=="native-emit-ir")))
                throw Error("ordinary leaf cannot use an unchecked global write or evaluator: "+site.name);
        }
    }
    return result;
}

Action authenticate_form(const Form& form,const Value& encoded,const std::string& origin,
                         std::span<const Value> canonical_promises,bool extended,
                         const PeerSignatures* peers=nullptr) {
    const auto fields=list(encoded);
    if (fields.size()!=2) throw Error("invalid AOT action");
    if (headed(form.ast,"load")) {
        const auto call=list(form.ast);
        if (call.size()!=2 || fields[0]!=Value(Symbol{"load"}) || fields[1]!=call[1])
            throw Error("AOT load differs from source");
        const auto target=as_text(call[1]);
        if (!checked_native_load_name(target) && !checked_native_module_path(target))
            throw Error("unsupported AOT source-load path");
        return {form.ast,target,{},false};
    }
    if (fields[0]==Value(Symbol{"binding-reference"})) {
        const auto definition=headed(form.ast,"def") ? list(form.ast) : List{};
        const auto* name=definition.size()==3 ? std::get_if<Symbol>(&definition[1].data) : nullptr;
        const auto* target=definition.size()==3 ? std::get_if<Symbol>(&definition[2].data) : nullptr;
        if (!name || !target || name->lexical_context || target->lexical_context)
            throw Error("invalid AOT binding reference source");
        const auto& destination=name->name();
        const auto& source=target->name();
        constexpr std::string_view tree="red-black-tree";
        constexpr std::array<std::string_view,15> suffixes={
            "", "?", "-size", "-empty?", "-from-pairs", "-get", "-contains?", "-set",
            "-remove", "-keys", "-values", "-items", "-min", "-max", "-valid?"};
        const auto valid_tree=[&] {
            if (!destination.starts_with(tree)) return false;
            const auto suffix=std::string_view(destination).substr(tree.size());
            return std::find(suffixes.begin(),suffixes.end(),suffix)!=suffixes.end() &&
                source=="sorted-dictionary"+std::string(suffix);
        };
        if ((!(destination=="vector-length" && source=="vector-size") && !valid_tree() &&
            !layout_source_reference(form.ast)) ||
            fields[1]!=Value(source))
            throw Error("AOT binding reference does not match the source");
        Action action{form.ast};
        action.binding_reference=std::pair{destination,source};
        return action;
    }
    if (fields[0]==Value(Symbol{"compact-artifact"})) return authenticate_compact_expression(form,fields[1],extended);
    if (fields[0]==Value(Symbol{"compact-seed"})) return authenticate_compact_seed(form,fields[1]);
    const bool compact_peer=fields[0]==Value(Symbol{"compact-peer-declaration"});
    if (compact_peer || fields[0]==Value(Symbol{"compact-declaration"})) {
        if (!compact_declaration(form,extended)) throw Error("compact AOT source is not an audited declaration");
        const auto parts=list(fields[1]);
        authenticate_compact_position(form,parts,5);
        if (const auto rhs=root_definition_rhs(form)) {
            if (compact_peer) throw Error("peer artifact cannot initialize a value");
            const auto source=rhs->source.substr(rhs->begin,rhs->end-rhs->begin);
            return authenticate_definition_value(form,Form{rhs->ast,source,0,source.size()},parts[4],origin);
        }
        const auto start=form.expression_begin();
        const auto source=form.source.substr(start,form.end-start);
        auto action=authenticate_form(Form{form.ast,source,0,source.size()},
                                      Value(List{Symbol{compact_peer ? "peer-artifact" : "artifact"},parts[4]}),
                                      origin,canonical_promises,false,peers);
        const bool named=action.definition && action.artifact && !action.artifact->initializer &&
            !action.artifact->program.saved_phase_entry;
        const auto* initializer=action.declaration_group.size()==1 && action.declaration_group.front().initializer
            ? &*action.declaration_group.front().initializer : nullptr;
        const bool inert=initializer && (wiki_table_definition(form.ast)
            ? initializer->wiki_tables : initializer->literal_binding);
        if (!(named || inert)) throw Error("unexpected compact declaration activation mode");
        return action;
    }
    if (native_pair::literal_wiki_startup_call(form.ast))
        throw Error("Wiki startup requires compact authenticated transport");
    if (fields[0]==Value(Symbol{"peer-artifact"})) {
        if (!peers) throw Error("ordinary artifact requires trusted unit declaration signatures");
        auto dependencies=checked_ordinary_unit_plan(form.ast,*peers);
        const auto data=octets(fields[1]);
        auto verified=native::verify_pair_machine_program(data,native::artifact::magic,false,origin,false,true);
        const auto magic=native::artifact::magic.size();
        auto header=std::span<const std::uint8_t>(data).subspan(magic);
        const auto length=native::artifact::take_u32(header);
        constexpr auto rest=4*sizeof(std::uint32_t);
        if (verified.source!=form.ast || length!=form.end || header.size()<rest+length ||
            !form.matches_legacy_padded({reinterpret_cast<const char*>(header.data()+rest),length}))
            throw Error("intra-unit peer artifact differs from trusted source");
        verified.source=form.ast;
        Action action{form.ast,{},std::move(verified),true,std::move(dependencies.members)};
        action.intra_unit_peer_fallback=true;
        action.required_lexical_data=std::move(dependencies.data);
        return action;
    }
    if (fields[0]!=Value(Symbol{"artifact"})) throw Error("missing AOT artifact");
    if (const auto projected=NativePairTraceAccess::budget_force_projection(form.ast)) {
        auto machine=native::verify_pair_machine_program(octets(fields[1]),native::artifact::magic,false);
        if (machine.source!=*projected || !machine.program.ordinary_lexical_entry ||
            machine.initializer || machine.program.saved_phase_entry)
            throw Error("budgeted Force artifact differs from its authenticated projection");
        Action result{form.ast,{},std::move(machine)};
        result.budget_closure=true;
        return result;
    }
    if (const auto split=split_inline_declaration_do(form)) {
        const auto bytes=octets(fields[1]);
        if (!native::artifact::has_magic(bytes,inline_declaration_do_magic))
            throw Error("missing inline declaration record");
        auto payload=std::span<const std::uint8_t>(bytes).subspan(inline_declaration_do_magic.size());
        const auto declaration_size=native::artifact::take_u32(payload);
        if (!declaration_size || declaration_size>=payload.size())
            throw Error("invalid inline declaration record length");
        const auto declaration=payload.first(declaration_size);
        payload=payload.subspan(declaration_size);
        // Verify the exact original declaration record and separately verify the
        // independently emitted native tail. Neither source expression is evaluated.
        auto verified_declaration=[&]() -> Verified {
            if (headed(split->declaration.ast,"defn")) {
                const auto magic=native::artifact::magic;
                if (!native::artifact::has_magic(declaration,magic))
                    throw Error("missing inline named definition");
                auto header=declaration.subspan(magic.size());
                const auto size=native::artifact::take_u32(header);
                constexpr auto rest=4*sizeof(std::uint32_t);
                if (header.size()<rest+size || !split->declaration.matches_legacy_padded(
                    {reinterpret_cast<const char*>(header.data()+rest),size}))
                    throw Error("inline named definition differs from original source");
                auto definition=native::verify_pair_machine_program(declaration,magic,false,origin);
                if (definition.source!=split->declaration.ast || definition.program.arity!=1 ||
                    definition.initializer || definition.program.saved_phase_entry)
                    throw Error("invalid inline named definition");
                definition.source=split->declaration.ast;
                return definition;
            }
            List encoded;
            encoded.reserve(declaration.size());
            for (auto byte:declaration) encoded.emplace_back(std::int64_t(byte));
            auto initializer=authenticate_pure_initializer(split->declaration,Value(std::move(encoded)));
            if (initializer.size()!=1 || !initializer.front().initializer)
                throw Error("invalid inline inert declaration");
            return std::move(initializer.front());
        }();
        const auto magic=native::artifact::expression_magic;
        if (!native::artifact::has_magic(payload,magic)) throw Error("missing inline declaration native tail");
        auto header=payload.subspan(magic.size());
        const auto size=native::artifact::take_u32(header);
        constexpr auto rest=4*sizeof(std::uint32_t);
        if (size!=split->tail_source.size() || header.size()<rest+size ||
            std::string_view(reinterpret_cast<const char*>(header.data()+rest),size)!=split->tail_source)
            throw Error("inline declaration tail differs from the original");
        auto tail=native::verify_pair_machine_program(payload,magic,true,origin);
        if (tail.source!=split->tail || !tail.program.ordinary_lexical_entry ||
            tail.program.saved_phase_entry)
            throw Error("invalid inline declaration activation mode");
        Action result{form.ast,{},std::move(tail)};
        result.inline_definition=std::move(verified_declaration);
        return result;
    }
    if (const auto rhs=root_definition_rhs(form))
        return authenticate_definition_value(form,*rhs,fields[1],origin);
    if (inert_literal_definition(form.ast) || original_pure_initializer(form.ast) || original_meta_template(form.ast) ||
        form.ast==original_layout_container_group()[1])
        return {form.ast,{},{},false,{},{},authenticate_pure_initializer(form,fields[1])};
    // Generic definitions are inert declarations. Method bodies are still
    // independently verified machine code, installed against live class and
    // generic identities by checked activation.
    if (headed(form.ast,"defgeneric")) {
        const auto declaration=native::artifact::module_initializer(form.ast);
        if (!declaration || !declaration->generic_arity)
            throw Error("invalid authenticated generic declaration");
        return {form.ast,{},{},false,{},{},authenticate_pure_initializer(form,fields[1])};
    }
    if (headed(form.ast,"defmethod")) {
        const auto bytes=octets(fields[1]);
        const auto magic=native::artifact::mixed_module_magic;
        if (!native::artifact::has_magic(bytes,magic)) throw Error("expected native method record");
        auto header=std::span<const std::uint8_t>(bytes).subspan(magic.size());
        const auto size=native::artifact::take_u32(header);
        if (native::artifact::take_u32(header)!=1 || size!=form.end || size>header.size() ||
            !form.matches_legacy_padded({reinterpret_cast<const char*>(header.data()),size}))
            throw Error("native method source differs from the original");
        auto staged=native::verify_pair_file_artifact(bytes);
        if (staged.size()!=1 || staged.front().source!=form.ast ||
            !staged.front().initializer || !staged.front().initializer->method)
            throw Error("invalid authenticated method declaration");
        // Preserve the actual file's independently parsed declaration origin.
        staged.front().source=form.ast;
        return {form.ast,{},{},false,{},{},std::move(staged)};
    }
    std::set<std::string> required_members;
    const auto admit_member=[&](auto predicate) {
        required_members.clear();
        return predicate(form.ast,required_members);
    };
    const bool member_definition=admit_member(original_lazy_sequence) || admit_member(original_lazy_matrix) ||
        admit_member(original_egraph_definition) || admit_member(original_derivative) ||
        admit_member(original_partial_eval) || admit_member(original_meta_attribute_or_property) ||
        admit_member(original_meta_optimizer) || admit_member(original_control_definition) ||
        admit_member(original_parallel_or_lazy) || admit_member(original_meta_staging) ||
        admit_member(complex_definition) || admit_member(sequence_definition) ||
        admit_member(linalg_definition) || admit_member(editor_definition) ||
        admit_member(layout_or_closure_definition) || admit_member(ui_or_meta_definition) ||
        admit_member([](const Value& source,std::set<std::string>& members) {
            static const auto declaration=read_one(R"LAXIS(
                (defn laxis-check-runtime ()
                    (map (fn (check) (assert-equal true (at check 1))) (laxis-runtime-checks))
                    true))LAXIS");
            if (source==declaration) {
                members.insert("laxis-runtime-checks");
                return true;
            }
            static const auto alien_member=read_one(R"LAXIS(
                (defn alien-member? (value items)
                    (if (null? items) false
                        (if (alien-equal? value (car items)) true (alien-member? value (cdr items))))))LAXIS");
            static const auto alien_find=read_one(R"LAXIS(
                (defn alien-find (id records)
                    (if (null? records) nil
                        (if (alien-equal? id (car (car records))) (car records) (alien-find id (cdr records))))))LAXIS");
            if (source==alien_member || source==alien_find) {
                members.insert("alien-equal?");
                return true;
            }
            static const auto alien_unique=read_one(R"LAXIS(
                (defn alien-unique? (items)
                    (if (null? items) true
                        (if (alien-member? (car items) (cdr items)) false (alien-unique? (cdr items))))))LAXIS");
            if (source==alien_unique) {
                members.insert("alien-member?");
                return true;
            }
            static const auto alien_id_list=read_one("(defn alien-id-list? (value) "
                "(if (list? value) (if (alien-all? alien-id? value) (alien-unique? value) false) false))");
            if (source==alien_id_list) {
                members={"alien-all?","alien-id?","alien-unique?"};
                return true;
            }
            static const auto alien_edit=read_one(R"LAXIS(
    (defn alien-edit? (edit)
    (if (list? edit)
        (if (= (length edit) 6)
            (if (alien-id? (car edit))
                (if (alien-id? (at edit 1))
                    (if (alien-id-list? (at edit 2))
                        (if (alien-id-list? (at edit 3))
                            (if (alien-value? (at edit 4)) (alien-value? (at edit 5)) false) false) false) false) false) false) false)))LAXIS");
            static const auto alien_state_entry=read_one(R"LAXIS(
    (defn alien-state-entry? (entry)
    (if (list? entry)
        (if (= (length entry) 2) (if (alien-id? (car entry)) (alien-value? (at entry 1)) false) false) false)))LAXIS");
            if (source==alien_edit || source==alien_state_entry) {
                members={"alien-id?","alien-value?"};
                if (source==alien_edit) members.insert("alien-id-list?");
                return true;
            }
            static const auto alien_records=read_one(R"LAXIS(
    (defn alien-records? (records predicate)
    (if (list? records)
        (if (alien-all? predicate records) (alien-unique? (map car records)) false) false)))LAXIS");
            static const auto alien_references=read_one(R"LAXIS(
    (defn alien-references (edit)
    (append (at edit 2) (at edit 3))))LAXIS");
            if (source==alien_records) {
                members={"alien-all?","alien-unique?"};
                return true;
            }
            if (source==alien_references) return true;
            static const auto alien_visit=read_one(R"LAXIS(
(defn alien-visit (id records visiting ordered)
    (if (alien-member? id ordered) (list true ordered)
        (if (alien-member? id visiting) (list false 'dependency-cycle id)
            (let ((edit (alien-find id records)))
                (if (null? edit) (list false 'missing-edit id)
                    (let ((result (alien-visit-many (alien-references edit) records (cons id visiting) ordered)))
                        (if (car result) (list true (append (at result 1) (list id))) result))))))))LAXIS");
            static const auto alien_visit_many=read_one(R"LAXIS(
(defn alien-visit-many (ids records visiting ordered)
    (if (null? ids) (list true ordered)
        (let ((result (alien-visit (car ids) records visiting ordered)))
            (if (car result) (alien-visit-many (cdr ids) records visiting (at result 1)) result)))))LAXIS");
            if (source==alien_visit) {
                members={"alien-member?","alien-find","alien-references","alien-visit-many"};
                return true;
            }
            if (source==alien_visit_many) {
                members={"alien-visit"};
                return true;
            }
            static const auto alien_closure=read_one(R"LAXIS(
(defn alien-closure (records ids)
    (if (alien-records? records alien-edit?)
        (if (alien-id-list? ids) (alien-visit-many ids records nil nil) (list false 'invalid-selection))
        (list false 'invalid-edit-records))))LAXIS");
            if (source==alien_closure) {
                members={"alien-records?","alien-edit?","alien-id-list?","alien-visit-many"};
                return true;
            }
            static const auto alien_order_visit=read_one(R"LAXIS(
(defn alien-order-visit (id graph visiting ordered)
    (if (alien-member? id visiting) (list false 'dependency-cycle id)
        (if (alien-member? id ordered) (list true ordered)
            (let ((entry (alien-find id graph)))
                (if (null? entry) (list false 'missing-dependency id)
                    (let ((result (alien-order-many (at entry 1) graph (cons id visiting) ordered)))
                        (if (car result) (list true (append (at result 1) (list id))) result))))))))LAXIS");
            static const auto alien_order_many=read_one(R"LAXIS(
(defn alien-order-many (ids graph visiting ordered)
    (if (null? ids) (list true ordered)
        (let ((result (alien-order-visit (car ids) graph visiting ordered)))
            (if (car result) (alien-order-many (cdr ids) graph visiting (at result 1)) result)))))LAXIS");
            static const auto alien_order=read_one(R"LAXIS(
(defn alien-order (ids graph)
    (alien-order-many ids graph nil nil)))LAXIS");
            if (source==alien_order_visit) {
                members={"alien-member?","alien-find","alien-order-many"};
                return true;
            }
            if (source==alien_order_many) {
                members={"alien-order-visit"};
                return true;
            }
            if (source==alien_order) {
                members={"alien-order-many"};
                return true;
            }
            static const auto alien_ancestor_step=read_one(R"LAXIS(
(defn alien-ancestor-step? (ancestor descendant records visited)
    (if (alien-member? descendant visited) false
        (let ((edit (alien-find descendant records)))
            (if (null? edit) false
                (if (alien-member? ancestor (at edit 2)) true
                    (alien-any-ancestor? ancestor (at edit 2) records (cons descendant visited))))))))LAXIS");
            static const auto alien_any_ancestor=read_one(R"LAXIS(
(defn alien-any-ancestor? (ancestor parents records visited)
    (if (null? parents) false
        (if (alien-ancestor-step? ancestor (car parents) records visited) true
            (alien-any-ancestor? ancestor (cdr parents) records visited)))))LAXIS");
            static const auto alien_ancestor=read_one(R"LAXIS(
(defn alien-ancestor? (ancestor descendant records)
    (if (alien-equal? ancestor descendant) false (alien-ancestor-step? ancestor descendant records nil))))LAXIS");
            if (source==alien_ancestor_step) {
                members={"alien-member?","alien-find","alien-any-ancestor?"};
                return true;
            }
            if (source==alien_any_ancestor) {
                members={"alien-ancestor-step?"};
                return true;
            }
            if (source==alien_ancestor) {
                members={"alien-equal?","alien-ancestor-step?"};
                return true;
            }
            static const auto alien_history=read_one(R"LAXIS(
(defn alien-history (entity records)
    (filter (fn (edit) (alien-equal? entity (at edit 1))) records)))LAXIS");
            static const auto alien_state_get=read_one(R"LAXIS(
(defn alien-state-get (entity state)
    (let ((entry (alien-find entity state)))
        (if (null? entry) '(absent) (at entry 1)))))LAXIS");
            if (source==alien_history) {
                members={"alien-equal?"};
                return true;
            }
            if (source==alien_state_get) {
                members={"alien-find"};
                return true;
            }
            static const auto alien_state_put=read_one(R"LAXIS(
(defn alien-state-put (entity value state)
    (if (null? state) (list (list entity value))
        (if (alien-equal? entity (car (car state))) (cons (list entity value) (cdr state))
            (cons (car state) (alien-state-put entity value (cdr state)))))))LAXIS");
            if (source==alien_state_put) {
                members={"alien-equal?"};
                return true;
            }
            static const auto alien_replay=read_one(R"LAXIS(
(defn alien-replay (ids records state owners)
    (if (null? ids) (list true state)
        (let ((edit (alien-find (car ids) records)))
            (let ((entity (at edit 1)) (before (at edit 4)) (after (at edit 5)))
                (let ((current (alien-state-get entity state)) (owner (alien-find entity owners)))
                    (if (alien-equal? current after)
                        (alien-replay (cdr ids) records state owners)
                        (if (alien-equal? current before)
                            (if (if (null? owner) true (alien-ancestor? (at owner 1) (car ids) records))
                                (alien-replay (cdr ids) records (alien-state-put entity after state)
                                    (alien-state-put entity (car ids) owners))
                                (list false 'concurrent-edit entity (at owner 1) (car ids)))
                            (list false 'precondition-conflict entity (car ids) before current)))))))))LAXIS");
            if (source==alien_replay) {
                members={"alien-find","alien-state-get","alien-equal?","alien-ancestor?","alien-state-put"};
                return true;
            }
            static const auto alien_plan=read_one(R"LAXIS(
(defn alien-plan (records selected baseline)
    (if (alien-records? baseline alien-state-entry?)
        (let ((closure (alien-closure records selected)))
            (if (car closure)
                (let ((result (alien-replay (at closure 1) records baseline nil)))
                    (if (car result) (list true (at closure 1) (at result 1)) result))
                closure))
        (list false 'invalid-baseline))))LAXIS");
            if (source==alien_plan) {
                members={"alien-records?","alien-state-entry?","alien-closure","alien-replay"};
                return true;
            }
            static const auto alien_three_way_lists=read_one(R"LAXIS(
(defn alien-three-way-lists (base ours theirs path index)
    (if (null? base) (list true nil)
        (let ((head (alien-three-way-step (car base) (car ours) (car theirs) (append path (list index)))))
            (if (car head)
                (let ((tail (alien-three-way-lists (cdr base) (cdr ours) (cdr theirs) path (+ index 1))))
                    (if (car tail) (list true (cons (at head 1) (at tail 1))) tail))
                head)))))LAXIS");
            if (source==alien_three_way_lists) {
                members={"alien-three-way-step"};
                return true;
            }
            static const auto alien_three_way_shape=read_one(R"LAXIS(
(defn alien-three-way-shape? (base ours theirs)
    (if (list? base)
        (if (list? ours)
            (if (list? theirs)
                (if (null? base) false
                    (if (= (length base) (length ours))
                        (if (= (length base) (length theirs))
                            (if (alien-equal? (car base) (car ours)) (alien-equal? (car base) (car theirs)) false) false) false)) false) false) false)))LAXIS");
            if (source==alien_three_way_shape) {
                members={"alien-equal?"};
                return true;
            }
            if (source==original_alien_three_way_step()) {
                members={"alien-equal?","alien-all?","alien-declaration?","alien-merge-declaration","alien-three-way-shape?","alien-three-way-lists"};
                return true;
            }
            static const auto alien_three_way=read_one(R"LAXIS(
(defn alien-three-way (base ours theirs)
    (alien-three-way-step base ours theirs nil)))LAXIS");
            if (source==alien_three_way) {
                members={"alien-three-way-step"};
                return true;
            }
            static const auto alien_structural_replay=read_one(R"LAXIS(
(defn alien-structural-replay (ids records state)
    (if (null? ids) (list true state)
        (let ((edit (alien-find (car ids) records)))
            (let ((entity (at edit 1)) (before (at edit 4)) (after (at edit 5)))
                (let ((result (alien-three-way before (alien-state-get entity state) after)))
                    (if (car result)
                        (alien-structural-replay (cdr ids) records (alien-state-put entity (at result 1) state))
                        (list false 'merge-conflict entity (car ids) result))))))))LAXIS");
            if (source==alien_structural_replay) {
                members={"alien-find","alien-state-get","alien-three-way","alien-state-put"};
                return true;
            }
            static const auto alien_structural_plan=read_one(R"LAXIS(
(defn alien-structural-plan (records selected baseline)
    (if (alien-records? baseline alien-state-entry?)
        (let ((closure (alien-closure records selected)))
            (if (car closure)
                (let ((result (alien-structural-replay (at closure 1) records baseline)))
                    (if (car result) (list true (at closure 1) (at result 1)) result))
                closure))
        (list false 'invalid-baseline))))LAXIS");
            if (source==alien_structural_plan) {
                members={"alien-records?","alien-state-entry?","alien-closure","alien-structural-replay"};
                return true;
            }
            static const auto alien_validate_history=read_one(R"LAXIS(
(defn alien-validate-history (form)
    (if (list? form)
        (if (= (length form) 2)
            (if (eq? (car form) 'history)
                (let ((records (at form 1)))
                    (if (alien-records? records alien-edit?)
                        (let ((closure (alien-closure records (map car records))))
                            (if (car closure) (list true records) closure))
                        (list false 'invalid-edit-records)))
                (list false 'expected-history))
            (list false 'expected-history))
        (list false 'expected-history))))LAXIS");
            if (source==alien_validate_history) {
                members={"alien-records?","alien-edit?","alien-closure"};
                return true;
            }
            static const auto alien_plan_form=read_one(R"LAXIS(
(defn alien-plan-form (form)
    (if (list? form)
        (if (= (length form) 4)
            (if (eq? (car form) 'plan) (alien-plan (at form 1) (at form 2) (at form 3))
                (if (eq? (car form) 'structural-plan) (alien-structural-plan (at form 1) (at form 2) (at form 3)) (list false 'expected-plan)))
            (list false 'expected-plan))
        (list false 'expected-plan))))LAXIS");
            if (source==alien_plan_form) {
                members={"alien-plan","alien-structural-plan"};
                return true;
            }
            static const auto alien_distinct=read_one(R"LAXIS(
(defn alien-distinct (items)
    (if (null? items) nil
        (cons (car items) (alien-distinct (filter (fn (x) (not (alien-equal? x (car items)))) (cdr items)))))))LAXIS");
            if (source==alien_distinct) {
                members={"alien-equal?"};
                return true;
            }
            static const auto alien_name_predicate=read_one(R"LAXIS(
(defn alien-name? (value)
    (if (string? value)
        (if (> (text-length value) 0)
            (if (< (text-length value) 201)
                (alien-all? (fn (i) (text-contains? "abcdefghijklmnopqrstuvwxyzABCDEFGHIJKLMNOPQRSTUVWXYZ0123456789-_/." (text-slice value i (+ i 1)))) (range (text-length value))) false) false) false)))LAXIS");
            if (source==alien_name_predicate) {
                members={"alien-all?"};
                return true;
            }
            static const auto alien_path_predicate=read_one(R"LAXIS(
(defn alien-path? (value)
    (if (alien-name? value)
        (if (text-prefix? value "/") false
            (if (text-prefix? value "-") false
                (if (text-contains? value "..") false
                    (if (text-contains? value "//") false
                        (if (text-prefix? value ".git") false
                            (not (text-contains? value "/.git"))))))) false)))LAXIS");
            if (source==alien_path_predicate) {
                members={"alien-name?"};
                return true;
            }
            static const auto alien_gitdep=read_one(R"LAXIS(
(defn alien-gitdep (form)
    (if (list? form)
        (if (null? form) (list false 'invalid-gitdep)
            (if (eq? (car form) 'depends)
                (if (alien-all? alien-name? (cdr form))
                    (if (alien-unique? (cdr form)) (list true (cdr form)) (list false 'duplicate-dependency))
                    (list false 'invalid-branch-name))
                (list false 'invalid-gitdep)))
        (list false 'invalid-gitdep))))LAXIS");
            if (source==alien_gitdep) {
                members={"alien-all?","alien-name?","alien-unique?"};
                return true;
            }
            static const auto alien_line_predicate=read_one(R"LAXIS(
(defn alien-line? (value)
    (if (string? value)
        (if (text-contains? value "\n") false (not (text-contains? value "\r"))) false)))LAXIS");
            if (source==alien_line_predicate) {
                return true;
            }
            static const auto alien_anchor_predicate=read_one(R"LAXIS(
(defn alien-anchor? (value)
    (if (list? value)
        (if (= (length value) 3)
            (if (alien-path? (car value))
                (if (integer? (at value 1)) (if (> (at value 1) 0) (alien-line? (at value 2)) false) false) false) false) false)))LAXIS");
            if (source==alien_anchor_predicate) {
                members={"alien-path?","alien-line?"};
                return true;
            }
            static const auto alien_line_edit_predicate=read_one(R"LAXIS(
(defn alien-line-edit? (edit)
    (if (list? edit)
        (if (= (length edit) 6)
            (if (alien-id? (car edit))
                (if (alien-anchor? (list (at edit 1) (at edit 2) (at edit 3)))
                    (if (alien-line? (at edit 4))
                        (if (list? (at edit 5)) (alien-all? alien-anchor? (at edit 5)) false) false) false) false) false) false)))LAXIS");
            if (source==alien_line_edit_predicate) {
                members={"alien-id?","alien-anchor?","alien-line?","alien-all?"};
                return true;
            }
            static const auto alien_line_key=read_one(R"LAXIS(
(defn alien-line-key (edit) (list (at edit 1) (at edit 2))))LAXIS");
            if (source==alien_line_key) return true;
            static const auto alien_line_after=read_one(R"LAXIS(
(defn alien-line-after (edit) (list (at edit 1) (at edit 2) (at edit 4))))LAXIS");
            if (source==alien_line_after) return true;
            static const auto alien_line_edges=read_one(R"LAXIS(
(defn alien-line-edges (edit edits)
    (alien-distinct
        (reduce (fn (ids anchor)
            (append ids (map car (filter (fn (candidate)
                (if (alien-equal? (car candidate) (car edit)) false
                    (alien-equal? anchor (alien-line-after candidate)))) edits))))
            (at edit 5) nil))))LAXIS");
            if (source==alien_line_edges) {
                members={"alien-distinct","alien-equal?","alien-line-after"};
                return true;
            }
            static const auto alien_line_graph=read_one(R"LAXIS(
(defn alien-line-graph (edits)
    (map (fn (edit) (list (car edit) (alien-line-edges edit edits))) edits)))LAXIS");
            if (source==alien_line_graph) {
                members={"alien-line-edges"};
                return true;
            }
            static const auto alien_line_plan=read_one(R"LAXIS(
(defn alien-line-plan (edits selected)
    (if (alien-records? edits alien-line-edit?)
        (if (alien-id-list? selected)
            (let ((ordered (alien-order selected (alien-line-graph edits))))
                (if (car ordered)
                    (let ((chosen (map (fn (id) (alien-find id edits)) (at ordered 1))))
                        (if (alien-unique? (map alien-line-key chosen))
                            (list true chosen (alien-distinct (reduce (fn (acc edit) (append acc (at edit 5))) chosen nil)))
                            (list false 'overlapping-line-edits)))
                    ordered))
            (list false 'invalid-selection))
        (list false 'invalid-line-edits))))LAXIS");
            if (source==alien_line_plan) {
                members={"alien-records?","alien-line-edit?","alien-id-list?","alien-order","alien-line-graph","alien-find","alien-unique?","alien-line-key","alien-distinct"};
                return true;
            }
            static const auto alien_provider=read_one(R"LAXIS(
(defn alien-provider (form)
    (if (list? form)
        (if (> (length form) 2)
            (if (alien-member? (car form) '(def defn defmacro))
                (if (symbol? (at form 1)) (at form 1) nil) nil) nil) nil)))LAXIS");
            if (source==alien_provider) {
                members={"alien-member?"};
                return true;
            }
            static const auto alien_references_in=read_one(R"LAXIS(
(defn alien-references-in (form bound)
    (if (list? form)
        (if (null? form) nil
            (if (alien-member? (car form) '(quote quasiquote)) nil
                (if (alien-member? (car form) '(defn defmacro))
                    (if (> (length form) 3)
                        (if (list? (at form 2)) (alien-references-many (cdr (cdr (cdr form))) (append bound (at form 2))) nil) nil)
                    (if (eq? (car form) 'fn)
                        (if (> (length form) 2)
                            (if (list? (at form 1)) (alien-references-many (cdr (cdr form)) (append bound (at form 1))) nil) nil)
                        (if (eq? (car form) 'let) nil
                            (if (eq? (car form) 'def)
                                (alien-references-many (cdr (cdr form)) bound)
                                (alien-references-many form bound)))))))
        (if (symbol? form) (if (alien-member? form bound) nil (list form)) nil))))LAXIS");
            if (source==alien_references_in) {
                members={"alien-member?","alien-references-many"};
                return true;
            }
            if (source==original_alien_references_many()) {
                members={"alien-references-in"};
                return true;
            }
            static const auto alien_infer_edit=read_one(R"LAXIS(
(defn alien-infer-edit (edit edits forms)
    (let ((entry (alien-find (car edit) forms)))
        (if (null? entry) edit
            (let ((symbols (alien-references-in (at entry 1) nil)))
                (let ((providers (filter (fn (candidate)
                    (let ((form (alien-find (car candidate) forms)))
                        (if (null? form) false
                            (if (alien-equal? (car candidate) (car edit)) false
                                (let ((name (alien-provider (at form 1))))
                                    (if (null? name) false (alien-member? name symbols))))))) edits)))
                    (with-at edit 5 (alien-distinct (append (at edit 5) (map alien-line-after providers))))))))))LAXIS");
            if (source==alien_infer_edit) {
                members={"alien-find","alien-references-in","alien-equal?","alien-provider","alien-member?","alien-distinct","alien-line-after"};
                return true;
            }
            static const auto alien_infer_lines=read_one(R"LAXIS(
(defn alien-infer-lines (edits forms)
    (map (fn (edit) (alien-infer-edit edit edits forms)) edits)))LAXIS");
            if (source==alien_infer_lines) {
                members={"alien-infer-edit"};
                return true;
            }
            static const auto alien_file_entry_predicate=read_one(R"LAXIS(
(defn alien-file-entry? (entry)
    (if (list? entry)
        (if (= (length entry) 3)
            (if (alien-path? (car entry))
                (if (alien-member? (at entry 1) '("100644" "100755"))
                    (if (list? (at entry 2)) (alien-all? alien-line? (at entry 2)) false) false) false) false) false)))LAXIS");
            if (source==alien_file_entry_predicate) {
                members={"alien-path?","alien-member?","alien-all?","alien-line?"};
                return true;
            }
            static const auto alien_line_matches_predicate=read_one(R"LAXIS(
(defn alien-line-matches? (anchor files)
    (let ((file (alien-find (car anchor) files)) (number (at anchor 1)))
        (if (null? file) false
            (if (> number (length (at file 2))) false
                (alien-equal? (at (at file 2) (- number 1)) (at anchor 2)))))))LAXIS");
            if (source==alien_line_matches_predicate) {
                members={"alien-find","alien-equal?"};
                return true;
            }
            static const auto alien_replace_line=read_one(R"LAXIS(
(defn alien-replace-line (lines number value)
    (if (= number 1) (cons value (cdr lines))
        (cons (car lines) (alien-replace-line (cdr lines) (- number 1) value)))))LAXIS");
            if (source==alien_replace_line) {
                return true;
            }
            static const auto alien_apply_lines=read_one(R"LAXIS(
(defn alien-apply-lines (edits files)
    (if (null? edits) (list true files)
        (let ((edit (car edits)))
            (if (alien-line-matches? (list (at edit 1) (at edit 2) (at edit 3)) files)
                (alien-apply-lines (cdr edits)
                    (map (fn (file)
                        (if (alien-equal? (car file) (at edit 1))
                            (list (car file) (at file 1) (alien-replace-line (at file 2) (at edit 2) (at edit 4))) file)) files))
                (list false 'stale-line-anchor (car edit)))))))LAXIS");
            if (source==alien_apply_lines) {
                members={"alien-line-matches?","alien-equal?","alien-replace-line"};
                return true;
            }
            static const auto alien_materialize=read_one(R"LAXIS(
(defn alien-materialize (edits selected files)
    (if (alien-records? files alien-file-entry?)
        (let ((plan (alien-line-plan edits selected)))
            (if (car plan)
                (let ((result (alien-apply-lines (at plan 1) files)))
                    (if (car result)
                        (let ((missing (filter (fn (anchor) (not (alien-line-matches? anchor (at result 1)))) (at plan 2))))
                            (if (null? missing) (list true (at result 1)) (list false 'unsatisfied-line-dependencies missing)))
                        result))
                plan))
        (list false 'invalid-source-files))))LAXIS");
            if (source==alien_materialize) {
                members={"alien-records?","alien-file-entry?","alien-line-plan","alien-apply-lines","alien-line-matches?"};
                return true;
            }
            static const auto alien_join=read_one(R"LAXIS(
(defn alien-join (items separator)
    (if (null? items) "" (reduce (fn (a b) (text+ a separator b)) items))))LAXIS");
            if (source==alien_join) {
                return true;
            }
            static const auto alien_source_text=read_one(R"LAXIS(
(defn alien-source-text (lines)
    (if (null? lines) "" (text+ (alien-join lines "\n") "\n"))))LAXIS");
            if (source==alien_source_text) {
                members={"alien-join"};
                return true;
            }
            static const auto alien_text_suffix_predicate=read_one(R"LAXIS(
(defn alien-text-suffix? (value suffix)
    (let ((size (text-length value)) (suffix-size (text-length suffix)))
        (if (< size suffix-size) false
            (eq? (text-slice value (- size suffix-size) size) suffix)))))LAXIS");
            if (source==alien_text_suffix_predicate) {
                return true;
            }
            static const auto alien_workspace_name_predicate=read_one(R"LAXIS(
(defn alien-workspace-name? (name)
    (if (alien-path? name)
        (if (text-contains? name "/") false (if (text-prefix? name ".") false (not (alien-text-suffix? name ".")))) false)))LAXIS");
            if (source==alien_workspace_name_predicate) {
                members={"alien-path?","alien-text-suffix?"};
                return true;
            }
            static const auto alien_shell_quote=read_one(R"LAXIS(
(defn alien-shell-quote (value)
    (text+ "'" (reduce (fn (acc i)
        (let ((c (text-slice value i (+ i 1))))
            (text+ acc (if (eq? c "'") "'\\''" c)))) (range (text-length value)) "") "'")))LAXIS");
            if (source==alien_shell_quote) {
                return true;
            }
            static const auto alien_workspace_prefix=read_one(R"LAXIS(
(defn alien-workspace-prefix (name)
    (text+ "refs/alien/workspaces/" name)))LAXIS");
            if (source==alien_workspace_prefix) {
                return true;
            }
            static const auto alien_workspace_setup=read_one(R"LAXIS(
(defn alien-workspace-setup (name base)
    (let ((ref (alien-shell-quote (alien-workspace-prefix name))))
        (text+ "set -eu; ref=" ref "; git check-ref-format \"$ref\"; "
            "base=$(git rev-parse --verify " (alien-shell-quote (text+ base "^{commit}")) "); "
            "if git show-ref --verify --quiet \"$ref/current\"; then expected=$(git rev-parse --verify \"$ref/current\"); before=$expected; else expected=; before=$base; fi; "
            "pos=$(git rev-parse --verify \"$ref/position\" 2>/dev/null || true); tip=$(git rev-parse --verify \"$ref/tip\" 2>/dev/null || true); "))))LAXIS");
            if (source==alien_workspace_setup) {
                members={"alien-shell-quote","alien-workspace-prefix"};
                return true;
            }
            static const auto alien_lease_command=read_one(R"LAXIS(
(defn alien-lease-command (name expected position tip)
    (text+ "test \"$expected\" = " (alien-shell-quote expected) "; test \"$pos\" = " (alien-shell-quote position)
        "; test \"$tip\" = " (alien-shell-quote tip) "; ")))LAXIS");
            if (source==alien_lease_command) {
                members={"alien-shell-quote"};
                return true;
            }
            static const auto alien_branch_lease=read_one(R"LAXIS(
(defn alien-branch-lease (entry)
    (text+ "test \"$(git rev-parse --verify " (alien-shell-quote (text+ "refs/heads/" (car entry) "^{commit}")) ")\" = " (alien-shell-quote (at entry 2)) "; ")))LAXIS");
            if (source==alien_branch_lease) {
                members={"alien-shell-quote"};
                return true;
            }
            static const auto alien_branch_verify=read_one(R"LAXIS(
(defn alien-branch-verify (entry)
    (text+ (alien-shell-quote (text+ "verify refs/heads/" (car entry) " " (at entry 2))) " ")))LAXIS");
            if (source==alien_branch_verify) {
                members={"alien-shell-quote"};
                return true;
            }
            static const auto alien_transaction_command=read_one(R"LAXIS(
(defn alien-transaction-command (entries)
    (text+ "zero=$(printf '%s' \"$candidate\" | tr '0-9a-f' 0); empty=$(git mktree </dev/null); "
        "if [ -n \"$pos\" ]; then log=$(printf '%s\\n%s\\n' \"$before\" \"$candidate\" | git commit-tree \"$empty\" -p \"$pos\"); else log=$(printf '%s\\n%s\\n' \"$before\" \"$candidate\" | git commit-tree \"$empty\"); fi; "
        "journal=$ref/journal/$log; "
        "if [ -z \"$expected\" ]; then current_line=\"create $ref/current $candidate\"; else current_line=\"update $ref/current $candidate $expected\"; fi; "
        "{ printf '%s\\n' start \"$current_line\" \"update $ref/position $log ${pos:-$zero}\" \"update $ref/tip $log ${tip:-$zero}\" "
        "\"update $journal/record $log\" \"update $journal/before $before\" \"update $journal/after $candidate\" "
        (alien-join (map alien-branch-verify entries) "") " prepare commit; } | git update-ref --stdin; "
        "printf 'Alien workspace: %s\\nBefore: %s\\nAfter: %s\\nTransaction: %s\\n' \"$ref/current\" \"$before\" \"$candidate\" \"$log\"; ")))LAXIS");
            if (source==alien_transaction_command) {
                members={"alien-join","alien-branch-verify"};
                return true;
            }
            static const auto alien_compose_step=read_one(R"LAXIS(
(defn alien-compose-step (entry)
    (text+ "next=" (alien-shell-quote (at entry 2)) "; "
        "if [ \"$candidate\" != \"$next\" ]; then "
        "if result=$(git merge-tree --write-tree --name-only --no-messages \"$candidate\" \"$next\"); then :; else code=$?; "
        "if [ \"$code\" != 1 ] || [ \"$(printf '%s\\n' \"$result\" | sed '1d')\" != .gitdep ]; then printf '%s\\n' \"$result\" >&2; exit 1; fi; fi; "
        "tree=$(printf '%s\\n' \"$result\" | head -n 1); git cat-file -e \"$tree^{tree}\"; "
        "GIT_INDEX_FILE=$tmp/index git read-tree \"$tree\"; GIT_INDEX_FILE=$tmp/index git update-index --force-remove -- .gitdep; "
        "tree=$(GIT_INDEX_FILE=$tmp/index git write-tree); candidate=$(git commit-tree \"$tree\" -p \"$candidate\" -p \"$next\" -m 'Alien workspace composition'); fi; ")))LAXIS");
            if (source==alien_compose_step) {
                members={"alien-shell-quote"};
                return true;
            }
            static const auto alien_temp_index=read_one(R"LAXIS(
(defn alien-temp-index ()
    "tmp=$(mktemp -d); trap 'rm -rf -- \"$tmp\"' EXIT; "))LAXIS");
            if (source==alien_temp_index) {
                return true;
            }
            static const auto alien_compose_command=read_one(R"LAXIS(
(defn alien-compose-command (name base expected position tip entries)
    (text+ (alien-workspace-setup name base) (alien-lease-command name expected position tip)
        (alien-join (map alien-branch-lease entries) "") (alien-temp-index)
        "candidate=$base; "
        (alien-join (map alien-compose-step entries) "")
        "GIT_INDEX_FILE=$tmp/index git read-tree \"$candidate\"; GIT_INDEX_FILE=$tmp/index git update-index --force-remove -- .gitdep; tree=$(GIT_INDEX_FILE=$tmp/index git write-tree); "
        "candidate=$(git commit-tree \"$tree\" -p \"$candidate\" -m 'Alien workspace snapshot'); "
        (alien-transaction-command entries))))LAXIS");
            if (source==alien_compose_command) {
                members={"alien-workspace-setup","alien-lease-command","alien-join","alien-branch-lease","alien-temp-index","alien-compose-step","alien-transaction-command"};
                return true;
            }
            static const auto alien_file_write_command=read_one(R"LAXIS(
(defn alien-file-write-command (old new)
    (let ((path (car old)) (mode (at old 1)) (before (alien-source-text (at old 2))) (after (alien-source-text (at new 2))))
        (text+ "path=" (alien-shell-quote path) "; "
            "oldblob=$(printf '%s' " (alien-shell-quote before) " | git hash-object --stdin); "
            "actual=$(git ls-tree \"$base\" -- \"$path\"); "
            "test \"$actual\" = \"$(printf '%s blob %s\\t%s' " (alien-shell-quote mode) " \"$oldblob\" \"$path\")\"; "
            "newblob=$(printf '%s' " (alien-shell-quote after) " | git hash-object -w --stdin); "
            "GIT_INDEX_FILE=$tmp/index git update-index --cacheinfo " (alien-shell-quote mode) " \"$newblob\" \"$path\"; "))))LAXIS");
            if (source==alien_file_write_command) {
                members={"alien-source-text","alien-shell-quote"};
                return true;
            }
            static const auto alien_materialize_command=read_one(R"LAXIS(
(defn alien-materialize-command (name base expected position tip entries files projected)
    (text+ (alien-workspace-setup name base) (alien-lease-command name expected position tip)
        (alien-join (map alien-branch-lease entries) "") (alien-temp-index) "GIT_INDEX_FILE=$tmp/index git read-tree \"$base\"; "
        (alien-join (map (fn (file) (alien-file-write-command file (alien-find (car file) projected))) files) "")
        "tree=$(GIT_INDEX_FILE=$tmp/index git write-tree); candidate=$(git commit-tree \"$tree\" -p \"$base\" -m 'Alien anchored materialization'); "
        (alien-transaction-command entries))))LAXIS");
            if (source==alien_materialize_command) {
                members={"alien-workspace-setup","alien-lease-command","alien-join","alien-branch-lease","alien-temp-index","alien-file-write-command","alien-find","alien-transaction-command"};
                return true;
            }
            static const auto alien_travel_query=read_one(R"LAXIS(
(defn alien-travel-query (name redo)
    (text+ "set -eu; ref=" (alien-shell-quote (alien-workspace-prefix name)) "; "
        "old=$(git rev-parse --verify \"$ref/current\"); pos=$(git rev-parse --verify \"$ref/position\" 2>/dev/null || true); tip=$(git rev-parse --verify \"$ref/tip\"); "
        (if redo
            "if [ -n \"$pos\" ]; then log=$(git rev-list --first-parent --reverse \"$tip\" \"^$pos\" | head -n 1); else log=$(git rev-list --first-parent --reverse \"$tip\" | head -n 1); fi; test -n \"$log\"; next=$log; "
            "test -n \"$pos\"; log=$pos; next=$(git rev-parse --verify \"$log^1\" 2>/dev/null || true); ")
        "before=$(git rev-parse --verify \"$ref/journal/$log/before\"); after=$(git rev-parse --verify \"$ref/journal/$log/after\"); "
        "test \"$old\" = " (if redo "\"$before\"" "\"$after\"") "; "
        "printf '%s\\n' \"$old\" \"${pos:-absent}\" \"$tip\" \"$log\" \"${next:-absent}\" \"$before\" \"$after\"; ")))LAXIS");
            if (source==alien_travel_query) {
                members={"alien-shell-quote","alien-workspace-prefix"};
                return true;
            }
            static const auto alien_travel_command=read_one(R"LAXIS(
(defn alien-travel-command (name old position tip log next before after redo)
    (let ((ref (alien-shell-quote (alien-workspace-prefix name))))
        (text+ "set -eu; ref=" ref "; old=" (alien-shell-quote old) "; pos=" (alien-shell-quote position)
            "; tip=" (alien-shell-quote tip) "; log=" (alien-shell-quote log) "; next=" (alien-shell-quote next)
            "; before=" (alien-shell-quote before) "; after=" (alien-shell-quote after) "; "
            "target=" (if redo "$after" "$before") "; "
            "test \"$old\" = " (if redo "\"$before\"" "\"$after\"") "; "
            "if [ -z \"$next\" ]; then movement=\"delete $ref/position $pos\"; elif [ -z \"$pos\" ]; then movement=\"create $ref/position $next\"; else movement=\"update $ref/position $next $pos\"; fi; "
            "printf '%s\\n' start \"verify $ref/tip $tip\" \"verify $ref/journal/$log/before $before\" \"verify $ref/journal/$log/after $after\" "
            "\"update $ref/current $target $old\" \"$movement\" prepare commit | git update-ref --stdin; git rev-parse \"$ref/current\"; "))))LAXIS");
            if (source==alien_travel_command) {
                members={"alien-shell-quote","alien-workspace-prefix"};
                return true;
            }
            static const auto alien_plan_paths=read_one(R"LAXIS(
(defn alien-plan-paths (plan)
    (alien-distinct (append (map (fn (edit) (at edit 1)) (at plan 1)) (map car (at plan 2))))))LAXIS");
            if (source==alien_plan_paths) {
                members={"alien-distinct"};
                return true;
            }
            static const auto alien_parameter_list_predicate=read_one(R"LAXIS(
(defn alien-parameter-list? (value)
    (if (list? value)
        (if (alien-all? symbol? value)
            (if (alien-unique? value)
                (alien-all? (fn (name) (not (text-prefix? (text+ name) "&"))) value) false) false) false)))LAXIS");
            if (source==alien_parameter_list_predicate) {
                members={"alien-all?","alien-unique?"};
                return true;
            }
            static const auto alien_parameter_gaps=read_one(R"LAXIS(
(defn alien-parameter-gaps (base changed pending)
    (if (null? base) (list true (list (append pending changed)))
        (if (null? changed) (list false 'parameter-removed)
            (if (alien-equal? (car base) (car changed))
                (let ((tail (alien-parameter-gaps (cdr base) (cdr changed) nil)))
                    (if (car tail) (list true (cons pending (at tail 1))) tail))
                (if (alien-member? (car changed) base) (list false 'parameter-reordered)
                    (alien-parameter-gaps base (cdr changed) (append pending (list (car changed))))))))))LAXIS");
            if (source==alien_parameter_gaps) {
                members={"alien-equal?","alien-member?"};
                return true;
            }
            static const auto alien_merge_gaps=read_one(R"LAXIS(
(defn alien-merge-gaps (base left right)
    (let ((a (car left)) (b (car right)))
        (if (if (null? a) true (if (null? b) true (alien-equal? a b)))
            (let ((gap (if (null? a) b a)))
                (if (null? base) (list true gap)
                    (let ((tail (alien-merge-gaps (cdr base) (cdr left) (cdr right))))
                        (if (car tail) (list true (append gap (list (car base)) (at tail 1))) tail))))
            (list false 'parameter-order-conflict a b)))))LAXIS");
            if (source==alien_merge_gaps) {
                members={"alien-equal?"};
                return true;
            }
            static const auto alien_merge_parameters=read_one(R"LAXIS(
(defn alien-merge-parameters (base ours theirs)
    (if (alien-all? alien-parameter-list? (list base ours theirs))
        (let ((a (alien-parameter-gaps base ours nil)) (b (alien-parameter-gaps base theirs nil)))
            (if (car a)
                (if (car b)
                    (let ((result (alien-merge-gaps base (at a 1) (at b 1))))
                        (if (car result)
                            (if (alien-unique? (at result 1)) result (list false 'duplicate-parameter))
                            result))
                    b)
                a))
        (list false 'unsupported-parameter-list))))LAXIS");
            if (source==alien_merge_parameters) {
                members={"alien-all?","alien-parameter-list?","alien-parameter-gaps","alien-merge-gaps","alien-unique?"};
                return true;
            }
            if (source==original_alien_declaration_predicate()) {
                members={"alien-member?"};
                return true;
            }
            static const auto alien_declaration_key=read_one(R"LAXIS(
(defn alien-declaration-key (form)
    (list (car form) (at form 1))))LAXIS");
            if (source==alien_declaration_key) {
                return true;
            }
            if (source==original_alien_merge_declaration()) {
                members={"alien-all?","alien-declaration?","alien-equal?","alien-declaration-key","alien-merge-parameters","alien-three-way"};
                return true;
            }
            return false;
        });
    if (!member_definition) required_members.clear();
    static const Value studio_wiki_back=read_one(R"LAXIS((defn %g-wiki-back ()
    (if (null? %g-wiki-history) (%g-wiki-close)
        (do (set %g-wiki-current (car %g-wiki-history))
            (set %g-wiki-history (cdr %g-wiki-history))
            (set %g-wiki-show-markup false)))))LAXIS");
    if (form.ast==studio_wiki_back) required_members={"%g-wiki-close"};
    static const Value studio_wiki_open=read_one(R"LAXIS((defn g-wiki (query)
    (let ((result (if (eq? query "")
                      '((text . "Search for a LAXIS symbol or feature."))
                      (%wiki-result query))))
        (if (%g-wiki-open?)
            (if (eq? (car %g-wiki-current) query) unit
                (set %g-wiki-history (take 32 (cons %g-wiki-current %g-wiki-history))))
            unit)
        (set %g-wiki-current (list query result))
        (set %g-wiki-show-markup false)
        (%g-wiki-field result 'text))))LAXIS");
    if (form.ast==studio_wiki_open)
        required_members={"%wiki-result","%g-wiki-open?","take","%g-wiki-field"};
    static const Value studio_wiki_dispatch=read_one(R"LAXIS((defn %g-wiki-dispatch (event argument)
    (cond
        ((eq? event "wiki-search") (g-wiki argument))
        ((eq? event "wiki-close") (%g-wiki-close))
        ((%g-wiki-open?)
            (let ((result (at %g-wiki-current 1)))
                (cond
                    ((eq? event "wiki-back") (%g-wiki-back))
                    ((eq? event "wiki-markup")
                        (if (null? (%g-wiki-field result 'markup)) unit
                            (set %g-wiki-show-markup (not %g-wiki-show-markup))))
                    ((eq? event "wiki-topic")
                        (let ((topic (%g-wiki-topic (append (%g-wiki-field result 'entries)
                                                            (%g-wiki-field result 'links))
                                                    argument)))
                            (if (null? topic) unit (g-wiki topic))))
                    (true unit))))
        (true unit))))LAXIS");
    if (form.ast==studio_wiki_dispatch)
        required_members={"g-wiki","%g-wiki-close","%g-wiki-open?","%g-wiki-back","%g-wiki-field","%g-wiki-topic"};
    static const Value studio_project_manifest=read_one(R"LAXIS((defn ps-manifest (kind name entry sources deps)
  (append (list kind (list 'name name) (list 'version "1.0.0") (list 'entry entry) (list 'sources sources) (list 'dependencies deps))
    (if (eq? kind 'project) (list (list 'modules nil)) nil)
    (list (list 'exports nil) '(profiles ((Debug mixed) (Release mixed))) (list 'tests (list "tests/check-project.lxs"))))))LAXIS");
    static const Value studio_project_doc=read_one(R"LAXIS((defn ps-project-doc (name)
  (ps-manifest 'project name "src/project-entry.lxs" (list "src/project-entry.lxs") nil)))LAXIS");
    static const Value studio_project_legacy=read_one(R"LAXIS((defn ps-legacy? (source)
  (let ((r (host-layout-read source)))
    (if (car r) (let ((d (at r 1))) (if (list? d) (if (= (length d) 3) (if (eq? (car d) 'def) (eq? (at d 1) 'project-name) false) false) false)) false))))LAXIS");
    static const Value studio_project_migrate_one=read_one(R"LAXIS((defn ps-migrate-one (path name)
  (if (member? path (host-files))
    (if (ps-legacy? (host-read path)) (host-write path (text+ (ps-project-doc name))) unit)
    (host-write path (text+ (ps-project-doc name))))))LAXIS");
    if (form.ast==studio_project_doc) required_members={"ps-manifest"};
    if (form.ast==studio_project_migrate_one) required_members={"member?","ps-legacy?","ps-project-doc"};
    static const Value studio_chat_remembered=read_one(R"LAXIS((defn chat-remembered ()
    (if (member? chat-access-path (host-files))
        (let ((r (lxd-read (host-read chat-access-path))))
            (if (car r)
                (if (if (eq? (at r 1) 'assistant-access) (eq? (at r 2) "assistant-access") false)
                    (let ((v (at r 3))) (if (list? v) (if (sequence-all? string? v) v nil) nil)) nil) nil)) nil)))LAXIS");
    static const Value studio_chat_load_access=read_one(R"LAXIS((defn chat-load-access () (set chat-shell (member? project (chat-remembered)))))LAXIS");
    if (form.ast==studio_chat_remembered) required_members={"member?","lxd-read","sequence-all?"};
    if (form.ast==studio_chat_load_access) required_members={"member?","chat-remembered"};
    static const Value assistant_identifier=read_one(R"LAXIS((defn ag-id? (id)
    (if (string? id) (if (if (> (text-length id) 0) (not (> (text-length id) 32)) false)
        (ag-all? (fn (i) (text-contains? "abcdefghijklmnopqrstuvwxyzABCDEFGHIJKLMNOPQRSTUVWXYZ0123456789_-" (text-slice id i (+ i 1)))) (range (text-length id))) false) false)))LAXIS");
    static const Value assistant_coordinate=read_one("(defn ag-coordinate? (v) (if (integer? v) (if (< v 0) false (not (> v 1200))) false))");
    static const Value assistant_command_name=read_one(R"LAXIS((defn ag-command-name? (name)
    (if (ag-id? name) (not (ag-member? name '("define" "remove" "commands"))) false)))LAXIS");
    if (form.ast==assistant_identifier) required_members={"ag-all?"};
    if (form.ast==assistant_command_name) required_members={"ag-id?","ag-member?"};
    static const Value assistant_command=read_one(R"LAXIS((defn ag-command? (c)
    (if (list? c) (if (= (length c) 2)
        (if (ag-command-name? (car c)) (if (string? (at c 1)) (if (> (text-length (at c 1)) 0) (not (> (text-length (at c 1)) 4000)) false) false) false) false) false)))LAXIS");
    static const Value assistant_command_list=read_one("(defn ag-commands (p) (if (= (length p) 7) (at p 6) nil))");
    if (form.ast==assistant_command) required_members={"ag-command-name?"};
    static const Value assistant_unique=read_one("(defn ag-unique? (xs) (if (null? xs) true (if (ag-member? (car xs) (cdr xs)) false (ag-unique? (cdr xs)))))");
    static const Value assistant_profile=read_one(R"LAXIS((defn ag-profile? (p)
    (if (list? p) (if (ag-member? (length p) '(6 7))
        (if (ag-id? (car p)) (if (string? (at p 1)) (if (if (> (text-length (at p 1)) 0) (not (> (text-length (at p 1)) 3000)) false)
          (if (string? (at p 2)) (if (if (> (text-length (at p 2)) 0) (not (> (text-length (at p 2)) 128)) false)
            (if (ag-member? (at p 3) '("read" "inherit")) (if (ag-coordinate? (at p 4)) (if (ag-coordinate? (at p 5)) (ag-commands? (ag-commands p)) false) false) false) false) false) false) false) false) false) false)))LAXIS");
    if (form.ast==assistant_profile)
        required_members={"ag-member?","ag-id?","ag-coordinate?","ag-commands?","ag-commands"};
    static const Value assistant_ids=read_one(R"LAXIS((defn ag-ids (g) (map car (ag-profiles g))))LAXIS");
    static const Value assistant_lookup=read_one(R"LAXIS((defn ag-profile (g id)
    (let ((matches (filter (fn (p) (eq? id (car p))) (ag-profiles g)))) (if (null? matches) nil (car matches)))))LAXIS");
    if (form.ast==assistant_ids || form.ast==assistant_lookup) required_members={"ag-profiles"};
    static const Value assistant_edge=read_one(R"LAXIS((defn ag-edge? (g edge)
    (if (list? edge) (if (= (length edge) 2)
        (if (ag-member? (car edge) (ag-ids g)) (if (ag-member? (at edge 1) (ag-ids g)) (not (eq? (car edge) (at edge 1))) false) false) false) false)))LAXIS");
    if (form.ast==assistant_edge) required_members={"ag-member?","ag-ids"};
    static const Value assistant_targets=read_one(R"LAXIS((defn ag-targets (g id) (map (fn (e) (at e 1)) (filter (fn (e) (eq? (car e) id)) (ag-edges g)))))LAXIS");
    if (form.ast==assistant_targets) required_members={"ag-edges"};
    static const Value assistant_reachable=read_one(R"LAXIS((defn ag-reachable? (g source target visited)
    (if (eq? source target) true (if (ag-member? source visited) false
        (not (ag-all? (fn (next) (not (ag-reachable? g next target (cons source visited)))) (ag-targets g source)))))))LAXIS");
    if (form.ast==assistant_reachable) required_members={"ag-member?","ag-all?","ag-targets"};
    static const Value assistant_graph=read_one(R"LAXIS((defn ag-valid? (g)
    (if (list? g) (if (= (length g) 3) (if (eq? (car g) 1)
        (if (if (list? (ag-profiles g)) (list? (ag-edges g)) false)
            (if (if (> (length (ag-profiles g)) 0) (not (> (length (ag-profiles g)) 12)) false)
                (if (ag-all? ag-profile? (ag-profiles g))
                    (if (if (ag-unique? (ag-ids g)) (ag-member? "assistant" (ag-ids g)) false)
                        (if (not (> (length (ag-edges g)) 48))
                            (if (ag-all? (fn (e) (ag-edge? g e)) (ag-edges g))
                                (if (ag-unique? (map (fn (e) (text+ e)) (ag-edges g)))
                                    (ag-all? (fn (e) (not (ag-reachable? g (at e 1) (car e) nil))) (ag-edges g)) false) false) false) false) false) false) false) false) false) false)))LAXIS");
    if (form.ast==assistant_graph) required_members={
        "ag-profiles","ag-edges","ag-all?","ag-profile?","ag-unique?","ag-ids","ag-member?","ag-edge?","ag-reachable?"};
    static const Value assistant_graph_edit_with_profile=read_one(R"LAXIS((defn ag-with-profile (g p)
    (list 1 (if (null? (ag-profile g (car p))) (append (ag-profiles g) (list p))
        (map (fn (old) (if (eq? (car old) (car p)) p old)) (ag-profiles g))) (ag-edges g))))LAXIS");
    if (form.ast==assistant_graph_edit_with_profile) required_members={"ag-profiles","ag-edges","ag-profile"};
    static const Value assistant_graph_edit_with_edge=read_one(R"LAXIS((defn ag-with-edge (g source target)
    (list 1 (ag-profiles g) (append (ag-edges g) (list (list source target))))))LAXIS");
    if (form.ast==assistant_graph_edit_with_edge) required_members={"ag-profiles","ag-edges"};
    static const Value assistant_graph_edit_without_edge=read_one(R"LAXIS((defn ag-without-edge (g source target)
    (list 1 (ag-profiles g) (filter (fn (e) (not (if (eq? (car e) source) (eq? (at e 1) target) false))) (ag-edges g)))))LAXIS");
    if (form.ast==assistant_graph_edit_without_edge) required_members={"ag-profiles","ag-edges"};
    static const Value assistant_graph_edit_without_profile=read_one(R"LAXIS((defn ag-without-profile (g id)
    (if (eq? id "assistant") g (list 1 (filter (fn (p) (not (eq? id (car p)))) (ag-profiles g))
        (filter (fn (e) (if (eq? id (car e)) false (not (eq? id (at e 1))))) (ag-edges g))))))LAXIS");
    if (form.ast==assistant_graph_edit_without_profile) required_members={"ag-profiles","ag-edges"};
    static const Value assistant_leaf_effective_shell=read_one(R"LAXIS((defn ag-effective-shell (profile shell) (if shell (eq? (at profile 3) "inherit") false)))LAXIS");
    static const Value assistant_leaf_model=read_one(R"LAXIS((defn ag-model (profile selected) (if (eq? (at profile 2) "inherit") selected (at profile 2))))LAXIS");
    static const Value assistant_leaf_whitespace=read_one(R"LAXIS((defn ag-whitespace? (text i) (text-contains? " \t\r\n" (text-slice text i (+ i 1)))))LAXIS");
    static const Value assistant_leaf_command=read_one(R"LAXIS((defn ag-command (p name)
    (let ((matches (filter (fn (c) (eq? (car c) name)) (ag-commands p)))) (if (null? matches) nil (car matches)))))LAXIS");
    if (form.ast==assistant_leaf_command) required_members={"ag-commands"};
    static const Value assistant_leaf_with_commands=read_one(R"LAXIS((defn ag-with-commands (p commands) (append (ag-take 6 p) (list commands))))LAXIS");
    if (form.ast==assistant_leaf_with_commands) required_members={"ag-take"};
    static const Value assistant_leaf_tail=read_one(R"LAXIS((defn ag-tail (text start) (text-slice text start (text-length text))))LAXIS");
    static const Value assistant_address=read_one(R"LAXIS((defn ag-address (g selected text)
    (let ((found (ag-find-mentions g text 0 "" nil 0)))
        (if (car found) (list true (if (eq? (at found 1) "") selected (at found 1)) (at found 2)) found))))LAXIS");
    if (form.ast==assistant_address) required_members={"ag-find-mentions"};
    static const Value assistant_with_command=read_one(R"LAXIS((defn ag-with-command (g id name instructions)
    (let ((p (ag-profile g id)) (command (list name instructions)))
        (if (if (null? p) false (ag-command? command))
            (ag-with-profile g (ag-with-commands p (append (filter (fn (c) (not (eq? (car c) name))) (ag-commands p)) (list command)))) g))))LAXIS");
    if (form.ast==assistant_with_command) required_members={"ag-profile","ag-command?","ag-with-profile","ag-with-commands","ag-commands"};
    static const Value assistant_without_command=read_one(R"LAXIS((defn ag-without-command (g id name)
    (let ((p (ag-profile g id))) (if (null? p) g (ag-with-profile g (ag-with-commands p (filter (fn (c) (not (eq? (car c) name))) (ag-commands p))))))))LAXIS");
    if (form.ast==assistant_without_command) required_members={"ag-profile","ag-with-profile","ag-with-commands","ag-commands"};
    static const Value assistant_trim_start=read_one(R"LAXIS((defn ag-trim-start (text) (ag-tail text (ag-skip-space text 0))))LAXIS");
    if (form.ast==assistant_trim_start) required_members={"ag-tail","ag-skip-space"};
    static const Value assistant_split_first=read_one(R"LAXIS((defn ag-split-first (text)
    (let ((clean (ag-trim-start text))) (let ((end (ag-next-token clean 0))) (list (text-slice clean 0 end) (ag-trim-start (ag-tail clean end)))))))LAXIS");
    if (form.ast==assistant_split_first) required_members={"ag-trim-start","ag-next-token","ag-tail"};
    static const Value assistant_chat_route=read_one(R"LAXIS((defn ag-chat-route (g selected text)
    (let ((address (ag-address g selected (ag-trim-start text))))
        (if (not (car address)) (list "error" selected (at address 1) "")
            (let ((id (at address 1)) (body (ag-trim-start (at address 2))))
                (if (not (text-prefix? body "#")) (list "send" id body "")
                    (let ((parts (ag-split-first (ag-tail body 1))))
                        (let ((name (car parts)) (rest (at parts 1)))
                            (if (ag-member? name '("define" "remove" "commands"))
                                (let ((args (ag-split-first rest))) (list name id (car args) (at args 1)))
                                (let ((command (ag-command (ag-profile g id) name)))
                                    (if (null? command) (list "error" id (text+ "Unknown command #" name " for @" id ". Use #commands.") "")
                                        (list "send" id (text+ "Invoke saved agent command #" name ":\n" (at command 1) (if (eq? rest "") "" (text+ "\nUser arguments: " rest))) name))))))))))))LAXIS");
    if (form.ast==assistant_chat_route) required_members={"ag-address","ag-trim-start","ag-split-first","ag-tail","ag-member?","ag-command","ag-profile"};
    static const Value assistant_move=read_one(R"LAXIS((defn ag-move (g id x y)
    (let ((p (ag-profile g id))) (if (null? p) g (ag-with-profile g (append (ag-take 4 p) (list x y (ag-commands p))))))))LAXIS");
    if (form.ast==assistant_move) required_members={"ag-profile","ag-with-profile","ag-take","ag-commands"};
    static const Value assistant_join=read_one(R"LAXIS((defn assistant-join (items separator)
    (if (null? items) "" (reduce (fn (a b) (text+ a separator b)) items))))LAXIS");
    static const Value assistant_array=read_one(R"LAXIS((defn assistant-array (items)
    (text+ "[" (assistant-join items ",") "]")))LAXIS");
    if (form.ast==assistant_array) required_members={"assistant-join"};
    static const Value assistant_json_string=read_one(R"LAXIS((defn assistant-json-string (gateway value)
    (gateway "json-string" value)))LAXIS");
    static const Value assistant_object=read_one(R"LAXIS((defn assistant-object (gateway fields)
    (text+ "{" (assistant-join (map (fn (field) (text+ (assistant-json-string gateway (car field)) ":" (at field 1))) fields) ",") "}")))LAXIS");
    if (form.ast==assistant_object) required_members={"assistant-json-string","assistant-join"};
    static const Value assistant_message=read_one(R"LAXIS((defn assistant-message (gateway role content)
    (assistant-object gateway (list (list "role" (assistant-json-string gateway role)) (list "content" (assistant-json-string gateway content))))))LAXIS");
    if (form.ast==assistant_message) required_members={"assistant-object","assistant-json-string"};
    static const Value assistant_tool_output=read_one(R"LAXIS((defn assistant-tool-output (gateway id output)
    (assistant-object gateway (list '("type" "\"function_call_output\"") (list "call_id" (assistant-json-string gateway id)) (list "output" (assistant-json-string gateway output))))))LAXIS");
    if (form.ast==assistant_tool_output) required_members={"assistant-object","assistant-json-string"};
    static const Value assistant_request=read_one(R"LAXIS((defn assistant-request (gateway model input tools)
    (assistant-object gateway (list (list "model" (assistant-json-string gateway model)) '("store" "false") '("stream" "true") '("include" "[\"reasoning.encrypted_content\"]") (list "input" (assistant-array input)) (list "tools" tools) '("parallel_tool_calls" "false")))))LAXIS");
    if (form.ast==assistant_request) required_members={"assistant-object","assistant-json-string","assistant-array"};
    static const Value assistant_emit=read_one(R"LAXIS((defn assistant-emit (gateway event message)
    (gateway "event" (list event message))))LAXIS");
    static const Value assistant_prefix=read_one(R"LAXIS((defn assistant-prefix (text maximum suffix)
    (if (> (text-length text) maximum) (text+ (text-utf8-slice text 0 maximum) suffix) text)))LAXIS");
    static const Value assistant_executor_p=read_one(R"LAXIS((defn assistant-executor? (name)
    (if (eq? name "run_terminal") true (if (eq? name "ide_task") true (eq? name "git_task")))))LAXIS");
    static const Value assistant_edit_p=read_one(R"LAXIS((defn assistant-edit? (name)
    (if (eq? name "write_project_file") true (if (eq? name "replace_project_text") true (if (eq? name "write_ide_file") true (eq? name "replace_ide_text"))))))LAXIS");
    static const Value assistant_report_tool=read_one(R"LAXIS((defn assistant-report-tool (gateway name result)
    (if (assistant-edit? name)
        (let ((offset (text-find result "\nEDIT DIFF ")))
            (if (< offset 0) (assistant-emit gateway "chat-progress" result)
                (do (assistant-emit gateway "chat-progress" (text-slice result 0 offset)) (assistant-emit gateway "chat-diff" (text-slice result (+ offset 1) (text-length result))))))
        (if (if (assistant-executor? name) true (eq? name "reload_ide")) (assistant-emit gateway "chat-progress" (assistant-prefix result 4096 "\n[display capped; tool received bounded output]")) unit))))LAXIS");
    if (form.ast==assistant_report_tool) required_members={"assistant-edit?","assistant-emit","assistant-prefix","assistant-executor?"};
    static const Value assistant_result_status=read_one(R"LAXIS((defn assistant-result-status (name result)
    (if (if (text-prefix? result "Tool error:") true (text-prefix? result "FAIL ")) " (error)"
        (if (assistant-executor? name)
            (if (if (< (text-length result) 8) false (eq? (text-slice result (- (text-length result) 8) (text-length result)) "[exit 0]")) " (exit 0)" " (nonzero or interrupted; inspect output)") ""))))LAXIS");
    if (form.ast==assistant_result_status) required_members={"assistant-executor?"};
    static const Value assistant_next_token=read_one(R"LAXIS((defn ag-next-token (text start)
    (let ((tail (text-slice text start (text-length text))))
        (+ start (reduce (fn (best separator)
            (let ((pos (text-find tail separator))) (if (if (< pos 0) false (< pos best)) pos best)))
            (list (text-length tail) " " "\t" "\r" "\n"))))))LAXIS");
    if (form.ast==assistant_unique) required_members={"ag-member?"};
    if (form.ast==original_assistant_commands_validator())
        required_members={"ag-all?","ag-command?","ag-unique?"};

    static const Value studio_layout_equal=read_one(R"LAXIS((defn layout-data-equal? (a b)
  (if (cons? a) (if (cons? b) (if (layout-data-equal? (car a) (car b)) (layout-data-equal? (cdr a) (cdr b)) false) false)
    (if (cons? b) false (eq? a b)))))LAXIS");
    static const Value studio_layout_load_bundled=read_one(R"LAXIS((defn layout-load-bundled ()
  (set layout-default-source layout-embedded-source)
  (set layout-default-origin "running Lisp IDE source")
  (if (member? layout-bundled-path (host-files))
    (if (layout-data-equal? (host-layout-read (host-read layout-bundled-path)) (host-layout-read layout-embedded-source))
      unit (set layout-default-origin "running Lisp IDE source (different adapter asset ignored)")) unit)))LAXIS");
    if (form.ast==studio_layout_load_bundled)
        required_members={"member?","layout-data-equal?"};
    static const Value alien_equal=read_one(R"LAXIS(
        (defn alien-equal? (a b)
            (if (cons? a)
                (if (cons? b) (if (alien-equal? (car a) (car b)) (alien-equal? (cdr a) (cdr b)) false) false)
                (if (cons? b) false (eq? a b)))))LAXIS");
    static const auto native_set_operations=list(read_one(R"LAXIS((
        (defn set-union (a b)
            (let ((left (set->list a)) (right (set->list b)))
                (list->set (append left (filter (fn (value) (not (set-contains? a value))) right)))))
        (defn set-intersection (a b)
            (let ((left (set->list a)))
                (set-size b)
                (list->set (filter (fn (value) (set-contains? b value)) left))))
        (defn set-difference (a b)
            (let ((left (set->list a)))
                (set-size b)
                (list->set (filter (fn (value) (not (set-contains? b value))) left))))
        (defn set-symmetric-difference (a b)
            (let ((left (set->list a)) (right (set->list b)))
                (list->set (append (filter (fn (value) (not (set-contains? b value))) left)
                                   (filter (fn (value) (not (set-contains? a value))) right)))))
    ))LAXIS"));
    static const Value alien_id=read_one(R"LAXIS(
        (defn alien-id? (value)
            (if (symbol? value) (not (null? value)) (if (string? value) (> (text-length value) 0) false))))LAXIS");
    static const Value alien_all=read_one(R"LAXIS(
        (defn alien-all? (predicate items)
            (if (null? items) true
                (if (predicate (car items)) (alien-all? predicate (cdr items)) false))))LAXIS");
    static const Value alien_value=read_one("(defn alien-value? (value) "
        "(if (list? value) (if (= (length value) 1) (eq? (car value) 'absent) "
        "(if (= (length value) 2) (eq? (car value) 'present) false)) false))");
    static const Value studio_member=read_one("(defn member? (x xs) "
        "(if (null? xs) false (if (eq? x (car xs)) true (member? x (cdr xs)))))");
    static const Value git_argv=read_one(R"LAXIS((defn git-argv (form)
    (if (list? form)
        (if (null? form) (error "Git operation required")
            (git-dispatch (car form) (cdr form)))
        (error "Expected (operation 'mode arguments...)"))))LAXIS");
    if (form.ast==git_argv) required_members={"git-dispatch"};
    static const Value git_dispatch=read_one(R"LAXIS((defn git-dispatch (op args)
    (if (eq? op 'clone) (git-clone-argv args)
    (if (eq? op 'repositories) (git-no-args args '("repositories"))
    (if (eq? op 'auth-status) (git-no-args args '("auth-status"))
    (if (eq? op 'version) (git-no-args args '("version"))
    (if (eq? op 'init) (git-no-args args '("init" "--template=" "-b" "main"))
    (if (eq? op 'status) (git-status-argv args)
    (if (eq? op 'diff) (git-diff-argv args)
    (if (eq? op 'log) (git-log-options args 'oneline 20 false false)
    (if (eq? op 'branch) (git-no-args args '("branch"))
    (if (eq? op 'add) (if (null? args) (error "At least one file is required") (cons "add" (map git-operand args)))
    (if (eq? op 'commit) (git-commit-argv args)
    (if (eq? op 'switch) (git-switch-argv args)
    (if (eq? op 'remote) (git-remote-argv args)
    (if (eq? op 'config) (git-config-argv args)
    (if (git-member? op '(fetch pull push)) (git-network-argv (text+ op) args)
        (error "Unsupported Git operation; omit the git prefix"))))))))))))))))))LAXIS");
    if (form.ast==git_dispatch) required_members={"git-clone-argv","git-no-args",
        "git-status-argv","git-diff-argv","git-log-options","git-operand",
        "git-commit-argv","git-switch-argv","git-remote-argv","git-config-argv",
        "git-member?","git-network-argv"};
    static const Value git_clone_argv=read_one(R"LAXIS((defn git-clone-argv (args)
    (if (= (length args) 2)
        (append '("clone" "--no-recurse-submodules" "--template=" "--") (map git-operand args))
        (error "Expected (clone \"https://github.com/OWNER/REPOSITORY.git\" \"destination\")"))))LAXIS");
    static const Value git_network_argv=read_one(R"LAXIS((defn git-network-argv (op args)
    (if (> (length args) 2) (error "Expected optional remote and branch")
        (append (if (eq? op "pull") (list op "--ff-only") (list op)) (if (null? args) '("origin") (map git-operand args))))))LAXIS");
    if (form.ast==git_network_argv || form.ast==git_clone_argv) required_members={"git-operand"};
    static const Value git_config_argv=read_one(R"LAXIS((defn git-config-argv (args)
    (if (= (length args) 2)
        (let ((mode (car args)) (value (git-operand (at args 1))))
            (if (git-mode? mode 'author-name) (list "config" "user.name" value)
                (if (git-mode? mode 'author-email) (list "config" "user.email" value) (error "Expected 'author-name or 'author-email"))))
        (error "Invalid author configuration"))))LAXIS");
    if (form.ast==git_config_argv) required_members={"git-mode?","git-operand"};
    static const Value git_remote_argv=read_one(R"LAXIS((defn git-remote-argv (args)
    (if (null? args) '("remote" "-v")
        (if (= (length args) 1)
            (if (git-mode? (car args) 'verbose) '("remote" "-v") (error "Expected 'verbose"))
            (if (= (length args) 3)
                (let ((mode (car args)) (name (git-operand (at args 1))) (url (git-operand (at args 2))))
                    (if (git-mode? mode 'add) (list "remote" "add" name url)
                        (if (git-mode? mode 'change-url) (list "remote" "set-url" name url) (error "Expected 'add or 'change-url"))))
                (error "Invalid remote arguments"))))))LAXIS");
    if (form.ast==git_remote_argv) required_members={"git-mode?","git-operand"};
    static const Value git_switch_argv=read_one(R"LAXIS((defn git-switch-argv (args)
    (if (= (length args) 1) (list "switch" (git-operand (car args)))
        (if (= (length args) 2)
            (if (git-mode? (car args) 'create) (list "switch" "-c" (git-operand (at args 1))) (error "Expected 'create"))
            (error "Expected (switch branch) or (switch 'create branch)")))))LAXIS");
    if (form.ast==git_switch_argv) required_members={"git-mode?","git-operand"};
    static const Value git_commit_argv=read_one(R"LAXIS((defn git-commit-argv (args)
    (if (= (length args) 2)
        (if (git-mode? (car args) 'message)
            (let ((message (git-literal (at args 1))))
                (if (= (text-length message) 0) (error "Commit message is empty") (list "commit" "-m" message)))
            (error "Expected 'message"))
        (error "Expected (commit 'message text)"))))LAXIS");
    if (form.ast==git_commit_argv) required_members={"git-mode?","git-literal"};
    static const Value git_log_options=read_one(R"LAXIS((defn git-log-options (args style limit seen-style seen-limit)
    (if (null? args)
        (append (list "log" "-n" (text+ limit)) (if (eq? style 'oneline) '("--oneline") nil))
        (if (git-mode? (car args) 'limit)
            (if (if seen-limit true (< (length args) 2)) (error "Expected one 'limit integer")
                (let ((n (at args 1)))
                    (if (integer? n)
                        (if (if (< n 1) true (> n 1000)) (error "Log limit must be 1..1000")
                            (git-log-options (cdr (cdr args)) style n seen-style true))
                        (error "Log limit must be an integer"))))
            (if seen-style (error "Duplicate log style")
                (if (git-mode? (car args) 'oneline) (git-log-options (cdr args) 'oneline limit true seen-limit)
                    (if (git-mode? (car args) 'detailed) (git-log-options (cdr args) 'detailed limit true seen-limit)
                        (error "Expected 'oneline, 'detailed or 'limit"))))))))LAXIS");
    static const Value git_diff_argv=read_one(R"LAXIS((defn git-diff-argv (args)
    (if (null? args) '("diff")
        (if (= (length args) 1)
            (if (git-mode? (car args) 'staged) '("diff" "--cached")
                (if (git-mode? (car args) 'unstaged) '("diff") (error "Expected 'staged or 'unstaged")))
            (error "Unexpected diff arguments")))))LAXIS");
    static const Value git_status_argv=read_one(R"LAXIS((defn git-status-argv (args)
    (if (null? args) '("status" "--short")
        (if (= (length args) 1)
            (if (git-mode? (car args) 'short) '("status" "--short")
                (if (git-mode? (car args) 'long) '("status" "--long") (error "Expected 'short or 'long")))
            (error "Unexpected status arguments")))))LAXIS");
    if (form.ast==git_status_argv || form.ast==git_diff_argv || form.ast==git_log_options) required_members={"git-mode?"};
    static const Value git_no_args=read_one(R"LAXIS((defn git-no-args (args output)
    (if (null? args) output (error "Unexpected Git arguments"))))LAXIS");
    static const Value git_operand=read_one(R"LAXIS((defn git-operand (x)
    (let ((value (git-literal x)))
        (if (= (text-length value) 0) (error "Empty Git operand")
            (if (eq? (text-slice value 0 1) "-") (error "Use semantic modes, not Git flags") value)))))LAXIS");
    if (form.ast==git_operand) required_members={"git-literal"};
    static const Value git_literal=read_one(R"LAXIS((defn git-literal (x)
    (if (string? x) x (if (git-quoted-symbol? x) (text+ (at x 1)) (error "Use a quoted symbol or a double-quoted string")))))LAXIS");
    static const Value git_mode=read_one(R"LAXIS((defn git-mode? (x mode)
    (if (git-quoted-symbol? x) (eq? (at x 1) mode) false)))LAXIS");
    if (form.ast==git_mode || form.ast==git_literal) required_members={"git-quoted-symbol?"};
    static const Value git_quoted_symbol=read_one(R"LAXIS((defn git-quoted-symbol?(x)
    (if (list? x) (if (= (length x) 2) (if (eq? (car x) 'quote) (symbol? (at x 1)) false) false) false)))LAXIS");
    static const Value git_member=read_one(R"LAXIS((defn git-member? (x xs)
    (if (null? xs) false (if (eq? x (car xs)) true (git-member? x (cdr xs))))))LAXIS");
    static const Value assistant_agent_member=read_one(R"LAXIS((defn agent-member? (value items) (if (null? items) false (if (eq? value (car items)) true (agent-member? value (cdr items))))))LAXIS");
    static const Value assistant_member=read_one("(defn ag-member? (v xs) "
        "(if (null? xs) false (if (eq? v (car xs)) true (ag-member? v (cdr xs)))))");
    static const Value assistant_all=read_one("(defn ag-all? (f xs) "
        "(if (null? xs) true (if (f (car xs)) (ag-all? f (cdr xs)) false)))");
    static const Value studio_wiki_field=read_one(R"LAXIS((defn %g-wiki-field (result key)
    (if (null? result) nil
        (if (eq? (car (car result)) key) (cdr (car result))
            (%g-wiki-field (cdr result) key)))))LAXIS");
    static const Value studio_migrate_library=read_one(R"LAXIS((defn ps-migrate-library (source)
  (let ((prefix (ps-owner-prefix source)) (file (file-name source)))
    (let ((name (text-slice file 0 (- (text-length file) (text-length ".lxs")))))
      (if (host-project-name? name)
        (let ((path (text+ prefix (ps-module-relative-path name))))
          (if (sequence-any? (fn (p) (text-prefix? p (text+ prefix "modules/" name "/"))) (host-files)) unit
            (let ((deps (if (eq? prefix "") (if (member? name '("bytecode" "linalg")) (list (list (ps-module-relative-path "sequence") "1.0.0")) nil) nil)))
              (let ((d (ps-manifest 'module name "" (list (host-relative source prefix)) deps)))
                (host-write path (ps-manifest-text (with-at d (- (length d) 1) (list 'tests nil)))))))) unit)))))LAXIS");
    static const Value studio_workspace_read=read_one(R"LAXIS((defn ps-workspace-read ()
  (let ((files (host-files)))
    (let ((descriptors (filter (fn (p) (if (text-suffix? p ".lxw") (= (length (host-path-parts p)) 1) false)) files)))
      (if (not (= (length descriptors) 1))
        (list false (if (null? descriptors) "Workspace descriptor missing" "Multiple workspace descriptors"))
        (let ((path (car descriptors)))
          (let ((name (text-slice path 0 (- (text-length path) 4))))
            (if (not (host-project-name? name)) (list false "Invalid workspace name")
              (let ((parsed (host-layout-read (host-read path))))
                (if (not (car parsed)) parsed
                  (let ((doc (at parsed 1)))
                    (if (not (list? doc)) (list false "Invalid workspace descriptor")
                      (if (null? doc) (list false "Invalid workspace descriptor")
                        (if (not (eq? (car doc) 'workspace)) (list false "Expected workspace object")
                          (let ((members (ps-field doc 'projects false)))
                            (if (not (list? members)) (list false "Invalid workspace projects")
                              (if (sequence-all? (fn (member)
                                    (if (host-text? member)
                                      (if (member? member (ps-project-paths-in files))
                                        (car (ps-read-in member files)) false) false)) members)
                                (append parsed (list path)) (list false "Workspace references a missing or invalid project"))))))))))))))))))LAXIS");
    static const Value studio_project_paths_in=read_one(R"LAXIS((defn ps-project-paths-in (files)
  (filter (fn (p)
    (let ((parts (host-path-parts p)))
      (if (= (length parts) 3)
        (if (eq? (car parts) "projects")
          (if (host-project-name? (at parts 1))
            (eq? (at parts 2) (text+ (at parts 1) ".lxp")) false) false) false))) files)))LAXIS");
    static const Value studio_adaptive_dimensions=read_one(R"LAXIS((defn %adaptive-set-dimensions (dimensions)
  (if (if (list? dimensions) (= (length dimensions) 2) false)
    (if (sequence-all? (fn (x) (if (integer? x) (> x 0) false)) dimensions)
      (do (set window-width (car dimensions)) (set window-height (at dimensions 1))) unit) unit)))LAXIS");
    static const Value studio_layout_backup_slot=read_one(R"LAXIS((defn layout-backup-slot (n)
  (let ((prefix (text+ "ide/layout-backups/" n)))
    (if (if (member? (text+ prefix "-draft.lxd") (host-files)) true (member? (text+ prefix "-active.lxd") (host-files))) (layout-backup-slot (+ n 1)) prefix))))LAXIS");
    static const Value studio_wiki_topic=read_one(R"LAXIS((defn %g-wiki-topic (ids argument)
    (if (null? ids) nil
        (if (eq? (text+ (car ids)) argument) (car ids)
            (%g-wiki-topic (cdr ids) argument)))))LAXIS");
    static const Value studio_wiki_markup=read_one(R"LAXIS((defn %g-wiki-markup-text (entries)
    (reduce (fn (body entry)
        (text+ body (car entry) "\n" (cdr entry) "\n\n"))
        entries "")))LAXIS");
    static const Value studio_wiki_topic_strip=read_one(R"LAXIS((defn %g-wiki-topic-strip (title ids)
    (if (null? ids) nil
        (list (label -24 "heading" title)
              (hscroll -42 (map (fn (id)
                  (let ((name (text+ id))) (button -140 "panel" name "wiki-topic" name)))
                  ids))))))LAXIS");
    if (form.ast==studio_wiki_topic_strip) required_members={"label","hscroll","button"};
    static const Value studio_wiki_view=read_one(R"LAXIS((defn %g-wiki-view ()
    (let ((query (car %g-wiki-current)) (result (at %g-wiki-current 1)))
        (let ((markup (%g-wiki-field result 'markup)))
            (col 1
                (append
                    (list (row -42
                              (list (button -72 "panel" "Back" "wiki-back" "")
                                    (label 1 "heading" "Wiki")
                                    (button -66 "panel" "Close" "wiki-close" "")))
                          (node "field" -44 "panel" "Search Wiki" "wiki-search" (text+ query) nil))
                    (if (null? markup) nil
                        (list (button -38 "panel"
                                      (if %g-wiki-show-markup "Explanation" "Markup source")
                                      "wiki-markup" "")))
                    (list (node "console" 1 "editor"
                                (if %g-wiki-show-markup (%g-wiki-markup-text markup)
                                    (%g-wiki-field result 'text))
                                "" "" nil))
                    (%g-wiki-topic-strip "Topics" (%g-wiki-field result 'entries))
                    (%g-wiki-topic-strip "Related" (%g-wiki-field result 'links))))))))LAXIS");
    static const Value studio_rich_wiki_view=read_one(R"LAXIS((defn %g-wiki-view ()
    (let ((query (car %g-wiki-current)) (result (at %g-wiki-current 1)))
        (let ((markup (%g-wiki-field result 'markup)))
            (col 1
                (append
                    (list (row -42
                              (list (button -72 "panel" "Back" "wiki-back" "")
                                    (label 1 "heading" "Wiki")
                                    (button -66 "panel" "Close" "wiki-close" "")))
                          (node "field" -44 "panel" "Search Wiki" "wiki-search" (text+ query) nil))
                    (if (null? markup) nil
                        (list (button -38 "panel"
                                      (if %g-wiki-show-markup "Explanation" "Markup source")
                                      "wiki-markup" "")))
                    (list (node (if %g-wiki-show-markup "console" "wiki-article") 1 "editor"
                                (if %g-wiki-show-markup (%g-wiki-markup-text markup)
                                    (%g-wiki-field result 'text))
                                "wiki-search" (text+ query) (%g-wiki-field result 'renderer-runs)))
                    (%g-wiki-topic-strip "Topics" (%g-wiki-field result 'entries))
                    (%g-wiki-topic-strip "Related" (%g-wiki-field result 'links))))))))LAXIS");
    if (form.ast==studio_wiki_view || form.ast==studio_rich_wiki_view) required_members={"col","row","label","button","node","%g-wiki-field","%g-wiki-markup-text","%g-wiki-topic-strip"};
    static const Value studio_outer_view=read_one(R"LAXIS((defn view () (list dark (col 1 (list (ide-version-row) (if (%g-wiki-open?) (%g-wiki-view) (if git-conflict-active (col 1 (list (row -38 (list (button -72 "panel" "Back" "git-conflict-close" "") (label 1 "heading" "Conflict resolver"))) (git-conflict-view 1))) (if git-diff-focused (git-diff-workspace) (if chat-focused (col 1 (list (row -40 (list (button -72 "panel" "Back" "chat-focus" "") (label 1 "heading" "ChatGPT"))) (layout-render-section 'chat -80) (chat-body 1))) (if (adaptive-enabled?) (layout-render-section (adaptive-variant) 1) (layout-render-section 'root 1)))))))) build-action buffer chat-working active (if (adaptive-enabled?) (text+ (adaptive-variant)) "legacy") layout-message (layout-style-model layout-current) (layout-palette layout-current dark) layout-accessory-enabled)))LAXIS");
    if (form.ast==studio_outer_view) required_members={"ide-version-row","col","%g-wiki-open?","%g-wiki-view",
        "row","button","label","git-conflict-view","git-diff-workspace","layout-render-section","chat-body",
        "adaptive-enabled?","adaptive-variant","layout-style-model","layout-palette"};
    const auto assistant_tail_edges=[&] {
        if (!headed(form.ast,"defn")) return 0u;
        const auto parts=list(form.ast);
        return parts.size()>=4 && std::holds_alternative<Symbol>(parts[1].data)
            ? native_pair::assistant_tail_sites(symbol(parts[1]),parts[2],std::span(parts).subspan(3)) : 0u;
    }();
    if (assistant_tail_edges==1 && symbol(car(cdr(form.ast)))=="ld-collect-row-children")
        required_members={"ld-collect-rows"};
    if (assistant_tail_edges==1 && symbol(car(cdr(form.ast)))=="ld-node-at")
        required_members={"ld-children"};
    if (assistant_tail_edges==1 && symbol(car(cdr(form.ast)))=="debug-continue")
        required_members={"member?","debug-step"};
    if (assistant_tail_edges==1 && symbol(car(cdr(form.ast)))=="assistant-round")
        required_members={"assistant-request","assistant-emit","assistant-trim-history","assistant-message","assistant-tools-run","assistant-array"};
    static const Value assistant_run=read_one(R"LAXIS((defn assistant-run (gateway model policy history question tools)
    (let ((user (assistant-message gateway "user" question)))
        (assistant-round gateway model tools (append (list (assistant-message gateway "developer" policy)) history (list user)) history user 0 0))))LAXIS");
    if (form.ast==assistant_run) required_members={"assistant-message","assistant-round"};
    static const Value assistant_field=read_one(R"LAXIS((defn assistant-field (gateway field)
    (list (car field)
        (assistant-object gateway
            (append (list (list "type" (assistant-json-string gateway (at field 1))))
                (if (= (length field) 3)
                    (list (list "enum" (assistant-array (map (fn (value) (assistant-json-string gateway value)) (at field 2))))) ()))))))LAXIS");
    if (form.ast==assistant_field) required_members={"assistant-object","assistant-json-string","assistant-array"};
    static const Value assistant_schema=read_one(R"LAXIS((defn assistant-schema (gateway name description fields)
    (assistant-object gateway
        (list '("type" "\"function\"") (list "name" (assistant-json-string gateway name)) (list "description" (assistant-json-string gateway description)) '("strict" "true")
            (list "parameters" (assistant-object gateway
                (list '("type" "\"object\"") (list "properties" (assistant-object gateway (map (fn (field) (assistant-field gateway field)) fields))) (list "required" (assistant-array (map (fn (field) (assistant-json-string gateway (car field))) fields))) '("additionalProperties" "false"))))))))LAXIS");
    if (form.ast==assistant_schema) required_members={"assistant-object","assistant-json-string","assistant-field","assistant-array"};
    const auto assistant_specs=[&] {
        static const auto signature=read_one("(shell storage)");
        static const auto storage_gate=read_one("(if shell storage false)");
        if (!headed(form.ast,"defn")) return false;
        const auto definition=list(form.ast);
        if (definition.size()!=4 || definition[1]!=Value(Symbol{"assistant-specs"}) ||
            definition[2]!=signature || !headed(definition[3],"append")) return false;
        const auto append_parts=list(definition[3]);
        if (append_parts.size()!=4) return false;
        const auto quoted_table=[](const Value& part,std::size_t entries) {
            if (!headed(part,"quote")) return false;
            const auto payload=list(part);
            return payload.size()==2 && is_list(payload[1]) && list(payload[1]).size()==entries;
        };
        const auto gated_table=[&](const Value& part,const Value& test,std::size_t entries) {
            if (!headed(part,"if")) return false;
            const auto branch=list(part);
            return branch.size()==4 && branch[1]==test && branch[3]==Value(Nil{}) &&
                   quoted_table(branch[2],entries);
        };
        return quoted_table(append_parts[1],6) &&
               gated_table(append_parts[2],Symbol{"shell"},8) &&
               gated_table(append_parts[3],storage_gate,1);
    }();
    static const Value assistant_schema_list=read_one(R"LAXIS((defn assistant-schema-list (gateway shell storage)
    (assistant-array (map (fn (spec) (assistant-schema gateway (car spec) (at spec 1) (at spec 2))) (assistant-specs shell storage)))))LAXIS");
    if (form.ast==assistant_schema_list) required_members={"assistant-array","assistant-schema","assistant-specs"};
    static const Value assistant_budget_exhausted=read_one(R"LAXIS((defn agent-budget-exhausted? ()
    (if (agent-budget-unlimited?) false (not (< agent-spent agent-budget)))))LAXIS");
    static const Value assistant_budget_unmetered=read_one(R"LAXIS((defn agent-budget-unmetered? ()
    (if (agent-budget-unlimited?) false agent-task-unmetered)))LAXIS");
    if (form.ast==assistant_budget_exhausted || form.ast==assistant_budget_unmetered)
        required_members={"agent-budget-unlimited?"};
    if (form.ast==original_assistant_budget_allowance())
        required_members={"agent-budget-unlimited?","agent-estimate"};
    static const Value assistant_response_maximum=read_one(R"LAXIS((defn agent-response-maximum ()
    (if (agent-budget-unlimited?) 8192 (agent-min 8192 (agent-max 1024 (/ (- agent-budget agent-spent) 4))))))LAXIS");
    if (form.ast==assistant_response_maximum)
        required_members={"agent-budget-unlimited?","agent-min","agent-max"};
    static const Value assistant_open_goals=read_one(R"LAXIS((defn agent-goal-open ()
    (filter (fn (item) (not (eq? (at item 1) "evidence-linked"))) agent-goal-criteria)))LAXIS");
    const auto& assistant_goal_summary=original_assistant_goal_summary_source();
    if (form.ast==assistant_goal_summary)
        required_members={"agent-goal-open","assistant-join"};
    static const Value assistant_goal_evidence=read_one(R"LAXIS((defn agent-goal-record-evidence (id name result)
    (if (if (eq? name "goal_update") false
            (if (eq? name "propose_agent_command") false
                (if (eq? name "call_agent") false
                    (if (assistant-executor? name)
                        (eq? (assistant-result-status name result) " (exit 0)")
                        (if (assistant-edit? name) (eq? (assistant-result-status name result) "") false)))))
        (set agent-goal-evidence (ag-take 128 (cons (list id name) agent-goal-evidence))) unit)))LAXIS");
    if (form.ast==assistant_goal_evidence)
        required_members={"assistant-executor?","assistant-result-status","assistant-edit?","ag-take"};
    static const Value assistant_goal_fields=read_one(R"LAXIS((defn agent-goal-update-fields (action criterion evidence)
    (if (eq? action "status") (agent-goal-summary)
        (if (if (eq? criterion "") true (> (text-length criterion) 500)) "Tool error: invalid criterion"
            (if (eq? action "add")
                (if (not (null? (agent-goal-find criterion))) "Criterion already recorded"
                    (if (> (length agent-goal-criteria) 31) "Tool error: criteria limit reached"
                        (do (set agent-goal-criteria (append agent-goal-criteria (list (list criterion "open" "")))) (agent-goal-summary))))
                (if (null? (agent-goal-find criterion)) "Tool error: add the criterion first"
                    (if (eq? action "reopen")
                        (do (set agent-goal-criteria (map (fn (item) (if (eq? (car item) criterion) (list criterion "open" "") item)) agent-goal-criteria)) (agent-goal-summary))
                        (if (eq? action "verify")
                            (let ((matches (filter (fn (item) (eq? (car item) evidence)) agent-goal-evidence)))
                                (if (null? matches) "Tool error: successful edit or executor evidence not recorded for this call ID"
                                    (do (set agent-goal-criteria (map (fn (item) (if (eq? (car item) criterion) (list criterion "evidence-linked" (text+ (at (car matches) 1) " " evidence)) item)) agent-goal-criteria))
                                        (agent-goal-summary))))
                            "Tool error: unknown goal action"))))))))LAXIS");
    if (form.ast==assistant_goal_fields)
        required_members={"agent-goal-summary","agent-goal-find"};
    static const Value assistant_meter_state=read_one(R"LAXIS((defn agent-meter-state () (list 1 agent-account-total agent-account-input agent-account-output agent-account-unknown)))LAXIS");
    static const Value assistant_journal_state=read_one(R"LAXIS((defn agent-state ()
    (list 5 agent-history agent-input-total agent-output-total agent-total agent-unknown agent-pending agent-receipts agent-inflight agent-steering-seen (agent-context-state) (agent-goal-state) agent-git-tracking)))LAXIS");
    if (form.ast==assistant_journal_state)
        required_members={"agent-context-state","agent-goal-state"};
    if (form.ast==original_assistant_journal_save())
        required_members={"agent-state","agent-meter-state","agent-diagnostic-summary"};
    if (form.ast==original_assistant_goal_update())
        required_members={"agent-goal-update-fields","agent-goal-state","agent-archive-record","agent-save"};
    static const Value assistant_restore_meter=read_one(R"LAXIS((defn agent-restore-meter (persisted)
    (if (eq? persisted "") unit
        (let ((meter (read persisted)))
            (if (if (list? meter) (if (= (length meter) 5) (= (car meter) 1) false) false)
                (do (set agent-account-total (at meter 1)) (set agent-account-input (at meter 2))
                    (set agent-account-output (at meter 3)) (set agent-account-unknown (at meter 4)))
                (error "Unsupported local account meter version"))))))LAXIS");
    static const Value assistant_archive_prefix=read_one(R"LAXIS((defn agent-archive-prefix-count (left right count)
    (if (if (null? left) true (null? right)) count
        (if (eq? (car left) (car right))
            (agent-archive-prefix-count (cdr left) (cdr right) (+ count 1)) count))))LAXIS");
    static const Value assistant_list_drop=read_one(R"LAXIS((defn agent-list-drop (items count)
    (if (if (= count 0) true (null? items)) items
        (agent-list-drop (cdr items) (- count 1)))))LAXIS");
    static const Value assistant_context_window=read_one(R"LAXIS((defn agent-context-window (model)
    (if (agent-member? model '("gpt-6-luna" "gpt-6-sol" "gpt-6-astra" "gpt-6.1-sol" "gpt-6.1-terra" "gpt-6.2-sol" "gpt-6.2-astra")) 1050000 -1)))LAXIS");
    if (form.ast==assistant_context_window) required_members={"agent-member?"};
    if (form.ast==original_assistant_model_reasoning()) required_members={"agent-context-window","agent-tier"};
    if (form.ast==original_assistant_model_compaction()) required_members={"agent-context-window","agent-member?","agent-min"};
    if (form.ast==original_assistant_archive_request())
        required_members={"agent-archive-prefix-count","agent-archive-record","agent-reasoning-effort",
                          "agent-list-drop","agent-compaction-threshold"};
    static const Value assistant_journal_restore=read_one(R"LAXIS((defn agent-restore (persisted)
    (agent-context-clear) (agent-goal-start "") (set agent-git-tracking nil)
    (if (eq? persisted "") unit
        (let ((data (read persisted)))
            (if (agent-journal-supported? data)
                (do (set agent-history (at data 1)) (set agent-input-total (at data 2))
                    (set agent-output-total (at data 3)) (set agent-total (at data 4))
                    (set agent-unknown (at data 5)) (set agent-pending (at data 6))
                    (set agent-receipts (at data 7)) (set agent-inflight (at data 8))
                    (set agent-steering-seen (if (> (length data) 9) (at data 9) nil))
                    (if (> (length data) 10) (if (if (= (car data) 3) (null? (at data 10)) false) unit (if (if (= (car data) 3) (agent-git-track-valid? (at data 10)) false) (set agent-git-tracking (at data 10)) (agent-context-restore (at data 10)))) unit)
                    (if (> (length data) 11) (agent-goal-restore (at data 11)) (agent-goal-start agent-pending))
                    (if (= (length data) 13) (if (agent-git-track-valid? (at data 12)) (set agent-git-tracking (at data 12)) unit) unit))
                (error "Unsupported local agent journal version"))))))LAXIS");
    if (form.ast==assistant_journal_restore)
        required_members={"agent-context-clear","agent-goal-start","agent-journal-supported?",
                          "agent-git-track-valid?","agent-context-restore","agent-goal-restore"};
    static const Value assistant_journal_supported=read_one(R"LAXIS((defn agent-journal-supported? (data)
    (if (list? data)
        (if (= (length data) 9) (= (car data) 1)
            (if (= (length data) 10) (= (car data) 2)
                (if (= (length data) 11) (= (car data) 3) (if (= (length data) 12) (= (car data) 4) (if (= (length data) 13) (= (car data) 5) false))))) false)))LAXIS");
    static const Value assistant_usage_field=read_one(R"LAXIS((defn agent-usage-field (response index fallback)
    (if (< index (length response)) (at response index) fallback)))LAXIS");
    static const Value assistant_usage_details=read_one(R"LAXIS((defn agent-record-usage-details (result)
    (let ((input-count (at result 1)) (output-count (at result 2)) (total (at result 3))
          (cached (agent-usage-field result 5 -1)) (reasoning (agent-usage-field result 6 -1))
          (writes (agent-usage-field result 7 -1)))
        (if (< total 0) unit (set agent-task-reported (+ agent-task-reported total)))
        (if (agent-count-valid? cached input-count)
            (do (set agent-task-cached (+ agent-task-cached cached))
                (set agent-task-cache-input (+ agent-task-cache-input input-count))
                (set agent-task-cache-samples (+ agent-task-cache-samples 1))) unit)
        (if (agent-count-valid? writes input-count)
            (do (set agent-task-cache-writes (+ agent-task-cache-writes writes))
                (set agent-task-write-samples (+ agent-task-write-samples 1))) unit)
        (if (agent-count-valid? reasoning output-count)
            (do (set agent-task-reasoning (+ agent-task-reasoning reasoning))
                (set agent-task-reasoning-samples (+ agent-task-reasoning-samples 1))) unit))))LAXIS");
    if (form.ast==assistant_usage_details) required_members={"agent-usage-field","agent-count-valid?"};
    static const Value assistant_count_valid=read_one(R"LAXIS((defn agent-count-valid? (value total)
    (if (< value 0) false (not (> value total)))))LAXIS");
    static const Value assistant_usage_details_label=read_one(R"LAXIS((defn agent-usage-details-label ()
    (text+ "\nOptimization: " agent-optimization-profile " | Local routing decisions: " agent-local-route-count
        "\nThis execution: " agent-task-requests " model requests | " agent-task-reported " reported tokens | " agent-global-tools " tool calls"
        "\nImmutable reads reused: " agent-observation-cache-hits " | Repeated observation text omitted: " agent-observation-omitted-length
        "\nRepository index hits: " agent-source-index-hits
        "\nProvider compactions: " agent-compaction-count " | Local context handoffs: " agent-context-handoffs
        "\nCached input: " (if (= agent-task-cache-samples 0) "not reported"
            (text+ agent-task-cached "/" agent-task-cache-input " tokens with cache breakdown (" agent-task-cache-samples " responses)"))
        " | Cache writes: " (if (= agent-task-write-samples 0) "not reported" (text+ agent-task-cache-writes " tokens (" agent-task-write-samples " responses)"))
        "\nReasoning: " (if (= agent-task-reasoning-samples 0) "not reported" (text+ agent-task-reasoning " output tokens (" agent-task-reasoning-samples " responses)")))))LAXIS");
    static const Value assistant_usage_label=read_one(R"LAXIS((defn agent-usage-label (model)
    (let ((left (agent-max 0 (- agent-budget agent-spent))) (window (agent-context-window model)))
        (text+ (if (agent-budget-unlimited?)
            (text+ "Task " agent-spent " accounted tokens | local limit disabled" (if agent-task-unmetered " | some usage unknown" ""))
            (text+ "Task " agent-spent "/" agent-budget " tokens | " (if agent-task-unmetered "remaining unknown" (text+ left " remaining (" (/ (* left 100) agent-budget) "%)")))) "\n"
            "Chat total " agent-total " | input " agent-input-total " | output " agent-output-total
            (if (> agent-unknown 0) (text+ " | " agent-unknown " unreported response(s)") "")
            " | IDE recorded total " agent-account-total
            (if (> agent-account-unknown 0) (text+ " (" agent-account-unknown " unreported)") "")
            "\n" model " | context "
            (if (if (> window 0) (not (< agent-last-context 0)) false)
                (let ((remaining (agent-max 0 (- window agent-last-context))))
                    (text+ remaining "/" window " remaining (~" (/ (* remaining 100) window) "%, last response)"))
                "unknown")
            (if (> agent-stall-reserve 0) (text+ "\nStalled requests: " agent-stall-reserve " estimated tokens; provider usage unknown") "")
            (agent-usage-details-label)
            "\nChatGPT subscription remaining: not reported by this connection"))))LAXIS");
    static const Value assistant_usage=read_one(R"LAXIS((defn agent-usage (gateway model)
    (assistant-emit gateway "chat-usage" (agent-usage-label model))))LAXIS");
    if (form.ast==assistant_usage_label)
        required_members={"agent-max","agent-context-window","agent-budget-unlimited?","agent-usage-details-label"};
    if (form.ast==assistant_usage)
        required_members={"assistant-emit","agent-usage-label"};
    static const Value assistant_develop=read_one(R"LAXIS((defn assistant-develop (gateway model context history question shell storage)
    (assistant-emit gateway "chat-progress" (text+ "Request submitted to " model "."))
    (assistant-run gateway model (assistant-policy context shell storage) history question (assistant-schema-list gateway shell storage))))LAXIS");
    if (form.ast==assistant_develop)
        required_members={"assistant-emit","assistant-run","assistant-policy","assistant-schema-list"};
    if (assistant_tail_edges==4)
        required_members={"ag-whitespace?","ag-next-token","ag-id?","ag-profile"};
    if (assistant_tail_edges==1 && symbol(car(cdr(form.ast)))=="assistant-tools-run")
        required_members={"assistant-emit","assistant-prefix","assistant-result-status","assistant-report-tool","assistant-tool-output"};
    if (assistant_tail_edges==1 && symbol(car(cdr(form.ast)))=="assistant-trim-history")
        required_members={"assistant-array"};
    static const Value studio_project_create_file=read_one(R"LAXIS((defn create-file (name)
    (if (member? name (host-files)) (set status "File already exists")
        (do (host-write name "") (open-file name)))))LAXIS");
    if (form.ast==studio_project_create_file) required_members={"member?","open-file"};
    if (form.ast==original_studio_project_manifests()) required_members={"ps-read","ps-project-paths"};
    static const Value studio_project_name_from_manifest=read_one(R"LAXIS((defn project-name-from-manifest (p) (host-project-from-manifest p)))LAXIS");
    static const Value studio_project_button=read_one(R"LAXIS((defn project-button (p) (let ((name (project-name-from-manifest p))) (button -32 "panel" name "switch-project" name))))LAXIS");
    if (form.ast==studio_project_button) required_members={"project-name-from-manifest","button"};
    static const Value build_kit_safe_field=read_one(R"LAXIS((defn kit-safe-field? (value)
    (if (string? value) (if (text-contains? value "\n") false (not (text-contains? value "\r"))) false)))LAXIS");
    static const Value build_kit_apk=read_one(R"LAXIS((defn kit-apk (port credential project suffix entry profile)
    (if (not (reduce (fn (ok value) (if ok (kit-safe-field? value) false)) (list credential project suffix entry profile) true))
        (list false "FAIL Invalid platform request field")
        (let ((socket (tcp-connect "127.0.0.1" (read port))))
            (unwind-protect
                (do (tcp-set-timeout socket 120)
                    (tcp-send socket (text+ credential "\n" project "\n" suffix "\n" entry "\n" profile "\n"))
                    (let ((state (tcp-read-line socket)))
                        (list (eq? state "OK") (tcp-read-all socket))))
                (socket-close socket))))))LAXIS");
    if (form.ast==build_kit_apk) required_members={"kit-safe-field?"};
    static const Value studio_new_project=read_one(R"LAXIS((defn new-project (name)
  (if (not (host-project-name? name)) (set status "Invalid project name")
    (let ((prefix (text+ "projects/" name "/")) (workspace (ps-workspace-read)))
      (if (if (car workspace) false (not (eq? (at workspace 1) "Workspace descriptor missing")))
        (set status (at workspace 1))
        (if (member? (text+ prefix name ".lxp") (host-files)) (set status "Project already exists")
          (do (host-write (text+ prefix name ".lxp") (text+ (ps-project-doc name)))
              (host-write (text+ prefix "src/project-entry.lxs") "(defn dispatch (event argument edited) (list false \"Hello from LAXIS\" nil))\n")
              (host-write (text+ prefix "tests/check-project.lxs") "(assert-equal 42 (+ 20 22))\n")
              (ps-sync-project-list name) (switch-project name))))))))LAXIS");
    static const Value studio_ps_sync_project_list=read_one(R"LAXIS((defn ps-sync-project-list (name)
  (let ((r (ps-workspace-read)))
    (if (car r)
      (let ((doc (at r 1)) (path (text+ "projects/" name "/" name ".lxp")))
        (let ((members (ps-field doc 'projects nil)))
          (if (member? path members) unit
            (let ((descriptor (at r 2)))
              (host-write descriptor
                (text+ (cons 'workspace
                  (map (fn (field) (if (eq? (car field) 'projects) (list 'projects (append members (list path))) field)) (cdr doc)))))))))
      (if (eq? (at r 1) "Workspace descriptor missing") unit (error (at r 1)))))))LAXIS");
    if (form.ast==studio_new_project)
        required_members={"ps-workspace-read","member?","ps-project-doc","ps-sync-project-list","switch-project"};
    if (form.ast==studio_ps_sync_project_list)
        required_members={"ps-workspace-read","ps-field","member?"};
    static const Value studio_new_module=read_one(R"LAXIS((defn new-module (name) (ps-create-module name)))LAXIS");
    if (form.ast==studio_new_module) required_members={"ps-create-module"};
    static const Value studio_ps_root=read_one(R"LAXIS((defn ps-root ()
  (if (host-project-name? project) (project-path (text+ project ".lxp"))
    (error "Select a named project"))))LAXIS");
    if (form.ast==studio_ps_root) required_members={"project-path"};
    if (form.ast==original_studio_ps_module_path()) required_members={"project-path","ps-module-relative-path"};
    static const Value studio_ps_module_doc=read_one(R"LAXIS((defn ps-module-doc (name)
  (let ((d (ps-manifest 'module name "" (list (text+ "src/lib/" name ".lxs")) nil)))
    (with-at d (- (length d) 1) (list 'tests (list (text+ "modules/" name "/tests/core.lxs")))))))LAXIS");
    if (form.ast==studio_ps_module_doc) required_members={"ps-manifest"};
    static const Value studio_ps_create_module=read_one(R"LAXIS((defn ps-create-module (name)
  (if (not (host-project-name? name)) (set status "Invalid module name")
    (let ((root (ps-root)) (source (project-path (text+ "src/lib/" name ".lxs"))) (manifest (ps-module-path name)))
      (let ((r (ps-read root)))
        (if (not (car r)) (set status (at r 1))
          (let ((doc (at r 1)) (modules (ps-field (at r 1) 'modules nil)))
            (if (member? name modules) (set status "Module already declared")
              (if (member? manifest (host-files)) (set status "Module already exists")
                (let ((next (cons (car doc) (map (fn (field) (if (eq? (car field) 'modules) (list 'modules (append modules (list name))) field)) (cdr doc)))))
                  (if (not (ps-valid-doc? next)) (set status "Invalid project manifest")
                    (do (if (member? source (host-files)) unit (host-write source ""))
                        (host-write manifest (ps-manifest-text (ps-module-doc name)))
                        (if (member? (project-path (text+ "modules/" name "/tests/core.lxs")) (host-files)) unit
                          (host-write (project-path (text+ "modules/" name "/tests/core.lxs")) (text+ (list 'load (text+ "src/lib/" name ".lxs")))))
                        (host-write root (text+ next))
                        (open-file source) (set status (text+ "Created module: " manifest))))))))))))))LAXIS");
    if (form.ast==studio_ps_create_module) required_members={"ps-root","project-path","ps-module-path","ps-read","ps-field","member?",
            "ps-valid-doc?","ps-manifest-text","ps-module-doc","open-file"};
    static const Value studio_project_create_file_scoped=read_one(R"LAXIS((defn project-create-file (name)
    (if (host-safe-path? name)
        (create-file (project-path name))
        (error "Invalid project file path"))))LAXIS");
    if (form.ast==studio_project_create_file_scoped) required_members={"create-file","project-path"};
    static const Value studio_save_buffer=read_one(R"LAXIS((defn save-buffer () (host-write active buffer) (set status (text+ "Saved " active))))LAXIS");
    static const Value studio_save_all=read_one(R"LAXIS((defn save-all () (save-buffer) (set status (text+ "Saved all " (length tabs) " open tabs (other tabs autosaved)"))))LAXIS");
    if (form.ast==studio_save_all) required_members={"save-buffer"};
    if (form.ast==original_studio_assembly_form()) required_members={"kit-line","bootstrap-compile"};
    static const Value studio_assembly_file=read_one(R"LAXIS((defn assembly-file (path) (assembly-file-with-prelude path nil)))LAXIS");
    if (form.ast==original_studio_assembly_file_with_prelude()) required_members={"kit-line","assembly-form"};
    if (form.ast==studio_assembly_file) required_members={"assembly-file-with-prelude"};
    static const Value studio_build_report_file=read_one(R"LAXIS((defn build-report-file (record)
    (if (not (at record 1))
        (text+ "  FAIL " (car record) " — source processing: " (at record 2) "\n")
        (let ((results (at record 2)) (handled (if (> (length record) 3) (at record 3) 0)))
            (text+ "  " (if (if (null? results) (> handled 0) (sequence-all? car results)) "PASS " "FAIL ") (car record) "\n"
                (if (> handled 0) (text+ "    Compile-time declarations processed: " handled "\n") "")
                (if (if (null? results) (= handled 0) false) "    No native output or compile-time declarations\n" "")
                (reduce (fn (acc r) (text+ acc (if (car r) "    Native assembly: " "    FAIL ") (at r 1) "\n")) results ""))))))LAXIS");
    if (form.ast==studio_build_report_file) required_members={"sequence-all?"};
    static const Value studio_build_files=read_one(R"LAXIS((defn build-files (paths)
    (let ((records (map assembly-file paths)))
        (set output (text+ "Native assembly build (no native linking).\n" (reduce (fn (acc r) (text+ acc (build-report-file r))) records "")))
        (set status (if (null? records) "No source files selected"
            (if (sequence-all? (fn (r) (if (at r 1)
                (if (null? (at r 2)) (> (at r 3) 0) (sequence-all? car (at r 2))) false)) records)
                (text+ "Processed " (length paths) " source files") "Native build incomplete")))
        (set panel "Output"))))LAXIS");
    if (form.ast==studio_build_files) required_members={"assembly-file","build-report-file","sequence-all?"};
    static const Value studio_listed_sources=read_one(R"LAXIS((defn ps-listed-sources-in (path doc files)
  (let ((prefix (ps-owner-prefix path)) (sources (ps-field doc 'sources nil)))
    (if (eq? sources 'auto)
      (let ((candidates (filter (fn (p) (if (text-prefix? p (text+ prefix "src/")) (text-suffix? p ".lxs") false)) files)))
        (let ((owned (list->sorted-set
                  (apply append (cons nil (map (fn (name)
                    (let ((r (ps-read-in (text+ prefix (ps-module-relative-path name)) files)))
                      (if (car r) (map (fn (source) (text+ prefix source)) (ps-field (at r 1) 'sources nil)) nil)))
                    (ps-field doc 'modules nil)))))))
          (filter (fn (p) (not (sorted-set-contains? owned p))) candidates)))
      (map (fn (source) (text+ prefix source)) sources)))))LAXIS");
    if (form.ast==studio_listed_sources)
        required_members={"ps-owner-prefix","ps-field","ps-read-in","ps-module-relative-path"};
    static const Value studio_entry_path=read_one(R"LAXIS((defn ps-entry-path (path doc)
  (if (eq? (car doc) 'project) (text+ (ps-owner-prefix path) (ps-field doc 'entry "")) "")))LAXIS");
    if (form.ast==studio_entry_path) required_members={"ps-owner-prefix","ps-field"};
    if (form.ast==original_studio_source_paths())
        required_members={"ps-listed-sources-in","ps-entry-path","ps-field","ps-unique"};
    static const Value studio_source_dependencies=read_one(R"LAXIS((defn ps-deps-in (path doc files)
  (let ((dependencies (ps-field doc 'dependencies nil)) (prefix (ps-owner-prefix path)))
    (append dependencies
      (if (eq? (car doc) 'project)
        (map (fn (name)
          (let ((path (text+ prefix (ps-module-relative-path name))))
            (let ((r (ps-read-in path files)))
              (list path (if (car r) (ps-field (at r 1) 'version "") "")))))
          (filter (fn (name) (not (member? (text+ prefix (ps-module-relative-path name)) (map car dependencies)))) (ps-field doc 'modules nil))) nil)))))LAXIS");
    if (form.ast==studio_source_dependencies)
        required_members={"ps-owner-prefix","ps-field","ps-read-in","ps-module-relative-path","member?"};
    static const Value studio_source_record=read_one(R"LAXIS((defn ps-record-in (path doc files)
  (list path doc (ps-source-paths-in path doc files) (ps-deps-in path doc files))))LAXIS");
    if (form.ast==studio_source_record) required_members={"ps-source-paths-in","ps-deps-in"};
    if (form.ast==original_studio_order_deps()) required_members={"ps-visit-in"};
    if (form.ast==original_studio_visit())
        required_members={"member?","ps-read-in","ps-field","ps-record-in","sequence-all?","ps-order-deps-in"};
    if (form.ast==original_studio_plan()) required_members={"ps-visit-in","ps-field","ps-unique"};
    static const Value studio_parse_source=read_one(R"LAXIS((defn ps-parse-source (p)
  (host-clear-assembly p)
  (let ((r (host-forms (host-read p))))
    (if (car r) (list p true (list (list false "Interpreter only (profile)"))) (list p false (at r 1))))))LAXIS");
    if (form.ast==original_studio_build_source()) required_members={"kit-line","ps-parse-source","assembly-file-with-prelude","sequence-all?","build-report-file"};
    if (form.ast==original_studio_build_sources()) required_members={"ps-build-source","ps-unique"};
    static const Value studio_fingerprint=read_one(R"LAXIS((defn ps-fingerprint (record previous)
  (host-content-id (append (list "native-lisp-v20" (text+ profile) (host-read (car record))) (map host-read (at record 2)) previous))))LAXIS");
    if (form.ast==original_studio_build_prelude()) required_members={"ps-unique"};
    static const Value studio_mode=read_one(R"LAXIS((defn ps-mode (doc) (let ((p (filter (fn (x) (eq? (car x) profile)) (ps-field doc 'profiles nil)))) (if (null? p) 'mixed (at (car p) 1)))))LAXIS");
    if (form.ast==studio_mode) required_members={"ps-field"};
    static const Value studio_kit_progress=read_one(R"LAXIS((defn kit-progress (done total) (kit-line "PROGRESS" (text+ done "/" total))))LAXIS");
    if (form.ast==studio_kit_progress) required_members={"kit-line"};
    static const Value studio_kit_total=read_one(R"LAXIS((defn kit-total (records) (length records)))LAXIS");
    static const Value studio_kit_record_result=read_one(R"LAXIS((defn kit-record-result (record results)
  (kit-line (if (sequence-all? car results) "PASS" "FAIL") (text+ "MODULE " (car record)))))LAXIS");
    if (form.ast==studio_kit_record_result) required_members={"kit-line","sequence-all?"};
    if (form.ast==original_studio_build_records())
        required_members={"kit-line","ps-fingerprint","ps-build-sources","ps-mode","ps-build-prelude",
                          "kit-record-result","kit-progress","sequence-all?","ps-unique"};
    if (form.ast==original_studio_build()) required_members={"kit-line","ps-plan","kit-progress","kit-total","ps-build-records"};
    if (form.ast==original_studio_build_module())
        required_members={"project-path","ps-module-path","member?","ps-build","build-files"};
    static const Value studio_kit_report_path=read_one(R"LAXIS((defn kit-report-path ()
  (if (host-project-name? project) (text+ "build-cache/projects/" project "/last-build.lxd")
    (error "Select a named project"))))LAXIS");
    static const Value studio_kit_file_task=read_one(R"LAXIS((defn kit-file-task (target)
  (let ((path (project-path target)))
    (if (if (text-suffix? path ".lxs") (member? path (project-files)) false)
      (let ((record (assembly-file path))) (list (at record 1) (text+ (kit-line "PHASE" "Compile source file") (build-report-file record) (kit-progress 1 1) (kit-line (if (at record 1) "PASS" "FAIL") "BUILD FILE"))))
      (list false "FAIL Source file not found")))))LAXIS");
    if (form.ast==studio_kit_file_task)
        required_members={"project-path","member?","project-files","assembly-file","kit-line","build-report-file","kit-progress"};
    static const Value studio_ps_cache_path=read_one(R"LAXIS((defn ps-cache-path (source) (text+ "build-cache/" source "/stamp.lxd")))LAXIS");
    static const Value studio_ps_clean=read_one(R"LAXIS((defn ps-clean (path)
  (let ((plan (ps-plan path))) (if (car plan)
    (do (map (fn (r) (map (fn (p) (host-clear-assembly p) (host-write (ps-cache-path p) "")) (at r 2))) (at plan 1)) (set status "Build artifacts cleaned")) (set status (at plan 1))))))LAXIS");
    if (form.ast==studio_ps_clean) required_members={"ps-plan","ps-cache-path"};
    static const Value studio_kit_clean_task=read_one(R"LAXIS((defn kit-clean-task (target)
  (let ((root (if (eq? target "") (ps-root) (project-path target))))
    (let ((plan (ps-plan root)))
      (if (car plan) (do (ps-clean root) (list true (kit-line "PASS" status))) (list false (kit-line "FAIL" (at plan 1))))))))LAXIS");
    if (form.ast==studio_kit_clean_task) required_members={"project-path","ps-root","ps-plan","ps-clean","kit-line"};
    static const Value studio_named_sources=read_one(R"LAXIS((defn ps-named-sources (paths)
  (map (fn (path) (list path (host-read path))) paths)))LAXIS");
    static const Value studio_runtime_sources=read_one(R"LAXIS((defn ps-runtime-sources (record)
  (filter (fn (p) (not (eq? p (ps-entry-path (car record) (at record 1))))) (at record 2))))LAXIS");
    if (form.ast==studio_runtime_sources) required_members={"ps-entry-path"};
    static const Value studio_all_sources=read_one(R"LAXIS((defn ps-all-sources (plan entry)
  (filter (fn (p) (not (eq? p entry))) (ps-unique (reduce append (map ps-runtime-sources plan) nil)))))LAXIS");
    if (form.ast==studio_all_sources) required_members={"ps-runtime-sources","ps-unique"};
    static const Value studio_test_prelude=read_one(R"LAXIS((defn ps-test-prelude (plan)
  (ps-named-sources (ps-all-sources plan ""))))LAXIS");
    if (form.ast==studio_test_prelude) required_members={"ps-all-sources","ps-named-sources"};
    static const Value studio_test_path=read_one(R"LAXIS((defn ps-test-path (manifest path)
  (let ((project-candidate (text+ (ps-owner-prefix manifest) path)))
    (if (ps-module-name manifest)
      (let ((module-candidate (text+ (text-slice manifest 0 (- (text-length manifest) (text-length (file-name manifest)))) path)))
        (if (text-prefix? path "modules/") project-candidate
          (if (member? module-candidate (host-files)) module-candidate project-candidate)))
      project-candidate))))LAXIS");
    if (form.ast==studio_test_path) required_members={"ps-owner-prefix","ps-module-name","member?"};
    static const Value studio_test_paths=read_one(R"LAXIS((defn ps-test-paths (manifest doc)
  (map (fn (p) (ps-test-path manifest p)) (ps-field doc 'tests nil))))LAXIS");
    if (form.ast==studio_test_paths) required_members={"ps-test-path","ps-field"};
    static const Value studio_test_result_lines=read_one(R"LAXIS((defn ps-test-result-lines (paths results)
  (apply text+ (map (fn (path result) (text+ (if (car result) "PASS " "FAIL ") path "\n" (at result 1) "\n")) paths results))))LAXIS");
    static const Value studio_agent_test_items=read_one(R"LAXIS((defn agent-test-items (paths prelude done total results)
    (if (null? paths) (reverse results)
        (let ((path (car paths)))
            (host-progress (kit-line "LIVE PHASE" (text+ "TEST " path)))
            (let ((result (if (member? path (project-files)) (host-test (append prelude (ps-named-sources (list path)))) (list false "Missing test file" 0))))
                (host-progress (text+ (kit-line (if (car result) "PASS" "FAIL") path) (kit-progress (+ done 1) total)))
                (agent-test-items (cdr paths) prelude (+ done 1) total (cons result results)))))))LAXIS");
    if (form.ast==studio_agent_test_items) required_members={"kit-line","member?","project-files","ps-named-sources","kit-progress"};
    static const Value studio_agent_test_record=read_one(R"LAXIS((defn agent-test-record (root plan target)
    (let ((record (car (reverse plan))))
        (let ((paths (if (eq? target "") (ps-test-paths root (at record 1)) (list (project-path target))))
              (prelude (ps-test-prelude plan)))
            (if (null? paths) (list false "FAIL No configured test files; no tests executed")
                (do (host-progress (kit-progress 0 (length paths)))
                    (let ((results (agent-test-items paths prelude 0 (length paths) nil)))
                        (list (sequence-all? car results)
                            (text+ (kit-line "PHASE" "Execute configured tests") (kit-progress 0 (length paths))
                                (ps-test-result-lines paths results)
                                (length (filter car results)) "/" (length results) " test files passed\n" (kit-progress (length results) (length paths)) (kit-line (if (sequence-all? car results) "PASS" "FAIL") "TESTS"))))))))))LAXIS");
    if (form.ast==studio_agent_test_record)
        required_members={"ps-test-paths","project-path","ps-test-prelude","kit-progress","agent-test-items",
                          "sequence-all?","kit-line","ps-test-result-lines"};
    static const Value studio_agent_manifest_task=read_one(R"LAXIS((defn agent-manifest-task (action target)
    (let ((root (if (eq? action "test-file") (ps-root) (if (eq? target "") (ps-root) (project-path target)))))
        (if (not (member? root (project-files))) (list false "FAIL Manifest not found in selected project")
            (if (member? action '("build" "rebuild"))
                (let ((ok (ps-build root (eq? action "rebuild")))) (list ok (text+ status "\n" output)))
                (let ((plan (ps-plan root)))
                    (if (car plan) (agent-test-record root (at plan 1) (if (eq? action "test-file") target "")) (list false (at plan 1)))))))))LAXIS");
    static const Value studio_agent_task_core=read_one(R"LAXIS((defn agent-task-core (name action target selected-profile)
    (if (not (member? selected-profile '("Debug" "Release"))) (list false "Invalid profile")
        (do (host-set-project name) (set project name) (set project-prefix (text+ "projects/" name "/"))
            (set profile (if (eq? selected-profile "Debug") 'Debug 'Release))
            (if (member? action '("build" "rebuild" "test" "test-file")) (agent-manifest-task action target)
                (if (member? action '("run" "run-mixed"))
                    (let ((path (project-path target)))
                        (if (member? path (project-files)) (let ((result (host-test (ps-named-sources (list path))))) (list (car result) (at result 1))) (list false "Source file not found")))
                    (list false "Unknown IDE task")))))))LAXIS");
    static const Value studio_agent_task=read_one(R"LAXIS((defn agent-task (name action target selected-profile)
  (if (not (host-project-name? name)) (list false "FAIL Select a named project")
  (if (not (member? selected-profile '("Debug" "Release"))) (list false "FAIL Invalid profile")
    (do (host-set-project name) (set project name) (set project-prefix (if (eq? name "") "" (text+ "projects/" name "/")))
      (set profile (read selected-profile))
      (if (eq? action "log")
        (if (member? (kit-report-path) (host-files)) (read (host-read (kit-report-path))) (list false "FAIL No previous task report"))
        (do (host-progress (kit-line "LIVE PHASE" (text+ action " [" selected-profile "]")))
        (let ((result (if (eq? action "clean") (kit-clean-task target)
                       (if (eq? action "build-file") (kit-file-task target)
                         (agent-task-core name action target selected-profile)))))
          (let ((report (list (car result) (text+ (kit-line "PHASE" (text+ action " [" selected-profile "]")) (at result 1) "\n" (kit-line (if (car result) "PASS" "FAIL") "TASK")))))
            (host-write (kit-report-path) (text+ report)) report)))))))))LAXIS");
    if (form.ast==original_studio_build_project()) required_members={"agent-task"};
    if (form.ast==studio_agent_manifest_task)
        required_members={"ps-root","project-path","member?","project-files","ps-build","ps-plan","agent-test-record"};
    if (form.ast==studio_agent_task_core)
        required_members={"member?","agent-manifest-task","project-path","project-files","ps-named-sources"};
    if (form.ast==studio_agent_task)
        required_members={"member?","kit-report-path","kit-line","kit-clean-task","kit-file-task","agent-task-core"};
    static const Value studio_run_one_test=read_one(R"LAXIS((defn run-one-test (path)
    (if (member? path (project-files))
        (let ((r (host-test (list (list path (host-read path))))))
            (set test-output (text+ (if (car r) "PASS " "FAIL ") path "\n" (at r 1))) (set panel "Tests") (set status (if (car r) "Test passed" "Test failed")))
        (set status "Test file not found"))))LAXIS");
    if (form.ast==studio_run_one_test) required_members={"member?","project-files"};
    const bool admitted_named=form.ast==studio_run_one_test || form.ast==original_studio_build_project() || form.ast==studio_agent_manifest_task || form.ast==studio_agent_task_core || form.ast==studio_agent_task || form.ast==studio_agent_test_record || form.ast==studio_agent_test_items || form.ast==studio_test_result_lines || form.ast==studio_test_path || form.ast==studio_test_paths || form.ast==studio_test_prelude || form.ast==studio_all_sources || form.ast==studio_runtime_sources || form.ast==studio_named_sources || form.ast==studio_ps_clean || form.ast==studio_kit_clean_task || form.ast==studio_ps_cache_path || form.ast==studio_kit_file_task || form.ast==studio_kit_report_path || form.ast==original_studio_build_module() || form.ast==original_studio_build() || form.ast==original_studio_build_records() || form.ast==studio_kit_progress || form.ast==studio_kit_total || form.ast==studio_kit_record_result || form.ast==studio_mode || form.ast==original_studio_build_prelude() || form.ast==studio_fingerprint || form.ast==original_studio_build_sources() || form.ast==original_studio_build_source() || form.ast==studio_parse_source || form.ast==original_studio_plan() || form.ast==original_studio_order_deps() || form.ast==original_studio_visit() || form.ast==studio_source_record || form.ast==studio_source_dependencies || form.ast==original_studio_source_paths() || form.ast==studio_entry_path || form.ast==studio_listed_sources || form.ast==studio_build_files || form.ast==studio_build_report_file || form.ast==original_studio_assembly_file_with_prelude() || form.ast==studio_assembly_file || form.ast==original_studio_assembly_form() || member_definition || assistant_specs || form.ast==assistant_open_goals || form.ast==assistant_goal_evidence || form.ast==assistant_goal_fields || form.ast==original_assistant_goal_find_source() || form.ast==original_assistant_archive_record() || form.ast==assistant_meter_state || form.ast==original_assistant_journal_save() || form.ast==original_assistant_goal_update() || form.ast==assistant_restore_meter || form.ast==assistant_archive_prefix || form.ast==assistant_list_drop || form.ast==assistant_context_window || form.ast==original_assistant_model_tier() || form.ast==original_assistant_model_reasoning() || form.ast==original_assistant_model_compaction() || form.ast==original_assistant_archive_request() || form.ast==assistant_journal_restore || form.ast==assistant_journal_supported || form.ast==assistant_usage_field || form.ast==assistant_usage_details || form.ast==assistant_count_valid || form.ast==assistant_usage_details_label || form.ast==assistant_usage_label || form.ast==assistant_usage || form.ast==assistant_develop || form.ast==assistant_schema_list || form.ast==assistant_schema || form.ast==assistant_field || form.ast==assistant_run || form.ast==build_kit_safe_field || form.ast==build_kit_apk || assistant_tail_edges || original_console_bytecode_core(form.ast) ||
        original_project_selection(form.ast) || form.ast==studio_project_create_file ||
        form.ast==studio_new_project || form.ast==studio_ps_sync_project_list ||
        form.ast==original_studio_bootstrap_compile() || form.ast==native::artifact::original_studio_memory_report() || form.ast==original_studio_kit_line() || form.ast==studio_save_buffer || form.ast==studio_save_all ||
        form.ast==studio_project_create_file_scoped || form.ast==studio_new_module || form.ast==studio_ps_root || form.ast==original_studio_ps_module_path() ||
        form.ast==studio_ps_module_doc || form.ast==studio_ps_create_module ||
        form.ast==original_studio_project_manifests() || form.ast==studio_project_name_from_manifest || form.ast==studio_project_button || form.ast==studio_adaptive_dimensions || form.ast==studio_layout_backup_slot ||
        named_index_leaf(form.ast) ||
        (headed(form.ast,"defn") && list(form.ast)==native_pair::studio_legacy_renderer_definition()) ||
        original_layout_migration(form.ast) || original_layout_validation(form.ast) ||
        form.ast==studio_member || form.ast==studio_layout_equal || form.ast==original_wiki_require() ||
        form.ast==studio_wiki_field || form.ast==studio_wiki_topic || form.ast==studio_wiki_markup || form.ast==studio_wiki_dispatch || form.ast==studio_wiki_topic_strip || form.ast==studio_wiki_view || form.ast==studio_rich_wiki_view ||
        form.ast==studio_chat_remembered || form.ast==studio_chat_load_access ||
        form.ast==studio_project_manifest ||
        form.ast==studio_project_doc ||
        form.ast==studio_project_legacy ||
        form.ast==studio_project_migrate_one || form.ast==studio_migrate_library ||
        form.ast==studio_workspace_read || form.ast==studio_project_paths_in ||
        typed_named_definition(form.ast) ||
        numeric_definition(form.ast) || form.ast==alien_equal || form.ast==alien_id ||
        form.ast==alien_all || form.ast==alien_value ||
        form.ast==git_member || form.ast==git_quoted_symbol || form.ast==git_mode || form.ast==git_literal || form.ast==git_operand || form.ast==git_no_args || form.ast==git_status_argv || form.ast==git_diff_argv || form.ast==git_log_options || form.ast==git_commit_argv || form.ast==git_switch_argv || form.ast==git_remote_argv || form.ast==git_config_argv || form.ast==git_network_argv || form.ast==git_clone_argv || form.ast==git_dispatch || form.ast==git_argv ||
        form.ast==assistant_member || form.ast==assistant_agent_member || form.ast==assistant_all ||
        form.ast==assistant_identifier || form.ast==assistant_coordinate ||
        form.ast==assistant_command || form.ast==assistant_command_list || form.ast==assistant_unique ||
        form.ast==original_assistant_commands_validator() ||
        form.ast==assistant_lookup || form.ast==assistant_edge || form.ast==assistant_targets ||
        form.ast==assistant_reachable || form.ast==assistant_graph || form.ast==assistant_next_token ||
        form.ast==assistant_leaf_effective_shell ||
        form.ast==assistant_leaf_model ||
        form.ast==assistant_leaf_whitespace ||
        form.ast==assistant_leaf_command ||
        form.ast==assistant_leaf_with_commands ||
        form.ast==assistant_leaf_tail || form.ast==assistant_address ||
        form.ast==assistant_json_string || form.ast==assistant_object || form.ast==assistant_message || form.ast==assistant_tool_output || form.ast==assistant_request || form.ast==assistant_emit || form.ast==assistant_prefix || form.ast==assistant_executor_p || form.ast==assistant_edit_p || form.ast==assistant_report_tool || form.ast==assistant_result_status ||
        form.ast==assistant_chat_route || form.ast==assistant_move || form.ast==assistant_join || form.ast==assistant_array ||
        form.ast==assistant_with_command || form.ast==assistant_without_command || form.ast==assistant_trim_start || form.ast==assistant_split_first ||
        form.ast==assistant_graph_edit_with_profile ||
        form.ast==assistant_graph_edit_with_edge ||
        form.ast==assistant_graph_edit_without_edge ||
        form.ast==assistant_graph_edit_without_profile ||
        std::find(canonical_promises.begin(),canonical_promises.end(),form.ast)!=canonical_promises.end() ||
        std::find(native_set_operations.begin(),native_set_operations.end(),form.ast)!=native_set_operations.end();
    const bool named=admitted_named || headed(form.ast,"defn");
    const bool phase=closed_saved_phase(form.ast);
    const bool standard=!named && standard_library_expression(form.ast).has_value();
    const bool promise=!named && native_pair::bundled_force_expression(form.ast);
    const bool graphical=standard && headed(form.ast,"g-wiki");
    const bool member_expression=!named && complex_expression(form.ast,required_members);
    if (!named && !member_expression) required_members.clear();
    if (graphical) required_members={"%wiki-result"};
    static const auto runtime_report=read_one("(print (list \"LAXIS 0.23.9 runtime self-check\" (laxis-runtime-checks)))");
    static const auto runtime_verify=read_one("(laxis-check-runtime)");
    if (form.ast==runtime_report) required_members={"laxis-runtime-checks"};
    if (form.ast==runtime_verify) required_members={"laxis-check-runtime"};
    if (!named && !member_expression && !phase && !graphical) {
        std::set<std::string> staged_members;
        if (bounded_staging_expression(form.ast,staged_members))
            required_members=std::move(staged_members);
    }
    const auto data=octets(fields[1]);
    const auto magic=named ? native::artifact::magic : native::artifact::expression_magic;
    if (!native::artifact::has_magic(data,magic)) throw Error("wrong AOT artifact kind");
    auto header=std::span<const std::uint8_t>(data).subspan(magic.size());
    const auto size=native::artifact::take_u32(header);
    constexpr unsigned rest=4*sizeof(std::uint32_t);
    if (size!=form.end || header.size()<rest+size ||
        !form.matches_legacy_padded({reinterpret_cast<const char*>(header.data()+rest),size}))
        throw Error("AOT artifact source differs from trusted unit");
    // This is the stock verifier, run only in preparation. It checks every
    // word plus metadata and returns privately owned, source-derived code.
    auto verified=native::verify_pair_machine_program(data,magic,!named,origin,true);
    if (verified.source!=form.ast || verified.program.saved_phase_entry!=phase)
        throw Error("unexpected AOT source or activation mode");
    // Named artifacts are parsed without a file label for byte verification;
    // activation uses the exact independently parsed companion spans.
    if (named && !phase) verified.source=form.ast;
    // Ordinary expressions already have a source-derived native entry and
    // are linked with the runtime's canonical binding checks during activation.
    // Saved phases and special module entries still require explicit admission.
    if (((named && !admitted_named) || (!named && !phase && !standard && !promise && !numeric_import(form.ast))) &&
        !verified.program.ordinary_lexical_entry)
        throw Error("expected verified ordinary lexical activation in "+origin+
                    (named && list(form.ast).size()>1 ? " for "+repr(list(form.ast)[1]) : ""));
    std::optional<Verified> phase_child;
    if (phase && closed_phase_module(form.ast)) phase_child=authenticate_phase_child(verified);
    if (phase && closed_lazy_builder(form.ast)) phase_child=authenticate_phase_child(verified,true);
    return {form.ast,{},std::move(verified),named,std::move(required_members),std::move(phase_child)};
}

constexpr std::array<std::string_view,6> lazy_sequence_group={
    "take-step","%lazy-list-class","lazy-list","lazy-list?","lazy-take-step","take"
};

bool original_lazy_sequence_group_at(const std::vector<Form>& forms,std::size_t start) {
    if (forms.size()-start<lazy_sequence_group.size() || !headed(forms[start].ast,"defn"))
        return false;
    for (std::size_t n=0;n<lazy_sequence_group.size();++n) {
        const auto& source=forms[start+n].ast;
        std::set<std::string> members;
        if (!(n==1 ? original_pure_initializer(source) : original_lazy_sequence(source,members)) ||
            symbol(list(source)[1])!=lazy_sequence_group[n])
            return false;
    }
    return true;
}

constexpr std::array<std::string_view,6> wiki_word_members={
    "%wiki-lower-code","%wiki-lower","%wiki-word-code?","%wiki-finish-word","%wiki-scan-words","%wiki-words"
};

bool original_wiki_named_member(const Value& source,std::string_view name) {
    std::set<std::string> members;
    return original_parallel_or_lazy(source,members) && symbol(list(source)[1])==name;
}

bool original_wiki_word_group_at(const std::vector<Form>& forms,std::size_t start) {
    if (forms.size()-start<wiki_word_members.size() || !headed(forms[start].ast,"defn")) return false;
    for (std::size_t n=0;n<wiki_word_members.size();++n)
        if (!original_wiki_named_member(forms[start+n].ast,wiki_word_members[n])) return false;
    return true;
}

constexpr std::array<std::string_view,12> wiki_key_validation_members={
    "%wiki-require","%wiki-field?","%wiki-payload","%wiki-lower-code","%wiki-lower",
    "%wiki-word-code?","%wiki-finish-word","%wiki-scan-words","%wiki-words",
    "%wiki-join","%wiki-key-set","%wiki-check-keys"
};

constexpr std::array<std::string_view,10> wiki_resolver_members={
    "%wiki-check-entry","%wiki-check-term","%wiki-load!","%wiki-intersect","%wiki-root-keys",
    "%wiki-bounded-keys","%wiki-visit","%wiki-unique","%wiki-result","wiki"
};

std::size_t original_wiki_validation_or_resolver_size(const std::vector<Form>& forms,std::size_t start) {
    const auto validation=wiki_key_validation_members.size();
    if (forms.size()-start<validation || forms[start].ast!=original_wiki_require()) return 0;
    for (std::size_t n=1;n<validation;++n)
        if (!original_wiki_named_member(forms[start+n].ast,wiki_key_validation_members[n])) return 0;
    // The full resolver shares the original table binding, immediately
    // preceding these declarations. Never cross any source action.
    if (!start || !wiki_table_definition(forms[start-1].ast) ||
        forms.size()-start<validation+wiki_resolver_members.size()) return validation;
    for (std::size_t n=0;n<wiki_resolver_members.size();++n)
        if (!original_wiki_named_member(forms[start+validation+n].ast,wiki_resolver_members[n]))
            return validation;
    return validation+wiki_resolver_members.size();
}

constexpr std::array<std::string_view,2> wiki_payload_members={"%wiki-field?","%wiki-payload"};

bool original_wiki_payload_group_at(const std::vector<Form>& forms,std::size_t start) {
    if (forms.size()-start<=wiki_payload_members.size() || forms[start].ast!=original_wiki_require()) return false;
    for (std::size_t n=0;n<wiki_payload_members.size();++n) {
        const auto& source=forms[start+1+n].ast;
        std::set<std::string> members;
        if (!original_parallel_or_lazy(source,members) || symbol(list(source)[1])!=wiki_payload_members[n])
            return false;
    }
    return true;
}
}

Value detail::invoke_studio_preview_policy(Runtime& compiler,const Value& query,const Value& data) {
    auto& env=NativePairTraceAccess::top_level(compiler);
    return invoke_compiled_entry(compiler,env,"arm64-studio-preview-policy",{query,data});
}

Value detail::invoke_studio_stage_entry(Runtime& compiler,bool emit_assembly,const Value& operand) {
    auto& env=NativePairTraceAccess::top_level(compiler);
    return invoke_compiled_entry(compiler,env,
        emit_assembly ? "arm64-independent-native-emit-ir" : "arm64-independent-native-ir",{operand});
}

namespace {
void install_verified_bootstrap(Runtime& compiler,std::span<const std::string_view> units,
                                std::span<const std::string_view> required) {
    if (units.empty()) throw Error("independent compiler requires its old-compiler native bootstrap bundle");
    std::vector<Verified> group;
    std::set<std::string> names;
    for (const auto& unit:units) {
        const auto data=std::span(reinterpret_cast<const std::uint8_t*>(unit.data()),unit.size());
        for (auto& verified:native::verify_pair_file_artifact(data)) {
            if (group.size()>=4096 || verified.initializer || verified.program.saved_phase_entry)
                throw Error("invalid native compiler bootstrap declaration");
            const auto signature=list(verified.source);
            if (signature.size()<4 || !names.insert(symbol(signature[1])).second)
                throw Error("duplicate or invalid native compiler bootstrap binding");
            group.push_back(std::move(verified));
        }
    }
    for (const auto& entry:required)
        if (!names.contains(std::string(entry))) throw Error("native compiler bootstrap is missing entry points");
    (void)activate_checked_artifacts(compiler,group);
}
}

void install_native_bootstrap(Runtime& compiler,std::span<const std::string_view> units) {
    static constexpr std::string_view required[]{"arm64-emit-module-set","arm64-compile-file-port",
        "arm64-emit-module-set-retry","arm64-aot-emit-peer-artifact"};
    install_verified_bootstrap(compiler,units,required);
}

void detail::install_independent_ir_compiler(Runtime& compiler,std::span<const std::string_view> units) {
    static constexpr std::string_view required[]{"arm64-independent-native-ir","arm64-independent-native-emit-ir"};
    if (units.size()!=23) throw Error("invalid independent IR compiler bundle");
    install_verified_bootstrap(compiler,units,required);
}

void detail::install_studio_preview_policy(Runtime& compiler,std::span<const std::string_view> units) {
    static constexpr std::string_view required[]{
        "arm64-studio-preview-policy","arm64-control-name-member?","arm64-phase-form?","arm64-phase-i64?"};
    if (units.size()!=3) throw Error("invalid native Studio preview policy bundle");
    install_verified_bootstrap(compiler,units,required);
}

Sources collect_sources(const std::string& entry,HostLoadSource source,const ResolveSource& resolve) {
    Sources catalog;
    std::size_t total=0;
    const auto collect=[&](auto&& self,const std::string& key,HostLoadSource unit)->void {
        if (catalog.size()>=128 || unit.bytes.size()>1024*1024-total)
            throw Error("AOT source catalog exceeds limit");
        total+=unit.bytes.size();
        const auto& saved=catalog.emplace(key,std::move(unit)).first->second;
        for (const auto& form:split_forms(saved)) {
            if (!headed(form.ast,"load")) continue;
            const auto call=list(form.ast);
            if (call.size()!=2) throw Error("expected a literal AOT load");
            const auto& dep=as_text(call[1]);
            if (!checked_native_load_name(dep) && !checked_native_module_path(dep))
                throw Error("unsupported AOT source-load path");
            if (!catalog.contains(dep)) self(self,dep,resolve(dep));
        }
    };
    collect(collect,entry,std::move(source));
    return catalog;
}

struct PreparedSet::Plan {
    std::string entry;
    std::map<std::string,Unit> units;
    std::shared_ptr<const PreparedPromiseBundle> promise_bundle;
    std::optional<SequenceLeafPrograms> sequence_leaves;
    std::shared_ptr<const PreparedIrBundle> ir;
};
namespace {
struct EmitResume {
    std::filesystem::path file;
    std::string build_key;
    const List& identity;
    std::int64_t batch=64;
    bool stop_after_save=false;
    static constexpr std::size_t byte_limit=16*1024*1024;

    static std::optional<EmitResume> select(const List& identity) {
        const auto* path=std::getenv("LAXIS_AOT_CHECKPOINT_FILE");
        if (!path || !*path) return std::nullopt;
        const auto* raw_key=std::getenv("LAXIS_AOT_CHECKPOINT_KEY");
        const std::string key=raw_key ? raw_key : "";
        if (key.size()!=64 || !std::all_of(key.begin(),key.end(),[](char c) {
            return (c>='0' && c<='9') || (c>='a' && c<='f');}))
            throw Error("AOT checkpoint requires an exact compiler SHA-256 key");
        EmitResume result{path,key,identity};
        if (const auto* raw_batch=std::getenv("LAXIS_AOT_CHECKPOINT_BATCH")) {
            const std::string_view batch=raw_batch;
            const auto [last,error]=std::from_chars(batch.data(),batch.data()+batch.size(),result.batch);
            if (error!=std::errc{} || last!=batch.data()+batch.size() || result.batch<1 || result.batch>512)
                throw Error("invalid AOT checkpoint batch size");
        }
        result.stop_after_save=std::getenv("LAXIS_AOT_CHECKPOINT_STOP_AFTER_SAVE")!=nullptr;
        return result;
    }

    List load() const {
        std::error_code ec;
        if (!std::filesystem::exists(file,ec)) {
            if (ec) throw Error("cannot check local AOT checkpoint");
            return {};
        }
        const auto size=std::filesystem::file_size(file,ec);
        if (ec || size>byte_limit) throw Error("local AOT checkpoint exceeds its limit or cannot be read");
        std::ifstream in(file,std::ios::binary);
        std::string bytes(static_cast<std::size_t>(size),'\0');
        if (!in.read(bytes.data(),static_cast<std::streamsize>(bytes.size())) || in.peek()!=std::char_traits<char>::eof())
            throw Error("cannot read complete local AOT checkpoint");
        const auto payload=list(read_one(bytes));
        if (payload.size()!=4 || payload[0]!=Value(Symbol{"aot-emit-checkpoint-v1"}) ||
            payload[1]!=Value(build_key) || payload[2]!=Value(identity))
            throw Error("local AOT checkpoint belongs to a different source or compiler");
        auto records=list(payload[3]);
        if (records.size()>4096) throw Error("local AOT checkpoint has too many records");
        std::set<std::string> seen;
        for (const auto& record:records) {
            if (!std::holds_alternative<Pair>(record.data) || !seen.insert(as_text(car(record))).second)
                throw Error("invalid local AOT checkpoint record");
            const auto item=list(cdr(record));
            if (item.size()!=2) throw Error("invalid local AOT checkpoint action");
        }
        std::clog << "AOT checkpoint resumed: " << records.size() << " completed actions\n" << std::flush;
        return records;
    }

    void save(const List& records) const {
        if (records.size()>4096) throw Error("local AOT checkpoint has too many records");
        const auto bytes=repr(Value(List{Symbol{"aot-emit-checkpoint-v1"},build_key,Value(identity),Value(records)}));
        if (bytes.size()>byte_limit) throw Error("local AOT checkpoint exceeds its byte limit");
        auto temporary=file;
        temporary += ".writing";
        std::error_code ec;
        if (std::filesystem::is_symlink(temporary,ec))
            throw Error("a local AOT checkpoint temporary path must not be a symbolic link");
        {
            std::ofstream out(temporary,std::ios::binary|std::ios::trunc);
            if (!out) throw Error("cannot open local AOT checkpoint for writing");
            const auto permissions=std::filesystem::perms::owner_read|std::filesystem::perms::owner_write;
            std::filesystem::permissions(temporary,permissions,std::filesystem::perm_options::replace,ec);
            if (ec) throw Error("cannot restrict local AOT checkpoint permissions");
            out.write(bytes.data(),static_cast<std::streamsize>(bytes.size()));
            out.close();
            if (!out) throw Error("cannot save local AOT checkpoint");
        }
        std::filesystem::rename(temporary,file,ec);
        if (ec) throw Error("cannot publish local AOT checkpoint");
        std::clog << "AOT checkpoint saved: " << records.size() << " completed actions\n" << std::flush;
        if (stop_after_save) throw Error("AOT checkpoint saved; resume requested");
    }
};
}
lisp::Value emit(Runtime& compiler,const std::string& entry,const Sources& sources) {
    List inputs,fragment_rows;
    const auto layout=catalog_layout(sources);
    std::size_t remaining_fragment_bytes=extended_fragment_limit;
    const auto budget_fragment=[&](std::size_t size,const Form& form) {
        if (!layout.compact_declarations) return;
        if (size>remaining_fragment_bytes) {
            const auto located=form.ast.origin ? " at "+form.ast.origin->source+":"+
                std::to_string(form.ast.origin->line)+":"+std::to_string(form.ast.origin->column) : "";
            throw Error("extended AOT fragment budget exceeded"+located);
        }
        remaining_fragment_bytes-=size;
    };
    for (const auto& [key,source]:sources) {
        inputs.emplace_back(List{key,source.bytes});
        List fragments;
        const auto& forms=layout.units.at(key);
        const bool extended=forms.size()>legacy_action_limit;
        bool has_compact=false;
        for (std::size_t index=0;index<forms.size();++index) {
            const auto& f=forms[index];
            if (compact_layout_edit_group_at(forms,index)) {
                const auto count=original_layout_edit_group().size();
                const auto begin=f.expression_begin(),end=forms[index+count-1].end;
                budget_fragment(4*sizeof(std::uint32_t)+end-begin,f);
                has_compact=true;
                fragments.emplace_back(List{std::int64_t(begin),std::int64_t(end),
                    std::int64_t(f.ast.origin->line),std::int64_t(f.ast.origin->column),
                    std::string(f.source.substr(begin,end-begin)),Symbol{"layout-edit-group"},std::int64_t(count)});
                for (std::size_t n=1;n<count;++n) fragments.emplace_back(std::string{});
                index+=count-1;
                continue;
            }
            const bool seed=compact_seed(f);
            const bool declaration=compact_declaration(f,layout.compact_declarations);
            if (seed || declaration || compact_expression(f,extended)) {
                const auto begin=f.expression_begin();
                budget_fragment(4*sizeof(std::uint32_t)+f.end-begin,f);
                has_compact=true;
                List metadata{std::int64_t(begin),std::int64_t(f.end),
                    std::int64_t(f.ast.origin->line),std::int64_t(f.ast.origin->column),
                    std::string(f.source.substr(begin,f.end-begin))};
                if (seed) metadata.emplace_back(Symbol{"seed"});
                if (declaration) {
                    if (const auto rhs=root_definition_rhs(f)) {
                        metadata[4]=std::string(rhs->source.substr(rhs->begin,rhs->end-rhs->begin));
                        metadata.emplace_back(Symbol{"value"});
                    } else metadata.emplace_back(Symbol{"declaration"});
                }
                fragments.emplace_back(std::move(metadata));
            } else if (layout_source_reference(f.ast) ||
                       (f.end>native::artifact::source_limit && headed(f.ast,"load"))) {
                // Both planner and verifier derive the checked dependency
                // from the trusted catalog, never from a padded fragment.
                // The exact layout alias likewise uses the trusted declaration.
                fragments.emplace_back(std::string{});
            } else {
                if (f.end>native::artifact::source_limit) {
                    auto location=source.origin;
                    if (f.ast.origin)
                        location+=":"+std::to_string(f.ast.origin->line)+":"+std::to_string(f.ast.origin->column);
                    throw Error("large AOT source extent requires an audited compact expression at "+location);
                }
                if (const auto split=split_inline_declaration_do(f)) {
                    budget_fragment(split->declaration.end+split->tail_source.size(),f);
                    fragments.emplace_back(List{split->declaration.legacy_padded(),split->tail_source});
                } else if (const auto budget=NativePairTraceAccess::budget_force_projection(f.ast)) {
                    auto projection=repr(*budget);
                    budget_fragment(projection.size(),f);
                    fragments.emplace_back(std::move(projection));
                } else if (const auto rhs=root_definition_rhs(f)) {
                    budget_fragment(rhs->end,f);
                    fragments.emplace_back(rhs->legacy_padded());
                } else {
                    budget_fragment(f.end,f);
                    fragments.emplace_back(f.legacy_padded());
                }
            }
        }
        if (extended && !has_compact)
            throw Error("extended AOT unit requires compact transport");
        fragment_rows.push_back(cons(Value(key),Value(std::move(fragments))));
    }
    auto& env=NativePairTraceAccess::top_level(compiler);
    const List original_args{entry,Value(std::move(inputs)),Value(fragment_rows)};
    // Recovery is only for checked ordinary lexical lowering rejected by
    // the preferred emitter, never for malformed input or resource limits.
    const auto managed_diagnostic=[](const Error& e)->std::string_view {
        std::string_view message=e.what();
        message=message.substr(0,message.find('\n'));
        if (message.starts_with(":error: ")) message.remove_prefix(8);
        return message;
    };
    const auto unsupported_peer=[&](const Error& e)->std::string_view {
        const auto message=managed_diagnostic(e);
        for (const std::string_view prefix:{"Unsupported native scoped operator: ","Unsupported managed operator: "})
            if (message.starts_with(prefix)) return message.substr(prefix.size());
        return {};
    };
    const auto retryable=[&](const Error& e) {
        const auto message=managed_diagnostic(e);
        return !unsupported_peer(e).empty() || message=="Unbound managed expression symbol" ||
            message=="Shadowed managed operator" ||
            message=="Managed text-length requires lexical text" ||
            message=="native artifact requires a named definition";
    };
    const bool diagnose=std::getenv("LAXIS_AOT_DIAGNOSE_EMIT")!=nullptr;
    List checkpoint_identity{original_args.at(0),original_args.at(1)};
    const auto checkpoint=EmitResume::select(checkpoint_identity);
    const auto resume_emit=[&](List replacements) -> Value {
        // Find the actual failed ordinary action by replaying the native
        // emitter with out-of-band progress. Never speculate about an
        // originally successful form or dispatch user source in C++.
        std::map<std::string,List,std::less<>> fragments_by_unit;
        for (const auto& row:fragment_rows)
            fragments_by_unit.emplace(as_text(car(row)),list(cdr(row)));
        using ArrayCall=native_pair::ArrayListCall;
        for (const auto& record:replacements) {
            const std::string_view address=as_text(car(record));
            const auto separator=address.rfind('#');
            if (separator==address.npos) throw Error("invalid local AOT checkpoint action address");
            const auto unit=layout.units.find(std::string(address.substr(0,separator)));
            const auto position=address.substr(separator+1);
            std::size_t index=0;
            const auto [last,error]=std::from_chars(position.data(),position.data()+position.size(),index);
            if (unit==layout.units.end() || error!=std::errc{} || last!=position.data()+position.size() ||
                index>=unit->second.size() || !headed(unit->second[index].ast,"defn"))
                throw Error("invalid local AOT checkpoint action address");
        }
        std::set<std::pair<std::string,std::size_t>> attempted;
        constexpr std::size_t max_peer_retries=128;
        for (;;) {
            List seed{Value(Nil{})};
            // Replaying older verified bootstrap bundles does not require the
            // optional yield mode; the second cell is reserved in this mode.
            if (checkpoint) seed.emplace_back(checkpoint->batch);
            const auto journal=native_pair::native_array_list_call(ArrayCall::Make,seed);
            const auto capture_completed=[&] {
                const auto completed=list(native_pair::native_array_list_call(ArrayCall::ToList,{journal}));
                replacements.insert(replacements.end(),completed.begin()+(checkpoint ? 2 : 1),completed.end());
            };
            auto retry_args=original_args;
            retry_args.push_back(journal);
            retry_args.emplace_back(replacements);
            try {
                return invoke_compiled_entry(compiler,env,"arm64-emit-module-set-retry",retry_args);
            } catch (const Error& selected_failure) {
                if (checkpoint && managed_diagnostic(selected_failure)=="AOT checkpoint yield") {
                    capture_completed();
                    checkpoint->save(replacements);
                    continue;
                }
                const auto selected_exception=std::current_exception();
                const auto operator_name=unsupported_peer(selected_failure);
                const auto failed=native_pair::native_array_list_call(ArrayCall::Ref,{journal,Value(std::int64_t(0))});
                if (!is_list(failed)) throw;
                const auto row=list(failed);
                if (row.size()!=2 || attempted.size()>=max_peer_retries) throw;
                const auto& key=as_text(row[0]);
                const auto at=integer(row[1]);
                if (!layout.units.contains(key) || !fragments_by_unit.contains(key) || at<0) throw;
                const auto index=static_cast<std::size_t>(at);
                const auto& forms=layout.units.at(key);
                const auto& fragments=fragments_by_unit.at(key);
                if (diagnose && index<forms.size()) {
                    const auto& source=forms[index].ast;
                    const auto head=is_list(source) ? list(source) : List{};
                    std::clog << "AOT emit failed: " << key << "[" << index << "]";
                    if (source.origin)
                        std::clog << " " << source.origin->source << ":" << source.origin->line;
                    if (head.size()>1 && headed(source,"defn")) std::clog << " " << repr(head[1]);
                    std::string_view message=selected_failure.what();
                    std::clog << ": " << message.substr(0,message.find('\n')) << '\n' << std::flush;
                }
                if (!retryable(selected_failure)) throw;
                if (index>=forms.size() || index>=fragments.size() || !headed(forms[index].ast,"defn") ||
                    !attempted.emplace(key,index).second) throw;
                const auto peers=ordinary_peers_at(layout,key,index);
                const auto& signatures=peers.signatures;
                try {
                    (void)checked_ordinary_unit_plan(forms[index].ast,signatures,operator_name);
                } catch (const Error&) {
                    // The preferred diagnostic remains authoritative if the
                    // independent stock compiler cannot derive a closed plan.
                    std::rethrow_exception(selected_exception);
                }
                capture_completed();
                const auto definition=list(forms[index].ast);
                const auto owner=signatures.find(symbol(definition[1]));
                if (owner==signatures.end() || owner->second<0) throw;
                List signatures_for_compiler;
                for (const auto& [name,arity]:signatures)
                    if (arity>=0) signatures_for_compiler.push_back(cons(Value(Symbol{name}),Value(std::int64_t(arity))));
                const auto artifact=invoke_compiled_entry(compiler,env,"arm64-aot-emit-peer-artifact",
                    {fragments[index],forms[index].ast,Value(std::move(signatures_for_compiler))});
                replacements.push_back(cons(Value(key+"#"+std::to_string(index)),artifact));
                if (checkpoint) checkpoint->save(replacements);
            }
        }
    };
    Value image;
    if (checkpoint) {
        image=resume_emit(checkpoint->load());
    } else {
        try {
            image=invoke_compiled_entry(compiler,env,"arm64-emit-module-set",original_args);
        } catch (const Error& original_failure) {
            if (!diagnose && !retryable(original_failure)) throw;
            image=resume_emit({});
        }
    }
    const bool promises=uses_prepared_promises(sources);
    const bool sequence=uses_sequence_leaves(sources);
    const auto ir=prepared_ir_sources(sources);
    if (!promises && !sequence && ir.empty()) return image;
    auto records=list(image);
    if (promises) records.push_back(emit_promise_bundle(compiler,env));
    if (sequence) records.push_back(emit_sequence_leaves(compiler,env));
    if (!ir.empty()) records.push_back(emit_prepared_ir(compiler,env,ir));
    return Value(std::move(records));
}
PreparedSet PreparedSet::authenticate(Runtime& reference,const std::string& entry,
                                        const Sources& sources,const Value& image) {
    auto plan=std::make_shared<Plan>();
    plan->entry=entry;
    const auto needs_bundle=uses_prepared_promises(sources);
    const auto canonical_promises=needs_bundle ? NativePairTraceAccess::original_promise_definitions(reference) : List{};
    const auto needs_sequence=uses_sequence_leaves(sources);
    const auto ir_sources=prepared_ir_sources(sources);
    const auto layout=catalog_layout(sources);
    for (const auto& raw:list(image)) {
        const auto record=list(raw);
        if (record.size()!=2) throw Error("invalid AOT unit record");
        const auto key=as_text(record[0]);
        if (key==promise_bundle_key) {
            if (!needs_bundle || plan->promise_bundle) throw Error("unexpected prepared Promise module");
            plan->promise_bundle=authenticate_promise_bundle(reference,record[1]);
            continue;
        }
        if (key==sequence_leaf_bundle_key) {
            if (!needs_sequence || plan->sequence_leaves) throw Error("unexpected prepared sequence leaf module");
            plan->sequence_leaves=authenticate_sequence_leaves(record[1]);
            continue;
        }
        if (key==prepared_ir_key) {
            if (ir_sources.empty() || plan->ir) throw Error("unexpected prepared IR module");
            plan->ir=authenticate_prepared_ir(ir_sources,record[1]);
            continue;
        }
        const auto it=sources.find(key);
        if (it==sources.end() || plan->units.contains(key)) throw Error("unknown or duplicate AOT unit");
        const auto& forms=layout.units.at(key);
        const auto code=list(record[1]);
        if (code.size()!=forms.size()) throw Error("incomplete AOT unit");
        const bool extended=forms.size()>legacy_action_limit;
        if (extended && std::none_of(code.begin(),code.end(),[](const auto& action) {
                return headed(action,"compact-artifact") || headed(action,"compact-seed") ||
                    headed(action,"compact-declaration") || headed(action,"compact-peer-declaration");
            }))
            throw Error("extended AOT unit requires compact transport");
        Unit unit{it->second,{}};
        const bool uses_peer_records=std::any_of(code.begin(),code.end(),[](const auto& action) {
            return headed(action,"peer-artifact") || headed(action,"compact-peer-declaration");
        });
        std::map<std::string,const Form*,std::less<>> templates;
        constexpr std::size_t promise_kernel_size=6;
        for (std::size_t i=0;i<forms.size();++i) {
            const bool promise_kernel=canonical_promises.size()>promise_kernel_size &&
                forms.size()-i>=promise_kernel_size &&
                std::equal(canonical_promises.begin(),canonical_promises.begin()+promise_kernel_size,
                    forms.begin()+i,[](const Value& expected,const Form& form){return expected==form.ast;});
            if (promise_kernel) {
                std::vector<Verified> group;
                group.reserve(promise_kernel_size);
                for (std::size_t j=i;j<i+promise_kernel_size;++j) {
                    auto action=authenticate_form(forms[j],code[j],unit.source.origin,canonical_promises,layout.compact_declarations);
                    if (!action.definition || !action.artifact || !action.required_members.empty())
                        throw Error("invalid bundled native Promise declaration");
                    group.push_back(std::move(*action.artifact));
                }
                unit.actions.push_back({forms[i].ast,{},{},false,{},{},std::move(group)});
                i+=promise_kernel_size-1;
            } else if (original_lazy_sequence_group_at(forms,i)) {
                std::vector<Verified> group;
                std::set<std::string> earlier;
                for (std::size_t j=0;j<lazy_sequence_group.size();++j) {
                    auto action=authenticate_form(forms[i+j],code[i+j],unit.source.origin,canonical_promises,layout.compact_declarations);
                    if (j==1 && action.declaration_group.size()==1 &&
                        action.declaration_group.front().initializer && !action.definition && !action.artifact &&
                        action.required_members.empty()) {
                        group.push_back(std::move(action.declaration_group.front()));
                    } else if (j!=1 && action.definition && action.artifact &&
                        std::includes(earlier.begin(),earlier.end(),
                            action.required_members.begin(),action.required_members.end())) {
                        group.push_back(std::move(*action.artifact));
                    } else {
                        throw Error("invalid bundled native lazy sequence declaration");
                    }
                    earlier.emplace(lazy_sequence_group[j]);
                }
                // Link only the exact contiguous kernel; leave earlier or later
                // actions in their existing source order.
                unit.actions.push_back({forms[i].ast,{},{},false,{},{},std::move(group)});
                i+=lazy_sequence_group.size()-1;
            } else if (const auto wiki_size=original_wiki_validation_or_resolver_size(forms,i)) {
                std::vector<Verified> group;
                std::set<std::string> earlier;
                if (wiki_size>wiki_key_validation_members.size()) earlier.emplace("%wiki-tables");
                for (std::size_t j=0;j<wiki_size;++j) {
                    auto action=authenticate_form(forms[i+j],code[i+j],unit.source.origin,canonical_promises,layout.compact_declarations);
                    if (!action.definition || !action.artifact ||
                        !std::includes(earlier.begin(),earlier.end(),
                            action.required_members.begin(),action.required_members.end()))
                        throw Error("invalid bundled native Wiki key validation declaration");
                    group.push_back(std::move(*action.artifact));
                    earlier.emplace(j<wiki_key_validation_members.size() ? wiki_key_validation_members[j] :
                        wiki_resolver_members[j-wiki_key_validation_members.size()]);
                }
                unit.actions.push_back({forms[i].ast,{},{},false,{},{},std::move(group)});
                i+=wiki_size-1;
            } else if (original_wiki_word_group_at(forms,i)) {
                std::vector<Verified> group;
                std::set<std::string> earlier;
                for (std::size_t j=0;j<wiki_word_members.size();++j) {
                    auto action=authenticate_form(forms[i+j],code[i+j],unit.source.origin,canonical_promises,layout.compact_declarations);
                    if (!action.definition || !action.artifact ||
                        !std::includes(earlier.begin(),earlier.end(),
                            action.required_members.begin(),action.required_members.end()))
                        throw Error("invalid bundled native Wiki scanner declaration");
                    group.push_back(std::move(*action.artifact));
                    earlier.emplace(wiki_word_members[j]);
                }
                unit.actions.push_back({forms[i].ast,{},{},false,{},{},std::move(group)});
                i+=wiki_word_members.size()-1;
            } else if (original_wiki_payload_group_at(forms,i)) {
                // All three declarations are exact and adjacent. Authenticate
                // each original span before linking the payload's private calls.
                std::vector<Verified> group;
                for (std::size_t j=0;j<=wiki_payload_members.size();++j) {
                    auto action=authenticate_form(forms[i+j],code[i+j],unit.source.origin,canonical_promises,layout.compact_declarations);
                    const auto required=j==wiki_payload_members.size()
                        ? std::set<std::string>{"%wiki-require","%wiki-field?"} : std::set<std::string>{};
                    if (!action.definition || !action.artifact || action.required_members!=required)
                        throw Error("invalid bundled native Wiki payload declaration");
                    group.push_back(std::move(*action.artifact));
                }
                unit.actions.push_back({forms[i].ast,{},{},false,{},{},std::move(group)});
                i+=wiki_payload_members.size();
            } else if (headed(forms[i].ast,"defgeneric") && i+1<forms.size() &&
                       headed(forms[i+1].ast,"defmethod")) {
                // Methods may only attach to a generic in the same checked
                // activation. Group adjacent methods for the same declaration
                // without hoisting anything across another source action.
                const auto declaration=native::artifact::module_initializer(forms[i].ast);
                if (!declaration || !declaration->generic_arity)
                    throw Error("invalid native generic declaration");
                auto first=authenticate_form(forms[i],code[i],unit.source.origin,
                    canonical_promises,layout.compact_declarations);
                if (first.declaration_group.size()!=1 ||
                    !first.declaration_group.front().initializer ||
                    !first.declaration_group.front().initializer->generic_arity)
                    throw Error("invalid native generic activation group");
                auto group=std::move(first.declaration_group);
                while (i+1<forms.size() && headed(forms[i+1].ast,"defmethod")) {
                    const auto method=native::artifact::module_initializer(forms[i+1].ast);
                    if (!method || !method->method)
                        throw Error("invalid native generic method");
                    if (method->binding!=declaration->binding) break;
                    auto checked=authenticate_form(forms[i+1],code[i+1],unit.source.origin,
                        canonical_promises,layout.compact_declarations);
                    if (checked.declaration_group.size()!=1 ||
                        !checked.declaration_group.front().initializer ||
                        !checked.declaration_group.front().initializer->method)
                        throw Error("invalid native generic method group");
                    group.push_back(std::move(checked.declaration_group.front()));
                    ++i;
                }
                const auto group_head=group.front().source;
                unit.actions.push_back({group_head,{},{},false,{},{},std::move(group)});
            } else if (forms[i].ast==original_ui_request_group().front()) {
                auto group=authenticate_ui_group(forms,code,i);
                i+=group.size()-1;
                const auto group_head=group.front().source;
                unit.actions.push_back({group_head,{},{},false,{},{},std::move(group)});
            } else if (compact_layout_edit_group_at(forms,i)) {
                auto group=authenticate_compact_layout_edit_group(forms,code,i);
                i+=group.size()-1;
                const auto head=group.front().source;
                unit.actions.push_back({head,{},{},false,{},{},std::move(group)});
            } else if (original_layout_container_group_at(forms,i)) {
                auto group=authenticate_layout_container_group(forms,code,i);
                i+=group.size()-1;
                const auto group_head=group.front().source;
                unit.actions.push_back({group_head,{},{},false,{},{},std::move(group)});
            } else if (const auto macro=original_meta_invocation(forms[i].ast); !macro.empty()) {
                const auto declaration=templates.find(macro);
                if (declaration==templates.end()) throw Error("missing preceding original meta declaration");
                unit.actions.push_back(authenticate_meta_projection(forms[i],*declaration->second,code[i]));
            } else {
                if (headed(forms[i].ast,"defmethod"))
                    throw Error("native method must follow its same-unit generic declaration");
                if (original_meta_template(forms[i].ast))
                    templates.insert_or_assign(symbol(list(forms[i].ast)[1]),&forms[i]);
                if (layout_source_reference(forms[i].ast) &&
                    std::none_of(forms.begin(),forms.begin()+i,[](const Form& earlier) {
                        return layout_text_definition(earlier.ast);
                    }))
                    throw Error("compiled layout source alias requires a preceding layout text in the same unit");
                try {
                    const bool peer=uses_peer_records &&
                        (headed(code[i],"peer-artifact") || headed(code[i],"compact-peer-declaration"));
                    const auto peers=peer ? ordinary_peers_at(layout,key,i) : OrdinaryPeersAt{};
                    auto action=authenticate_form(forms[i],code[i],unit.source.origin,canonical_promises,
                                                  layout.compact_declarations,peer ? &peers.signatures : nullptr);
                    for (const auto& member:action.required_members)
                        if (const auto import=peers.imports.find(member);import!=peers.imports.end())
                            action.required_literal_imports.emplace(member,import->second);
                    unit.actions.push_back(std::move(action));
                } catch (const Error&) {
                    if (std::getenv("LAXIS_AOT_DIAGNOSE_EMIT")) {
                        std::clog << "AOT authentication failed: " << key << "[" << i << "]";
                        if (forms[i].ast.origin)
                            std::clog << " " << forms[i].ast.origin->source << ":" << forms[i].ast.origin->line;
                        if (headed(forms[i].ast,"defn"))
                            std::clog << " " << repr(list(forms[i].ast)[1]);
                        std::clog << '\n' << std::flush;
                    }
                    throw;
                }
            }
        }
        plan->units.emplace(key,std::move(unit));
    }
    if (needs_bundle!=static_cast<bool>(plan->promise_bundle))
        throw Error("required prepared Promise module is missing");
    if (needs_sequence!=static_cast<bool>(plan->sequence_leaves))
        throw Error("required prepared sequence leaf module is missing");
    if ((!ir_sources.empty())!=static_cast<bool>(plan->ir))
        throw Error("required prepared IR module is missing");
    std::set<std::string> active,done;
    const auto visit=[&](auto&& self,const std::string& key)->void {
        if (done.contains(key)) return;
        if (active.size()>=128 || !active.insert(key).second) throw Error("cyclic or excessive AOT dependencies");
        const auto it=plan->units.find(key);
        if (it==plan->units.end()) throw Error("required AOT artifact is missing: "+key);
        for (const auto& action:it->second.actions) if (action.load) self(self,*action.load);
        active.erase(key); done.insert(key);
    };
    visit(visit,entry);
    if (done.size()!=plan->units.size()) throw Error("unreachable AOT unit");
    return PreparedSet(std::move(plan));
}
HostLoadSource live_definition_changes(const HostLoadSource& previous,const HostLoadSource& updated) {
    if (previous.origin!=updated.origin) throw Error("cannot rename a live source unit");
    const auto old=split_forms(previous), now=split_forms(updated);
    if (old.size()!=now.size()) throw Error("native reload cannot add or remove declarations");
    const auto own_name=[](const Value& expr) -> std::string {
        if (!headed(expr,"defn") || !is_list(expr)) return {};
        const auto fields=list(expr);
        if (fields.size()<4) return {};
        const auto* name=std::get_if<Symbol>(&fields[1].data);
        return name && !name->lexical_context ? name->name() : std::string{};
    };
    std::map<std::string,std::size_t,std::less<>> owners;
    for (const auto& form:old) if (const auto name=own_name(form.ast);!name.empty()) ++owners[name];
    HostLoadSource result{"",updated.origin};
    unsigned changed=0;
    for (std::size_t i=0;i<old.size();++i) {
        if (old[i].ast==now[i].ast) continue;
        const auto name=own_name(now[i].ast);
        if (name.empty() || name!=own_name(old[i].ast) || owners[name]!=1)
            throw Error("native reload requires the same uniquely named function declarations");
        if (++changed>128) throw Error("too many native reload definitions");
        const auto begin=now[i].expression_begin(), size=now[i].end-begin;
        if (size>=64*1024 || result.bytes.size()>=64*1024-size)
            throw Error("native reload unit is too large");
        result.bytes.append(now[i].source.substr(begin,size));
        result.bytes.push_back('\n');
    }
    return result;
}

List PreparedSet::live_function_candidates(Runtime& target) const {
    require_pair_compiler_context(target);
    auto& root=NativePairTraceAccess::top_level(target);
    if (plan_->units.size()!=1 || plan_->promise_bundle || plan_->sequence_leaves || plan_->ir)
        throw Error("native reload requires one independent declaration unit");
    const auto& actions=plan_->units.at(plan_->entry).actions;
    if (actions.empty() || actions.size()>128) throw Error("invalid native reload definition count");
    std::set<std::string,std::less<>> names;
    List pairs;
    for (const auto& action:actions) {
        if (!action.definition || !action.artifact || action.artifact->initializer ||
            action.budget_closure || action.projected_menu || !action.required_members.empty() ||
            !headed(action.source,"defn") || action.artifact->source!=action.source)
            throw Error("native reload accepts independent ordinary function definitions only");
        const auto& artifact=*action.artifact;
        const auto fields=list(artifact.source);
        const auto name=symbol(fields[1]);
        if (!names.insert(name).second) throw Error("duplicate native reload definition: "+name);
        const auto active=root.get(name);
        const auto* previous=std::get_if<std::shared_ptr<Function>>(&active.data);
        if (!previous || !*previous || (*previous)->debug_name!=name ||
            !is_verified_pair_callable(*resolve_replacement(*previous),root))
            throw Error("native reload requires an existing verified function: "+name);
        if (NativePairTraceAccess::has_call_transformer(target,root,artifact.source) ||
            !native_pair::bindings_match(root,artifact.program.dependencies))
            throw Error("native reload refuses transformed syntax or replaced primitives");
        auto candidate=NativePairTraceAccess::prepare_definition(target,fields,artifact.source);
        const auto fn=std::get<std::shared_ptr<Function>>(candidate.data);
        fn->native=prepare_checked_native(*fn,artifact.program,root);
        link_private_forward_import(*fn,root,root,{});
        link_verified_import(*fn,fn->native,root,root);
        check_verified_import_chain(*fn,*fn,fn->native,root,root);
        if (!is_verified_pair_callable(*fn,root) || fn->params.size()!=(*previous)->params.size() ||
            fn->types!=(*previous)->types || fn->result_type!=(*previous)->result_type)
            throw Error("native reload signature or code owner mismatch: "+name);
        pairs.emplace_back(List{active,std::move(candidate)});
    }
    return pairs;
}

Value PreparedSet::activate(Runtime& target) const {
    require_pair_compiler_context(target);
    auto& root=NativePairTraceAccess::top_level(target);
    if (const auto& bundle=plan_->promise_bundle)
        NativePairTraceAccess::set_prepared_promise_lookup(target,
            [bundle](const Value& definition)->std::shared_ptr<const native::PairProgram> {
                const auto it=std::find_if(bundle->begin(),bundle->end(),[&](const Verified& member) {
                    return member.source==definition;
                });
                if (it==bundle->end()) return {};
                return {bundle,&it->program};
            });
    if (const auto& leaves=plan_->sequence_leaves) {
        auto prepared=std::make_shared<const SequenceLeafPair>(SequenceLeafPair{
            SequenceLeafCode((*leaves)[0]),SequenceLeafCode((*leaves)[1])});
        NativePairTraceAccess::set_prepared_sequence_leaves(target,std::move(prepared));
        NativePairTraceAccess::set_prepared_sequence_callback_lookup(target,
            [plan=plan_](const Value& definition)->std::shared_ptr<const native::PairProgram> {
                for (const auto& [key,unit]:plan->units)
                    for (const auto& action:unit.actions)
                        if (action.definition && action.artifact && action.artifact->source==definition) {
                            const auto& p=action.artifact->program;
                            if (p.arity==1 && p.slots==3 && p.result_slot==2 &&
                                p.dependencies==native_pair::mask(native_pair::Primitive::Add))
                                return {plan,&p};
                        }
                return {};
            });
    }
    NativePairTraceAccess::set_prepared_stage_lookup(target,
        [ir=plan_->ir](std::string_view operation,const Value& operand)->std::optional<Value> {
            if (!ir) return {};
            for (const auto& record:*ir) {
                if (operation=="native-ir" && record.source==operand) return record.ir;
                if (operation=="native-emit-ir" && record.ir==operand) return record.assembly;
            }
            return {};
        });
    std::map<std::string,Value> installed;
    std::optional<Value> installed_menu_template;
    const auto replay=[&](auto&& self,const std::string& key)->Value {
        const auto& unit=plan_->units.at(key);
        std::set<std::string> pending_peers;
        // Ordinary native definitions capture a named target on invocation,
        // not during definition. Authenticate a unique later definition in
        // this unit without installing it early or moving any initializer.
        struct LaterPeer { const Action* declaration; std::optional<Value> binding; };
        std::map<std::string,LaterPeer,std::less<>> late_native_peers;
        const bool uses_local_peers=std::any_of(unit.actions.begin(),unit.actions.end(),[](const auto& action) {
            return action.intra_unit_peer_fallback;
        });
        std::map<std::string,Value> local_native_peers, local_lexical_data, local_literal_imports;
        std::map<std::string,std::set<std::string>,std::less<>> imports_by_unit;
        for (const auto& action:unit.actions)
            for (const auto& [member,dep]:action.required_literal_imports)
                imports_by_unit[dep].insert(member);
        std::optional<Value> local_wiki_loader,local_layout_default;
        std::map<std::string,Value,std::less<>> local_studio_startups;
        const auto require_prepared_peers=[&] {
            for (const auto& name:pending_peers) {
                const auto found=installed.find(name);
                if (found==installed.end() || found->second!=root.get(name))
                    throw Error("unresolved checked lexical peer: "+name);
            }
            pending_peers.clear();
        };
        Value result;
        for (const auto& action:unit.actions) {
            // The original estimate and model tier may both follow these two inert defaults.
            // Neither declaration can call or replace a pending checked function.
            const bool inert_assistant_state=!pending_peers.empty() &&
                original_assistant_attachment_state(action.source) &&
                std::all_of(pending_peers.begin(),pending_peers.end(),[&](const std::string& name) {
                    if (name=="agent-estimate" || name=="agent-tier") return true;
                    const auto found=installed.find(name);
                    return found!=installed.end() && found->second==root.get(name);
                });
            if (!action.definition && !inert_assistant_state) require_prepared_peers();
            result=NativePairTraceAccess::within_loaded_expression(target,action.source,[&]()->Value {
                if (NativePairTraceAccess::has_call_transformer(target,root,action.source))
                    throw Error("AOT source has an active transformer");
                if (action.load) {
                    const auto& expected=plan_->units.at(*action.load).source;
                    const auto actual=checked_source_host(root).resolve_source(*action.load);
                    if (actual.bytes!=expected.bytes || actual.origin!=expected.origin)
                        throw Error("AOT dependency no longer matches its authenticated source");
                    const auto requested=imports_by_unit.find(*action.load);
                    if (requested!=imports_by_unit.end())
                        for (const auto& name:requested->second)
                            if (root.bindings.contains(name))
                                throw Error("existing binding would hide direct AOT import: "+name);
                    const auto result=self(self,*action.load);
                    if (requested!=imports_by_unit.end())
                        for (const auto& name:requested->second) {
                            const auto binding=root.get(name);
                            const auto* fn=std::get_if<std::shared_ptr<Function>>(&binding.data);
                            if (!fn || !*fn || (*fn)->debug_name!=name ||
                                !is_verified_pair_callable(**fn,root) ||
                                !local_literal_imports.try_emplace(name,binding).second)
                                throw Error("direct AOT import did not produce its verified binding: "+name);
                        }
                    return result;
                }
                if (action.inline_definition) {
                    native_pair::require_unshadowed_managed_syntax(root,"do",
                        "compiled inline declaration requires unshadowed do syntax");
                    const auto& declaration=*action.inline_definition;
                    const auto binding=NativePairTraceAccess::within_loaded_expression(target,declaration.source,[&] {
                        if (NativePairTraceAccess::has_call_transformer(target,root,declaration.source))
                            throw Error("compiled inline declaration refuses an active transformer");
                        if (!declaration.initializer)
                            native_pair::require_unshadowed_managed_syntax(root,"defn",
                                "compiled inline function requires unshadowed defn syntax");
                        return activate_checked_artifacts(target,{declaration});
                    });
                    if (!declaration.initializer) {
                        const auto name=symbol(list(declaration.source)[1]);
                        const auto* function=std::get_if<std::shared_ptr<Function>>(&binding.data);
                        if (!function || !*function || !is_verified_pair_callable(**function,root) ||
                            root.get(name)!=binding)
                            throw Error("compiled inline function lost its declared owner");
                        installed.insert_or_assign(name,binding);
                    } else if (headed(declaration.source,"defclass")) {
                        const auto* type=std::get_if<ClassRef>(&binding.data);
                        const auto& name=declaration.initializer->binding;
                        if (!type || !*type || (*type)->name!=name || root.get(name)!=binding)
                            throw Error("compiled inline class lost its declared owner");
                        installed.insert_or_assign(name,binding);
                    }
                }
                if (action.binding_reference) {
                    native_pair::require_unshadowed_managed_syntax(root,"def",
                        "compiled alias requires unshadowed def syntax");
                    const auto& [destination,source]=*action.binding_reference;
                    const auto binding=root.get(source);
                    if (layout_source_reference(action.source)) {
                        if (!local_layout_default || binding!=*local_layout_default)
                            throw Error("compiled layout source alias requires its live same-unit layout text");
                        return root.define(destination,binding);
                    }
                    if (!NativePairTraceAccess::canonical_core_leaf(target,root,source)) {
                        const auto found=installed.find(source);
                        const auto* function=std::get_if<std::shared_ptr<Function>>(&binding.data);
                        if (found==installed.end() || found->second!=binding || !function || !*function ||
                            !is_verified_pair_callable(**function,root))
                            throw Error("compiled alias requires an authenticated native binding: "+source);
                    }
                    installed.insert_or_assign(destination,binding);
                    return root.define(destination,binding);
                }
                if (!action.declaration_group.empty()) {
                    if (action.source==original_wiki_require() ||
                        original_wiki_named_member(action.source,wiki_word_members.front())) {
                        native_pair::require_unshadowed_managed_syntax(root,"defn",
                            "compiled Wiki payload requires unshadowed defn syntax");
                        for (const auto& member:action.declaration_group)
                            if (NativePairTraceAccess::has_call_transformer(target,root,member.source))
                                throw Error("compiled Wiki payload refuses an active declaration transformer");
                    }
                    auto value=activate_checked_artifacts(target,action.declaration_group);
                    for (const auto& entry:action.declaration_group) {
                        const auto name=symbol(list(entry.source)[1]);
                        const auto binding=root.get(name);
                        installed.insert_or_assign(name,binding);
                        if (uses_local_peers && !entry.initializer && headed(entry.source,"defn"))
                            local_native_peers.insert_or_assign(name,binding);
                        if (uses_local_peers && entry.initializer && entry.initializer->literal_binding &&
                            headed(entry.source,"def"))
                            local_lexical_data.insert_or_assign(name,binding);
                        // The unchanged Studio declares the Wiki loader as
                        // part of the checked resolver group, not a single action.
                        if (name=="%wiki-load!" && original_wiki_named_member(entry.source,name)) {
                            const auto* callable=std::get_if<std::shared_ptr<Function>>(&binding.data);
                            if (!callable || !*callable || !is_verified_wiki_loader(**callable,root))
                                throw Error("compiled Wiki resolver did not install its native loader");
                            local_wiki_loader=binding;
                        }
                        if (entry.initializer && entry.initializer->template_macro && menu_template(entry.source))
                            installed_menu_template=binding;
                        if (entry.initializer && entry.initializer->literal_binding &&
                            layout_text_definition(entry.source) && std::holds_alternative<Text>(binding.data))
                            local_layout_default=binding;
                    }
                    return value;
                }
                const auto& verified=action.artifact.value();
                if (action.budget_closure) {
                    auto value=NativePairTraceAccess::install_budget_force(target,action.source,verified.program);
                    installed.insert_or_assign("force-with-budget",value);
                    return value;
                }
                if (!native_pair::bindings_match(root,verified.program.dependencies))
                    throw Error("AOT dependency bindings changed");
                for (const auto& data:action.required_lexical_data) {
                    const auto previous=local_lexical_data.find(data);
                    if (previous==local_lexical_data.end() || previous->second!=root.get(data))
                        throw Error("ordinary lexical leaf requires earlier checked unit data: "+data);
                }
                for (const auto& member:action.required_members) {
                    if (action.required_literal_imports.contains(member)) {
                        const auto found=local_literal_imports.find(member);
                        if (found==local_literal_imports.end() || found->second!=root.get(member))
                            throw Error("direct AOT import binding changed: "+member);
                        continue;
                    }
                    const auto& eligible=action.intra_unit_peer_fallback ? local_native_peers : installed;
                    const auto previous=eligible.find(member);
                    if (previous==eligible.end() && !action.intra_unit_peer_fallback && action.definition && checked_lexical_peer(action.source,member)) {
                        const auto peers=std::count_if(unit.actions.begin(),unit.actions.end(),[&](const Action& candidate) {
                            if (!candidate.definition || !candidate.artifact ||
                                symbol(list(candidate.source)[1])!=member) return false;
                            if (member=="agent-archive-record")
                                return candidate.source==original_assistant_archive_record();
                            if (member=="agent-save")
                                return candidate.source==original_assistant_journal_save();
                            if (member=="agent-reasoning-effort")
                                return candidate.source==original_assistant_model_reasoning();
                            if (member=="agent-compaction-threshold")
                                return candidate.source==original_assistant_model_compaction();
                            if (member=="agent-tier")
                                return candidate.source==original_assistant_model_tier();
                            if (member=="agent-estimate")
                                return candidate.source==original_assistant_attachment_estimate();
                            if (member=="alien-three-way-step")
                                return candidate.source==original_alien_three_way_step();
                            if (member=="alien-declaration?")
                                return candidate.source==original_alien_declaration_predicate();
                            if (member=="alien-merge-declaration")
                                return candidate.source==original_alien_merge_declaration();
                            if (member=="alien-references-many")
                                return candidate.source==original_alien_references_many();
                            return true;
                        });
                        if (peers==1) {
                            pending_peers.insert(member);
                            continue;
                        }
                    }
                    if (previous==eligible.end() && action.definition &&
                        (verified.program.ordinary_lexical_entry ||
                         ordered_studio_project_peer(action.source,member))) {
                        const auto future=std::span(unit.actions).subspan(
                            static_cast<std::size_t>(&action-unit.actions.data())+1);
                        const Action* peer=nullptr;
                        for (const auto& candidate:future) {
                            if (!candidate.definition || !candidate.artifact ||
                                symbol(list(candidate.artifact->source)[1])!=member) continue;
                            if ((member=="bootstrap-compile" && candidate.artifact->source!=original_studio_bootstrap_compile()) ||
                                (member=="kit-line" && candidate.artifact->source!=original_studio_kit_line()) ||
                                (member=="ps-module-path" && candidate.artifact->source!=original_studio_ps_module_path()) ||
                                (member=="ps-build" && candidate.artifact->source!=original_studio_build()) ||
                                (member=="ps-unique" && candidate.artifact->source!=original_studio_unique()) ||
                                (member=="ps-visit-in" && candidate.artifact->source!=original_studio_visit()))
                                throw Error("unexpected original deferred AOT member: "+member);
                            if (peer)
                                throw Error("ambiguous deferred AOT member: "+member);
                            peer=&candidate;
                        }
                        if (peer) {
                            if (root.bindings.contains(member))
                                throw Error("stale binding for deferred AOT member: "+member);
                            const auto [it,inserted]=late_native_peers.try_emplace(member,LaterPeer{peer,{}});
                            if (!inserted && it->second.declaration!=peer)
                                throw Error("conflicting deferred AOT member: "+member);
                            continue;
                        }
                    }
                    if (previous==eligible.end() || previous->second!=root.get(member))
                        throw Error("AOT member was not installed from this prepared set: "+member);
                }
                if (const auto member=compact_studio_startup_target(action.source); !member.empty()) {
                    const auto found=local_studio_startups.find(member);
                    if (found==local_studio_startups.end() || found->second!=root.get(std::string(member)))
                        throw Error("compact Studio startup requires its earlier same-unit native binding: "+std::string(member));
                }
                if (action.local_wiki_loader) {
                    if (!local_wiki_loader || *local_wiki_loader!=root.get("%wiki-load!"))
                        throw Error("compact Wiki startup requires its earlier same-unit native loader");
                }
                if (action.definition) {
                    const auto name=symbol(list(verified.source)[1]);
                    if (name=="gcd" && extended_math_definition(verified.source)) {
                        const auto absolute=installed.find("math-abs");
                        if (absolute==installed.end() || absolute->second!=root.get("math-abs"))
                            throw Error("AOT gcd requires math-abs from this prepared set");
                    }
                    if (name=="power" && extended_math_definition(verified.source)) {
                        const auto step=installed.find("power-step");
                        if (step==installed.end() || step->second!=root.get("power-step"))
                            throw Error("AOT power requires power-step from this prepared set");
                    }
                    const auto value=[&] {
                        if (!action.projected_menu)
                            return activate_checked_artifacts(target,{verified});
                        if (!installed_menu_template || *installed_menu_template!=root.get("define-menu"))
                            throw Error("compiled menu requires the original prepared define-menu template");
                        native_pair::require_unshadowed_managed_syntax(root,"defn",
                            "compiled menu requires unshadowed defn syntax");
                        const auto choice=root.get("choose-action");
                        const auto* callable=std::get_if<std::shared_ptr<Function>>(&choice.data);
                        if (!callable || !*callable || !is_verified_pair_callable(**callable,root))
                            throw Error("compiled menu requires a verified native choose-action");
                        auto definition=verified;
                        const auto& macro=std::get<std::shared_ptr<Function>>(installed_menu_template->data);
                        if (definition.source.origin) {
                            auto origin=*definition.source.origin;
                            origin.definition=macro->definition_origin;
                            definition.source.origin=std::make_shared<SourceOrigin>(std::move(origin));
                        }
                        return activate_checked_artifacts(target,{std::move(definition)});
                    }();
                    const auto binding=root.get(name);
                    installed.insert_or_assign(name,binding);
                    if (uses_local_peers && headed(action.source,"defn")) local_native_peers.insert_or_assign(name,binding);
                    if (name=="%wiki-load!") local_wiki_loader=binding;
                    if (std::find(studio_startup_names.begin(),studio_startup_names.end(),name)!=studio_startup_names.end())
                        local_studio_startups.insert_or_assign(name,binding);
                    return value;
                }
                if (numeric_import(action.source)) {
                    const auto name=symbol(car(action.source));
                    const auto known=installed.find(name);
                    if (known==installed.end() || known->second!=root.get(name))
                        throw Error("AOT call target was not installed from this prepared set: "+name);
                }
                if (auto calls=checked_native_load_calls(action.source))
                    for (const auto& call:*calls)
                        if (NativePairTraceAccess::has_call_transformer(target,root,call))
                            throw Error("AOT arithmetic contains an active transformer");
                if (const auto call=standard_library_expression(action.source))
                    return activate_standard_expression(target,verified,*call);
                if (native_pair::bundled_force_expression(action.source))
                    return activate_bundled_force_expression(target,verified);
                if (action.phase_child)
                    return activate_phase_child(target,root,verified.source,*action.phase_child);
                if (verified.program.saved_phase_entry)
                    return activate_closed_saved_phase(target,verified);
                if (action.value_definition)
                    native_pair::require_unshadowed_managed_syntax(root,"def",
                        "compiled value requires unshadowed def syntax");
                Function owner;
                owner.closure=&root; owner.body.push_back(verified.source);
                owner.native=prepare_checked_native(owner,verified.program,root);
                link_verified_import(owner,owner.native,root,root);
                check_verified_import_chain(owner,owner,owner.native,root,root);
                auto value=owner.native(target,root,{});
                if (!action.value_definition) return value;
                const auto& name=*action.value_definition;
                if (auto* fn=std::get_if<std::shared_ptr<Function>>(&value.data);fn && *fn && (*fn)->debug_name.empty()) {
                    (*fn)->debug_name=name;
                    if (!(*fn)->definition_origin) (*fn)->definition_origin=action.source.origin;
                }
                installed.insert_or_assign(name,value);
                if (uses_local_peers && headed(action.source,"def")) local_lexical_data.insert_or_assign(name,value);
                return root.define(name,std::move(value));
            });
            for (auto& [name,peer]:late_native_peers) {
                if (peer.declaration==&action) {
                    const auto found=installed.find(name);
                    if (found==installed.end() || found->second!=root.get(name))
                        throw Error("unresolved deferred AOT member: "+name);
                    const auto* callable=std::get_if<std::shared_ptr<Function>>(&found->second.data);
                    if (!callable || !*callable ||
                        !(name=="bootstrap-compile" ? is_verified_studio_bootstrap(**callable,root)
                                                    : is_verified_pair_callable(**callable,root)))
                        throw Error("deferred AOT member is not verified native code: "+name);
                    peer.binding=found->second;
                } else if (peer.binding) {
                    if (*peer.binding!=root.get(name))
                        throw Error("deferred AOT member was replaced: "+name);
                } else if (root.bindings.contains(name))
                    throw Error("deferred AOT member was installed out of order: "+name);
            }
        }
        require_prepared_peers();
        for (const auto& [name,peer]:late_native_peers)
            if (!peer.binding) throw Error("unresolved deferred AOT member: "+name);
        return result;
    };
    return replay(replay,plan_->entry);
}
}

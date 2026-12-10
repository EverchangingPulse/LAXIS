#ifdef LAXIS_PORT_AOT
#include "port-files.hpp"
#include "studio-template-preview.hpp"
#include "native-pair-trace.hpp"
#include "editor_test_explorer.hpp"
#endif
#include "ide_host.hpp"
#include "editor_build_declarations.hpp"
#include "wiki_bootstrap.hpp"
#include "studio_alien_scoped.hpp"
#include "native-activation.hpp"
#include <set>
#include "native-pair-bindings.hpp"
#include <algorithm>
#include <fstream>
#ifdef LAXIS_COMPILED_LAYOUT_READER
#include "unicode.hpp"
#endif
#ifdef LAXIS_COMPILED_JSON_STREAM
#include <exception>
#include <limits>
#endif
#include <chrono>
#include <cctype>
#include <unordered_set>
namespace lisp {
namespace fs=std::filesystem;
namespace {
const std::string& txt(const Value& v) { auto p=std::get_if<Text>(&v.data); if(!p) throw Error("expected text"); return *p->storage; }
void count(const List& a,size_t n) { if(a.size()!=n) throw Error("incorrect host argument count"); }
#ifndef LAXIS_COMPILED_JSON_STREAM
std::string json_string(const std::string& s) {
    std::string out="\""; const char* hex="0123456789abcdef";
    for(unsigned char c:s) { if(c=='"'||c=='\\') {out+='\\';out+=char(c);} else if(c<32) {out+="\\u00";out+=hex[c>>4];out+=hex[c&15];} else out+=char(c); } return out+'"';
}
#endif
}
#ifdef LAXIS_COMPILED_LAYOUT_READER
namespace {
struct LayoutPack {
    const char* source;
    const uint16_t* events;
    std::size_t bytes;
    uint16_t* tokens;
    std::size_t capacity, count;
    void* arena;
};
struct LayoutCursor { const uint16_t* tokens; std::size_t count, position; };
struct LayoutValueReceiver {
    std::vector<List> stack;
    std::optional<Value> value;
    std::string text;
    int64_t atom=0;
    std::exception_ptr failure;
    void put(Value item) {
        if(!stack.empty())stack.back().push_back(std::move(item));
        else if(!value)value=std::move(item);
        else throw Error("Multiple layout values");
    }
    void event(int64_t tag,int64_t payload) {
        if(tag!=5&&tag!=6&&tag!=7&&atom)throw Error("Unclosed layout atom");
        switch(tag) {
        case 1: stack.emplace_back(); break;
        case 2: {
            if(stack.empty())throw Error("Unbalanced layout value");
            Value item(std::move(stack.back()));
            stack.pop_back();
            put(std::move(item));
            break;
        }
        case 3: case 4: atom=tag; text.clear(); break;
        case 5:
            if(atom!=3||payload<0||payload>127)throw Error("Invalid layout symbol byte");
            text+=static_cast<char>(payload); break;
        case 6:
            if(atom!=4||payload<0||payload>0x10ffff||!unicode::scalar(static_cast<uint32_t>(payload)))
                throw Error("Invalid layout Unicode scalar");
            unicode::append(text,static_cast<uint32_t>(payload)); break;
        case 7:
            if(atom==3)put(Symbol{std::move(text)});
            else if(atom==4)put(std::move(text));
            else throw Error("Unopened layout atom");
            atom=0;
            break;
        case 8: put(payload); break;
        case 9: put(payload!=0); break;
        case 10: put(Unit{}); break;
        default: throw Error("Unknown layout value type");
        }
    }
};
}
extern "C" int64_t laxis_layout_arena_init(void*,std::size_t,std::size_t,std::size_t);
extern "C" int64_t laxis_layout_lex(const char*,std::size_t,uint16_t*,std::size_t);
extern "C" int64_t laxis_reader_pack_layout(LayoutPack*);
extern "C" int64_t laxis_reader_layout_tree(void*,LayoutCursor*);
extern "C" int64_t laxis_reader_layout_emit_model(void*,int64_t,LayoutValueReceiver*);
extern "C" __attribute__((visibility("hidden"))) int64_t laxis_layout_value_event(
    LayoutValueReceiver* receiver,int64_t tag,int64_t payload) noexcept {
    try {receiver->event(tag,payload);return 0;}
    catch(...) {receiver->failure=std::current_exception();return -1;}
}
namespace {
Value read_layout_document(const std::string& source) {
    constexpr std::size_t source_limit=32768, handle_limit=65531;
    if(source.size()>source_limit)throw Error("layout exceeds 32 KiB");
    if(source.empty())throw Error("Expected layout data");
    // All tokens fit in one u16 per byte. Raw atom text uses at most the
    // input bytes; each element uses at most two scratch cons slots.
    const std::size_t slots=std::min(handle_limit,source.size()*3+8);
    std::vector<uint64_t> arena(4+slots*4+(source.size()+7)/8);
    std::vector<uint16_t> events(source.size()), tokens(source.size());
    if(laxis_layout_arena_init(arena.data(),arena.size()*8,slots,source.size())!=0||
       laxis_layout_lex(source.data(),source.size(),events.data(),events.size())!=static_cast<int64_t>(source.size()))
        throw Error("Invalid layout syntax");
    LayoutPack pack{source.data(),events.data(),source.size(),tokens.data(),tokens.size(),0,arena.data()};
    if(laxis_reader_pack_layout(&pack)!=0)throw Error("Invalid layout tokens");
    LayoutCursor cursor{tokens.data(),pack.count,0};
    const auto root=laxis_reader_layout_tree(arena.data(),&cursor);
    if(root<0)throw Error("Invalid layout list");
    LayoutValueReceiver receiver;
    if(laxis_reader_layout_emit_model(arena.data(),root,&receiver)!=0||
       receiver.atom||!receiver.stack.empty()||!receiver.value) {
        if(receiver.failure)std::rethrow_exception(receiver.failure);
        throw Error("Invalid layout value");
    }
    return std::move(*receiver.value);
}
}
#endif

IdeHost::IdeHost(const fs::path& root,const std::string& program,Function::Native network,
                 std::function<void(const std::string&)> progress,Function::Native device)
    :IdeHost(root,program,std::move(network),std::move(progress),std::move(device),std::nullopt) {}

IdeHost::IdeHost(const fs::path& root,const std::string& program,Function::Native network,
                 std::function<void(const std::string&)> progress,Function::Native device,
                 std::optional<std::string_view> startup_image,const StartupCompanions& startup_companions)
    :root_(fs::absolute(root)),program_(program),network_(std::move(network)),
     device_(std::move(device)),progress_(std::move(progress)),native_preview_(startup_image.has_value()) {
    if (!startup_image && !startup_companions.empty())
        throw Error("packaged Studio companions require a native startup image");
#ifndef LAXIS_PORT_AOT
    if (startup_image) throw Error("this Studio build does not support native startup images");
#endif
    constexpr auto origin="ide/studio.lxs";
    fs::create_directories(root_);
    root_=fs::canonical(root_);
    ide_=std::make_unique<Runtime>(input_,output_);
    install(*ide_);
    install_project(*ide_);
#ifdef LAXIS_PORT_AOT
    if (startup_image) {
        laxis::aot::load_file(*ide_,"<entry>",{program_,origin},
            [this,&startup_companions](const std::string& name) -> HostLoadSource {
                const auto packaged=startup_companions.find(name);
                auto source=packaged==startup_companions.end() ? project_source(name) :
                    HostLoadSource{packaged->second,path(name).lexically_relative(root_).generic_string()};
                if (name.starts_with("src/lib/") && name.ends_with(".lxs"))
                    native_companions_.try_emplace(name,NativeCompanion{source.bytes,source.origin,{},std::nullopt});
                return source;
            },*startup_image);
    } else
#endif
        execute_source(*ide_,program_,false,origin);
    // Both Studio startup paths can run the legacy inline initializer. The
    // first graphical lookup must use the current immutable bundled data.
    auto& bindings=*ide_->global_;
    if (bindings.bindings.contains("%wiki-tables")&&bindings.bindings.contains("%g-wiki-view"))
        bindings.assign("%wiki-tables",Value(Nil{}));
}

fs::path IdeHost::path(const std::string& name) const {
    fs::path p(name); if(name.empty()||name.size()>240||p.is_absolute()||(p.extension()!=".lisp" && p.extension()!=".lxs" && p.extension()!=".lxp" && p.extension()!=".lxw" && p.extension()!=".lxd")) throw Error("use a relative LAXIS file path");
    auto result=root_; for(const auto& part:p) {auto s=part.string();if(s.empty()||s=="."||s==".."||!std::all_of(s.begin(),s.end(),[](unsigned char c){return std::isalnum(c)||c=='_'||c=='-'||c=='.';}))throw Error("invalid project path");result/=part;if(fs::is_symlink(result))throw Error("symlink not permitted");} return result;
}
std::string IdeHost::read(const std::string& name) const {
    auto p=path(name);
    constexpr std::size_t limit=1024*1024;
    if(!fs::is_regular_file(p)||fs::file_size(p)>limit)throw Error("missing or oversized file: "+name);
    std::ifstream in(p,std::ios::binary);
    if(!in)throw Error("cannot read "+name);
    std::string result;
    char chunk[8192];
    while(in.read(chunk,sizeof(chunk))||in.gcount()) {
        auto count=static_cast<std::size_t>(in.gcount());
        if(count>limit-result.size())throw Error("oversized file: "+name);
        result.append(chunk,count);
    }
    if(in.bad()||!in.eof())throw Error("cannot read "+name);
    return result;
}
HostLoadSource IdeHost::project_source(const std::string& name) const {
    auto scoped=(staging_?std::string{}:project_)+name;
    if(!fs::is_regular_file(path(scoped))&&name.starts_with("src/lib/"))scoped=name;
    return {read(scoped),std::move(scoped)};
}

Value IdeHost::write(const std::string& name,const std::string& source) {auto p=path(name);if(source.size()>1024*1024)throw Error("file exceeds 1 MiB");if(fs::is_regular_file(p)&&fs::file_size(p)==source.size()&&read(name)==source)return true;require_live();fs::create_directories(p.parent_path());auto temp=p;temp+=".tmp";if(fs::is_symlink(temp))throw Error("symlink not permitted");{std::ofstream out(temp,std::ios::binary|std::ios::trunc);out<<source;if(!out)throw Error("cannot save "+name);}fs::rename(temp,p);return true;}
Value IdeHost::files() const {std::vector<std::string> names;for(auto it=fs::recursive_directory_iterator(root_),end=fs::recursive_directory_iterator();it!=end;++it){const auto& item=*it;if(item.path().filename()==".git"){if(item.is_directory()&&!item.is_symlink())it.disable_recursion_pending();continue;}if(!item.is_symlink()&&item.is_regular_file()&&(item.path().extension()==".lisp" || item.path().extension()==".lxs" || item.path().extension()==".lxp" || item.path().extension()==".lxw" || item.path().extension()==".lxd"))names.push_back(item.path().lexically_relative(root_).generic_string());}std::sort(names.begin(),names.end());List out;for(auto& n:names)out.emplace_back(n);return out;}
fs::path IdeHost::artifact_path(const std::string& kind,const std::string& source,std::int64_t index) const {
    path(source);if(index<1)throw Error("invalid artifact index");
    if(kind!="asm")throw Error("invalid artifact kind");
    auto target=path("build-"+kind+"/"+source+"/form-"+std::to_string(index)+".lisp");
    target.replace_extension(".lxc");if(fs::is_symlink(target))throw Error("symlink not permitted");return target;
}
Value IdeHost::write_artifact(const std::string& kind,const std::string& source,std::int64_t index,const std::string& content) {
    require_live();if(content.size()>1024*1024)throw Error("artifact too large");auto target=artifact_path(kind,source,index);
    fs::create_directories(target.parent_path());auto temp=target;temp+=".tmp";if(fs::is_symlink(temp))throw Error("symlink not permitted");
    {std::ofstream out(temp,std::ios::binary|std::ios::trunc);out<<content;if(!out)throw Error("cannot write artifact");}fs::rename(temp,target);return target.lexically_relative(root_).generic_string();
}
Value IdeHost::clear_artifact(const std::string& kind,const std::string& source) {
    require_live();auto dir=artifact_path(kind,source,1).parent_path();if(fs::is_directory(dir))fs::remove_all(dir);return true;
}
Value IdeHost::execute_source(Runtime& runtime,const std::string& source,bool mixed,const std::string& name) {
    Reader reader(source,name);runtime.configure_reader(reader);Value result;
    while(auto form=reader.next()) {
        if (!mixed || &runtime!=user_.get() || !is_list(*form) || has_lexical_context(*form)) {
            result=runtime.eval(*form);
            continue;
        }
        auto parts=list(*form);
        auto head=parts.empty()?nullptr:std::get_if<Symbol>(&parts[0].data);
        auto candidate=head?console_candidates_.find(head->name()):console_candidates_.end();
        auto binding=head?runtime.global_->bindings.find(head->name()):runtime.global_->bindings.end();
        auto current=binding==runtime.global_->bindings.end()?nullptr:std::get_if<std::shared_ptr<Function>>(&binding->second.data);
        if (candidate!=console_candidates_.end() && current && *current==candidate->second.definition &&
            resolve_replacement(*current)==*current) {
            auto key=head->name();
            Runtime::ConsoleCallSelector select=[this,&runtime,key](const std::shared_ptr<Function>& fn,const List& args) {
                auto found=console_candidates_.find(key);
                if (found==console_candidates_.end() || found->second.definition!=fn ||
                    args.size()!=fn->params.size()) return fn;
                for (std::size_t i=0;i<args.size();++i) {
                    if (fn->types[i]==":i64" && !std::holds_alternative<std::int64_t>(args[i].data)) return fn;
                    if (fn->types[i]==":bool" && !std::holds_alternative<bool>(args[i].data)) return fn;
                }
                auto& entry=found->second;
                if (entry.arithmetic_op) {
                    const std::string op(1,entry.arithmetic_op);
                    auto actual=runtime.global_->bindings.find(op);
                    auto saved=console_compiler_->bindings.find(op);
                    if (actual==runtime.global_->bindings.end() || saved==console_compiler_->bindings.end()) return fn;
                    auto now=std::get_if<std::shared_ptr<Function>>(&actual->second.data);
                    auto original=std::get_if<std::shared_ptr<Function>>(&saved->second.data);
                    if (!now || !original || *now!=*original || resolve_replacement(*now)!=*now) return fn;
                }
                if (entry.calls && !entry.compile_attempted) {
                    entry.compile_attempted=true;
                    auto program=runtime.eval(List{Symbol{"bytecode-compile-via-ir"},
                        List{Symbol{"quote"},entry.source}},*console_compiler_);
                    const auto& fields=list(program);
                    if (!fields.empty() && std::holds_alternative<bool>(fields[0].data) && std::get<bool>(fields[0].data))
                        entry.compiled=runtime.eval(List{Symbol{"bytecode-vm-link"},
                            List{Symbol{"quote"},program}},*console_compiler_);
                }
                ++entry.calls;
                auto compiled=std::get_if<std::shared_ptr<Function>>(&entry.compiled.data);
                return compiled?*compiled:fn;
            };
            result=runtime.eval_impl(*form,*runtime.global_,&select);
        } else result=runtime.eval(*form);
        // Cache literals, typed identities, and simple two-argument i64 arithmetic.
        // Other definitions retain ordinary interpretation.
        if (head && head->name()=="defn" && parts.size()==5 &&
            std::holds_alternative<Symbol>(parts[1].data) && is_list(parts[2]) &&
            std::holds_alternative<Symbol>(parts[3].data)) {
            auto type=symbol(parts[3]);
            bool literal=(type==":i64" && std::holds_alternative<std::int64_t>(parts[4].data)) ||
                         (type==":bool" && std::holds_alternative<bool>(parts[4].data));
            // Special forms take precedence over bindings during evaluation.
            static const std::unordered_set<std::string> special={
                "quote", "if", "hygienic-quote", "syntax-quote", "quasiquote", "unquote", "unquote-splicing",
                "defmacro", "defreader", "macro", "defsymbol", "defsetter", "defcompiler-macro",
                "defphase-module", "import-phase", "compile-time", "with-syntax-context", "defoperative",
                "cond", "do", "def", "set", "fn", "defn", "defclass", "defgeneric", "defmethod",
                "for/list", "handler-bind", "handler-case", "restart-case", "try", "unwind-protect",
                "parallel", "let", "let-values", "loop"};
            auto fn=std::get_if<std::shared_ptr<Function>>(&result.data);
            bool identity=false;
            auto params=list(parts[2]);
            if (params.size()==1 && is_list(params[0])) {
                auto param=list(params[0]);
                identity=param.size()==2 && std::holds_alternative<Symbol>(param[0].data) &&
                    std::holds_alternative<Symbol>(param[1].data) && param[0]==parts[4] &&
                    symbol(param[1])==type && (type==":i64" || type==":bool");
            }
            char arithmetic_op='\0';
            if (type==":i64" && params.size()==2 && is_list(params[0]) && is_list(params[1]) && is_list(parts[4])) {
                auto left=list(params[0]), right=list(params[1]), body=list(parts[4]);
                if (left.size()==2 && right.size()==2 && body.size()==3 &&
                    std::holds_alternative<Symbol>(left[0].data) && std::holds_alternative<Symbol>(right[0].data) &&
                    std::holds_alternative<Symbol>(left[1].data) && std::holds_alternative<Symbol>(right[1].data) &&
                    std::holds_alternative<Symbol>(body[0].data) &&
                    symbol(left[1])==":i64" && symbol(right[1])==":i64" &&
                    left[0]!=right[0] && body[0]!=left[0] && body[0]!=right[0] &&
                    body[1]==left[0] && body[2]==right[0]) {
                    const auto& op=symbol(body[0]);
                    if (op=="+" || op=="-" || op=="*") arithmetic_op=op[0];
                }
            }
            if (((params.empty() && literal) || identity || arithmetic_op) && !special.contains(symbol(parts[1])) &&
                fn && *fn && (*fn)->closure==runtime.global_ && (*fn)->body.size()==1 &&
                (*fn)->body[0]==parts[4] && (*fn)->result_type==type)
                console_candidates_[symbol(parts[1])]=ConsoleCandidate{*fn,*form,Value{},0,false,arithmetic_op};
        }
    }
    return result;
}
Value IdeHost::run(const std::string& source,bool reset,bool mixed) {
    wiki_render_payload_.reset();
    require_live();wiki_request_.reset();if(reset||!user_) {console_candidates_.clear();user_mixed_=mixed;user_=std::make_unique<Runtime>(user_input_,user_output_);console_compiler_=nullptr;if(mixed){console_compiler_=&user_->scope(user_->global_);console_compiler_->bindings=user_->global_->bindings;user_->install_console_bytecode(*console_compiler_);}install_project(*user_,mixed,mixed);
        user_->bind_host("g-wiki", native_pair::WikiWindowEntry{[this](Runtime& caller, Environment& env, const List& a)->Value {
            if (&caller != user_.get()) throw Error("Wiki requests are console-only");
            if(a.size()!=1&&a.size()!=2)throw Error("g-wiki expects a query and an optional renderer function");
            std::pair<std::string,bool> query;
            if (auto text=std::get_if<Text>(&a[0].data)) query={*text->storage,false};
            else if (auto symbol=std::get_if<Symbol>(&a[0].data)) query={symbol->name(),true};
            else throw Error("Wiki expects a symbol or a search string");
            std::optional<std::string> payload;
            if(a.size()==2&&!std::holds_alternative<Nil>(a[1].data)){
                if(!std::holds_alternative<std::shared_ptr<Function>>(a[1].data))throw Error("g-wiki renderer must be a function");
                const auto explanation=caller.invoke(env.get("wiki"),{a[0]},env);
                auto result=caller.invoke(a[1],{a[0],explanation},env);
                List checked;std::string plain;
                while(!std::holds_alternative<Nil>(result.data)){
                    if(!std::holds_alternative<Pair>(result.data)||checked.size()>=1024)
                        throw Error("g-wiki renderer must return at most 1024 display runs");
                    const auto value=car(result);
                    if(!is_list(value))throw Error("g-wiki renderer run must be (text target style)");
                    const auto fields=list(value);count(fields,3);
                    const auto& text=txt(fields[0]);const auto& target=txt(fields[1]);const auto& style=txt(fields[2]);
                    if((style!=""&&style!="heading"&&style!="bold"&&style!="code")||
                       target.size()>128||text.size()>65536-plain.size())
                        throw Error("Invalid g-wiki renderer target, style or output size");
                    plain+=text;checked.emplace_back(fields);
                    result=cdr(result);
                }
                if(!checked.empty())payload=repr(List{cons(Symbol{"text"},Value(plain)),cons(Symbol{"renderer-runs"},Value(checked))});
            }
            wiki_request_=std::move(query);
            wiki_render_payload_=std::move(payload);
            return Unit{};
        }
#ifdef LAXIS_PORT_AOT
        ,[this](Runtime& caller,Environment&,const List& a)->Value {
            if (&caller!=user_.get()) throw Error("Wiki requests are console-only");
            count(a,2);
            if (const auto* text=std::get_if<Text>(&a[0].data)) wiki_request_=std::pair{*text->storage,false};
            else if (const auto* sym=std::get_if<Symbol>(&a[0].data)) wiki_request_=std::pair{sym->name(),true};
            else throw Error("Wiki expects a symbol or a search string");
            wiki_render_payload_=repr(a[1]);
            return Unit{};
        }
#endif
        });
    }
    user_output_.str("");user_output_.clear();auto start=std::chrono::steady_clock::now();bool ok=true;std::string result;
    try{result=repr(execute_source(*user_,source,user_mixed_));}catch(const std::exception& e){wiki_request_.reset();ok=false;result=std::string("Error: ")+e.what();}
    auto ms=std::chrono::duration_cast<std::chrono::milliseconds>(std::chrono::steady_clock::now()-start).count();
    return List{ok,user_output_.str()+result,static_cast<int64_t>(ms)};
}
void IdeHost::install_project(Runtime& runtime,bool mixed,[[maybe_unused]] bool prefer_native_loads){
    if(device_) runtime.set_device_provider([this](Runtime& rt,Environment& env,const List& a){require_live();return device_(rt,env,a);});
    const bool studio_runtime=&runtime==ide_.get() || staging_;
    runtime.set_text_reader([this,studio_runtime](const std::string& name) {
        // The shipped Wiki is independent of the selected project and its
        // working files. The catalogue is read only when Wiki asks for it.
        if (studio_runtime && name=="lib/wiki-entries.lxd") return std::string(wiki_entries);
        if (studio_runtime && name=="lib/wiki-terms.lxd") return std::string(wiki_terms);
        if ((std::filesystem::path(name).extension() == ".lxw" || std::filesystem::path(name).extension() == ".lxp")) throw Error("project or workspace descriptor is data");
        if (name.starts_with("ide/") || name.starts_with("projects/") || name.starts_with("build-cache/") ||
            name.starts_with("build-asm/") || name.starts_with("build-bytecode/")) throw Error("file outside project source scope");
        if (std::filesystem::path(name).is_absolute()) throw Error("use a relative project path");
        return read((staging_?std::string{}:project_) + name);
    });
    const auto native_project_path=[this](const std::string& source_name) {
        const auto source=fs::path(source_name);
        if(source.extension()!=".lxs" || source.is_absolute() ||
           source_name.starts_with("ide/") || source_name.starts_with("projects/") ||
           source_name.starts_with("build-cache/") || source_name.starts_with("build-asm/") ||
           source_name.starts_with("build-bytecode/"))
            throw Error("use a project-relative .lxs native source path");
        return path((staging_?std::string{}:project_)+source_name);
    };
    const auto source_reader=[this,studio_runtime](const std::string& name) -> HostLoadSource {
        auto source=project_source(name);
        if(studio_runtime&&name=="src/lib/alien-git.lxs"){
            source.bytes+='\n';
            source.bytes+=studio_alien_scoped_source;
        }
        return source;
    };
    runtime.bind_host("compile-file",[this,native_project_path,source_reader,studio_runtime](Runtime& rt,Environment&,const List& a)->Value {
        count(a,1);
        require_pair_compiler_context(rt);
        require_live();
        auto source_path=native_project_path(txt(a[0]));
        auto target=source_path;
        target.replace_extension(".lxc");
        if(fs::is_symlink(target)) throw Error("symlink not permitted");
#ifdef LAXIS_PORT_AOT
        const auto origin=source_path.lexically_relative(root_).generic_string();
        if(!project_compile_cache_)project_compile_cache_=std::make_shared<laxis::aot::VerifiedCompileCache>();
        const auto context=(studio_runtime ? "studio:" : "project:")+origin;
        const auto compiled=project_compile_cache_->build(context,"<entry>",{read(origin),origin},source_reader);
        const auto& artifact=compiled.artifact;
#else
        const auto artifact=compile_pair_file_source(rt,read(source_path.lexically_relative(root_).generic_string()));
#endif
        auto result=fs::path(txt(a[0]));
        result.replace_extension(".lxc");
#ifdef LAXIS_PORT_AOT
        // No cache metadata can substitute for the artifact bytes. Repair a
        // missing or altered file from the verified in-memory result.
        if(compiled.reused && fs::is_regular_file(target) && fs::file_size(target)==artifact.size()) {
            std::ifstream existing(target,std::ios::binary);
            if(existing) {
                std::string bytes(artifact.size(),'\0');
                if(existing.read(bytes.data(),static_cast<std::streamsize>(bytes.size())) &&
                   existing.peek()==std::char_traits<char>::eof() && bytes==artifact)
                    return result.generic_string();
            }
        }
#endif
        auto temporary=target;
        temporary+=".tmp";
        if(fs::is_symlink(temporary)) throw Error("symlink not permitted");
        { std::ofstream out(temporary,std::ios::binary|std::ios::trunc);
          if(!out.write(artifact.data(),artifact.size()))throw Error("cannot save native artifact"); }
        fs::rename(temporary,target);
        return result.generic_string();
    });
    runtime.bind_host("load",HostLoadEntry{[this,native_project_path,source_reader,prefer_native_loads](Runtime& rt,Environment&,const List& a)->Value {
        count(a,1);
        auto name=txt(a[0]);
        const auto ext=fs::path(name).extension();
        const auto read_native=[](const fs::path& target) {
#ifdef LAXIS_PORT_AOT
            constexpr auto limit=laxis::aot::saved_image_size_limit;
#else
            constexpr std::size_t limit=1024*1024;
#endif
            if(fs::is_symlink(target)||!fs::is_regular_file(target)||fs::file_size(target)>limit)
                throw Error("missing or oversized native artifact");
            std::ifstream input(target,std::ios::binary);
            if(!input)throw Error("cannot open native artifact");
            std::string bytes(limit+1,'\0');
            input.read(bytes.data(),static_cast<std::streamsize>(bytes.size()));
            if(input.bad()||!input.eof()||static_cast<std::size_t>(input.gcount())>limit)
                throw Error("invalid native artifact size");
            bytes.resize(input.gcount());
            return bytes;
        };
        if(ext==".lxc") {
            require_pair_compiler_context(rt);
            auto source=fs::path(name);
            source.replace_extension(".lxs");
            auto target=native_project_path(source.generic_string());
            target.replace_extension(".lxc");
            const auto bytes=read_native(target);
#ifdef LAXIS_PORT_AOT
            const auto origin=native_project_path(source.generic_string()).lexically_relative(root_).generic_string();
            return laxis::aot::load_file(rt,"<entry>",{read(origin),origin},source_reader,bytes);
#else
            return load_pair_compiler_artifact(rt,bytes,(staging_?std::string{}:project_)+source.generic_string());
#endif
        }
        if(ext==".lxw" || ext==".lxp" || ext==".lxd") throw Error("data file cannot be loaded as source");
        auto source=source_reader(name);
#ifdef LAXIS_PORT_AOT
        if(prefer_native_loads && ext==".lxs") {
            auto target=native_project_path(name);
            target.replace_extension(".lxc");
            if(fs::is_regular_file(target) && !fs::is_symlink(target)) {
                std::optional<laxis::aot::PreparedSet> verified;
                try {
                    const auto bytes=read_native(target);
                    verified=laxis::aot::prepare_file(rt,"<entry>",source,source_reader,bytes);
                } catch(const Error& e) {
                    if(rt.output_)*rt.output_<<"[Interpreted "<<name<<": "<<e.what()<<"]\n";
                }
                // A failed native initializer may have had effects. Do not
                // interpret on activation errors or execute the unit twice.
                if(verified){
                    if(progress_)progress_("Native artifact: "+name);
                    return verified->activate(rt);
                }
            }
        }
#endif
        return execute_source(rt,source.bytes,false,source.origin);
    },source_reader});
    if(network_) runtime.bind_host("net-request",native_pair::CheckedHostPrimitive{"net-request",
        [this](Runtime& rt,Environment& env,const List& a){require_live();return network_(rt,env,a);}});
    else runtime.bind_host("net-request",native_pair::CheckedHostPrimitive{"net-request",
        [](Runtime&,Environment&,const List&)->Value{throw Error("Network transport unavailable on this host");}});
    if(mixed){
        for(const auto* name : {"src/lib/sequence.lxs", "src/lib/bytecode.lxs"}) {
            auto source=read(name); Reader reader(source,name); runtime.configure_reader(reader);
            while(auto form=reader.next()) runtime.eval(*form,*console_compiler_);
        }
    }
}
void IdeHost::install(Runtime& runtime){
    runtime.bind_host("host-staging?",native_pair::CheckedHostPrimitive{"host-staging?",
        [this](Runtime&,Environment&,const List& a)->Value{count(a,0);return staging_;}});
#ifdef LAXIS_PORT_AOT
    if(native_preview_) runtime.bind_host("host-stage-ide",native_pair::CheckedHostPrimitive{"host-stage-ide",
        [this](Runtime& runtime,Environment&,const List& a)->Value {
            count(a,2);
            return stage_native_functions(runtime,txt(a[0]));
        }});
    else
#endif
    runtime.bind_host("host-stage-ide",[this](Runtime&,Environment&,const List& a)->Value{count(a,2);require_live();return stage_program(txt(a[0]),txt(a[1]));});
    runtime.bind_host("host-progress",native_pair::CheckedHostPrimitive{"host-progress",
        [this](Runtime&,Environment&,const List& a)->Value {
            count(a,1);
            if(progress_)progress_(txt(a[0]));
            return true;
        }});
    runtime.bind_host("host-path-parts",native_pair::CheckedHostPrimitive{"host-path-parts",[](Runtime&,Environment&,const List& a)->Value{count(a,1);List out;for(const auto& part:fs::path(txt(a[0])))out.emplace_back(part.string());return out;}});
    runtime.bind_host("host-safe-path?",native_pair::CheckedHostPrimitive{"host-safe-path?",[this](Runtime&,Environment&,const List& a)->Value{count(a,1);try{path(txt(a[0]));return true;}catch(...){return false;}}});
    runtime.bind_host("host-version?",native_pair::CheckedHostPrimitive{"host-version?",[](Runtime&,Environment&,const List& a)->Value{count(a,1);auto p=std::get_if<Text>(&a[0].data);if(!p)return false;const auto& v=*p->storage;if(v.empty()||v.size()>40)return false;unsigned dots=0,digits=0;for(char c:v){if(c=='.'){if(!digits)return false;++dots;digits=0;}else if(c>='0'&&c<='9')++digits;else return false;}return dots==2&&digits>0;}});
    runtime.bind_host("host-content-id",native_pair::CheckedHostPrimitive{"host-content-id",[](Runtime&,Environment&,const List& a)->Value{count(a,1);std::uint64_t h=14695981039346656037ULL;for(const auto& v:list(a[0])){for(unsigned char c:repr(v)){h^=c;h*=1099511628211ULL;}h^=255;h*=1099511628211ULL;}return std::to_string(h);}});
    runtime.bind_host("host-artifact-state",[this](Runtime&,Environment&,const List& a)->Value{count(a,1);List state;for(auto kind:{"asm"}){auto dir=artifact_path(kind,txt(a[0]),1).parent_path();std::vector<fs::path> paths;if(fs::is_directory(dir))for(auto& x:fs::directory_iterator(dir))if(x.is_regular_file()&&!x.is_symlink())paths.push_back(x.path());std::sort(paths.begin(),paths.end());for(auto& p:paths){std::ifstream in(p,std::ios::binary);std::uint64_t h=14695981039346656037ULL;char c;while(in.get(c)){h^=static_cast<unsigned char>(c);h*=1099511628211ULL;}state.emplace_back(std::string(kind)+":"+p.filename().string()+":"+std::to_string(h));}}return state;});
    runtime.bind_host("host-project-from-manifest",native_pair::CheckedHostPrimitive{"host-project-from-manifest",[](Runtime&,Environment&,const List& a)->Value{
        count(a,1);
        auto path = fs::path(txt(a[0]));
        auto name = path.parent_path().filename().string();
        if (name.empty() || name.size() > 40 ||
            !std::all_of(name.begin(), name.end(), [](unsigned char c){return std::isalnum(c) || c == '_' || c == '-';}) ||
            path != fs::path("projects") / name / (name + ".lxp"))
            throw Error("invalid manifest path");
        return name;
    }});
    runtime.bind_host("host-relative",native_pair::CheckedHostPrimitive{"host-relative",[](Runtime&,Environment&,const List& a)->Value{count(a,2);auto name=txt(a[0]),prefix=txt(a[1]);if(!name.starts_with(prefix))throw Error("path outside project");return name.substr(prefix.size());}});
    runtime.bind_host("host-project-name?",native_pair::CheckedHostPrimitive{"host-project-name?",[](Runtime&,Environment&,const List& a)->Value{count(a,1);auto n=txt(a[0]);return !n.empty()&&n.size()<=40&&std::all_of(n.begin(),n.end(),[](unsigned char c){return std::isalnum(c)||c=='_'||c=='-';});}});
    runtime.bind_host("host-set-project",native_pair::CheckedHostPrimitive{"host-set-project",[this](Runtime&,Environment&,const List& a)->Value{count(a,1);require_live();auto name=txt(a[0]);if(!name.empty()&&(name.size()>40||!std::all_of(name.begin(),name.end(),[](unsigned char c){return std::isalnum(c)||c=='_'||c=='-';})))throw Error("invalid project name");auto prefix=name.empty()?std::string{}:"projects/"+name+"/";if(!name.empty()&&!fs::is_regular_file(path(prefix+name+".lxp")))throw Error("project does not exist");project_=prefix;console_candidates_.clear();user_.reset();console_compiler_=nullptr;debug_.reset();return true;}});
    runtime.bind_host("host-clear-assembly",native_pair::CheckedHostPrimitive{"host-clear-assembly",
        [this](Runtime&,Environment&,const List& a)->Value{count(a,1);return clear_artifact("asm",txt(a[0]));}});
    runtime.bind_host("host-write-assembly",native_pair::CheckedHostPrimitive{"host-write-assembly",
        [this](Runtime&,Environment&,const List& a)->Value{count(a,3);return write_artifact("asm",txt(a[0]),integer(a[1]),txt(a[2]));}});

    runtime.bind_host("host-text?",native_pair::CheckedHostPrimitive{"host-text?",
        [](Runtime&,Environment&,const List& a)->Value{count(a,1);return std::holds_alternative<Text>(a[0].data);}});
    runtime.bind_host("host-layout-read",native_pair::CheckedHostPrimitive{"host-layout-read",
        [](Runtime&,Environment&,const List& a)->Value{
            count(a,1);try{const auto& source=txt(a[0]);if(source.size()>32768)throw Error("layout exceeds 32 KiB");return List{true,read_one(source)};}catch(const std::exception& e){return List{false,std::string(e.what())};}
        }});
    runtime.bind_host("host-layout-document-read",native_pair::CheckedHostPrimitive{"host-layout-document-read",
        [](Runtime&,Environment&,const List& a)->Value{
            count(a,1);
            try {
                const auto& source=txt(a[0]);
#ifdef LAXIS_COMPILED_LAYOUT_READER
                return List{true,read_layout_document(source)};
#else
                if(source.size()>32768)throw Error("layout exceeds 32 KiB");
                return List{true,read_one(source)};
#endif
            } catch(const std::exception& e){return List{false,std::string(e.what())};}
        }});
    runtime.bind_host("host-forms",native_pair::CheckedHostPrimitive{"host-forms",
        [](Runtime&,Environment&,const List& a)->Value{
            count(a,1);try{std::istringstream input(txt(a[0]));Reader reader(input);List forms;while(auto form=reader.next())forms.emplace_back(repr(*form));return List{true,forms};}catch(const std::exception& e){return List{false,std::string(e.what())};}
        }});
    runtime.bind_host("host-debug-reset",native_pair::CheckedHostPrimitive{"host-debug-reset",[this](Runtime&,Environment&,const List& a)->Value{
        count(a,0);require_live();debug_=std::make_unique<Runtime>(debug_input_,debug_output_);install_project(*debug_);return true;
    }});
    runtime.bind_host("host-debug-eval",native_pair::CheckedHostPrimitive{"host-debug-eval",[this](Runtime&,Environment&,const List& a)->Value{
        count(a,1);require_live();if(!debug_)throw Error("No debug session");debug_output_.str("");debug_output_.clear();auto start=std::chrono::steady_clock::now();bool ok=true;std::string value;
        try{value=repr(debug_->eval(read_one(txt(a[0]))));}catch(const std::exception& e){ok=false;value=std::string("Error: ")+e.what();}
        auto us=std::chrono::duration_cast<std::chrono::microseconds>(std::chrono::steady_clock::now()-start).count();return List{ok,debug_output_.str()+value,static_cast<int64_t>(us)};
    }});
    runtime.bind_host("host-debug-expand",native_pair::CheckedHostPrimitive{"host-debug-expand",[this](Runtime&,Environment&,const List& a)->Value{
        count(a,1);require_live();if(!debug_)return List{false,std::string("No debug session")};try{return List{true,repr(debug_->expand(read_one(txt(a[0])),true))};}catch(const std::exception& e){return List{false,std::string(e.what())};}
    }});
    runtime.bind_host("host-debug-watch",native_pair::CheckedHostPrimitive{"host-debug-watch",[this](Runtime&,Environment&,const List& a)->Value{
        count(a,1);require_live();if(!debug_)return List{false,std::string("No debug session")};try{auto form=read_one(txt(a[0]));if(!std::holds_alternative<Symbol>(form.data))throw Error("Watch must be a variable name");return List{true,repr(debug_->eval(form))};}catch(const std::exception& e){return List{false,std::string(e.what())};}
    }});
    runtime.bind_host("host-debug-index",native_pair::CheckedHostPrimitive{"host-debug-index",[](Runtime&,Environment&,const List& a)->Value{
        count(a,1);try{auto form=read_one(txt(a[0]));auto n=std::get_if<int64_t>(&form.data);return n&&*n>0?Value(*n):Value(false);}catch(const std::exception&){return false;}
    }});
    runtime.bind_host("host-ide-source",native_pair::CheckedHostPrimitive{"host-ide-source",
        [this](Runtime&,Environment&,const List& a)->Value{count(a,0);return staging_?pending_source_:program_;}});
    runtime.bind_host("host-check-source",native_pair::CheckedHostPrimitive{"host-check-source",[](Runtime&,Environment&,const List& a)->Value{count(a,1);try{std::istringstream input(txt(a[0]));Reader reader(input);bool dispatch=false;std::int64_t n=0;while(auto form=reader.next()){++n;if(is_list(*form)){auto xs=list(*form);if(xs.size()>1&&std::holds_alternative<Symbol>(xs[0].data)&&symbol(xs[0])=="defn"&&std::holds_alternative<Symbol>(xs[1].data)&&symbol(xs[1])=="dispatch")dispatch=true;}}return List{dispatch,dispatch?std::string("Parsed ")+std::to_string(n)+" forms":std::string("Entry must define dispatch(event argument edited)")};}catch(const std::exception& e){return List{false,std::string(e.what())};}}});
    runtime.bind_host("host-package-id?",native_pair::CheckedHostPrimitive{"host-package-id?",[](Runtime&,Environment&,const List& a)->Value{count(a,1);auto s=txt(a[0]);return s.size()==6&&s[0]>='a'&&s[0]<='z'&&std::all_of(s.begin(),s.end(),[](char c){return (c>='a'&&c<='z')||(c>='0'&&c<='9');})&&s!="studio";}});
    runtime.bind_host("host-files",native_pair::CheckedHostPrimitive{"host-files",
        [this](Runtime&,Environment&,const List& a){count(a,0);return files();}});
    runtime.bind_host("host-read",native_pair::CheckedHostPrimitive{"host-read",
        [this](Runtime&,Environment&,const List& a)->Value{count(a,1);return read(txt(a[0]));}});
    runtime.bind_host("host-write",native_pair::CheckedHostPrimitive{"host-write",
        [this](Runtime&,Environment&,const List& a){count(a,2);return write(txt(a[0]),txt(a[1]));}});
    runtime.bind_host("host-take-wiki-request",native_pair::CheckedHostPrimitive{"host-take-wiki-request",[this](Runtime&,Environment&,const List& a)->Value {
        count(a,0); auto request=std::move(wiki_request_); wiki_request_.reset();
        if (!request) return Nil{};
        List reply{request->second ? Value(Symbol{request->first}) : Value(request->first),request->second};
        auto payload=std::move(wiki_render_payload_);
        wiki_render_payload_.reset();
        if (payload) reply.emplace_back(std::move(*payload));
        return reply;
    }});
    // Native Studio still runs user programs in the separate console runtime.
    runtime.bind_host("host-run",native_pair::CheckedHostPrimitive{"host-run",
        [this](Runtime&,Environment&,const List& a){count(a,2);return run(txt(a[0]),std::get<bool>(a[1].data));}});
    runtime.bind_host("host-run-mixed",native_pair::CheckedHostPrimitive{"host-run-mixed",
        [this](Runtime&,Environment&,const List& a)->Value{count(a,1);return run(txt(a[0]),true,true);}});
    runtime.bind_host("host-test",native_pair::CheckedHostPrimitive{"host-test",[this](Runtime&,Environment&,const List& a)->Value{
        require_live();if(a.size()!=1&&a.size()!=2)throw Error("incorrect host argument count");const bool prefer_native=a.size()==2&&std::get<bool>(a[1].data);const bool mixed=false;std::istringstream empty;std::ostringstream output;Runtime rt(empty,output);bool ok=true;std::string value;auto start=std::chrono::steady_clock::now();
        try {
            install_project(rt,mixed,prefer_native);
            Value result;
            if (std::holds_alternative<Text>(a[0].data)) result=execute_source(rt,txt(a[0]),mixed,"<test>");
            else for (const auto& source : list(a[0])) {
                auto fields=list(source);
                count(fields,2);
                result=execute_source(rt,txt(fields[1]),mixed,txt(fields[0]));
            }
            value=repr(result);
        } catch(const std::exception& e) {ok=false;value=std::string("Error: ")+e.what();}
        auto ms=std::chrono::duration_cast<std::chrono::milliseconds>(std::chrono::steady_clock::now()-start).count();return List{ok,output.str()+value,static_cast<int64_t>(ms)};
    }});
    runtime.bind_host("host-build-declarations",native_pair::CheckedHostPrimitive{"host-build-declarations",
        [this](Runtime&,Environment&,const List& args)->Value {
            count(args,1);
            const auto& name=txt(args[0]);
            try {
                if(!name.ends_with(".lxs"))throw Error("Build symbols require a project-relative .lxs file");
                const auto source=project_source(name);
                List rows;
                for(auto& declaration:editor_build_declarations(source.bytes,source.origin))
                    rows.emplace_back(List{Symbol{declaration.kind},std::move(declaration.name),
                        std::move(declaration.signature),int64_t(declaration.line),int64_t(declaration.column),
                        int64_t(declaration.definition_line),int64_t(declaration.definition_column),
                        int64_t(declaration.definition_end_line),int64_t(declaration.definition_end_column)});
                return List{true,std::move(rows)};
            } catch(const Error& e){return List{false,std::string(e.what())};}
        }});
    runtime.bind_host("host-symbols",native_pair::CheckedHostPrimitive{"host-symbols",
        [](Runtime&,Environment&,const List& a)->Value{
        count(a,1);std::istringstream input(txt(a[0]));Reader reader(input);List names;
        try{while(auto form=reader.next()){if(!is_list(*form))continue;auto xs=list(*form);if(xs.size()<2)continue;auto op=std::get_if<Symbol>(&xs[0].data);auto name=std::get_if<Symbol>(&xs[1].data);if(op&&name&&(op->name()=="def"||op->name()=="defn"||op->name()=="defclass"||op->name()=="defgeneric"))names.emplace_back(name->name());}}catch(const Error&){}return names;
    }});
#ifdef LAXIS_PORT_AOT
    if (native_preview_) {
        runtime.bind_host("host-compile-forms",native_pair::CheckedHostPrimitive{"host-compile-forms",
            [](Runtime&,Environment&,const List& a)->Value {
                count(a,1);
                return laxis::aot::detail::preview_studio_templates(a[0]).tuple;
            }});
    } else
#endif
    runtime.bind_host("host-compile-forms",[](Runtime&,Environment&,const List& a)->Value{
        count(a,1);
        try{
            std::vector<std::pair<std::string,std::string>> sources;
            if(std::holds_alternative<Text>(a[0].data))sources.emplace_back("source",txt(a[0]));
            else for(const auto& entry:list(a[0])) {auto pair=list(entry);count(pair,2);sources.emplace_back(txt(pair[0]),txt(pair[1]));}
            if(sources.empty())throw Error("compiler source required");
            List forms;std::int64_t compile_time_macros=0;
            auto expanded=expand_macro_sources(sources,true,true);
            if (sources.size()==1)
                expanded=bundle_checked_native_module(std::move(expanded),
                    std::holds_alternative<Text>(a[0].data) ? std::optional<std::string_view>("<editor>") : std::nullopt);
            for(auto& form:expanded) {
                if(is_list(form)) {
                    auto fields=list(form);
                    if(!fields.empty())if(auto op=std::get_if<Symbol>(&fields[0].data);op && op->name()=="defmacro") {++compile_time_macros;continue;}
                }
                // Only the origin-sensitive native template needs to transport
                // its locations through the existing text preview interface.
                const auto editor=std::holds_alternative<Text>(a[0].data);
                const auto source_name=editor ? std::optional<std::string_view>("<editor>") : std::nullopt;
                auto origin=native_pair::literal_lazy_builder_ir(form,source_name);
                if (!origin) origin=native_pair::literal_phase_module_ir(form,source_name);
                if (!origin) origin=native_pair::literal_defsymbol_ir(form,source_name);
                if (!origin) origin=native_pair::literal_syntax_quote_ir(form,source_name);
                if (!origin) origin=native_pair::literal_compiler_macro_ir(form,source_name);
                if (!origin) origin=native_pair::literal_setter_ir(form,source_name);
                if (!origin) origin=native_pair::literal_operative_ir(form,source_name);
                if (!origin) origin=native_pair::literal_reader_dispatch_ir(form,source_name);
                if (!origin) origin=native_pair::literal_handler_restart_ir(form,source_name);
                if (!origin) origin=native_pair::literal_throw_catch_ir(form,source_name);
                if (!origin) origin=native_pair::literal_macroexpand_ir(form,source_name);
                if (!origin) origin=native_pair::literal_macro_inspect_ir(form,source_name);
                if (!origin) origin=native_pair::literal_active_macro_ir(form,source_name);
                if (!origin) origin=native_pair::literal_raw_macro_ir(form,source_name);
                if (!origin) origin=native_pair::literal_macro_add_ir(form,source_name);
                if (!origin) origin=native_pair::literal_variadic_macro_ir(form,source_name);
                if (!origin) origin=native_pair::literal_restart_inspect_ir(form,source_name);
                if (!origin) origin=native_pair::literal_restart_transfer_ir(form,source_name);
                forms.emplace_back(repr(origin ? *origin : form));
            }
            return List{true,forms,compile_time_macros};
        }catch(const std::exception& e){return List{false,std::string(e.what())};}
    });
    runtime.bind_host("host-expand-macros",native_pair::CheckedHostPrimitive{"host-expand-macros",[](Runtime&,Environment&,const List& a)->Value{count(a,1);try{const auto& source=txt(a[0]);if(source.size()>1024*1024)throw Error("macro source too large");std::string report;for(auto& form:expand_macro_source(source))report+=repr(form)+"\n";return List{true,report};}catch(const std::exception& e){return List{false,std::string(e.what())};}}});
    runtime.bind_host("host-meta-inspect",native_pair::CheckedHostPrimitive{"host-meta-inspect",[](Runtime&,Environment&,const List& a)->Value{
        count(a,3);try{
            auto mode=txt(a[0]);auto forms=expand_macro_sources({{txt(a[1]),txt(a[2])}});std::string report;
            for(auto& form:forms) {
                if(mode=="origins")report+=repr(List{form,syntax_source_map(form)})+"\n";
                else if(mode=="ir") {try{report+=repr(native_ir(form))+"\n";}catch(const Error& e){report+="Unsupported native form: "+std::string(e.what())+"\n";}}
                else throw Error("unknown meta inspector");
                if(report.size()>256*1024)throw Error("inspection output limit exceeded");
            }
            return List{true,report};
        }catch(const std::exception& e){return List{false,std::string(e.what())};}
    }});
    runtime.bind_host("host-compile",[](Runtime&,Environment&,const List& a)->Value{count(a,1);try{std::ostringstream out;emit_arm64(read_one(txt(a[0])),out);return List{true,out.str()};}catch(const std::exception& e){return List{false,std::string(e.what())};}});
    runtime.bind_host("text-contains?",native_pair::TextSearchEntry<native_pair::TextSearch::Contains,true>{});
    runtime.bind_host("text-prefix?",native_pair::TextSearchEntry<native_pair::TextSearch::Prefix,true>{});
    runtime.bind_host("text-suffix?",native_pair::CheckedHostPrimitive{"text-suffix?",[](Runtime&,Environment&,const List& a)->Value{count(a,2);return txt(a[0]).ends_with(txt(a[1]));}});
    runtime.bind_host("text-lines",[](Runtime&,Environment&,const List& a)->Value{count(a,1);List out;std::istringstream in(txt(a[0]));std::string line;while(std::getline(in,line))out.emplace_back(line);return out;});
    runtime.bind_host("file-name",native_pair::CheckedHostPrimitive{"file-name",[](Runtime&,Environment&,const List& a)->Value{count(a,1);return fs::path(txt(a[0])).filename().string();}});
}
void IdeHost::require_live() const {if(staging_)throw Error("side effect not allowed during IDE reload validation");}
Value IdeHost::stage_program(const std::string& source,const std::string& state) {
    if(pending_)throw Error("IDE reload already staged");
    if(source.empty()||source.size()>1024*1024) return List{false,std::string("IDE candidate missing or too large")};
    pending_source_=source;
    staging_=true;
    try {
        auto candidate=std::make_unique<Runtime>(input_,output_);
        candidate->begin_validation(10000000);
        install(*candidate);install_project(*candidate);
        execute_source(*candidate,source,false,"ide/studio.lxs");
        auto entry=candidate->eval(Symbol{"dispatch"});
        auto fn=std::get_if<std::shared_ptr<Function>>(&entry.data);
        if(!fn||(*fn)->params.size()!=3||(*fn)->native||(*fn)->macro||(*fn)->operative)throw Error("candidate dispatch must be a three-argument Lisp function");
        auto model=candidate->eval(List{Symbol{"ide-live-restore"},Value(state)});
        auto fields=list(model);
        if(fields.size()!=11||!std::holds_alternative<bool>(fields[0].data)||!is_list(fields[1])||!is_list(fields[2])||!list(fields[2]).empty()||!std::holds_alternative<Text>(fields[3].data)||!std::holds_alternative<bool>(fields[4].data))throw Error("invalid candidate view or pending platform action");
        json(model);
        auto transferable=read_one(repr(model));
        candidate->end_validation();
        pending_=std::move(candidate);staging_=false;
        return List{true,transferable};
    } catch(const std::exception& e){staging_=false;pending_.reset();pending_source_.clear();return List{false,std::string(e.what())};}
}
#ifdef LAXIS_PORT_AOT
namespace {
std::shared_ptr<Function> native_reload_primitive(Runtime& runtime,const char* name="reload-functions") {
    auto& root=NativePairTraceAccess::top_level(runtime);
    const auto value=root.get(name);
    const auto* function=std::get_if<std::shared_ptr<Function>>(&value.data);
    const auto* primitive=function && *function
        ? (*function)->native.target<native_pair::CheckedHostPrimitive>() : nullptr;
    if (!primitive || primitive->name!=name || (*function)->replacement)
        throw Error("the native reload primitive is no longer available");
    return *function;
}
}
Value IdeHost::stage_native_functions(Runtime& runtime,const std::string& source) {
    try {
        if (&runtime!=ide_.get() || pending_ || pending_native_functions_)
            throw Error("IDE reload already staged or not in the live runtime");
        (void)native_reload_primitive(runtime);
        auto changes=laxis::aot::live_definition_changes({program_,"ide/studio.lxs"},{source,"ide/studio.lxs"});
        auto candidates=changes.bytes.empty() ? List{} : laxis::aot::prepare_live_functions(runtime,std::move(changes));
        // No candidate code or initializer runs during staging. Reuse the
        // live state and its current view instead of replaying the IDE.
        auto& root=NativePairTraceAccess::top_level(runtime);
        const auto view=root.get("view");
        const auto* callable=std::get_if<std::shared_ptr<Function>>(&view.data);
        if (!callable || !*callable ||
            !is_verified_pair_callable(*resolve_replacement(*callable),root))
            throw Error("native reload requires the verified Studio view");
        const auto actual=resolve_replacement(*callable);
        auto model=NativePairTraceAccess::invoke_native_terminal(runtime,root,Symbol{"view"},*actual,{});
        const auto fields=list(model);
        if (fields.size()!=11 || !is_list(fields[2]) || !list(fields[2]).empty())
            throw Error("invalid view or pending platform action");
        json(model);
        pending_source_=source;
        pending_native_functions_=std::move(candidates);
        return List{true,std::move(model)};
    } catch (const std::exception& e) {
        // Startup treats a false stage result as permission to overwrite the
        // saved candidate. A rejected cold reload must preserve that file.
        if (!native_live_user_request_) throw;
        return List{false,std::string(e.what())};
    }
}
Value IdeHost::reload_native_companion(const std::string& name,bool rollback) {
    try {
        require_live();
        if (!native_preview_ || pending_ || pending_native_functions_)
            throw Error("module reload requires an active native Studio runtime");
        const auto found=native_companions_.find(name);
        if (found==native_companions_.end()) throw Error("module was not loaded from the native Studio image");
        auto& current=found->second;
        auto& root=NativePairTraceAccess::top_level(*ide_);
        if (rollback) {
            if (!current.rollback) throw Error("no previous active version of this module");
            const auto operation=native_reload_primitive(*ide_,"rollback-functions");
            const auto count=static_cast<int64_t>(list(*current.rollback).size());
            Value result=List{true,std::string("Native Studio module rolled back"),count};
            (void)NativePairTraceAccess::invoke_native_terminal(*ide_,root,Symbol{"rollback-functions"},*operation,{*current.rollback});
            current.rollback.reset();
            current.source.swap(current.previous);
            current.previous.clear();
            return result;
        }
        // Keep the installed companion bytes unchanged so a later cold
        // start can still authenticate the original startup image.
        auto next=read("ide/modules/"+fs::path(name).filename().string());
        auto changes=laxis::aot::live_definition_changes({current.source,current.origin},{next,current.origin});
        if (changes.bytes.empty()) return List{true,std::string("No native module definitions changed"),int64_t{0}};
        auto candidates=laxis::aot::prepare_live_functions(*ide_,std::move(changes));
        for (const auto& pair:candidates) {
            const auto target=std::get<std::shared_ptr<Function>>(car(pair).data);
            if (!target->definition_origin || target->definition_origin->source!=current.origin)
                throw Error("native module reload cannot replace another source unit's binding");
        }
        const auto operation=native_reload_primitive(*ide_);
        Value result=List{true,std::string("Native Studio module activated"),static_cast<int64_t>(candidates.size())};
        auto receipt=NativePairTraceAccess::invoke_native_terminal(*ide_,root,Symbol{"reload-functions"},*operation,
                                                                  {Value(std::move(candidates))});
        current.rollback=std::move(receipt);
        current.previous.swap(current.source);
        current.source.swap(next);
        return result;
    } catch (const std::exception& e) {
        return List{false,std::string(e.what()),int64_t{0}};
    }
}
void IdeHost::publish_native_functions() {
    if (!pending_native_functions_) return;
    if (!pending_native_functions_->empty()) {
        auto& root=NativePairTraceAccess::top_level(*ide_);
        const auto reload=native_reload_primitive(*ide_);
        (void)NativePairTraceAccess::invoke_native_terminal(*ide_,root,Symbol{"reload-functions"},*reload,
                                                          List{Value(*pending_native_functions_)});
    }
    pending_native_functions_.reset();
    program_=std::move(pending_source_);
}

List IdeHost::editor_refactor_project(const std::string& active_file, bool symbols) {
    if(!native_preview_||active_file.empty()||!active_file.ends_with(".lxs"))
        throw Error("Refactoring needs an authenticated Studio source editor");
    auto& runtime=*ide_;
    auto& root=NativePairTraceAccess::top_level(runtime);
    if(txt(root.get("active"))!=active_file)
        throw Error("The active source file changed");
    const auto checked=[&](const std::string& name, List inputs={}) -> Value {
        const auto value=root.get(name);
        const auto* function=std::get_if<std::shared_ptr<Function>>(&value.data);
        if(!function||!*function||!is_verified_pair_callable(**function,root))
            throw Error("The Studio project graph is not authenticated");
        List form{Symbol{name}};
        for(const auto& arg:inputs)form.emplace_back(List{Symbol{"quote"},arg});
        const Value site(form);
        return NativePairTraceAccess::invoke_native_multicall(runtime,root,{&site,1},**function,std::move(inputs));
    };
    const auto manifest=txt(checked("ps-root"));
    const auto original_manifest=read(manifest);
    const auto scope=list(checked("ps-plan",{manifest}));
    if(scope.size()!=2||!std::holds_alternative<bool>(scope.front().data)||!std::get<bool>(scope.front().data))
        throw Error("Cannot verify the active project's source graph");
    const auto projects=list(scope[1]);
    if(projects.size()!=1)throw Error("This refactor requires a project without cross-file dependencies");
    const auto project=list(projects[0]);
    if(project.size()!=4||txt(project[0])!=manifest||!list(project[3]).empty())
        throw Error("Cannot verify a closed project source scope");
    const auto entry=txt(checked("ps-entry-path",{project[0],project[1]}));
    if(original_manifest!=read(manifest)||original_manifest.size()>64*1024)
        throw Error("The project manifest changed or exceeds the refactor size limit");
    if(!symbols)return {manifest,original_manifest,entry,project[2]};
    if(!list(checked("ps-field",{project[1],Symbol{"exports"},Value(List{})})).empty())
        throw Error("Symbol tools require a private project without exported bindings");
    return {manifest,original_manifest,entry,project[2],checked("ps-test-paths",{project[0],project[1]})};
}

Value IdeHost::editor_refactor_scope(const std::string& active_file) {
    const auto facts=editor_refactor_project(active_file);
    const auto files=list(facts[3]);
    if(txt(facts[2])!=active_file || std::any_of(files.begin(),files.end(),[&](const Value& file){return txt(file)!=active_file;}))
        throw Error("This refactor currently requires a single-source project");
    const auto persisted=read(active_file);
    if(persisted.size()>64*1024)throw Error("The source exceeds the refactor size limit");
    return List{facts[0],facts[1],active_file,persisted};
}

Value IdeHost::editor_move_scope(const std::string& active_file) {
    const auto facts=editor_refactor_project(active_file);
    const auto& manifest=txt(facts[0]);
    const auto& entry=txt(facts[2]);
    const auto files_in_project=list(facts[3]);
    if(active_file==entry||files_in_project.size()<2||files_in_project.size()>8)
        throw Error("Move requires a listed non-entry source in a closed project");
    const auto prefix=manifest.substr(0,manifest.rfind('/')+1);
    if(!prefix.starts_with("projects/")||!active_file.starts_with(prefix+"src/"))
        throw Error("Move requires a private named project");
    auto& root=NativePairTraceAccess::top_level(*ide_);
    const auto tabs=list(root.get("tabs"));
    List files_with_bytes, occupied;
    bool saw_origin=false,saw_entry=false;
    for(const auto& item:files_in_project){
        const auto& name=txt(item);
        if(!name.starts_with(prefix+"src/")||!fs::is_regular_file(path(name))||name==manifest)
            throw Error("Move source files must be regular files in this project");
        if(name!=active_file&&std::find(tabs.begin(),tabs.end(),Value(name))!=tabs.end())
            throw Error("Close other source tabs before moving this definition");
        const auto bytes=read(name);
        if(bytes.size()>64*1024)throw Error("A project source exceeds the move size limit");
        saw_origin|=name==active_file;
        saw_entry|=name==entry;
        files_with_bytes.emplace_back(List{name,bytes});
    }
    if(!saw_origin||!saw_entry||std::find(tabs.begin(),tabs.end(),Value(manifest))!=tabs.end())
        throw Error("Move needs a closed manifest and a complete explicit source order");
    for(const auto& file:list(files()))if(txt(file).starts_with(prefix))occupied.push_back(file);
    for(const auto& tab:tabs)if(txt(tab).starts_with(prefix)&&std::find(occupied.begin(),occupied.end(),tab)==occupied.end())
        occupied.push_back(tab);
    return List{facts[0],facts[1],entry,active_file,Value(std::move(files_with_bytes)),Value(std::move(occupied))};
}
Value IdeHost::editor_symbol_scope(const std::string& active_file) {
    // Include configured tests: they can reference definitions in the project
    // prelude even though they are not in the Run Project source bundle.
    const auto facts=editor_refactor_project(active_file,true);
    const auto& manifest=txt(facts[0]);
    const auto& entry=txt(facts[2]);
    const auto sources=list(facts[3]), tests=list(facts[4]);
    const auto prefix=manifest.substr(0,manifest.rfind('/')+1);
    if(!prefix.starts_with("projects/")||!manifest.ends_with(".lxp")||
       sources.empty()||sources.size()+tests.size()>8||txt(sources.back())!=entry)
        throw Error("Symbol tools need a private project with the entry listed last and at most eight source/test files");
    auto& bindings=NativePairTraceAccess::top_level(*ide_);
    // Studio saves text when switching files. An open manifest or a queued
    // editor event must not be used as evidence for a different on-disk graph.
    if(active_file!=txt(bindings.get("active")))throw Error("The active source file changed");
    const auto flat=[](std::string_view name) {
        return name.size()>=5 && name.size()<=68 && name.ends_with(".lxs") &&
            name.front()>='a'&&name.front()<='z'&&
            std::all_of(name.begin(),name.end()-4,[](char c) {
                return (c>='a'&&c<='z')||(c>='0'&&c<='9')||c=='-';
            });
    };
    List file_rows;
    std::set<std::string> seen;
    auto collect=[&](const List& paths,bool test) {
        const auto folder=prefix+(test?"tests/":"src/");
        for(const auto& item:paths){
            const auto& name=txt(item);
            if(!name.starts_with(folder)||!flat(std::string_view(name).substr(folder.size()))||
               !seen.insert(name).second)
                throw Error("Use distinct flat .lxs files under this project's src/ or tests/");
            auto source=read(name);
            if(source.size()>64*1024)throw Error("A project file exceeds the symbol tool size limit");
            if(test||name==entry)file_rows.emplace_back(List{name,std::move(source),std::string(test?"test":"entry")});
            else file_rows.emplace_back(List{name,std::move(source)});
        }
    };
    collect(sources,false);
    collect(tests,true);
    if(!seen.contains(active_file)||read(manifest)!=txt(facts[1]))
        throw Error("The active file or project graph changed");
    return List{facts[0],facts[1],std::move(file_rows)};
}

Value IdeHost::editor_test_scope() {
    if(!native_preview_)throw Error("Test Explorer needs authenticated Studio");
    auto& runtime=*ide_;
    auto& root=NativePairTraceAccess::top_level(runtime);
    const auto checked=[&](const std::string& name,List inputs={}) -> Value {
        const auto target=root.get(name);
        const auto* function=std::get_if<std::shared_ptr<Function>>(&target.data);
        if(!function||!*function||!is_verified_pair_callable(**function,root))
            throw Error("The project test graph is not authenticated");
        List form{Symbol{name}};
        for(const auto& v:inputs)form.emplace_back(List{Symbol{"quote"},v});
        const Value call(form);
        return NativePairTraceAccess::invoke_native_multicall(runtime,root,{&call,1},**function,std::move(inputs));
    };
    const auto manifest=txt(checked("ps-root"));
    const auto manifest_bytes=read(manifest);
    const auto plan=list(checked("ps-plan",{manifest}));
    if(plan.size()!=2||!std::get<bool>(plan[0].data))
        throw Error("Could not verify the configured project test graph");
    const auto projects=list(plan[1]);
    if(projects.empty())throw Error("Open a named project to use Test Explorer");
    const auto project=list(projects.back());
    if(project.size()!=4||txt(project[0])!=manifest)
        throw Error("The active project changed");
    const auto record=list(checked("ps-test-paths",{project[0],project[1]}));
    if(record.size()>48)throw Error("Test Explorer currently supports at most 48 configured test files");
    std::set<std::string> seen;
    List tests;
    std::size_t test_bytes=0;
    for(const auto& value:record){
        const auto name=txt(value);
        if(!name.ends_with(".lxs")||!seen.insert(name).second)
            throw Error("Use distinct configured .lxs test paths");
        auto bytes=read(name);
        test_bytes+=bytes.size();
        if(bytes.size()>256*1024||test_bytes>1024*1024)throw Error("Configured tests exceed the Explorer analysis limit");
        tests.emplace_back(List{name,std::move(bytes)});
    }
    const auto prelude=list(checked("ps-test-prelude",{plan[1]}));
    if(prelude.size()>64||manifest_bytes!=read(manifest))
        throw Error("The manifest changed or has too many test dependencies");
    std::size_t prelude_bytes=0;
    for(const auto& item:prelude){
        const auto row=list(item);
        if(row.size()!=2)throw Error("Invalid configured test dependency");
        prelude_bytes+=txt(row[1]).size();
        if(prelude_bytes>1024*1024)throw Error("The test dependencies exceed the Explorer analysis limit");
    }
    return List{manifest,manifest_bytes,prelude,tests};
}

Value IdeHost::editor_test_run(const Value& scope,const std::string& id) {
    require_live();
    const auto fields=list(scope);
    if(fields.size()!=4)throw Error("Invalid Test Explorer source snapshot");
    return editor_test_explorer_run(list(fields[2]),list(fields[3]),id,
        [this](Runtime& runtime){install_project(runtime,false);});
}

Value IdeHost::editor_refresh_refactor(const std::string& focus,const std::string& removed) {
    require_live();
    if(!native_preview_)throw Error("The refactor view is not authenticated");
    auto& runtime=*ide_;
    auto& root=NativePairTraceAccess::top_level(runtime);
    const auto checked=[&](const std::string& name)->std::shared_ptr<Function>{
        const auto target=root.get(name);
        const auto* f=std::get_if<std::shared_ptr<Function>>(&target.data);
        if(!f||!*f||!is_verified_pair_callable(**f,root))throw Error("The Studio editor view is not authenticated");
        return *f;
    };
    const auto open=checked("open-file"), view=checked("view");
    if(!fs::is_regular_file(path(focus)))throw Error("No saved source to open after the refactor");
    if(!removed.empty()){
        if(fs::exists(path(removed)))throw Error("The removed source changed after undo");
        auto tabs=list(root.get("tabs"));
        std::erase(tabs,Value(removed));
        root.assign("tabs",std::move(tabs));
    }
    const Value open_site(List{Symbol{"open-file"},focus});
    const Value view_site(List{Symbol{"view"}});
    (void)NativePairTraceAccess::invoke_native_multicall(runtime,root,{&open_site,1},*open,List{focus});
    root.assign("build-action",List{});
    root.assign("observer-dirty",false);
    return NativePairTraceAccess::invoke_native_multicall(runtime,root,{&view_site,1},*view,{});
}

Value IdeHost::standalone_export_scope() {
    if(!native_preview_)throw Error("Standalone APK export requires authenticated Studio");
    auto& runtime=*ide_;
    auto& root=NativePairTraceAccess::top_level(runtime);
    const auto checked=[&](const std::string& name,List inputs={}) -> Value {
        const auto target=root.get(name);
        const auto* function=std::get_if<std::shared_ptr<Function>>(&target.data);
        if(!function||!*function||!is_verified_pair_callable(**function,root))
            throw Error("The project APK graph function is not authenticated: "+name);
        List form{Symbol{name}};
        for(const auto& v:inputs)form.emplace_back(List{Symbol{"quote"},v});
        const Value call(form);
        return NativePairTraceAccess::invoke_native_multicall(runtime,root,{&call,1},**function,std::move(inputs));
    };
    const auto manifest=txt(checked("ps-root"));
    const auto base=path(manifest);
    const auto project=base.stem().string();
    const auto prefix="projects/"+project+"/";
    if(manifest!=prefix+project+".lxp"||project.empty())
        throw Error("Open a named project to build a standalone app");
    const auto app=prefix+"app.lxd";
    if(!fs::is_regular_file(path(app)))
        throw Error("This project has no app.lxd. Create a standalone app from File → New Android app.");
    const auto descriptor=read(app), before=read(manifest);
    if(before.size()>65536||descriptor.size()>65536)throw Error("Project or app descriptor exceeds 64 KiB");
    const auto plan=list(checked("ps-plan",{manifest}));
    if(plan.size()!=2||!std::get<bool>(plan[0].data))
        throw Error("Standalone project graph: "+(plan.size()>1?txt(plan[1]):std::string("invalid plan")));
    const auto projects=list(plan[1]);
    if(projects.empty())throw Error("No project record for APK export");
    const auto record=list(projects.back());
    if(record.size()!=4||txt(record[0])!=manifest)
        throw Error("The active project changed before APK export");
    const auto entry=txt(checked("ps-entry-path",{record[0],record[1]}));
    auto paths=list(checked("ps-all-sources",{plan[1],entry}));
    paths.emplace_back(entry);
    if(paths.size()>64)throw Error("Standalone build supports up to 64 resolved source files");
    std::set<std::string> seen;
    std::string program;
    for(const auto& item:paths){
        const auto& file=txt(item);
        if(!file.ends_with(".lxs")||!seen.insert(file).second)
            throw Error("APK graph contains a duplicate or non-.lxs source");
        const auto source=read(file);
        if(source.size()+1>256*1024-program.size())
            throw Error("Standalone source bundle exceeds 256 KiB");
        program+=source;
        program+='\n';
    }
    List file_names;
    const auto asset_root=root_/prefix/"assets";
    std::error_code status_error;
    const auto type=fs::symlink_status(asset_root,status_error).type();
    if(type==fs::file_type::symlink)throw Error("Project assets must not use a linked directory");
    if(type==fs::file_type::directory){
        std::size_t visited=0;
        for(auto it=fs::recursive_directory_iterator(asset_root),end=fs::recursive_directory_iterator();it!=end;++it){
            if(++visited>2048)throw Error("Project asset inventory exceeds 2048 entries");
            if(it->is_symlink()){it.disable_recursion_pending();continue;}
            if(it.depth()>12){it.disable_recursion_pending();continue;}
            if(it->is_regular_file())
                file_names.emplace_back(it->path().lexically_relative(root_).generic_string());
        }
    }
    if(before!=read(manifest)||descriptor!=read(app))throw Error("The app descriptor changed during export");
    return List{project,prefix,entry,std::move(paths),std::move(file_names),descriptor,std::move(program)};
}

Value IdeHost::standalone_new_project(const std::string& project,const std::string& descriptor,
    const std::string& entry,const std::string& test,const std::string& edited) {
    require_live();
    if(!native_preview_)throw Error("Creating an Android app needs authenticated Studio");
    if(project.empty()||project.size()>40||project[0]<'a'||project[0]>'z'||
       !std::all_of(project.begin(),project.end(),[](char c){return (c>='a'&&c<='z')||(c>='0'&&c<='9')||c=='-';}))
        throw Error("Use a lowercase project slug with letters, digits or hyphens");
    const auto prefix="projects/"+project+"/";
    const auto manifest=prefix+project+".lxp", source=prefix+"src/project-entry.lxs",
               test_path=prefix+"tests/check-project.lxs", app=prefix+"app.lxd";
    if(fs::exists(path(manifest).parent_path())||fs::is_symlink(path(manifest).parent_path()))
        throw Error("A project directory with that name already exists");
    if(descriptor.empty()||descriptor.size()>65536||entry.empty()||entry.size()>65536||test.size()>65536)
        throw Error("Invalid standalone app starter files");
    const auto first=dispatch("new-project",project,edited);
    const auto fields=list(first);
    if(fields.size()<6||fields[5]!=Value(source)||!fs::is_regular_file(path(manifest)))
        throw Error("Studio did not create the requested project; check that a workspace is selected");
    const auto stub=read(source);
    if(stub!="(defn dispatch (event argument edited) (list false \"Hello from LAXIS\" nil))\n"||
       read(test_path)!="(assert-equal 42 (+ 20 22))\n"||fs::exists(path(app)))
        throw Error("The newly created project has unexpected files; no starter was applied");
    // Install the descriptor last. In an interrupted creation a project
    // without app.lxd remains ordinary Studio source, not a half-build target.
    (void)write(source,entry);
    (void)write(test_path,test);
    (void)write(app,descriptor);
    return editor_refresh_refactor(source,"");
}

#endif
#ifdef LAXIS_COMPILED_BOOT_OVERRIDE
extern "C" int64_t laxis_boot_apply_at_root(const char*,const char*,std::size_t);
#endif

Value IdeHost::dispatch(const std::string& event,const std::string& argument,const std::string& buffer){
#ifdef LAXIS_PORT_AOT
    native_live_user_request_=event=="ide-live-apply" || event=="ide-live-rollback" ||
        event=="chat-ide-agent-reload" ||
        (event=="file-command" && (argument=="ide-live-apply" || argument=="ide-live-rollback"));
#endif
    try {
#ifdef LAXIS_PORT_AOT
        // A saved live override belongs to the bundled source it was edited
        // against. On upgrade, boot the verified image without trying an
        // incompatible hot reload. Keep the saved code for explicit recovery.
        if (event=="init" && native_preview_) {
#ifdef LAXIS_COMPILED_BOOT_OVERRIDE
            const auto update=laxis_boot_apply_at_root(root_.c_str(),program_.data(),program_.size());
            if(update==-2)throw Error("Cannot preserve the previous Studio override; it was not changed");
            if(update!=0)throw Error("Cannot reconcile the native Studio override");
#else
            // Reference behavior for non-Android hosts, never an Android fallback.
            constexpr auto marker="ide/.laxis-native-bundle-id.lxd";
            constexpr auto active="ide/studio-active-v239.lxs";
            std::uint64_t id=14695981039346656037ULL;
            for (const unsigned char byte:program_) { id^=byte; id*=1099511628211ULL; }
            const auto revision="(native-bundle-id "+std::to_string(program_.size())+" \""+std::to_string(id)+"\")\n";
            if (fs::is_regular_file(path(active)) && (!fs::is_regular_file(path(marker)) || read(marker)!=revision)) {
                if (fs::is_regular_file(path(active)) && read(active)!=program_) {
                    const auto previous=read(active);
                    bool preserved=false;
                    for (unsigned i=0;i<128 && !preserved;++i) {
                        const auto backup="ide/studio-active-before-native-upgrade-"+std::to_string(i)+".lxs";
                        if (fs::exists(path(backup))) {
                            preserved=fs::is_regular_file(path(backup)) && read(backup)==previous;
                        } else {
                            write(backup,previous);
                            preserved=true;
                        }
                    }
                    if (!preserved) throw Error("Cannot preserve the previous Studio override; it was not changed");
                    write(active,program_);
                }
                write(marker,revision);
            }
#endif
        }
#endif
        auto model=ide_->eval(List{Symbol{"dispatch"},Value(event),Value(argument),Value(buffer)});
        if(pending_){json(model);ide_=std::move(pending_);program_=std::move(pending_source_);}
#ifdef LAXIS_PORT_AOT
        if (pending_native_functions_) { json(model); publish_native_functions(); }
        native_live_user_request_=false;
#endif
        return model;
    } catch(...) {
        pending_.reset();pending_source_.clear();
#ifdef LAXIS_PORT_AOT
        pending_native_functions_.reset();
        native_live_user_request_=false;
#endif
        throw;
    }
}
#ifdef LAXIS_COMPILED_JSON_STREAM
namespace {
struct ModelCursor {
    struct Frame {
        const Value* next;
        const ConsCell* checkpoint;
        std::size_t steps=0, interval=1;
    };
    const Value* root;
    std::vector<Frame> frames;
    std::unordered_set<const ConsCell*> active;
    const std::string* text=nullptr;
    int64_t word=0;
    std::exception_ptr failure;

    explicit ModelCursor(const Value& value) : root(&value) {}
    int64_t next() {
        const Value* value=root;
        int64_t sibling=0;
        root=nullptr;
        if(!value) {
            if(frames.empty())return 0;
            auto& frame=frames.back();
            if(std::holds_alternative<Nil>(frame.next->data)) {
                active.erase(frame.checkpoint);
                frames.pop_back();
                return 2;
            }
            const auto* pair=std::get_if<Pair>(&frame.next->data);
            if(!pair||!*pair)throw Error("UI model contains unsupported value");
            const auto* cell=pair->get();
            if(frame.steps) {
                if(cell==frame.checkpoint||active.contains(cell))
                    throw Error("UI model contains a cyclic list");
                if(frame.steps==frame.interval) {
                    active.erase(frame.checkpoint);
                    active.insert(cell);
                    frame.checkpoint=cell;
                    frame.interval*=2;
                    frame.steps=0;
                }
                sibling=8;
            }
            ++frame.steps;
            frame.next=&cell->tail;
            value=&cell->head;
        }
        if(const auto* t=std::get_if<Text>(&value->data)) { text=t->storage.get(); return 3+sibling; }
        if(const auto* t=std::get_if<Symbol>(&value->data)) { text=&t->name(); return 3+sibling; }
        if(const auto* n=std::get_if<int64_t>(&value->data)) { word=*n; return 4+sibling; }
        if(const auto* b=std::get_if<bool>(&value->data)) { word=*b; return 5+sibling; }
        if(std::holds_alternative<Nil>(value->data)) {
            frames.push_back({value,nullptr});
            return 1+sibling;
        }
        const auto* pair=std::get_if<Pair>(&value->data);
        if(!pair||!*pair)throw Error("UI model contains unsupported value");
        if(!active.insert(pair->get()).second)throw Error("UI model contains a cyclic list");
        frames.push_back({value,pair->get()});
        return 1+sibling;
    }
};
struct ModelReply {
    std::string bytes;
    std::exception_ptr failure;
    // The JNI byte array accepts a nonnegative signed 32-bit size.
    void append(const char* span,std::size_t size) {
        constexpr std::size_t maximum=std::numeric_limits<int32_t>::max();
        if(size>maximum-bytes.size())throw Error("UI model exceeds the Android reply limit");
        bytes.append(span,size);
    }
};
}
extern "C" int64_t laxis_reader_stream_json_encode(ModelCursor*,ModelReply*);
extern "C" __attribute__((visibility("hidden"))) int64_t laxis_json_next(ModelCursor* cursor) noexcept {
    try { return cursor->next(); }
    catch (...) { cursor->failure=std::current_exception(); return -1; }
}
extern "C" __attribute__((visibility("hidden"))) int64_t laxis_json_word(const ModelCursor* cursor) noexcept {return cursor->word;}
extern "C" __attribute__((visibility("hidden"))) const char* laxis_json_text(const ModelCursor* cursor) noexcept {return cursor->text->data();}
extern "C" __attribute__((visibility("hidden"))) std::size_t laxis_json_size(const ModelCursor* cursor) noexcept {return cursor->text->size();}
extern "C" __attribute__((visibility("hidden"))) int64_t laxis_json_append(ModelReply* out,const char* data,std::size_t len) noexcept {
    try {out->append(data,len); return 0;}
    catch (...) {out->failure=std::current_exception(); return -1;}
}
extern "C" __attribute__((visibility("hidden"))) int64_t laxis_json_put(ModelReply* out,char byte) noexcept {
    return laxis_json_append(out,&byte,1);
}
std::string IdeHost::json(const Value& model) {
    ModelCursor cursor(model);
    ModelReply reply;
    if(laxis_reader_stream_json_encode(&cursor,&reply)!=0) {
        if(cursor.failure)std::rethrow_exception(cursor.failure);
        if(reply.failure)std::rethrow_exception(reply.failure);
        throw Error("Cannot encode Studio reply");
    }
    return std::move(reply.bytes);
}
#else
std::string IdeHost::json(const Value& v){if(auto t=std::get_if<Text>(&v.data))return json_string(*t->storage);if(auto t=std::get_if<Symbol>(&v.data))return json_string(t->name());if(auto t=std::get_if<int64_t>(&v.data))return std::to_string(*t);if(auto t=std::get_if<bool>(&v.data))return *t?"true":"false";if(is_list(v)){std::string out="[";bool first=true;for(auto& x:list(v)){if(!first)out+=',';first=false;out+=json(x);}return out+"]";}throw Error("UI model contains unsupported value");}
#endif
}

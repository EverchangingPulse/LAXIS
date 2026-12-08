#ifdef LAXIS_PORT_AOT
#include "port-files.hpp"
#endif
#include "ide_host.hpp"
#if defined(LAXIS_PORT_AOT) && defined(__aarch64__)
#include "studio-native-tier.hpp"
#endif
#include "bytecode_vm.hpp"
#include "stdlib_bootstrap.hpp"
#include "native-activation.hpp"
#include "native-pair-bindings.hpp"
#include <algorithm>
#include <fstream>
#include <chrono>
#include <cctype>
#include <unordered_set>
namespace lisp {
namespace fs=std::filesystem;
namespace {
const std::string& txt(const Value& v) { auto p=std::get_if<Text>(&v.data); if(!p) throw Error("expected text"); return *p->storage; }
void count(const List& a,size_t n) { if(a.size()!=n) throw Error("incorrect host argument count"); }
std::string json_string(const std::string& s) {
    std::string out="\""; const char* hex="0123456789abcdef";
    for(unsigned char c:s) { if(c=='"'||c=='\\') {out+='\\';out+=char(c);} else if(c<32) {out+="\\u00";out+=hex[c>>4];out+=hex[c&15];} else out+=char(c); } return out+'"';
}
}
IdeHost::IdeHost(const fs::path& root,const std::string& program,Function::Native network,std::function<void(const std::string&)> progress,Function::Native device,bool studio_bytecode):root_(fs::absolute(root)),program_(program),network_(std::move(network)),device_(std::move(device)),progress_(std::move(progress)),studio_bytecode_enabled_(studio_bytecode) {
    fs::create_directories(root_); root_=fs::canonical(root_); ide_=std::make_unique<Runtime>(input_,output_); install(*ide_); install_project(*ide_); if (studio_bytecode_enabled_) studio_bytecode_=capture_studio_bytecode(*ide_);
    execute_source(*ide_,program,false,"ide/studio.lxs");
    if (studio_bytecode_enabled_) prepare_studio_bytecode(*ide_,studio_bytecode_);
#if defined(LAXIS_PORT_AOT) && defined(__aarch64__)
    queue_studio_native();
#endif
}
namespace {
constexpr std::array<const char*, 6> studio_ops{"+", "-", "*", "<", ">", "="};
std::shared_ptr<Function> bound_function(const Environment& env, const std::string& name) {
    auto binding = env.bindings.find(name);
    if (binding == env.bindings.end()) return {};
    auto fn = std::get_if<std::shared_ptr<Function>>(&binding->second.data);
    return fn ? *fn : nullptr;
}
// Admit only bounded pure value trees. The shared IR compiler verifies types.
bool studio_value_tree(const Value& form, const Function& fn, unsigned& deps, unsigned& fuel, unsigned depth) {
    if (!fuel || depth > 16) return false;
    --fuel;
    if (std::holds_alternative<std::int64_t>(form.data) || std::holds_alternative<bool>(form.data)) return true;
    if (const auto* id = std::get_if<Symbol>(&form.data))
        return !id->lexical_context && std::find(fn.params.begin(), fn.params.end(), id->name()) != fn.params.end();
    if (!is_list(form)) return false;
    auto xs = list(form);
    if (xs.size() != 3 && xs.size() != 4) return false;
    const auto* op = std::get_if<Symbol>(&xs[0].data);
    if (!op || op->lexical_context) return false;
    if (xs.size() == 4) {
        if (op->name() != "if") return false;
    } else {
        auto found = std::find(studio_ops.begin(), studio_ops.end(), op->name());
        if (found == studio_ops.end() || std::find(fn.params.begin(), fn.params.end(), op->name()) != fn.params.end()) return false;
        deps |= 1u << (found - studio_ops.begin());
    }
    for (std::size_t i = 1; i < xs.size(); ++i)
        if (!studio_value_tree(xs[i], fn, deps, fuel, depth + 1)) return false;
    return true;
}
}
#if defined(LAXIS_PORT_AOT) && defined(__aarch64__)
namespace {
bool studio_native_leaf(const Function& fn, const std::string& result, const std::vector<std::string>& types) {
    if (result != ":i64" || types != std::vector<std::string>{":i64",":i64"} ||
        fn.body.size()!=1 || !is_list(fn.body[0])) return false;
    auto xs=list(fn.body[0]);
    if (xs.size()!=3 || !std::holds_alternative<Symbol>(xs[0].data) ||
        !std::holds_alternative<Symbol>(xs[1].data) || !std::holds_alternative<Symbol>(xs[2].data)) return false;
    auto op=symbol(xs[0]);
    return (op=="+" || op=="-" || op=="*") && symbol(xs[1])==fn.params[0] && symbol(xs[2])==fn.params[1];
}
}
void IdeHost::queue_studio_native() {
    try {
        std::deque<std::pair<std::string,std::string>> definitions;
        for (const auto& [fn, entry]:studio_bytecode_.entries)
            if (!entry.native_source.empty()) definitions.emplace_back(entry.native_source,entry.native_name);
        std::sort(definitions.begin(),definitions.end());
        if (!studio_native_ && !definitions.empty()) studio_native_=std::make_shared<StudioNativeTier>();
        if (studio_native_) studio_native_->submit(std::move(definitions));
    } catch (const std::exception&) {
        // This optimization must not make a validated revision fail to open.
    }
}
#endif
IdeHost::StudioBytecode IdeHost::capture_studio_bytecode(Runtime& runtime) {
    StudioBytecode cache;
    for (std::size_t i=0; i<studio_ops.size(); ++i)
        cache.primitives[i] = bound_function(*runtime.global_, studio_ops[i]);
    return cache;
}
void IdeHost::prepare_studio_bytecode(Runtime& runtime, StudioBytecode& cache) {
    // Separate from the running IDE and Console. No access to editor state,
    // project files or platform callbacks. Only verified VM instructions escape.
    std::istringstream input;
    std::ostringstream output;
    std::unique_ptr<Runtime> compiler;
    unsigned attempted = 0;
    for (const auto& [name, value] : runtime.global_->bindings) {
        const auto* binding = std::get_if<std::shared_ptr<Function>>(&value.data);
        if (!binding || !*binding || cache.entries.contains(binding->get())) continue;
        const auto& fn = *binding;
        if (fn->native || fn->macro || fn->operative || fn->generic || fn->closure != runtime.global_ ||
            fn->params.size() > 8 || fn->body.size() != 1) continue;
        unsigned deps = 0, fuel = 48;
        if (!studio_value_tree(fn->body.front(), *fn, deps, fuel, 0) || !deps) continue;
        const bool untyped = fn->result_type.empty() &&
            std::all_of(fn->types.begin(), fn->types.end(), [](const auto& type) { return type.empty(); });
        auto result = untyped ? ":i64" : fn->result_type;
        if (result != ":i64" && result != ":bool") continue;
        auto types = untyped ? std::vector<std::string>(fn->params.size(), ":i64") : fn->types;
        if (std::any_of(types.begin(), types.end(), [](const auto& t) { return t != ":i64" && t != ":bool"; })) continue;
        if (++attempted > 64) break;
        try {
            if (!compiler) {
                compiler = std::make_unique<Runtime>(input, output);
                compiler->install_console_bytecode(*compiler->global_);
                for (auto source : {sequence_bootstrap, bytecode_bootstrap}) {
                    Reader reader{source, "<studio-bytecode>"};
                    while (auto form = reader.next()) compiler->eval(*form);
                }
            }
            List parameters;
            for (std::size_t i=0; i<fn->params.size(); ++i)
                parameters.emplace_back(List{Symbol{fn->params[i]}, Symbol{types[i]}});
            Value definition(List{Symbol{"defn"}, Symbol{name}, Value(parameters), Symbol{result}, fn->body.front()});
            auto lowered = compiler->eval(List{Symbol{"bytecode-compile-via-ir"}, List{Symbol{"quote"}, definition}});
            const auto fields = list(lowered);
            if (fields.empty() || !truth(fields[0])) continue;
            auto program = compiler->eval(List{Symbol{"bytecode-vm-compile"}, List{Symbol{"quote"}, lowered}});
            StudioBytecode::Entry entry{fn, std::move(program), deps, std::move(types)
#if defined(LAXIS_PORT_AOT) && defined(__aarch64__)
                , {}, {}
#endif
            };
#if defined(LAXIS_PORT_AOT) && defined(__aarch64__)
            if (studio_native_leaf(*fn,result,entry.argument_types)) {
                entry.native_source=repr(definition);
                entry.native_name=name;
            }
#endif
            cache.entries.emplace(fn.get(), std::move(entry));
        } catch (const std::bad_alloc&) {
            throw;
        } catch (const std::exception&) {
            // Unsupported IR or a linking failure is a cache miss, not an IDE error.
        }
    }
}
std::optional<Value> IdeHost::run_studio_bytecode(const std::shared_ptr<Function>& fn, const List& args) {
    auto found = studio_bytecode_.entries.find(fn.get());
    if (found == studio_bytecode_.entries.end()) return std::nullopt;
    const auto& entry = found->second;
    for (std::size_t i=0; i<args.size(); ++i) {
        if (entry.argument_types[i] == ":i64" && !std::holds_alternative<std::int64_t>(args[i].data)) return std::nullopt;
        if (entry.argument_types[i] == ":bool" && !std::holds_alternative<bool>(args[i].data)) return std::nullopt;
    }
    for (std::size_t i=0; i<studio_ops.size(); ++i) {
        if (!(entry.operators & (1u << i))) continue;
        auto current = bound_function(*ide_->global_, studio_ops[i]);
        if (!current || current != studio_bytecode_.primitives[i] || resolve_replacement(current) != current)
            return std::nullopt;
    }
#if defined(LAXIS_PORT_AOT) && defined(__aarch64__)
    if (studio_native_ && !entry.native_source.empty() &&
        std::all_of(args.begin(),args.end(),[](const auto& arg){
            const auto* number=std::get_if<std::int64_t>(&arg.data);
            return number && *number>=-(std::int64_t{1}<<30) && *number<=(std::int64_t{1}<<30);
        })) {
        if (auto native=studio_native_->run(entry.native_source,args)) { ++studio_native_hits_; return native; }
    }
#endif
    auto result = try_studio_bytecode(entry.program, args);
    if (result) ++studio_bytecode_.hits;
    return result;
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
#ifdef LAXIS_PORT_AOT
    compiled_wiki_payload_.reset();
#endif
    require_live();wiki_request_.reset();if(reset||!user_) {console_candidates_.clear();user_mixed_=mixed;user_=std::make_unique<Runtime>(user_input_,user_output_);console_compiler_=nullptr;if(mixed){console_compiler_=&user_->scope(user_->global_);console_compiler_->bindings=user_->global_->bindings;user_->install_console_bytecode(*console_compiler_);}install_project(*user_,mixed);
        user_->bind_host("g-wiki", native_pair::WikiWindowEntry{[this](Runtime& caller, Environment&, const List& a)->Value {
            if (&caller != user_.get()) throw Error("Wiki requests are console-only");
            count(a,1);
            if (auto text=std::get_if<Text>(&a[0].data)) wiki_request_=std::pair{*text->storage,false};
            else if (auto symbol=std::get_if<Symbol>(&a[0].data)) wiki_request_=std::pair{symbol->name(),true};
            else throw Error("Wiki expects a symbol or a search string");
#ifdef LAXIS_PORT_AOT
            compiled_wiki_payload_.reset();
#endif
            return Unit{};
        }
#ifdef LAXIS_PORT_AOT
        ,[this](Runtime& caller,Environment&,const List& a)->Value {
            if (&caller!=user_.get()) throw Error("Wiki requests are console-only");
            count(a,2);
            if (const auto* text=std::get_if<Text>(&a[0].data)) wiki_request_=std::pair{*text->storage,false};
            else if (const auto* sym=std::get_if<Symbol>(&a[0].data)) wiki_request_=std::pair{sym->name(),true};
            else throw Error("Wiki expects a symbol or a search string");
            compiled_wiki_payload_=repr(a[1]);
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
void IdeHost::install_project(Runtime& runtime,bool mixed){
    if(device_) runtime.set_device_provider([this](Runtime& rt,Environment& env,const List& a){require_live();return device_(rt,env,a);});
    runtime.set_text_reader([this](const std::string& name) {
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
    const auto source_reader=[this](const std::string& name) -> HostLoadSource {
        auto scoped=(staging_?std::string{}:project_)+name;
        auto p=path(scoped);
        if(!fs::is_regular_file(p)&&name.starts_with("src/lib/"))scoped=name;
        return {read(scoped),std::move(scoped)};
    };
    runtime.bind_host("compile-file",[this,native_project_path,source_reader](Runtime& rt,Environment&,const List& a)->Value {
        count(a,1);
        require_pair_compiler_context(rt);
        auto source_path=native_project_path(txt(a[0]));
        auto target=source_path;
        target.replace_extension(".lxc");
        if(fs::is_symlink(target)) throw Error("symlink not permitted");
#ifdef LAXIS_PORT_AOT
        const auto origin=source_path.lexically_relative(root_).generic_string();
        const auto artifact=laxis::aot::compile_file("<entry>",{read(origin),origin},source_reader);
#else
        const auto artifact=compile_pair_file_source(rt,read(source_path.lexically_relative(root_).generic_string()));
#endif
        require_live();
        auto temporary=target;
        temporary+=".tmp";
        if(fs::is_symlink(temporary)) throw Error("symlink not permitted");
        { std::ofstream out(temporary,std::ios::binary|std::ios::trunc);
          if(!out.write(artifact.data(),artifact.size()))throw Error("cannot save native artifact"); }
        fs::rename(temporary,target);
        auto result=fs::path(txt(a[0]));
        result.replace_extension(".lxc");
        return result.generic_string();
    });
    runtime.bind_host("load",HostLoadEntry{[this,native_project_path,source_reader](Runtime& rt,Environment&,const List& a)->Value {
        count(a,1);
        auto name=txt(a[0]);
        const auto ext=fs::path(name).extension();
        if(ext==".lxc") {
            require_pair_compiler_context(rt);
            auto source=fs::path(name);
            source.replace_extension(".lxs");
            auto target=native_project_path(source.generic_string());
            target.replace_extension(".lxc");
            constexpr std::size_t limit=1024*1024;
            if(fs::is_symlink(target)||!fs::is_regular_file(target)||fs::file_size(target)>limit)
                throw Error("missing or oversized native artifact");
            std::ifstream input(target,std::ios::binary);
            if(!input)throw Error("cannot open native artifact");
            std::string bytes(limit+1,'\0');
            input.read(bytes.data(),static_cast<std::streamsize>(bytes.size()));
            if(input.bad()||!input.eof()||static_cast<std::size_t>(input.gcount())>limit)
                throw Error("invalid native artifact size");
            bytes.resize(input.gcount());
#ifdef LAXIS_PORT_AOT
            const auto origin=native_project_path(source.generic_string()).lexically_relative(root_).generic_string();
            return laxis::aot::load_file(rt,"<entry>",{read(origin),origin},source_reader,bytes);
#else
            return load_pair_compiler_artifact(rt,bytes,(staging_?std::string{}:project_)+source.generic_string());
#endif
        }
        if(ext==".lxw" || ext==".lxp" || ext==".lxd") throw Error("data file cannot be loaded as source");
        auto source=source_reader(name);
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
    runtime.bind_host("host-staging?",[this](Runtime&,Environment&,const List& a)->Value{count(a,0);return staging_;});
    runtime.bind_host("host-stage-ide",[this](Runtime&,Environment&,const List& a)->Value{count(a,2);require_live();return stage_program(txt(a[0]),txt(a[1]));});
    runtime.bind_host("host-progress",[this](Runtime&,Environment&,const List& a)->Value{count(a,1);if(progress_)progress_(txt(a[0]));return true;});
    runtime.bind_host("host-path-parts",[](Runtime&,Environment&,const List& a)->Value{count(a,1);List out;for(const auto& part:fs::path(txt(a[0])))out.emplace_back(part.string());return out;});
    runtime.bind_host("host-safe-path?",[this](Runtime&,Environment&,const List& a)->Value{count(a,1);try{path(txt(a[0]));return true;}catch(...){return false;}});
    runtime.bind_host("host-version?",[](Runtime&,Environment&,const List& a)->Value{count(a,1);auto p=std::get_if<Text>(&a[0].data);if(!p)return false;const auto& v=*p->storage;if(v.empty()||v.size()>40)return false;unsigned dots=0,digits=0;for(char c:v){if(c=='.'){if(!digits)return false;++dots;digits=0;}else if(c>='0'&&c<='9')++digits;else return false;}return dots==2&&digits>0;});
    runtime.bind_host("host-content-id",[](Runtime&,Environment&,const List& a)->Value{count(a,1);std::uint64_t h=14695981039346656037ULL;for(const auto& v:list(a[0])){for(unsigned char c:repr(v)){h^=c;h*=1099511628211ULL;}h^=255;h*=1099511628211ULL;}return std::to_string(h);});
    runtime.bind_host("host-artifact-state",[this](Runtime&,Environment&,const List& a)->Value{count(a,1);List state;for(auto kind:{"asm"}){auto dir=artifact_path(kind,txt(a[0]),1).parent_path();std::vector<fs::path> paths;if(fs::is_directory(dir))for(auto& x:fs::directory_iterator(dir))if(x.is_regular_file()&&!x.is_symlink())paths.push_back(x.path());std::sort(paths.begin(),paths.end());for(auto& p:paths){std::ifstream in(p,std::ios::binary);std::uint64_t h=14695981039346656037ULL;char c;while(in.get(c)){h^=static_cast<unsigned char>(c);h*=1099511628211ULL;}state.emplace_back(std::string(kind)+":"+p.filename().string()+":"+std::to_string(h));}}return state;});
    runtime.bind_host("host-project-from-manifest",[](Runtime&,Environment&,const List& a)->Value{
        count(a,1);
        auto path = fs::path(txt(a[0]));
        auto name = path.parent_path().filename().string();
        if (name.empty() || name.size() > 40 ||
            !std::all_of(name.begin(), name.end(), [](unsigned char c){return std::isalnum(c) || c == '_' || c == '-';}) ||
            path != fs::path("projects") / name / (name + ".lxp"))
            throw Error("invalid manifest path");
        return name;
    });
    runtime.bind_host("host-relative",[](Runtime&,Environment&,const List& a)->Value{count(a,2);auto name=txt(a[0]),prefix=txt(a[1]);if(!name.starts_with(prefix))throw Error("path outside project");return name.substr(prefix.size());});
    runtime.bind_host("host-project-name?",[](Runtime&,Environment&,const List& a)->Value{count(a,1);auto n=txt(a[0]);return !n.empty()&&n.size()<=40&&std::all_of(n.begin(),n.end(),[](unsigned char c){return std::isalnum(c)||c=='_'||c=='-';});});
    runtime.bind_host("host-set-project",[this](Runtime&,Environment&,const List& a)->Value{count(a,1);require_live();auto name=txt(a[0]);if(!name.empty()&&(name.size()>40||!std::all_of(name.begin(),name.end(),[](unsigned char c){return std::isalnum(c)||c=='_'||c=='-';})))throw Error("invalid project name");auto prefix=name.empty()?std::string{}:"projects/"+name+"/";if(!name.empty()&&!fs::is_regular_file(path(prefix+name+".lxp")))throw Error("project does not exist");project_=prefix;console_candidates_.clear();user_.reset();console_compiler_=nullptr;debug_.reset();return true;});
    runtime.bind_host("host-clear-assembly",[this](Runtime&,Environment&,const List& a)->Value{count(a,1);return clear_artifact("asm",txt(a[0]));});
    runtime.bind_host("host-write-assembly",[this](Runtime&,Environment&,const List& a)->Value{count(a,3);return write_artifact("asm",txt(a[0]),integer(a[1]),txt(a[2]));});

    runtime.bind_host("host-text?",[](Runtime&,Environment&,const List& a)->Value{count(a,1);return std::holds_alternative<Text>(a[0].data);});
    runtime.bind_host("host-layout-read",[](Runtime&,Environment&,const List& a)->Value{
        count(a,1);try{const auto& source=txt(a[0]);if(source.size()>32768)throw Error("layout exceeds 32 KiB");return List{true,read_one(source)};}catch(const std::exception& e){return List{false,std::string(e.what())};}
    });
    runtime.bind_host("host-forms",[](Runtime&,Environment&,const List& a)->Value{
        count(a,1);try{std::istringstream input(txt(a[0]));Reader reader(input);List forms;while(auto form=reader.next())forms.emplace_back(repr(*form));return List{true,forms};}catch(const std::exception& e){return List{false,std::string(e.what())};}
    });
    runtime.bind_host("host-debug-reset",[this](Runtime&,Environment&,const List& a)->Value{
        count(a,0);require_live();debug_=std::make_unique<Runtime>(debug_input_,debug_output_);install_project(*debug_);return true;
    });
    runtime.bind_host("host-debug-eval",[this](Runtime&,Environment&,const List& a)->Value{
        count(a,1);require_live();if(!debug_)throw Error("No debug session");debug_output_.str("");debug_output_.clear();auto start=std::chrono::steady_clock::now();bool ok=true;std::string value;
        try{value=repr(debug_->eval(read_one(txt(a[0]))));}catch(const std::exception& e){ok=false;value=std::string("Error: ")+e.what();}
        auto us=std::chrono::duration_cast<std::chrono::microseconds>(std::chrono::steady_clock::now()-start).count();return List{ok,debug_output_.str()+value,static_cast<int64_t>(us)};
    });
    runtime.bind_host("host-debug-expand",[this](Runtime&,Environment&,const List& a)->Value{
        count(a,1);require_live();if(!debug_)return List{false,std::string("No debug session")};try{return List{true,repr(debug_->expand(read_one(txt(a[0])),true))};}catch(const std::exception& e){return List{false,std::string(e.what())};}
    });
    runtime.bind_host("host-debug-watch",[this](Runtime&,Environment&,const List& a)->Value{
        count(a,1);require_live();if(!debug_)return List{false,std::string("No debug session")};try{auto form=read_one(txt(a[0]));if(!std::holds_alternative<Symbol>(form.data))throw Error("Watch must be a variable name");return List{true,repr(debug_->eval(form))};}catch(const std::exception& e){return List{false,std::string(e.what())};}
    });
    runtime.bind_host("host-debug-index",[](Runtime&,Environment&,const List& a)->Value{
        count(a,1);try{auto form=read_one(txt(a[0]));auto n=std::get_if<int64_t>(&form.data);return n&&*n>0?Value(*n):Value(false);}catch(const std::exception&){return false;}
    });
    runtime.bind_host("host-ide-source",[this](Runtime&,Environment&,const List& a)->Value{count(a,0);return staging_?pending_source_:program_;});
    runtime.bind_host("host-check-source",[](Runtime&,Environment&,const List& a)->Value{count(a,1);try{std::istringstream input(txt(a[0]));Reader reader(input);bool dispatch=false;std::int64_t n=0;while(auto form=reader.next()){++n;if(is_list(*form)){auto xs=list(*form);if(xs.size()>1&&std::holds_alternative<Symbol>(xs[0].data)&&symbol(xs[0])=="defn"&&std::holds_alternative<Symbol>(xs[1].data)&&symbol(xs[1])=="dispatch")dispatch=true;}}return List{dispatch,dispatch?std::string("Parsed ")+std::to_string(n)+" forms":std::string("Entry must define dispatch(event argument edited)")};}catch(const std::exception& e){return List{false,std::string(e.what())};}});
    runtime.bind_host("host-package-id?",[](Runtime&,Environment&,const List& a)->Value{count(a,1);auto s=txt(a[0]);return s.size()==6&&s[0]>='a'&&s[0]<='z'&&std::all_of(s.begin(),s.end(),[](char c){return (c>='a'&&c<='z')||(c>='0'&&c<='9');})&&s!="studio";});
    runtime.bind_host("host-files",[this](Runtime&,Environment&,const List& a){count(a,0);return files();});
    runtime.bind_host("host-read",[this](Runtime&,Environment&,const List& a)->Value{count(a,1);return read(txt(a[0]));});
    runtime.bind_host("host-write",[this](Runtime&,Environment&,const List& a){count(a,2);return write(txt(a[0]),txt(a[1]));});
    runtime.bind_host("host-take-wiki-request",[this](Runtime&,Environment&,const List& a)->Value {
        count(a,0); auto request=std::move(wiki_request_); wiki_request_.reset();
        if (!request) return Nil{};
        List reply{request->second ? Value(Symbol{request->first}) : Value(request->first),request->second};
#ifdef LAXIS_PORT_AOT
        auto payload=std::move(compiled_wiki_payload_);
        compiled_wiki_payload_.reset();
        if (payload) reply.emplace_back(std::move(*payload));
#endif
        return reply;
    });
    runtime.bind_host("host-run",[this](Runtime&,Environment&,const List& a){count(a,2);return run(txt(a[0]),std::get<bool>(a[1].data));});
    runtime.bind_host("host-run-mixed",[this](Runtime&,Environment&,const List& a)->Value{count(a,1);return run(txt(a[0]),true,true);});
    runtime.bind_host("host-test",[this](Runtime&,Environment&,const List& a)->Value{
        require_live();if(a.size()!=1&&a.size()!=2)throw Error("incorrect host argument count");if(a.size()==2)(void)std::get<bool>(a[1].data);const bool mixed=false;std::istringstream empty;std::ostringstream output;Runtime rt(empty,output);bool ok=true;std::string value;auto start=std::chrono::steady_clock::now();
        try {
            install_project(rt,mixed);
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
    });
    runtime.bind_host("host-symbols",[](Runtime&,Environment&,const List& a)->Value{
        count(a,1);std::istringstream input(txt(a[0]));Reader reader(input);List names;
        try{while(auto form=reader.next()){if(!is_list(*form))continue;auto xs=list(*form);if(xs.size()<2)continue;auto op=std::get_if<Symbol>(&xs[0].data);auto name=std::get_if<Symbol>(&xs[1].data);if(op&&name&&(op->name()=="def"||op->name()=="defn"||op->name()=="defclass"||op->name()=="defgeneric"))names.emplace_back(name->name());}}catch(const Error&){}return names;
    });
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
    runtime.bind_host("host-expand-macros",[](Runtime&,Environment&,const List& a)->Value{count(a,1);try{const auto& source=txt(a[0]);if(source.size()>1024*1024)throw Error("macro source too large");std::string report;for(auto& form:expand_macro_source(source))report+=repr(form)+"\n";return List{true,report};}catch(const std::exception& e){return List{false,std::string(e.what())};}});
    runtime.bind_host("host-meta-inspect",[](Runtime&,Environment&,const List& a)->Value{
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
    });
    runtime.bind_host("host-compile",[](Runtime&,Environment&,const List& a)->Value{count(a,1);try{std::ostringstream out;emit_arm64(read_one(txt(a[0])),out);return List{true,out.str()};}catch(const std::exception& e){return List{false,std::string(e.what())};}});
    runtime.bind_host("text-contains?",native_pair::TextSearchEntry<native_pair::TextSearch::Contains,true>{});
    runtime.bind_host("text-prefix?",native_pair::TextSearchEntry<native_pair::TextSearch::Prefix,true>{});
    runtime.bind_host("text-suffix?",[](Runtime&,Environment&,const List& a)->Value{count(a,2);return txt(a[0]).ends_with(txt(a[1]));});
    runtime.bind_host("text-lines",[](Runtime&,Environment&,const List& a)->Value{count(a,1);List out;std::istringstream in(txt(a[0]));std::string line;while(std::getline(in,line))out.emplace_back(line);return out;});
    runtime.bind_host("file-name",[](Runtime&,Environment&,const List& a)->Value{count(a,1);return fs::path(txt(a[0])).filename().string();});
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
        auto bytecode = studio_bytecode_enabled_ ? capture_studio_bytecode(*candidate) : StudioBytecode{};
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
        if (studio_bytecode_enabled_) prepare_studio_bytecode(*candidate,bytecode);
        pending_bytecode_=std::move(bytecode);
        pending_=std::move(candidate);staging_=false;
        return List{true,transferable};
    } catch(const std::exception& e){staging_=false;pending_bytecode_={};pending_.reset();pending_source_.clear();return List{false,std::string(e.what())};}
}
Value IdeHost::dispatch(const std::string& event,const std::string& argument,const std::string& buffer){
    try {
        auto call=List{Symbol{"dispatch"},Value(event),Value(argument),Value(buffer)};
        auto model=[&] {
            if (studio_bytecode_.entries.empty()) return ide_->eval(call);
            Runtime::StudioBytecodeHook hook=[this](const auto& fn, const auto& args) { return run_studio_bytecode(fn,args); };
            const Runtime::StudioBytecodeScope scope{ide_.get(),hook};
            struct Restore {
                const Runtime::StudioBytecodeScope*& current;
                const Runtime::StudioBytecodeScope* previous;
                ~Restore() { current=previous; }
            } restore{Runtime::studio_bytecode_scope_,Runtime::studio_bytecode_scope_};
            Runtime::studio_bytecode_scope_=&scope;
            return ide_->eval(call);
        }();
        if(pending_){
            json(model);studio_bytecode_=std::move(pending_bytecode_);ide_=std::move(pending_);program_=std::move(pending_source_);
#if defined(LAXIS_PORT_AOT) && defined(__aarch64__)
            queue_studio_native();
#endif
        }
        return model;
    }catch(...){pending_bytecode_={};pending_.reset();pending_source_.clear();throw;}
}
std::string IdeHost::json(const Value& v){if(auto t=std::get_if<Text>(&v.data))return json_string(*t->storage);if(auto t=std::get_if<Symbol>(&v.data))return json_string(t->name());if(auto t=std::get_if<int64_t>(&v.data))return std::to_string(*t);if(auto t=std::get_if<bool>(&v.data))return *t?"true":"false";if(is_list(v)){std::string out="[";bool first=true;for(auto& x:list(v)){if(!first)out+=',';first=false;out+=json(x);}return out+"]";}throw Error("UI model contains unsupported value");}
}

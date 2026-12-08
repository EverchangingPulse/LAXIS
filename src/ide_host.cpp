#ifdef LAXIS_PORT_AOT
#include "port-files.hpp"
#include "studio-template-preview.hpp"
#endif
#include "ide_host.hpp"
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
                if (packaged==startup_companions.end()) return project_source(name);
                // Validate the same workspace path even if the seed does
                // not exist yet. Preserve its live resolver's origin.
                const auto origin=path(name).lexically_relative(root_).generic_string();
                return {packaged->second,origin};
            },*startup_image);
        return;
    }
#endif
    execute_source(*ide_,program_,false,origin);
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
        if (st
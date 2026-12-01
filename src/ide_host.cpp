#include "ide_host.hpp"
#include <algorithm>
#include <fstream>
#include <chrono>
#include <cctype>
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
IdeHost::IdeHost(const fs::path& root,const std::string& program,Function::Native network,std::function<void(const std::string&)> progress,Function::Native device):root_(fs::absolute(root)),program_(program),network_(std::move(network)),device_(std::move(device)),progress_(std::move(progress)) {
    fs::create_directories(root_); root_=fs::canonical(root_); ide_=std::make_unique<Runtime>(input_,output_); install(*ide_); install_project(*ide_); execute_source(*ide_,program,false,"ide/studio.lisp");
}
fs::path IdeHost::path(const std::string& name) const {
    fs::path p(name); if(name.empty()||name.size()>240||p.is_absolute()||p.extension()!=".lisp") throw Error("use a relative .lisp path");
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
Value IdeHost::files() const {std::vector<std::string> names;for(auto it=fs::recursive_directory_iterator(root_),end=fs::recursive_directory_iterator();it!=end;++it){const auto& item=*it;if(item.path().filename()==".git"){if(item.is_directory()&&!item.is_symlink())it.disable_recursion_pending();continue;}if(!item.is_symlink()&&item.is_regular_file()&&item.path().extension()==".lisp")names.push_back(item.path().lexically_relative(root_).generic_string());}std::sort(names.begin(),names.end());List out;for(auto& n:names)out.emplace_back(n);return out;}
fs::path IdeHost::artifact_path(const std::string& kind,const std::string& source,std::int64_t index) const {
    path(source);if(index<1)throw Error("invalid artifact index");
    if(kind!="asm"&&kind!="bytecode")throw Error("invalid artifact kind");
    auto target=path("build-"+kind+"/"+source+"/form-"+std::to_string(index)+".lisp");
    target.replace_extension(kind=="asm"?".s":".nlbc");if(fs::is_symlink(target))throw Error("symlink not permitted");return target;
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
        if(!mixed){result=runtime.eval(*form);continue;}
        Value candidate=*form;
        if(is_list(candidate)) {auto parts=list(candidate);if(parts.size()==5 && std::holds_alternative<Symbol>(parts[0].data) && symbol(parts[0])=="defn" && std::holds_alternative<Symbol>(parts[3].data) && symbol(parts[3]).starts_with(":")) candidate=runtime.expand(candidate,true);}
        if(has_lexical_context(candidate)){result=runtime.eval(*form);continue;}
        auto converted=runtime.eval(List{Symbol{"hybrid-form"},List{Symbol{"quote"},candidate}});
        if (!converted.origin) converted.origin=form->origin;
        result=runtime.eval(converted==candidate?*form:converted);
    }
    return result;
}
std::string IdeHost::mixed_report(Runtime& runtime){return "\nMixed bytecode (compiled definitions, calls): "+repr(runtime.eval(read_one("(bytecode-stats)")));}
Value IdeHost::run(const std::string& source,bool reset,bool mixed) {
    require_live();if(reset||!user_) {user_mixed_=mixed;user_=std::make_unique<Runtime>(user_input_,user_output_);install_project(*user_,mixed); }
    user_output_.str("");user_output_.clear();auto start=std::chrono::steady_clock::now();bool ok=true;std::string result;
    try{result=repr(execute_source(*user_,source,user_mixed_));if(user_mixed_)result+=mixed_report(*user_);}catch(const std::exception& e){ok=false;result=std::string("Error: ")+e.what();}
    auto ms=std::chrono::duration_cast<std::chrono::milliseconds>(std::chrono::steady_clock::now()-start).count();
    return List{ok,user_output_.str()+result,static_cast<int64_t>(ms)};
}
void IdeHost::install_project(Runtime& runtime,bool mixed){
    if(device_) runtime.set_device_provider([this](Runtime& rt,Environment& env,const List& a){require_live();return device_(rt,env,a);});
    runtime.set_text_reader([this](const std::string& name) {
        if (name.starts_with("ide/") || name.starts_with("projects/") || name.starts_with("build-cache/") ||
            name.starts_with("build-asm/") || name.starts_with("build-bytecode/")) throw Error("file outside project source scope");
        if (std::filesystem::path(name).is_absolute()) throw Error("use a relative project path");
        return read((staging_?std::string{}:project_) + name);
    });
    runtime.bind_host("load",[this,mixed](Runtime& rt,Environment&,const List& a)->Value{count(a,1);auto name=txt(a[0]);auto scoped=(staging_?std::string{}:project_)+name;auto p=path(scoped);if(!fs::is_regular_file(p)&&name.starts_with("src/lib/"))scoped=name;return execute_source(rt,read(scoped),mixed,scoped);});
    runtime.bind_host("load-bytecode",[this](Runtime&,Environment&,const List& a)->Value{
        count(a,2);auto source=project_+txt(a[0]);auto target=artifact_path("bytecode",source,integer(a[1]));
        if(!fs::is_regular_file(target)||fs::file_size(target)>1024*1024)throw Error("missing or oversized bytecode artifact");
        if(fs::last_write_time(path(source))>fs::last_write_time(target))throw Error("stale bytecode artifact; rebuild the source file");
        std::ifstream input(target,std::ios::binary);if(!input)throw Error("cannot open bytecode");std::string code{std::istreambuf_iterator<char>(input),{}};return read_one(code);
    });
    if(network_) runtime.bind_host("net-request",[this](Runtime& rt,Environment& env,const List& a){require_live();return network_(rt,env,a);});
    else runtime.bind_host("net-request",[](Runtime&,Environment&,const List&)->Value{throw Error("Network transport unavailable on this host");});
    if(mixed){execute_source(runtime,read("src/lib/sequence.lisp"),false,"src/lib/sequence.lisp");execute_source(runtime,read("src/lib/bytecode.lisp"),false,"src/lib/bytecode.lisp");}
}
void IdeHost::install(Runtime& runtime){
    runtime.bind_host("host-staging?",[this](Runtime&,Environment&,const List& a)->Value{count(a,0);return staging_;});
    runtime.bind_host("host-stage-ide",[this](Runtime&,Environment&,const List& a)->Value{count(a,2);require_live();return stage_program(txt(a[0]),txt(a[1]));});
    runtime.bind_host("host-progress",[this](Runtime&,Environment&,const List& a)->Value{count(a,1);if(progress_)progress_(txt(a[0]));return true;});
    runtime.bind_host("host-path-parts",[](Runtime&,Environment&,const List& a)->Value{count(a,1);List out;for(const auto& part:fs::path(txt(a[0])))out.emplace_back(part.string());return out;});
    runtime.bind_host("host-safe-path?",[this](Runtime&,Environment&,const List& a)->Value{count(a,1);try{path(txt(a[0]));return true;}catch(...){return false;}});
    runtime.bind_host("host-version?",[](Runtime&,Environment&,const List& a)->Value{count(a,1);auto p=std::get_if<Text>(&a[0].data);if(!p)return false;const auto& v=*p->storage;if(v.empty()||v.size()>40)return false;unsigned dots=0,digits=0;for(char c:v){if(c=='.'){if(!digits)return false;++dots;digits=0;}else if(c>='0'&&c<='9')++digits;else return false;}return dots==2&&digits>0;});
    runtime.bind_host("host-content-id",[](Runtime&,Environment&,const List& a)->Value{count(a,1);std::uint64_t h=14695981039346656037ULL;for(const auto& v:list(a[0])){for(unsigned char c:repr(v)){h^=c;h*=1099511628211ULL;}h^=255;h*=1099511628211ULL;}return std::to_string(h);});
    runtime.bind_host("host-artifact-state",[this](Runtime&,Environment&,const List& a)->Value{count(a,1);List state;for(auto kind:{"asm","bytecode"}){auto dir=artifact_path(kind,txt(a[0]),1).parent_path();std::vector<fs::path> paths;if(fs::is_directory(dir))for(auto& x:fs::directory_iterator(dir))if(x.is_regular_file()&&!x.is_symlink())paths.push_back(x.path());std::sort(paths.begin(),paths.end());for(auto& p:paths){std::ifstream in(p,std::ios::binary);std::uint64_t h=14695981039346656037ULL;char c;while(in.get(c)){h^=static_cast<unsigned char>(c);h*=1099511628211ULL;}state.emplace_back(std::string(kind)+":"+p.filename().string()+":"+std::to_string(h));}}return state;});
    runtime.bind_host("host-project-from-manifest",[](Runtime&,Environment&,const List& a)->Value{count(a,1);auto s=txt(a[0]);if(!s.starts_with("projects/")||!s.ends_with("/project.lisp"))throw Error("invalid manifest path");return fs::path(s).parent_path().filename().string();});
    runtime.bind_host("host-relative",[](Runtime&,Environment&,const List& a)->Value{count(a,2);auto name=txt(a[0]),prefix=txt(a[1]);if(!name.starts_with(prefix))throw Error("path outside project");return name.substr(prefix.size());});
    runtime.bind_host("host-project-name?",[](Runtime&,Environment&,const List& a)->Value{count(a,1);auto n=txt(a[0]);return !n.empty()&&n.size()<=40&&std::all_of(n.begin(),n.end(),[](unsigned char c){return std::isalnum(c)||c=='_'||c=='-';});});
    runtime.bind_host("host-set-project",[this](Runtime&,Environment&,const List& a)->Value{count(a,1);require_live();auto name=txt(a[0]);if(!name.empty()&&(name.size()>40||!std::all_of(name.begin(),name.end(),[](unsigned char c){return std::isalnum(c)||c=='_'||c=='-';})))throw Error("invalid project name");auto prefix=name.empty()?std::string{}:"projects/"+name+"/";if(!name.empty()&&!fs::is_regular_file(path(prefix+"project.lisp")))throw Error("project does not exist");project_=prefix;user_.reset();debug_.reset();return true;});
    runtime.bind_host("host-clear-assembly",[this](Runtime&,Environment&,const List& a)->Value{count(a,1);clear_artifact("asm",txt(a[0]));return clear_artifact("bytecode",txt(a[0]));});
    runtime.bind_host("host-write-assembly",[this](Runtime&,Environment&,const List& a)->Value{count(a,3);return write_artifact("asm",txt(a[0]),integer(a[1]),txt(a[2]));});
    runtime.bind_host("host-write-bytecode",[this](Runtime&,Environment&,const List& a)->Value{count(a,3);return write_artifact("bytecode",txt(a[0]),integer(a[1]),repr(a[2]));});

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
    runtime.bind_host("host-run",[this](Runtime&,Environment&,const List& a){count(a,2);return run(txt(a[0]),std::get<bool>(a[1].data));});
    runtime.bind_host("host-run-mixed",[this](Runtime&,Environment&,const List& a)->Value{count(a,1);return run(txt(a[0]),true,true);});
    runtime.bind_host("host-test",[this](Runtime&,Environment&,const List& a)->Value{
        require_live();if(a.size()!=1&&a.size()!=2)throw Error("incorrect host argument count");bool mixed=a.size()==2&&std::get<bool>(a[1].data);std::istringstream empty;std::ostringstream output;Runtime rt(empty,output);bool ok=true;std::string value;auto start=std::chrono::steady_clock::now();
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
            if(mixed)value+=mixed_report(rt);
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
            List forms;for(auto& form:expand_macro_sources(sources,true,true))forms.emplace_back(repr(form));
            return List{true,forms};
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
    runtime.bind_host("text-contains?",[](Runtime&,Environment&,const List& a)->Value{count(a,2);return txt(a[0]).find(txt(a[1]))!=std::string::npos;});
    runtime.bind_host("text-prefix?",[](Runtime&,Environment&,const List& a)->Value{count(a,2);return txt(a[0]).starts_with(txt(a[1]));});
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
        execute_source(*candidate,source,false,"ide/studio.lisp");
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
Value IdeHost::dispatch(const std::string& event,const std::string& argument,const std::string& buffer){
    try {
        auto model=ide_->eval(List{Symbol{"dispatch"},Value(event),Value(argument),Value(buffer)});
        if(pending_){json(model);ide_=std::move(pending_);program_=std::move(pending_source_);}
        return model;
    }catch(...){pending_.reset();pending_source_.clear();throw;}
}
std::string IdeHost::json(const Value& v){if(auto t=std::get_if<Text>(&v.data))return json_string(*t->storage);if(auto t=std::get_if<Symbol>(&v.data))return json_string(t->name());if(auto t=std::get_if<int64_t>(&v.data))return std::to_string(*t);if(auto t=std::get_if<bool>(&v.data))return *t?"true":"false";if(is_list(v)){std::string out="[";bool first=true;for(auto& x:list(v)){if(!first)out+=',';first=false;out+=json(x);}return out+"]";}throw Error("UI model contains unsupported value");}
}

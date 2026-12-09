#pragma once

// A parked interpreter, not a reconstruction of past evaluations. Runtime,
// lexical environment pointers and effects remain on the execution thread;
// clients only receive bounded immutable source/locals snapshots.
#include "editor_binding_index.hpp"
#include "editor_debug_hook.hpp"
#include "native-pair-trace.hpp"
#include <atomic>
#include <condition_variable>
#include <mutex>
#include <thread>

namespace lisp {
namespace editor_debug_detail {
using PositionInt=std::int64_t;
struct Position {
    std::string file;
    PositionInt line=0,column=0;
    bool operator==(const Position&) const=default;
    bool located() const { return line>0&&!file.empty(); }
};
struct Frame {
    std::string name;
    Position position;
    std::vector<std::pair<std::string,std::string>> locals;
};

struct Snapshot {
    std::string status="running",reason;
    Position position;
    std::vector<Frame> frames;
    std::string output,result;
    List tuple() const {
        List rows;
        for(const auto& frame:frames) {
            List locals;
            for(const auto& [name,value]:frame.locals)locals.emplace_back(List{name,value});
            rows.emplace_back(List{frame.name,frame.position.file,frame.position.line,frame.position.column,
                                   std::move(locals)});
        }
        return {status,reason,position.file,position.line,position.column,std::move(rows),output,result};
    }
};

enum class Motion { run, enter, into, over, out, line };
struct Limit {}; // private execution-bound interrupt, not a catchable Lisp error

inline std::string_view text(const Value& value) {
    const auto* string=std::get_if<Text>(&value.data);
    if(!string)throw Error("Invalid debugger project snapshot");
    return *string->storage;
}

struct Source {
    std::string path, bytes;
    std::vector<std::size_t> lines{0};
    std::vector<std::uint32_t> characters{0};
    std::map<PositionInt,PositionInt> executable; // line -> first exact source column
    Source(std::string_view path,std::string_view bytes):path(path),bytes(bytes) {
        characters.reserve(bytes.size()+1);
        for(std::size_t i=0;i<bytes.size();++i) {
            if(bytes[i]=='\n')lines.push_back(i+1);
            characters.push_back(characters.back()+((static_cast<unsigned char>(bytes[i])&0xc0)!=0x80));
        }
    }
    Position origin(const SourceOrigin& origin) const {
        if(origin.line==0||origin.line>lines.size()||origin.column==0)return {};
        const auto start=lines[origin.line-1];
        const auto end=origin.line<lines.size()?lines[origin.line]-1:bytes.size();
        if(origin.column-1>end-start)return {};
        auto column=PositionInt{1}+characters[start+origin.column-1]-characters[start];
        return {path,origin.line,column};
    }
};

class ClosedSource final : public editor_binding_detail::InspectionObserver {
public:
    void unresolved(const editor_binding_detail::Source&,const Value&,const std::string& name,bool) override {
        throw Error("Debugger cannot run an unresolved or external binding: "+name);
    }
    void signature(editor_binding_detail::Binding,std::size_t) override {}
    void assignment(editor_binding_detail::Binding) override {}
    void invocation(const editor_binding_detail::Source&,const Value&,editor_binding_detail::Binding,
                    std::size_t) override {}
};

// Only ask for execution checkpoints at original source forms the stock
// interpreter can evaluate. Parameter/assignment names and quoted data do
// not become sites just because the Reader assigned them source extents.
inline void executable_sites(Source& source,const Value& form) {
    if(form.origin) {
        const auto at=source.origin(*form.origin);
        if(at.located()){
            const auto [it,inserted]=source.executable.emplace(at.line,at.column);
            if(!inserted)it->second=std::min(it->second,at.column);
        }
    }
    if(!std::holds_alternative<Pair>(form.data))return;
    const auto fields=list(form);
    const auto* name=std::get_if<Symbol>(&fields[0].data);
    const std::string_view op=name?std::string_view(name->name()):std::string_view{};
    if(op=="quote")return;
    std::size_t first=0;
    if(op=="def"||op=="set")first=2;
    else if(op=="defn"||op=="fn") {
        first=op=="defn"?3:2;
        if(const auto* type=std::get_if<Symbol>(&fields.at(first).data);
           type&&type->name().starts_with(':'))++first;
    } else if(op=="let"||op=="let-values"){
        for(const auto& item:list(fields.at(1)))executable_sites(source,list(item).at(1));
        first=2;
    } else if(op=="if"||op=="loop"||op=="do")first=1;
    for(;first<fields.size();++first)executable_sites(source,fields[first]);
}

inline std::shared_ptr<const std::vector<Source>> prepare(const List& documents,const Environment& stock) {
    if(documents.empty()||documents.size()>8)throw Error("Debugger expects one to eight source files");
    std::vector<Source> files;
    files.reserve(documents.size());
    std::set<std::string> seen;
    for(const auto& item:documents) {
        const auto row=list(item);
        if(row.size()<2||row.size()>3)throw Error("Invalid debugger source row");
        const auto path=text(row[0]), bytes=text(row[1]);
        if(path.empty()||path.size()>1024||bytes.size()>65536||!seen.emplace(path).second)
            throw Error("Invalid or oversized debugger source");
        if(row.size()==3&&text(row[2])=="test")
            throw Error("Debug Run Project expects executable sources, not configured test files");
        files.emplace_back(path,bytes);
    }
    ClosedSource closed;
    (void)editor_binding_detail::Index(stock,{},0,0,&closed).project(documents);
    for(auto& file:files) {
        Reader reader(std::string_view(file.bytes),file.path);
        while(const auto form=reader.next())executable_sites(file,*form);
    }
    return std::make_shared<const std::vector<Source>>(std::move(files));
}

struct BindingStatus {
    std::string status,path,detail;
    PositionInt requested=0,column=0;
    bool enabled=false;
    List tuple() const {
        return {status,path,requested,column?requested:0,column,enabled,detail};
    }
};

inline BindingStatus bind(const std::vector<Source>& files,std::string_view path,PositionInt line,
                          std::optional<std::string_view> expected={}) {
    const auto file=std::find_if(files.begin(),files.end(),[&](const auto& source){return source.path==path;});
    if(file==files.end()||(expected&&file->bytes!=*expected))
        return {"stale",std::string(path),"The source does not match the pinned debug snapshot.",line,0,false};
    const auto site=file->executable.find(line);
    if(site==file->executable.end())
        return {"unverified",std::string(path),"There is no executable expression starting on this exact line.",line,0,false};
    return {"verified",std::string(path),{},line,site->second,false};
}

inline std::string utf8_cut(std::string_view text,std::size_t limit) {
    if(text.size()<=limit)return std::string(text);
    while(limit>0&&(static_cast<unsigned char>(text[limit])&0xc0)==0x80)--limit;
    return std::string(text.substr(0,limit));
}

inline void summarize(const Value& value,std::string& out,std::size_t& nodes,unsigned depth) {
    constexpr std::size_t output_limit=768;
    if(out.size()>=output_limit)return;
    if(nodes==0||depth>12){out+="…";return;}
    --nodes;
    if(const auto* text=std::get_if<Text>(&value.data)) {
        const auto& bytes=*text->storage;
        const auto prefix=utf8_cut(bytes,192);
        out+=repr(Value(prefix));
        if(prefix.size()!=bytes.size())out+="…";
        return;
    }
    if(const auto* name=std::get_if<Symbol>(&value.data)) {
        out+=utf8_cut(name->name(),128);
        if(name->name().size()>128)out+="…";
        return;
    }
    if(const auto* number=std::get_if<BigInt>(&value.data)) {
        static const Value low=parse_big("-"+std::string(192,'9'));
        static const Value high=parse_big(std::string(192,'9'));
        if(std::get<bool>(numeric_binary('<',value,low).data)||
           std::get<bool>(numeric_binary('>',value,high).data))out+="<bigint: more than 192 digits>";
        else out+=repr_big(*number);
        return;
    }
    if(std::holds_alternative<Pair>(value.data)) {
        out+='(';
        const auto* next=&value;
        bool first=true;
        while(const auto* cell=std::get_if<Pair>(&next->data)) {
            if(!first)out+=' ';
            first=false;
            if(nodes==0||out.size()>=output_limit){out+="…)";return;}
            summarize((*cell)->head,out,nodes,depth+1);
            next=&(*cell)->tail;
        }
        if(!std::holds_alternative<Nil>(next->data)) {
            out+=" . ";
            summarize(*next,out,nodes,depth+1);
        }
        out+=')';
        return;
    }
    out+=repr(value);
}

inline std::string summary(const Value& value) {
    std::string text;
    auto nodes=std::size_t{96};
    summarize(value,text,nodes,0);
    if(text.size()>768)text=utf8_cut(text,765)+"…";
    return text;
}

class BoundedOutput : public std::streambuf {
    static constexpr std::size_t limit=32*1024;
    std::string text_;
    bool truncated_=false;
protected:
    std::streamsize xsputn(const char* bytes,std::streamsize count) override {
        if(count<=0)return count;
        const auto available=limit-text_.size();
        const auto wanted=static_cast<std::size_t>(count);
        if(wanted>available) {
            if(!truncated_)text_+=utf8_cut(std::string_view(bytes,wanted),available);
            truncated_=true;
        } else if(!truncated_)text_.append(bytes,wanted);
        return count;
    }
    int_type overflow(int_type value) override {
        if(!traits_type::eq_int_type(value,traits_type::eof())) {
            const char ch=traits_type::to_char_type(value);
            xsputn(&ch,1);
        }
        return traits_type::not_eof(value);
    }
public:
    std::string snapshot() const {
        return truncated_?text_+"\n[debug output truncated]\n":text_;
    }
};
} // namespace editor_debug_detail

class EditorDebugger final {
    using Position=editor_debug_detail::Position;
    using Snapshot=editor_debug_detail::Snapshot;
    using Frame=editor_debug_detail::Frame;
    using Motion=editor_debug_detail::Motion;
    using Source=editor_debug_detail::Source;
    using BoundedOutput=editor_debug_detail::BoundedOutput;
    using Site=std::pair<std::string,std::int64_t>;
    using Sites=std::set<Site>;
    static constexpr std::size_t eval_limit=250000;
    mutable std::mutex mutex_;
    std::condition_variable wake_;
    std::atomic<bool> stop_{false};
    Snapshot state_;
    std::optional<Motion> command_;
    std::shared_ptr<const std::vector<Source>> breakpoint_sources_;
    std::atomic<bool> has_breakpoints_{false};
    Sites breakpoints_;
    std::map<Site,editor_debug_detail::BindingStatus> breakpoint_report_;
    std::thread thread_;

    class Execution final : public editor_debug_hook::Observer {
        struct Eval {
            const void* key;
            const Environment* env=nullptr;
            Position position;
            std::string function;
            std::uint64_t activation=0;
        };
        struct Anchor {
            std::size_t scope=0, function_scope=0;
            std::uint64_t activation=0;
            Position position;
        };

        EditorDebugger& owner_;
        const Environment& global_;
        const std::set<std::string>& stock_;
        const std::vector<Source>& files_;
        const BoundedOutput& output_;
        std::vector<Eval> active_;
        Motion move_;
        Anchor anchor_;
        std::optional<std::pair<Position,std::uint64_t>> encountered_;
        std::uint64_t next_activation_=0;
        std::size_t fuel_=eval_limit;
        Position last_;

        Position source_position(const std::shared_ptr<const SourceOrigin>& origin) const {
            if(!origin||origin->previous||origin->definition||!origin->transformer.empty())return {};
            for(const auto& file:files_)if(file.path==origin->source)return file.origin(*origin);
            return {};
        }

        bool matches(const void* scope) const noexcept {
            return !active_.empty()&&active_.back().key==scope;
        }

        std::size_t function_scope(std::size_t scope) const {
            for(auto i=scope+1;i>0;--i)if(active_[i-1].activation)return i-1;
            return 0;
        }

        void interrupt() const {
            if(owner_.stop_.load(std::memory_order_relaxed))throw editor_debug_hook::Interrupted{};
        }

        std::vector<std::pair<std::string,std::string>> locals(const Environment* env) const {
            std::map<std::string,const Value*> visible;
            std::size_t frames=0;
            for(auto* frame=env;frame&&frames++<64;frame=frame->parent) {
                if(frame==&global_) {
                    if(env==&global_)for(const auto& [name,value]:frame->bindings)
                        if(!stock_.contains(name))visible.emplace(name,&value);
                    break;
                }
                for(const auto& [name,value]:frame->bindings)visible.emplace(name,&value);
            }
            std::vector<std::pair<std::string,std::string>> result;
            for(const auto& [name,value]:visible) {
                if(result.size()==64){result.emplace_back("…","[more locals]");break;}
                result.emplace_back(name,editor_debug_detail::summary(*value));
            }
            return result;
        }

        std::vector<Frame> frames(std::size_t through) const {
            std::vector<Frame> result;
            auto current=through;
            while(result.size()<32) {
                const auto fn=function_scope(current);
                const auto& lexical=active_[current];
                const auto& activation=active_[fn];
                auto pos=lexical.position.located()?lexical.position:activation.position;
                result.push_back({activation.function.empty()?"<top-level>":activation.function,
                                  std::move(pos),locals(lexical.env?lexical.env:activation.env)});
                if(fn==0)break;
                current=fn-1;
            }
            return result;
        }

        void pause(std::size_t scope, const Position& position,std::string reason) {
            if(!position.located())return;
            auto visible=frames(scope);
            const auto fn=function_scope(scope);
            anchor_={scope,fn,active_[fn].activation,position};
            std::unique_lock lock(owner_.mutex_);
            interrupt();
            owner_.state_={"paused",std::move(reason),position,std::move(visible),output_.snapshot(),{}};
            owner_.wake_.wait(lock,[&]{return owner_.stop_.load(std::memory_order_relaxed)||owner_.command_.has_value();});
            interrupt();
            move_=*owner_.command_;
            owner_.command_.reset();
        }

        void checkpoint(std::size_t scope,const Position& at,bool expression,bool entering) {
            if(!at.located())return;
            last_=at;
            const auto frame=function_scope(scope);
            const auto activation=active_[frame].activation;
            const auto key=std::make_pair(at,activation);
            const auto first_encounter=!encountered_||*encountered_!=key;
            encountered_=key;
            const bool another_line=at.file!=anchor_.position.file||at.line!=anchor_.position.line;
            if(first_encounter&&(move_!=Motion::line||another_line)&&owner_.breakpoint_enabled(at)) {
                pause(scope,at,"breakpoint");
                return;
            }
            if(move_==Motion::line) {
                // Step Line is source-level Step Over: nested expressions
                // in the same function can reach a new line; a called or
                // tail-replacement frame cannot stop it on its own.
                if(another_line&&(frame<anchor_.function_scope||activation==anchor_.activation))
                    pause(scope,at,"step");
                return;
            }
            if(!expression&&!entering)return;
            switch(move_) {
            case Motion::enter: pause(scope,at,"entry");break;
            case Motion::into:
                if(entering||at!=anchor_.position||scope!=anchor_.scope)
                    pause(scope,at,"step");
                break;
            case Motion::over:
                if(scope<=anchor_.scope&&
                   (frame<anchor_.function_scope||
                    (activation==anchor_.activation&&(at!=anchor_.position||scope!=anchor_.scope))))
                    pause(scope,at,"step");
                break;
            case Motion::out:
                // A tail call replaces, rather than nests, the frame. Do
                // not pause until execution is actually back in its caller.
                if(frame<anchor_.function_scope)pause(scope,at,"step");
                break;
            case Motion::run:case Motion::line:break;
            }
        }

    public:
        Execution(EditorDebugger& owner,Runtime& runtime,const Environment& global,
                  const std::set<std::string>& stock,const std::vector<Source>& files,
                  const BoundedOutput& output,bool entry)
            :Observer(runtime),owner_(owner),global_(global),stock_(stock),files_(files),output_(output),
             move_(entry?Motion::enter:Motion::run) {active_.reserve(256);}
        const Position& last_position() const {return last_;}

        void push(const void* scope) override {
            interrupt();
            active_.push_back({scope});
        }
        void pop(const void* scope) noexcept override {
            if(matches(scope))active_.pop_back();
        }
        void before(const void* scope,const Value& form,const Environment& env) override {
            interrupt();
            if(fuel_==0)throw editor_debug_detail::Limit{};
            --fuel_;
            if(!matches(scope))return;
            auto& current=active_.back();
            current.env=&env;
            if(const auto* cell=std::get_if<Pair>(&form.data);
               cell&&std::holds_alternative<std::shared_ptr<Function>>((*cell)->head.data))
                return; // Runtime::invoke's synthetic call copies the caller's origin.
            const auto at=source_position(form.origin);
            if(!at.located())return;
            current.position=at;
            checkpoint(active_.size()-1,at,std::holds_alternative<Pair>(form.data)||active_.size()==1,false);
        }
        void enter(const void* scope,const Function& function,const Value& call,
                   const Environment& env) override {
            if(!matches(scope))return;
            auto& current=active_.back();
            current.env=&env;
            current.activation=++next_activation_;
            current.function=function.debug_name.empty()?"<lambda>":function.debug_name;
            auto at=source_position(function.body.front().origin);
            if(!at.located())at=source_position(function.definition_origin);
            if(!at.located())at=source_position(call.origin);
            if(at.located())current.position=at;
            checkpoint(active_.size()-1,current.position,true,true);
        }
        void returned(const void* scope) override {
            if(!matches(scope)||active_.size()<2||!active_.back().activation)return;
            // eval_loop already destroyed its owned lexical scopes. Never
            // dereference the returning slot; the caller is still parked.
            const auto parent=active_.size()-2;
            if((move_==Motion::out&&parent<anchor_.function_scope)||
               (move_==Motion::over&&parent+1<=anchor_.scope)||move_==Motion::into) {
                for(auto i=parent+1;i>0;--i)if(active_[i-1].position.located()) {
                    pause(i-1,active_[i-1].position,"return");
                    break;
                }
            }
        }
    };

    // exact expected source bytes can be sent by the host to reject stale
    // buffer/disk state after the run pins its own immutable snapshots.
    List modify_breakpoint(std::string_view path,std::int64_t line,std::optional<bool> requested,
                           std::optional<std::string_view> expected) {
        using editor_debug_detail::BindingStatus;
        std::lock_guard lock(mutex_);
        if(!breakpoint_sources_)return BindingStatus{"unavailable",std::string(path),
            "No authenticated debugger source snapshot is ready.",line,0,false}.tuple();
        auto state=editor_debug_detail::bind(*breakpoint_sources_,path,line,expected);
        if(state.status!="verified")return state.tuple();
        const auto site=Site{std::string(path),line};
        const auto enabled=requested.value_or(!breakpoints_.contains(site));
        if(enabled&&!breakpoints_.contains(site)&&breakpoints_.size()>=256)
            return BindingStatus{"unavailable",std::string(path),"At most 256 breakpoints may be enabled.",
                line,0,false}.tuple();
        state.enabled=enabled;
        if(enabled)breakpoints_.insert(site);
        else breakpoints_.erase(site);
        if(breakpoint_report_.size()>=512&&!breakpoint_report_.contains(site)){
            const auto old=std::find_if(breakpoint_report_.begin(),breakpoint_report_.end(),
                [](const auto& item){return !item.second.enabled;});
            if(old!=breakpoint_report_.end())breakpoint_report_.erase(old);
        }
        breakpoint_report_.insert_or_assign(site,state);
        has_breakpoints_.store(!breakpoints_.empty(),std::memory_order_release);
        return state.tuple();
    }

    bool breakpoint_enabled(const Position& position) const {
        if(!has_breakpoints_.load(std::memory_order_acquire))return false;
        std::lock_guard lock(mutex_);
        const auto site=Site{position.file,position.line};
        if(!breakpoints_.contains(site))return false;
        const auto setting=breakpoint_report_.find(site);
        return setting!=breakpoint_report_.end()&&setting->second.column==position.column;
    }

    static Motion motion(std::string_view command) {
        if(command=="continue")return Motion::run;
        if(command=="step-into")return Motion::into;
        if(command=="step-over")return Motion::over;
        if(command=="step-out")return Motion::out;
        if(command=="step-line")return Motion::line;
        throw Error("Unknown debugger command");
    }

    void terminal(std::string status,std::string message,Position last,const BoundedOutput& output) {
        std::lock_guard lock(mutex_);
        state_={std::move(status),{},std::move(last),{},output.snapshot(),std::move(message)};
    }

    void execute(const List& sources,const List& points,bool break_on_entry) {
        using namespace editor_debug_detail;
        BoundedOutput output;
        Position last;
        try {
            if(points.size()>256)throw Error("Too many breakpoints");
            std::istringstream input;
            std::ostream transcript(&output);
            Runtime runtime(input,transcript);
            auto& env=NativePairTraceAccess::top_level(runtime);
            const auto files=prepare(sources,env);
            Sites active_points;
            std::map<Site,BindingStatus> reported;
            for(const auto& item:points) {
                const auto row=list(item);
                if(row.size()!=2&&row.size()!=3)throw Error("Invalid source breakpoint record");
                const auto path=text(row[0]);
                const auto line=integer(row[1]);
                auto state=editor_debug_detail::bind(*files,path,line,
                    row.size()==3?std::optional{text(row[2])}:std::nullopt);
                const auto key=Site{std::string(path),line};
                state.enabled=state.status=="verified";
                if(state.enabled)active_points.insert(key);
                else active_points.erase(key);
                reported.insert_or_assign(key,std::move(state));
            }
            {
                std::lock_guard lock(mutex_);
                breakpoint_sources_=files;
                breakpoints_=std::move(active_points);
                breakpoint_report_=std::move(reported);
                has_breakpoints_.store(!breakpoints_.empty(),std::memory_order_release);
            }
            std::set<std::string> stock;
            for(const auto& [name,_]:env.bindings)stock.insert(name);

            // Match normal print's return value while bounding debugger output
            // before formatting an arbitrarily large nested value.
            runtime.bind_host("print",[&](Runtime&,Environment&,const List& args)->Value {
                if(args.size()!=1)throw Error("print expects one value");
                transcript<<summary(args.front())<<'\n';
                return args.front();
            });
            Execution executing(*this,runtime,env,stock,*files,output,break_on_entry);
            editor_debug_hook::Install instrumentation(executing);
            try {
                Value result;
                for(const auto& file:*files) {
                    Reader reader(std::string_view(file.bytes),file.path);
                    while(const auto form=reader.next())result=runtime.eval(*form);
                }
                terminal("completed",summary(result),executing.last_position(),output);
            } catch(...) {
                last=executing.last_position();
                throw;
            }
        } catch(const editor_debug_hook::Interrupted&) {
            terminal("stopped",{},std::move(last),output);
        } catch(const Limit&) {
            terminal("failed","Debugger evaluation limit reached",std::move(last),output);
        } catch(const std::exception& failure) {
            if(stop_.load(std::memory_order_relaxed))terminal("stopped",{},std::move(last),output);
            else terminal("failed",utf8_cut(failure.what(),8192),std::move(last),output);
        } catch(...) {
            terminal("failed","Unexpected debugger execution failure",std::move(last),output);
        }
    }
public:
    EditorDebugger(List sources,List breakpoints,bool break_on_entry)
        :thread_([this,sources=std::move(sources),breakpoints=std::move(breakpoints),break_on_entry]{
            execute(sources,breakpoints,break_on_entry);
        }){}
    ~EditorDebugger() {
        {
            std::lock_guard lock(mutex_);
            stop_.store(true,std::memory_order_relaxed);
        }
        wake_.notify_all();
        if(thread_.joinable())thread_.join();
    }
    EditorDebugger(const EditorDebugger&)=delete;
    EditorDebugger& operator=(const EditorDebugger&)=delete;

    // Idle eligibility check against the project snapshot passed by the
    // authenticated host. It never starts or evaluates user source.
    static List verify_breakpoint(const List& sources,std::string_view path,std::int64_t line) {
        std::istringstream input;
        std::ostringstream output;
        Runtime runtime(input,output);
        try {
            const auto files=editor_debug_detail::prepare(sources,NativePairTraceAccess::top_level(runtime));
            return editor_debug_detail::bind(*files,path,line).tuple();
        } catch(const Error& failure) {
            return editor_debug_detail::BindingStatus{"unverified",std::string(path),
                editor_debug_detail::utf8_cut(failure.what(),8192),line,0,false}.tuple();
        }
    }

    List set_breakpoint(std::string_view path,std::int64_t line,bool enabled,
                        std::optional<std::string_view> expected={}) {
        return modify_breakpoint(path,line,enabled,expected);
    }

    List toggle_breakpoint(std::string_view path,std::int64_t line,
                           std::optional<std::string_view> expected={}) {
        return modify_breakpoint(path,line,std::nullopt,expected);
    }

    List breakpoint_statuses() const {
        std::lock_guard lock(mutex_);
        List rows;
        rows.reserve(breakpoint_report_.size());
        for(const auto& [_,status]:breakpoint_report_)rows.emplace_back(status.tuple());
        return rows;
    }

    List snapshot() const {
        std::lock_guard lock(mutex_);
        return state_.tuple();
    }

    List resume(std::string_view command) {
        std::lock_guard lock(mutex_);
        if(command=="stop") {
            stop_.store(true,std::memory_order_relaxed);
            if(state_.status=="paused"){
                state_.status="running";
                state_.reason.clear();
                state_.frames.clear();
            }
            wake_.notify_all();
            return state_.tuple();
        }
        const auto step=motion(command);
        if(state_.status!="paused"||stop_.load(std::memory_order_relaxed))
            throw Error("Debugger is not paused");
        command_=step;
        state_.status="running";
        state_.reason.clear();
        state_.frames.clear();
        wake_.notify_all();
        return state_.tuple();
    }
};
} // namespace lisp

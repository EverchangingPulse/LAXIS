#pragma once

// Runtime for the APK template only. Android owns the durable state file and
// commits it only after this pure source/state -> next-state/model call succeeds.
// No IdeHost, loaders, editor state, Java reflection, device or network hooks.
#include "editor_binding_index.hpp"
#include "native-pair-trace.hpp"
#include "unicode.hpp"
#ifdef LAXIS_PORT_AOT
#include "port-files.hpp"
#endif
#include <sstream>

namespace lisp::standalone_app {
inline constexpr std::size_t source_limit=256*1024,state_limit=64*1024,
    event_limit=64,argument_limit=4096,node_limit=512,node_depth_limit=16,
    model_limit=256*1024,response_limit=512*1024,text_limit=4096;
inline constexpr std::size_t evaluation_limit=100000;

inline std::string_view text(const Value& value,const char* why) {
    const auto* string=std::get_if<Text>(&value.data);
    if(!string)throw Error(why);
    return *string->storage;
}

inline bool valid_event(std::string_view event,bool allow_init) {
    if(event.empty()||event.size()>event_limit||event.front()<'a'||event.front()>'z'||
       (!allow_init&&event=="init"))return false;
    return std::all_of(event.begin(),event.end(),[](char c) {
        return (c>='a'&&c<='z')||(c>='0'&&c<='9')||c=='-';
    });
}

inline void append(std::string& out,std::string_view bytes,std::size_t limit,const char* why) {
    if(bytes.size()>limit-out.size())throw Error(why);
    out+=bytes;
}

inline void json_string(std::string& out,std::string_view text,std::size_t limit,const char* why) {
    static constexpr char hex[]="0123456789abcdef";
    append(out,"\"",limit,why);
    for(const unsigned char c:text) {
        if(c=='"'||c=='\\') {
            const char quoted[]{'\\',static_cast<char>(c)};
            append(out,{quoted,2},limit,why);
        } else if(c<32) {
            const char escaped[]{'\\','u','0','0',hex[c>>4],hex[c&15]};
            append(out,{escaped,6},limit,why);
        } else {
            const auto one=static_cast<char>(c);
            append(out,{&one,1},limit,why);
        }
    }
    append(out,"\"",limit,why);
}

inline const Pair* pair(const Value& value) {
    const auto* cell=std::get_if<Pair>(&value.data);
    return cell&&*cell?cell:nullptr;
}

inline std::vector<const Value*> fields(const Value& value,std::size_t max,const char* why) {
    std::vector<const Value*> result;
    result.reserve(max);
    const Value* tail=&value;
    while(const auto* cell=pair(*tail)) {
        if(result.size()>=max)throw Error(why);
        result.push_back(&(*cell)->head);
        tail=&(*cell)->tail;
    }
    if(!std::holds_alternative<Nil>(tail->data))throw Error(why);
    return result;
}

inline void state_text(std::string& out,std::string_view value) {
    constexpr auto why="Standalone state exceeds its 64 KiB limit";
    if(value.size()>state_limit)throw Error(why);
    if(!unicode::valid(value)||value.find('\0')!=std::string_view::npos)
        throw Error("Standalone state text must be valid UTF-8 without NUL");
    append(out,"\"",state_limit,why);
    for(const char c:value) {
        switch(c) {
        case '\\': append(out,"\\\\",state_limit,why);break;
        case '"': append(out,"\\\"",state_limit,why);break;
        case '\n': append(out,"\\n",state_limit,why);break;
        case '\r': append(out,"\\r",state_limit,why);break;
        case '\t': append(out,"\\t",state_limit,why);break;
        case '\b': append(out,"\\b",state_limit,why);break;
        case '\f': append(out,"\\f",state_limit,why);break;
        default: append(out,{&c,1},state_limit,why);
        }
    }
    append(out,"\"",state_limit,why);
}

inline void write_state(const Value& value,std::string& out,std::size_t& count,unsigned depth) {
    constexpr auto why="Standalone state exceeds its 64 KiB limit";
    if(++count>4096||depth>32)throw Error("Standalone state is too complex");
    if(const auto* integer=std::get_if<std::int64_t>(&value.data))
        append(out,std::to_string(*integer),state_limit,why);
    else if(const auto* flag=std::get_if<bool>(&value.data))append(out,*flag?"true":"false",state_limit,why);
    else if(const auto* string=std::get_if<Text>(&value.data))state_text(out,*string->storage);
    else {
        const auto* tail=&value;
        append(out,"(",state_limit,why);
        bool first=true;
        while(const auto* cell=pair(*tail)) {
            if(!first)append(out," ",state_limit,why);
            first=false;
            write_state((*cell)->head,out,count,depth+1);
            tail=&(*cell)->tail;
        }
        if(!std::holds_alternative<Nil>(tail->data))
            throw Error("Standalone state must be integers, booleans, text, or proper lists of data");
        append(out,")",state_limit,why);
    }
}

inline std::string encode_state(const Value& value) {
    std::string state;
    std::size_t count=0;
    write_state(value,state,count,0);
    return state;
}

inline Value read_state(std::string_view bytes) {
    if(bytes.empty())return Nil{};
    if(bytes.size()>state_limit||!unicode::valid(bytes)||bytes.find('\0')!=std::string_view::npos)
        throw Error("Stored standalone state is invalid or too large");
    Reader reader(bytes,"<stored app state>");
    const auto value=reader.next();
    if(!value||reader.next()||encode_state(*value)!=bytes)
        throw Error("Stored standalone state has an invalid data encoding");
    return *value;
}

inline std::string_view model_text(const Value& value,std::size_t limit=text_limit) {
    const auto string=text(value,"Standalone label, caption, event and argument must be text");
    if(string.size()>limit||!unicode::valid(string)||string.find('\0')!=std::string_view::npos)
        throw Error("Standalone UI text is invalid or too large");
    return string;
}

inline void write_node(const Value& value,std::string& out,std::size_t& count,unsigned depth) {
    constexpr auto why="Standalone UI model exceeds its size limit";
    if(++count>node_limit||depth>=node_depth_limit)throw Error("Standalone UI model is too complex");
    const auto node=fields(value,4,"Standalone UI node is not a valid node list");
    if(node.empty())throw Error("Standalone UI node cannot be empty");
    const auto type=text(*node[0],"Standalone UI node type must be text");
    if(type=="column"&&node.size()==2) {
        append(out,"[\"column\",[",model_limit,why);
        const auto* children=node[1];
        bool first=true;
        while(const auto* cell=pair(*children)) {
            if(!first)append(out,",",model_limit,why);
            first=false;
            write_node((*cell)->head,out,count,depth+1);
            children=&(*cell)->tail;
        }
        if(!std::holds_alternative<Nil>(children->data))throw Error("Standalone column children must be a proper list");
        append(out,"]]",model_limit,why);
    } else if(type=="label"&&node.size()==2) {
        append(out,"[\"label\",",model_limit,why);
        json_string(out,model_text(*node[1]),model_limit,why);
        append(out,"]",model_limit,why);
    } else if(type=="button"&&node.size()==4) {
        const auto caption=model_text(*node[1]);
        if(std::none_of(caption.begin(),caption.end(),[](unsigned char c){return c>0x20;}))
            throw Error("Standalone button caption must contain visible text");
        const auto event=model_text(*node[2],event_limit);
        if(!valid_event(event,false))throw Error("Standalone button event must be a lowercase key other than init");
        append(out,"[\"button\",",model_limit,why);
        json_string(out,caption,model_limit,why);
        append(out,",",model_limit,why);
        json_string(out,event,model_limit,why);
        append(out,",",model_limit,why);
        json_string(out,model_text(*node[3],argument_limit),model_limit,why);
        append(out,"]",model_limit,why);
    } else throw Error("Standalone UI accepts only column, label, and button with the documented fields");
}

inline std::string error_json(std::string_view error) {
    constexpr std::size_t message_limit=4096;
    if(!unicode::valid(error))error="The standalone runtime returned an invalid diagnostic";
    if(error.size()>message_limit) {
        auto end=message_limit;
        while(end&&((static_cast<unsigned char>(error[end])&0xc0)==0x80))--end;
        error=error.substr(0,end);
    }
    std::string response="[false,";
    json_string(response,error,message_limit*6+64,"Oversized standalone diagnostic");
    response+=']';
    return response;
}

struct Result {
    std::string node,state;
    std::string json() const {
        std::string response="[true,"+node+",";
        json_string(response,state,response_limit,"Oversized standalone response");
        append(response,"]",response_limit,"Oversized standalone response");
        return response;
    }
};

inline void validate_event(std::string_view event,std::string_view argument) {
    if(!valid_event(event,true)||argument.size()>argument_limit||!unicode::valid(argument)||
       argument.find('\0')!=std::string_view::npos)
        throw Error("Invalid standalone app event or argument");
    if(event=="init"&&!argument.empty())throw Error("Standalone init does not take an argument");
}

inline Result render_result(const Value& answer) {
    const auto failure="Standalone dispatch must return (list next-state node), not a Studio editor model";
    const auto result=fields(answer,2,failure);
    if(result.size()!=2)throw Error(failure);
    std::size_t nodes=0;
    Result rendered;
    write_node(*result[1],rendered.node,nodes,0);
    rendered.state=encode_state(*result[0]);
    return rendered;
}

inline void reduce_environment(Environment& global) {
    // All callable values originate in this pure stock set or the checked
    // app source. No native loader/compiler, file writes/reads, device API,
    // shell, control over worker pools, arbitrary eval, or meta-object API.
    static const std::set<std::string,std::less<>> allowed{
        "%","*","+","-","/","<","=",">","append","apply","at","bit-and","bit-not",
        "bit-or","bit-xor","boolean?","car","cdr","cons","cons?","eq?","filter","first","float?",
        "funcall","integer?","length","list","list?","map","not","null?","number?","rest","reverse",
        "sqrt","string?","symbol?","text+","text-length","unit?","values","with-at"
    };
    for(auto at=global.bindings.begin();at!=global.bindings.end();)
        if(allowed.contains(at->first))++at;else at=global.bindings.erase(at);
}

struct ClosedCode final:editor_binding_detail::InspectionObserver {
    void unresolved(const editor_binding_detail::Source&,const Value&,const std::string& name,bool) override {
        throw Error("Standalone source cannot access "+name);
    }
    void signature(editor_binding_detail::Binding,std::size_t) override {}
    void assignment(editor_binding_detail::Binding) override {}
    void invocation(const editor_binding_detail::Source&,const Value&,editor_binding_detail::Binding,
                    std::size_t) override {}
};

inline const std::string& word(const Value& value) {
    const auto* symbol=std::get_if<Symbol>(&value.data);
    if(!symbol||symbol->lexical_context)throw Error("Standalone source requires plain names");
    return symbol->name();
}

class Program {
    std::string bytes_;
    List forms_;

public:
    explicit Program(std::string_view source) {
        if(source.empty()||source.size()>source_limit||source.find('\0')!=std::string_view::npos)
            throw Error("Standalone app source is missing or exceeds 256 KiB");
        const auto syntax=EditorRefactorSyntax(source);
        bool dispatch=false;
        List chunks;
        std::string chunk;
        auto flush=[&] {
            if(chunk.empty())return;
            chunks.emplace_back(List{"app-section-"+std::to_string(chunks.size()+1)+".lxs",std::move(chunk)});
            chunk.clear();
        };
        for(const auto& form:syntax.forms()) {
            if(!is_list(form))throw Error("Standalone source must contain top-level def or defn declarations");
            const auto parts=list(form);
            if(parts.size()<3)throw Error("Standalone source must contain top-level def or defn declarations");
            const auto& kind=word(parts[0]);
            if(kind!="def"&&kind!="defn")throw Error("Standalone source must contain top-level def or defn declarations");
            const auto& name=word(parts[1]);
            if(name=="dispatch") {
                if(dispatch||kind!="defn"||parts.size()<4||!is_list(parts[2]))
                    throw Error("Provide one standalone (defn dispatch (event argument state) ...) function");
                const auto params=fields(parts[2],3,"Standalone dispatch needs exactly three plain parameters");
                if(params.size()!=3)throw Error("Standalone dispatch needs exactly three plain parameters");
                for(const auto* param:params)(void)word(*param);
                dispatch=true;
            }
            const auto original=syntax.text(syntax.span(form));
            if(original.size()>64*1024)throw Error("A standalone definition exceeds 64 KiB");
            if(!chunk.empty()&&original.size()+chunk.size()+1>64*1024)flush();
            if(!chunk.empty())chunk+='\n';
            chunk+=original;
        }
        flush();
        if(!dispatch)throw Error("Missing standalone dispatch function (event argument state)");
        std::istringstream input;
        std::ostringstream output;
        Runtime runtime(input,output);
        auto& root=NativePairTraceAccess::top_level(runtime);
        reduce_environment(root);
        ClosedCode observer;
        (void)editor_binding_detail::Index(root,{},0,0,&observer).project(chunks);
        bytes_=source;
        forms_=syntax.forms();
    }

    bool matches(std::string_view source) const { return bytes_==source; }
    const List& declarations() const { return forms_; }

    Result render(std::string_view event,std::string_view argument,std::string_view previous) const {
        validate_event(event,argument);
        const auto state=read_state(previous);
        std::istringstream input;
        std::ostringstream output;
        Runtime runtime(input,output);
        auto& environment=NativePairTraceAccess::top_level(runtime);
        reduce_environment(environment);
        runtime.begin_validation(evaluation_limit);
        for(const auto& form:forms_)runtime.eval(form);
        const auto target=environment.get("dispatch");
        const auto* fn=std::get_if<std::shared_ptr<Function>>(&target.data);
        if(!fn||!*fn||(*fn)->params.size()!=3||(*fn)->native||(*fn)->macro||(*fn)->body.empty())
            throw Error("Standalone dispatch is no longer the required interpreted function");
        const auto answer=runtime.invoke(target,List{std::string(event),std::string(argument),state},environment);
        auto rendered=render_result(answer);
        runtime.end_validation();
        return rendered;
    }
};
#ifdef LAXIS_PORT_AOT
inline constexpr std::string_view native_seal_tag="LAXAPP-SOURCE-1\n";
inline constexpr auto native_source_name="assets/app.lxs";
inline constexpr auto native_image_limit=laxis::aot::saved_image_size_limit;

inline bool raw_laxaot(std::string_view image) {
    return image.starts_with("LAXAOT1\n")||image.starts_with("LAXAOT2\n");
}

// The standard compiler independently authenticates exact generated words
// against the app's LAXIS forms. The signed APK also pins the ENTIRE asset,
// including trailing comments that are deliberately irrelevant to LAXAOT.
// Pin by exact bytes instead of adding a crypto dependency or changing LAXAOT.
inline std::string seal_native(std::string_view source,std::string_view image) {
    if(source.empty()||source.size()>source_limit||image.size()>native_image_limit||
       !raw_laxaot(image)||image.size()+source.size()+4+native_seal_tag.size()>native_image_limit)
        throw Error("Missing or oversized standalone native source/image");
    std::string sealed(image);
    sealed+=source;
    for(unsigned shift=0;shift<32;shift+=8)sealed.push_back(static_cast<char>((source.size()>>shift)&0xff));
    sealed+=native_seal_tag;
    return sealed;
}

inline std::string_view checked_laxaot(std::string_view source,std::string_view sealed) {
    if(source.empty()||source.size()>source_limit||sealed.size()>native_image_limit||
       sealed.size()<native_seal_tag.size()+12||!raw_laxaot(sealed)||!sealed.ends_with(native_seal_tag))
        throw Error("Missing, oversized, or unsealed standalone native image");
    const auto field=sealed.size()-native_seal_tag.size()-4;
    std::uint32_t count=0;
    for(unsigned i=0;i<4;++i)
        count|=std::uint32_t(static_cast<unsigned char>(sealed[field+i]))<<(i*8);
    if(count!=source.size()||count>field||sealed.substr(field-count,count)!=source)
        throw Error("Standalone native image does not match the exact bundled app.lxs bytes");
    return sealed.substr(0,field-count);
}

struct NativeDecl {
    std::string name;
    std::size_t arity=0,cost=0,depth=0;
};

class NativePolicy {
    using Names=std::set<std::string,std::less<>>;
    // These are direct verified stock primitives only. No function values,
    // interpreted callbacks, recursion, loops or dynamic/special host calls.
    static inline const Names leaf{
        "%","*","+","-","/","<","=",">","append","at","bit-and","bit-not","bit-or","bit-xor",
        "boolean?","car","cdr","cons","cons?","eq?","first","float?","integer?","length",
        "list","list?","not","null?","number?","rest","reverse","sqrt","string?","symbol?",
        "text+","text-length","unit?","values","with-at"
    };
    std::map<std::string,NativeDecl,std::less<>> earlier_;

    static void charge(std::size_t& total,std::size_t count) {
        if(count>evaluation_limit-total)throw Error("Standalone Native Release exceeds its static work bound");
        total+=count;
    }

    static bool scalar_type(const Value& value) {
        const auto* name=std::get_if<Symbol>(&value.data);
        return name&&(name->name()==":i64"||name->name()==":f64"||name->name()==":bool");
    }

    void body(const List& forms,std::size_t first,const Names& locals,
              std::size_t& cost,std::size_t& call_depth,unsigned syntax_depth) const {
        for(;first<forms.size();++first)expression(forms[first],locals,cost,call_depth,syntax_depth+1);
    }

    void expression(const Value& form,const Names& locals,std::size_t& cost,
                    std::size_t& call_depth,unsigned syntax_depth) const {
        if(syntax_depth>96)throw Error("Standalone Native Release syntax depth limit");
        charge(cost,1);
        if(const auto* name=std::get_if<Symbol>(&form.data)) {
            if(!locals.contains(name->name()))
                throw Error("Standalone Native Release requires lexical data rather than function values");
            return;
        }
        if(!std::holds_alternative<Pair>(form.data)) {
            if(std::holds_alternative<BigInt>(form.data))
                throw Error("Standalone Native Release needs scalar literals without big integers");
            return;
        }
        const auto fields=list(form);
        const auto* callable=std::get_if<Symbol>(&fields.at(0).data);
        if(!callable||callable->lexical_context)
            throw Error("Standalone Native Release requires named direct function calls");
        const auto& op=callable->name();
        if(op=="quote") {
            (void)encode_state(fields.at(1)); // bounded inert literal, not a second language route
            return;
        }
        if(op=="do"||op=="if") {
            body(fields,1,locals,cost,call_depth,syntax_depth);
            return;
        }
        if(op=="let"||op=="let-values") {
            auto nested=locals;
            for(const auto& item:list(fields.at(1))) {
                const auto binding=list(item);
                expression(binding.at(1),locals,cost,call_depth,syntax_depth+1);
                if(op=="let-values")
                    for(const auto& name:list(binding.at(0)))nested.insert(word(name));
                else nested.insert(word(binding.at(0)));
            }
            body(fields,2,nested,cost,call_depth,syntax_depth);
            return;
        }
        if(locals.contains(op))
            throw Error("Standalone Native Release cannot invoke a local function value");
        if(const auto target=earlier_.find(op);target!=earlier_.end()) {
            if(fields.size()-1!=target->second.arity)
                throw Error("Standalone Native Release has an incorrect call arity: "+op);
            charge(cost,target->second.cost);
            call_depth=std::max(call_depth,target->second.depth+1);
            if(call_depth>32)throw Error("Standalone Native Release call graph is too deep");
        } else if(!leaf.contains(op)) {
            throw Error("Standalone Native Release needs bounded direct calls to earlier functions: "+op);
        }
        body(fields,1,locals,cost,call_depth,syntax_depth);
    }

public:
    std::vector<NativeDecl> check(const Program& app) {
        std::vector<NativeDecl> declarations;
        for(const auto& declaration:app.declarations()) {
            const auto form=list(declaration);
            if(word(form.at(0))!="defn")
                throw Error("Standalone Native Release currently requires top-level defn declarations only");
            const auto& name=word(form.at(1));
            const auto parameters=list(form.at(2));
            Names locals;
            for(const auto& value:parameters) {
                if(std::holds_alternative<Symbol>(value.data))locals.insert(word(value));
                else {
                    const auto typed=list(value);
                    if(typed.size()!=2||!scalar_type(typed[1]))
                        throw Error("Standalone Native Release parameter has an unsupported type");
                    locals.insert(word(typed[0]));
                }
            }
            const auto first=scalar_type(form.at(3))?4:3;
            auto checked=NativeDecl{name,parameters.size(),0,1};
            body(form,first,locals,checked.cost,checked.depth,0);
            earlier_.emplace(name,checked);
            declarations.push_back(std::move(checked));
        }
        return declarations;
    }
};

inline HostLoadSource no_native_dependencies(const std::string&) {
    throw Error("Standalone Native Release cannot load additional sources");
}

class NativeProgram {
    Program authority_;
    std::string image_;
    std::istringstream input_;
    std::ostringstream output_;
    Runtime runtime_{input_,output_};
    std::vector<NativeDecl> declarations_;
    std::shared_ptr<Function> dispatch_;

    static std::string owned_checked_image(std::string_view source,std::string_view image) {
        (void)checked_laxaot(source,image);
        return std::string(image);
    }

    std::shared_ptr<Function> checked(const NativeDecl& declaration,Environment& root) {
        const auto target=root.get(declaration.name);
        const auto* function=std::get_if<std::shared_ptr<Function>>(&target.data);
        if(!function||!*function||(*function)->debug_name!=declaration.name||
           (*function)->params.size()!=declaration.arity||!is_verified_pair_callable(**function,root))
            throw Error("Standalone app declaration is not verified native code: "+declaration.name);
        return *function;
    }

public:
    NativeProgram(std::string_view source,std::string_view sealed)
        :authority_(source),image_(owned_checked_image(source,sealed)),declarations_(NativePolicy().check(authority_)) {
        const auto native_code=checked_laxaot(source,image_);
        auto& root=NativePairTraceAccess::top_level(runtime_);
        reduce_environment(root);
        (void)laxis::aot::load_file(runtime_,"<entry>",{std::string(source),native_source_name},
                                   no_native_dependencies,native_code);
        for(const auto& declaration:declarations_) {
            auto function=checked(declaration,root);
            if(declaration.name=="dispatch")dispatch_=std::move(function);
        }
        if(!dispatch_||dispatch_->params.size()!=3)
            throw Error("Standalone dispatch did not activate as a verified native function");
    }

    bool matches(std::string_view source,std::string_view image) const {
        return authority_.matches(source)&&image_==image;
    }
    Result render(std::string_view event,std::string_view argument,std::string_view previous) {
        validate_event(event,argument);
        const auto state=read_state(previous);
        auto& root=NativePairTraceAccess::top_level(runtime_);
        for(const auto& declaration:declarations_)(void)checked(declaration,root);
        if(root.get("dispatch")!=Value(dispatch_))
            throw Error("Standalone native dispatch changed after activation");
        // No Runtime::eval, Runtime::invoke, or fallback on this route.
        const Value call(List{Symbol{"dispatch"}});
        const auto answer=NativePairTraceAccess::invoke_native_multicall(runtime_,root,{&call,1},
            *dispatch_,List{std::string(event),std::string(argument),state});
        return render_result(answer);
    }
};
#endif
} // namespace lisp::standalone_app


namespace lisp {
// Export preflight and the installed APK use the exact same interpreter,
// persisted-state grammar, model validation and initial event path.
inline standalone_app::Result standalone_app_render(std::string_view source,std::string_view event,
                                                      std::string_view argument,std::string_view previous) {
    auto result=standalone_app::Program(source).render(event,argument,previous);
    // Verify complete transport size as well as model and state limits.
    (void)result.json();
    return result;
}
} // namespace lisp


#ifdef LAXIS_PORT_AOT
namespace lisp {
inline std::string standalone_app_seal_native(std::string_view source,std::string_view raw_image) {
    return standalone_app::seal_native(source,raw_image);
}
inline standalone_app::Result standalone_app_render_native(std::string_view source,std::string_view image,
        std::string_view event,std::string_view argument,std::string_view previous) {
    auto result=standalone_app::NativeProgram(source,image).render(event,argument,previous);
    (void)result.json();
    return result;
}
inline std::string standalone_app_compile_native(std::string_view source) {
    const auto authority=standalone_app::Program(source);
    (void)standalone_app::NativePolicy().check(authority);
    const auto raw=laxis::aot::compile_file("<entry>",{std::string(source),standalone_app::native_source_name},
        standalone_app::no_native_dependencies);
    auto sealed=standalone_app_seal_native(source,raw);
    (void)standalone_app_render_native(source,sealed,"init","","");
    return sealed;
}
} // namespace lisp
#endif

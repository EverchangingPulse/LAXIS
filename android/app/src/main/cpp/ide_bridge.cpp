#include <jni.h>
#include "ide_host.hpp"
#include "editor_delimiters.hpp"
#include "library_image.hpp"
#include "mobile_window.hpp"
#ifdef LAXIS_PORT_AOT
#include "native-pair-bindings.hpp"
#include "native-pair-trace.hpp"
#include "port-files.hpp"
#include "editor_refactor_service.hpp"
#include "editor_binding_index.hpp"
#include "editor_change_signature.hpp"
#include "editor_inline.hpp"
#include "editor_macro_preview.hpp"
#include "editor_safe_delete.hpp"
#include "editor_inspections.hpp"
#include "editor_call_hierarchy.hpp"
#include "editor_structural_search.hpp"
#include "editor_implementations.hpp"
#include "editor_structural_edit.hpp"
#include "editor_test_explorer.hpp"
#include "editor_live_diagnostics.hpp"
#include "editor_inline_completion.hpp"
#include "editor_voice_code.hpp"
#include "editor_debugger.hpp"
#include "standalone_app.hpp"
#include "editor_refactor_syntax.hpp"
#endif
#include <memory>
#include <fstream>
#include <sstream>
#include <array>
#include <charconv>
namespace {
thread_local std::unique_ptr<lisp::IdeHost> host;
thread_local JNIEnv* current_env=nullptr;
thread_local jclass current_class=nullptr;
struct JniScope { JniScope(JNIEnv* e,jclass c){current_env=e;current_class=c;} ~JniScope(){current_env=nullptr;current_class=nullptr;} };
std::string bytes(JNIEnv* env,jbyteArray arr){if(!arr)return {};auto n=env->GetArrayLength(arr);std::string s(n,'\0');if(n)env->GetByteArrayRegion(arr,0,n,reinterpret_cast<jbyte*>(s.data()));return s;}
jbyteArray result(JNIEnv* env,const std::string& s){auto a=env->NewByteArray(static_cast<jsize>(s.size()));if(a&&!s.empty())env->SetByteArrayRegion(a,0,s.size(),reinterpret_cast<const jbyte*>(s.data()));return a;}
const std::string& as_text(const lisp::Value& v){auto p=std::get_if<lisp::Text>(&v.data);if(!p)throw lisp::Error("network requires text");return *p->storage;}
lisp::Value network(lisp::Runtime&,lisp::Environment&,const lisp::List& a){
    if(a.size()!=4)throw lisp::Error("net-request requires method, url, headers, body");
    if(!current_env||!current_class)throw lisp::Error("network only available on the IDE owner thread");
    std::vector<std::string> args{as_text(a[0]),as_text(a[1]),as_text(a[3])};
    for(auto& h:lisp::list(a[2])){auto pair=lisp::list(h);if(pair.size()!=2)throw lisp::Error("invalid HTTP header");args.push_back(as_text(pair[0]));args.push_back(as_text(pair[1]));}
    auto* e=current_env;auto method=e->GetStaticMethodID(current_class,"networkRequest","([[B)[[B");if(!method){e->ExceptionClear();throw lisp::Error("network adapter unavailable");}
    auto cls=e->FindClass("[B");if(!cls)throw lisp::Error("byte array class unavailable");auto array=e->NewObjectArray(static_cast<jsize>(args.size()),cls,nullptr);e->DeleteLocalRef(cls);
    for(size_t i=0;i<args.size();++i){auto b=result(e,args[i]);e->SetObjectArrayElement(array,i,b);e->DeleteLocalRef(b);}
    auto reply=static_cast<jobjectArray>(e->CallStaticObjectMethod(current_class,method,array));e->DeleteLocalRef(array);
    if(e->ExceptionCheck()){e->ExceptionClear();throw lisp::Error("HTTP request failed (connection, TLS, timeout or validation)");}
    if(!reply||e->GetArrayLength(reply)!=2)throw lisp::Error("invalid network reply");
    auto status=static_cast<jbyteArray>(e->GetObjectArrayElement(reply,0));auto body=static_cast<jbyteArray>(e->GetObjectArrayElement(reply,1));auto code=bytes(e,status);auto content=bytes(e,body);e->DeleteLocalRef(status);e->DeleteLocalRef(body);e->DeleteLocalRef(reply);
    std::int64_t n=0;auto [end,ec]=std::from_chars(code.data(),code.data()+code.size(),n);if(ec!=std::errc{}||end!=code.data()+code.size())throw lisp::Error("invalid HTTP status");return lisp::List{n,content};
}
lisp::Value device(lisp::Runtime&,lisp::Environment&,const lisp::List& a){
    if(!current_env||!current_class)throw lisp::Error("device bridge only available on the IDE owner thread");
    auto* e=current_env;
    auto method=e->GetStaticMethodID(current_class,"deviceRequest","([B)[B");
    if(!method){e->ExceptionClear();throw lisp::Error("device adapter unavailable");}
    auto request=result(e,lisp::IdeHost::json(lisp::Value(a)));
    if(!request)throw lisp::Error("device request allocation failed");
    auto response=static_cast<jbyteArray>(e->CallStaticObjectMethod(current_class,method,request));
    e->DeleteLocalRef(request);
    if(e->ExceptionCheck()){e->ExceptionClear();throw lisp::Error("Android device request failed");}
    if(!response)throw lisp::Error("missing device response");
    auto raw=bytes(e,response);e->DeleteLocalRef(response);
    auto values=lisp::list(lisp::read_one(raw));
    if(values.size()!=2||!std::holds_alternative<bool>(values[0].data))throw lisp::Error("invalid device response");
    if(!std::get<bool>(values[0].data))throw lisp::Error(as_text(values[1]));
    if(as_text(a[0])=="preview-input"){
        if(!std::holds_alternative<bool>(values[1].data)||!std::get<bool>(values[1].data))throw lisp::Error("preview input permission denied");
        if(a.size()<2)throw lisp::Error("preview-input requires event type");
        const auto& kind=as_text(a[1]);auto w=lisp::mobile_window();if(!w)throw lisp::Error("no active Lisp graphics preview");
        if(kind=="key-down"||kind=="key-up"){
            if(a.size()!=3)throw lisp::Error("key event requires text");w->key(kind=="key-down",as_text(a[2]));
        }else{
            if(a.size()!=4)throw lisp::Error("pointer event requires x and y");auto x=lisp::integer(a[2]),y=lisp::integer(a[3]);
            if(x<0||y<0||x>=w->canvas().width||y>=w->canvas().height)throw lisp::Error("pointer outside graphics preview");
            if(kind=="pointer-move")w->touch(2,int(x),int(y));else if(kind=="pointer-down")w->touch(0,int(x),int(y));else if(kind=="pointer-up")w->touch(1,int(x),int(y));else if(kind=="click"){w->touch(0,int(x),int(y));w->touch(1,int(x),int(y));}else throw lisp::Error("unknown preview input event");
        }
        return true;
    }
    return values[1];
}

}
extern "C" JNIEXPORT jboolean JNICALL Java_org_nativelisp_studio_StudioActivity_requiresNativeStartup(JNIEnv*,jclass) {
#ifdef LAXIS_PORT_AOT
    return JNI_TRUE;
#else
    return JNI_FALSE;
#endif
}

extern "C" JNIEXPORT jbyteArray JNICALL Java_org_nativelisp_studio_StudioActivity_nativeStartCompiled(
        JNIEnv* e,jclass type,jbyteArray root,jbyteArray source,jbyteArray image,
        jobjectArray names,jobjectArray companions,jbyteArray argument,jbyteArray buffer) {
    JniScope scope(e,type);
#ifdef LAXIS_PORT_AOT
    try {
        constexpr jsize limit=1024*1024;
        if(!image||!names||!companions||e->GetArrayLength(image)<=0||e->GetArrayLength(image)>static_cast<jsize>(laxis::aot::saved_image_size_limit))
            throw lisp::Error("missing or oversized Studio native startup image");
        const auto count=e->GetArrayLength(names);
        if(count>128||count!=e->GetArrayLength(companions))
            throw lisp::Error("invalid Studio startup companions");
        lisp::IdeHost::StartupCompanions catalog;
        std::size_t remaining=limit;
        for(jsize i=0;i<count;++i) {
            auto key=static_cast<jbyteArray>(e->GetObjectArrayElement(names,i));
            auto data=static_cast<jbyteArray>(e->GetObjectArrayElement(companions,i));
            if(!key||!data||e->GetArrayLength(key)>240||
               static_cast<std::size_t>(e->GetArrayLength(data))>remaining)
                throw lisp::Error("invalid Studio startup companion");
            auto name=bytes(e,key);
            auto text=bytes(e,data);
            e->DeleteLocalRef(key);
            e->DeleteLocalRef(data);
            remaining-=text.size();
            if(!catalog.emplace(std::move(name),std::move(text)).second)
                throw lisp::Error("duplicate Studio startup companion");
        }
        const auto startup=bytes(e,image);
        auto candidate=std::make_unique<lisp::IdeHost>(bytes(e,root),bytes(e,source),network,
            std::function<void(const std::string&)>{},device,std::string_view(startup),catalog);
        auto model=candidate->dispatch("init",bytes(e,argument),bytes(e,buffer));
        host=std::move(candidate);
        return result(e,lisp::IdeHost::json(lisp::List{true,model}));
    } catch (const std::exception& ex) {
        return result(e,lisp::IdeHost::json(lisp::List{false,std::string(ex.what())}));
    }
#else
    (void)root;(void)source;(void)image;(void)names;(void)companions;(void)argument;(void)buffer;
    return result(e,lisp::IdeHost::json(lisp::List{false,std::string("native Studio startup requires the LAXIS compiler")}));
#endif
}

extern "C" JNIEXPORT jbyteArray JNICALL Java_org_nativelisp_studio_StudioActivity_nativeRequest(JNIEnv* e,jclass activity,jbyteArray root,jbyteArray program,jbyteArray event,jbyteArray argument,jbyteArray buffer){
    JniScope scope(e,activity);
    try{auto op=bytes(e,event);if(op=="init") {
#ifdef LAXIS_PORT_AOT
        throw lisp::Error("native Studio startup requires the packaged image");
#else
        host=std::make_unique<lisp::IdeHost>(bytes(e,root),bytes(e,program),network,std::function<void(const std::string&)>{},device);
#endif
    }if(!host)throw lisp::Error("IDE is not initialized");auto model=host->dispatch(op,bytes(e,argument),bytes(e,buffer));return result(e,lisp::IdeHost::json(lisp::List{true,model}));}
    catch(const std::exception& ex){return result(e,lisp::IdeHost::json(lisp::List{false,std::string(ex.what())}));}
}

extern "C" JNIEXPORT jbyteArray JNICALL Java_org_nativelisp_studio_LispServices_nativeInvoke(JNIEnv* e,jclass,jbyteArray source,jbyteArray image,jbyteArray arguments,jobject callback){
    try {
        std::istringstream input;
        std::ostringstream output;
        lisp::Runtime runtime(input,output);
        auto cls=e->GetObjectClass(callback);
        auto method=e->GetMethodID(cls,"call","([B)[B");
        e->DeleteLocalRef(cls);
        if(!method)return nullptr;
        auto gateway=[&](lisp::Runtime&,lisp::Environment&,const lisp::List& a)->lisp::Value{
            auto request=result(e,lisp::IdeHost::json(lisp::Value(a)));
            auto response=static_cast<jbyteArray>(e->CallObjectMethod(callback,method,request));
            e->DeleteLocalRef(request);
            if(e->ExceptionCheck())throw lisp::Error("Platform service failed");
            if(!response)throw lisp::Error("Missing platform service result");
            auto value=bytes(e,response);e->DeleteLocalRef(response);
            return lisp::read_one(value);
        };
#ifdef LAXIS_PORT_AOT
        runtime.bind_host("platform-call",lisp::native_pair::CheckedHostPrimitive{"platform-call",gateway});
        const auto no_deps=[](const std::string&) -> lisp::HostLoadSource {
            throw lisp::Error("Native assistant service has an unpackaged dependency");
        };
        (void)laxis::aot::load_file(runtime,"<entry>",{bytes(e,source),"assistant.lxs"},no_deps,bytes(e,image));
#else
        runtime.bind_host("platform-call",gateway);
        lisp::execute_library(runtime,bytes(e,source),bytes(e,image));
#endif
        auto args=lisp::list(lisp::read_one(bytes(e,arguments)));
        if(args.empty())throw lisp::Error("Missing service function");
        auto name=as_text(args[0]);
        lisp::List call{lisp::Symbol{name},lisp::Symbol{"platform-call"}};
        for(size_t i=1;i<args.size();++i)call.emplace_back(lisp::List{lisp::Symbol{"quote"},args[i]});
#ifdef LAXIS_PORT_AOT
        auto& root=lisp::NativePairTraceAccess::top_level(runtime);
        const auto target=root.get(name);
        const auto* function=std::get_if<std::shared_ptr<lisp::Function>>(&target.data);
        if(!function||!*function||!lisp::is_verified_pair_callable(**function,root))
            throw lisp::Error("Assistant service requires an authenticated native function: "+name);
        lisp::List inputs{root.get("platform-call")};
        inputs.insert(inputs.end(),args.begin()+1,args.end());
        const lisp::Value site(call);
        auto value=lisp::NativePairTraceAccess::invoke_native_multicall(runtime,root,{&site,1},**function,inputs);
#else
        auto value=runtime.eval(lisp::Value(call));
#endif
        return result(e,lisp::IdeHost::json(lisp::List{true,value}));
    } catch(const std::exception& ex){if(e->ExceptionCheck())return nullptr;return result(e,lisp::IdeHost::json(lisp::List{false,std::string(ex.what())}));}
}

namespace {
lisp::Value editor_platform(lisp::Runtime&,lisp::Environment&,const lisp::List& args) {
    if(args.size()!=3||as_text(args[0])!="editor-delimiter-context")
        throw lisp::Error("Unknown editor analysis operation");
    return lisp::editor_delimiter_context(as_text(args[1]),lisp::integer(args[2]));
}
struct EditorService {
    std::istringstream input;
    std::ostringstream output;
    lisp::Runtime runtime{input,output};
    EditorService(){
#ifdef LAXIS_PORT_AOT
        runtime.bind_host("platform-call",lisp::native_pair::CheckedHostPrimitive{"platform-call",editor_platform});
#else
        runtime.bind_host("platform-call",editor_platform);
#endif
    }
};
thread_local std::unique_ptr<EditorService> editor_service;

lisp::Value editor_analysis(lisp::Runtime& runtime, lisp::List inputs) {
    constexpr std::string_view name="editor-intelligence";
    lisp::List call{lisp::Symbol{std::string(name)},lisp::Symbol{"platform-call"}};
    for (const auto& value:inputs)
        call.emplace_back(lisp::List{lisp::Symbol{"quote"},value});
    const lisp::Value site(call);
#ifdef LAXIS_PORT_AOT
    auto& root=lisp::NativePairTraceAccess::top_level(runtime);
    const auto target=root.get(std::string(name));
    const auto* function=std::get_if<std::shared_ptr<lisp::Function>>(&target.data);
    if (!function||!*function||!lisp::is_verified_pair_callable(**function,root))
        throw lisp::Error("Editor analysis requires authenticated native code");
    inputs.insert(inputs.begin(),root.get("platform-call"));
    return lisp::NativePairTraceAccess::invoke_native_multicall(runtime,root,{&site,1},**function,inputs);
#else
    return runtime.eval(site);
#endif
}
}

extern "C" JNIEXPORT jbyteArray JNICALL Java_org_nativelisp_studio_EditorAnalysis_nativeEditorAnalyze(
        JNIEnv* e,jclass,jbyteArray source,jbyteArray image,jbyteArray text,jint caret,jbyteArray indent) {
    try {
        constexpr jsize limit=4*1024*1024; // UTF-8 bytes for at most 1 Mi UTF-16 code units.
        if (!text||e->GetArrayLength(text)>limit||!indent||e->GetArrayLength(indent)>4||caret< -1||caret>limit)
            throw lisp::Error("Invalid editor snapshot");
        const auto unit=bytes(e,indent);
        if (unit!="  "&&unit!="    "&&unit!="\t")throw lisp::Error("Invalid indentation setting");
        if (!editor_service) {
            if (!source||e->GetArrayLength(source)>64*1024)
                throw lisp::Error("Missing or oversized editor service source");
            auto candidate=std::make_unique<EditorService>();
#ifdef LAXIS_PORT_AOT
            if (!image||e->GetArrayLength(image)<=0||
                static_cast<std::size_t>(e->GetArrayLength(image))>laxis::aot::saved_image_size_limit)
                throw lisp::Error("Missing or oversized native editor service image");
            const auto no_deps=[](const std::string&) -> lisp::HostLoadSource {
                throw lisp::Error("Unpackaged editor service dependency");
            };
            (void)laxis::aot::load_file(candidate->runtime,"<entry>",
                {bytes(e,source),"editor-delimiters.lxs"},no_deps,bytes(e,image));
#else
            lisp::execute_library(candidate->runtime,bytes(e,source),{});
#endif
            const auto first=editor_analysis(candidate->runtime,{bytes(e,text),std::int64_t(caret),unit});
            const auto json=lisp::IdeHost::json(lisp::List{true,first});
            editor_service=std::move(candidate);
            return result(e,json);
        }
        const auto value=editor_analysis(editor_service->runtime,{bytes(e,text),std::int64_t(caret),unit});
        return result(e,lisp::IdeHost::json(lisp::List{true,value}));
    } catch (const std::exception& ex) {
        return result(e,lisp::IdeHost::json(lisp::List{false,std::string(ex.what())}));
    }
}

#ifdef LAXIS_PORT_AOT
namespace {
constexpr const char* refactor_unit_names[]{
    "editor-refactor-native.lxs","editor-refactor-method-native.lxs","editor-refactor-class-native.lxs",
    "editor-refactor-move-native.lxs","editor-symbol-native.lxs"};
thread_local std::array<std::unique_ptr<lisp::EditorRefactorService>,5> refactor_services;
}
#endif

extern "C" JNIEXPORT jbyteArray JNICALL Java_org_nativelisp_studio_EditorRefactorRun_nativeLease(
        JNIEnv* e,jclass,jbyteArray path,jint kind) {
    try {
#ifdef LAXIS_PORT_AOT
        if(!host||!path||e->GetArrayLength(path)>2048||kind<0||kind>14)
            throw lisp::Error("Invalid editor refactor path");
        const auto active=bytes(e,path);
        auto scope=kind>=4?host->editor_symbol_scope(active):
                   kind==3?host->editor_move_scope(active):host->editor_refactor_scope(active);
        return result(e,lisp::IdeHost::json(lisp::List{true,std::move(scope)}));
#else
        (void)path;(void)kind;
        throw lisp::Error("Extract Function requires native Studio");
#endif
    } catch (const std::exception& ex) {
        return result(e,lisp::IdeHost::json(lisp::List{false,std::string(ex.what())}));
    }
}

extern "C" JNIEXPORT jbyteArray JNICALL Java_org_nativelisp_studio_EditorRefactorRun_nativePreview(
        JNIEnv* e,jclass,jbyteArray program,jbyteArray image,jbyteArray path,jbyteArray source,
        jint start,jint end,jint kind,jbyteArray name,jbyteArray additional_name) {
    try {
#ifdef LAXIS_PORT_AOT
        if(!host||!path||e->GetArrayLength(path)>2048||!source||e->GetArrayLength(source)>64*1024||
           start<0||end<=start||kind<0||kind>14||!name||e->GetArrayLength(name)>4096||
           !additional_name||e->GetArrayLength(additional_name)>64)
            throw lisp::Error("Invalid editor refactor selection or source");
        const auto active=bytes(e,path), snapshot=bytes(e,source), requested=bytes(e,name);
        const auto begin=static_cast<std::size_t>(start), through=static_cast<std::size_t>(end);
        if(through>snapshot.size())throw lisp::Error("The selection is outside the source snapshot");
        const auto lease=kind>=4?host->editor_symbol_scope(active):
                         kind==3?host->editor_move_scope(active):host->editor_refactor_scope(active);

        // Allocate planner runtimes once per route, only on the Studio worker.
        const auto checked_service=[&](std::size_t slot) -> lisp::EditorRefactorService& {
            auto& service=refactor_services[slot];
            if(!service){
                if(!program||e->GetArrayLength(program)>64*1024||!image||
                   e->GetArrayLength(image)<=0||
                   static_cast<std::size_t>(e->GetArrayLength(image))>laxis::aot::saved_image_size_limit)
                    throw lisp::Error("Missing or oversized native refactoring service");
                service=std::make_unique<lisp::EditorRefactorService>(
                    bytes(e,program),bytes(e,image),refactor_unit_names[slot]);
            }
            return *service;
        };
        lisp::Value plan;
        if(kind<4){
            auto& service=checked_service(kind);
            plan=kind==1?service.preview_method(snapshot,begin,through,requested):
                 kind==2?service.preview_class(snapshot,begin,through,requested,bytes(e,additional_name)):
                 kind==3?service.preview_move(lease,snapshot,begin,through,requested):
                         service.preview(snapshot,begin,through,requested);
        } else {
            const auto checked=lisp::list(lisp::list(lease)[2]);
            lisp::List files;
            for(const auto& item:checked){
                const auto row=lisp::list(item);
                const auto& file=*std::get<lisp::Text>(row[0].data).storage;
                const auto& persisted=*std::get<lisp::Text>(row[1].data).storage;
                const auto& text=file==active?snapshot:persisted;
                if(row.size()==3)files.emplace_back(lisp::List{file,text,row[2]});
                else files.emplace_back(lisp::List{file,text});
            }
            static thread_local std::istringstream input;
            static thread_local std::ostringstream output;
            static thread_local lisp::Runtime syntax_runtime(input,output);
            const auto& stock=lisp::NativePairTraceAccess::top_level(syntax_runtime);
            if(kind<=6){
                if(kind==4&&!lisp::editor_refactor_identifier(requested))
                    throw lisp::Error("Use a lowercase name with letters, digits or hyphens");
                auto index=lisp::editor_binding_index(files,active,begin,through,stock);
                if(kind==4){
                    const auto fields=lisp::list(index);
                    const auto id=std::get<std::int64_t>(fields[0].data);
                    for(const auto& item:lisp::list(fields[1])){
                        const auto row=lisp::list(item);
                        if(std::get<std::int64_t>(row[0].data)!=id||!std::get<bool>(row[5].data))continue;
                        const auto& old=*std::get<lisp::Text>(row[4].data).storage;
                        if(old==requested)throw lisp::Error("Choose a different name");
                        if(old=="dispatch"||old=="view"||old=="ide-live-restore"){
                            const auto& declaring=*std::get<lisp::Text>(row[1].data).storage;
                            const auto offset=std::get<std::int64_t>(row[2].data);
                            for(const auto& item:files){
                                const auto file=lisp::list(item);
                                if(file[0]!=lisp::Value(declaring))continue;
                                const lisp::EditorRefactorSyntax syntax(*std::get<lisp::Text>(file[1].data).storage);
                                for(const auto& f:syntax.forms()){
                                    if(!lisp::is_list(f))continue;
                                    const auto fields=lisp::list(f);
                                    if(fields.size()>1&&std::holds_alternative<lisp::Symbol>(fields[1].data)&&
                                       syntax.span(fields[1]).begin==static_cast<std::size_t>(offset))
                                        throw lisp::Error("This platform callback is looked up by name and cannot be renamed");
                                }
                            }
                        }
                    }
                }
                plan=checked_service(4).preview_symbol(kind,std::move(index),requested);
            } else if(kind==7) {
                plan=lisp::List{lisp::Symbol{"ok"},lisp::editor_change_signature(files,active,begin,through,requested,stock)};
            } else if(kind==8) {
                plan=lisp::List{lisp::Symbol{"ok"},lisp::editor_inline(files,active,begin,through,stock)};
            } else if(kind==9) {
                bool in_test=false;
                for(const auto& item:files){
                    const auto row=lisp::list(item);
                    if(row.size()==3&&row[2]==lisp::Value(std::string("test"))&&row[0]==lisp::Value(active))in_test=true;
                }
                lisp::List macro_files;
                for(const auto& item:files){
                    const auto row=lisp::list(item);
                    if(row.size()==3&&row[0]!=lisp::Value(active)&&
                       (in_test||row[2]==lisp::Value(std::string("test"))))continue;
                    macro_files.emplace_back(lisp::List{row[0],row[1]});
                }
                plan=lisp::List{lisp::Symbol{"ok"},lisp::editor_macro_preview(macro_files,active,begin,through,stock)};
            } else if(kind==10) {
                plan=lisp::editor_safe_delete(files,active,begin,through,stock);
            } else if(kind==11) {
                plan=lisp::List{lisp::Symbol{"ok"},lisp::editor_inspect(files,stock)};
            } else if(kind==12) {
                plan=lisp::List{lisp::Symbol{"ok"},lisp::editor_call_hierarchy(files,active,begin,through,stock)};
            } else if(kind==13) {
                lisp::List snapshots;
                for(const auto& item:files){
                    const auto row=lisp::list(item);
                    snapshots.emplace_back(lisp::List{row[0],row[1]});
                }
                plan=lisp::List{lisp::Symbol{"ok"},lisp::editor_structural_search(snapshots,requested)};
            } else {
                plan=lisp::List{lisp::Symbol{"ok"},lisp::editor_implementations(files,active,begin,through,stock)};
            }
        }
        return result(e,lisp::IdeHost::json(lisp::List{true,lisp::List{lease,std::move(plan)}}));
#else
        (void)program;(void)image;(void)path;(void)source;(void)start;(void)end;(void)name;(void)kind;(void)additional_name;
        throw lisp::Error("Extract Function requires native Studio");
#endif
    } catch (const std::exception& ex) {
        return result(e,lisp::IdeHost::json(lisp::List{false,std::string(ex.what())}));
    }
}

extern "C" JNIEXPORT jbyteArray JNICALL Java_org_nativelisp_studio_EditorStructuralEdit_nativePlan(
    JNIEnv* e,jclass,jbyteArray source,jint begin,jint end,jbyteArray action) {
    try {
#ifdef LAXIS_PORT_AOT
        if(!source||e->GetArrayLength(source)>1024*1024||begin<0||end<begin||
           !action||e->GetArrayLength(action)>32)
            throw lisp::Error("Invalid structural editor request");
        auto plan=lisp::editor_structural_edit(bytes(e,source),std::size_t(begin),std::size_t(end),bytes(e,action));
        return result(e,lisp::IdeHost::json(lisp::List{true,std::move(plan)}));
#else
        (void)source;(void)begin;(void)end;(void)action;
        throw lisp::Error("Structural tools require the native editor");
#endif
    }catch(const std::exception& failure){
        return result(e,lisp::IdeHost::json(lisp::List{false,std::string(failure.what())}));
    }
}

namespace {
#ifdef LAXIS_PORT_AOT
thread_local lisp::Value explorer_scope;
thread_local lisp::List explorer_rows,explorer_reports;
thread_local std::unique_ptr<lisp::EditorRefactorService> explorer_policy;
thread_local std::int64_t explorer_generation=0;
#endif
}

extern "C" JNIEXPORT jbyteArray JNICALL Java_org_nativelisp_studio_EditorTestExplorer_nativeDiscover(
    JNIEnv* e,jclass) {
    try {
#ifdef LAXIS_PORT_AOT
        if(!host)throw lisp::Error("Open a named project to use Test Explorer");
        auto scope=host->editor_test_scope();
        const auto fields=lisp::list(scope);
        auto cases=lisp::editor_test_explorer_discover(lisp::list(fields.at(3)));
        explorer_rows=lisp::list(cases.at(0));
        explorer_reports.clear();
        // A new discovery always invalidates previously displayed results.
        if(explorer_generation==INT64_MAX)explorer_generation=0;
        ++explorer_generation;
        explorer_scope=std::move(scope);
        lisp::List files=lisp::list(fields.at(2));
        const auto test_files=lisp::list(fields.at(3));
        files.insert(files.end(),test_files.begin(),test_files.end());
        return result(e,lisp::IdeHost::json(lisp::List{true,lisp::List{explorer_generation,std::move(cases),std::move(files)}}));
#else
        throw lisp::Error("Test Explorer needs the native Studio runtime");
#endif
    }catch(const std::exception& failure){
        return result(e,lisp::IdeHost::json(lisp::List{false,std::string(failure.what())}));
    }
}
extern "C" JNIEXPORT jbyteArray JNICALL Java_org_nativelisp_studio_EditorTestExplorer_nativeRun(
    JNIEnv* e,jclass,jlong token,jbyteArray id) {
    try {
#ifdef LAXIS_PORT_AOT
        if(!host||token<=0||token!=explorer_generation||!id||e->GetArrayLength(id)>1024)
            throw lisp::Error("Refresh Test Explorer before running a case");
        const auto actual=host->editor_test_scope();
        if(actual!=explorer_scope)throw lisp::Error("Test files or dependencies changed. Refresh Test Explorer and try again.");
        const auto key=bytes(e,id);
        auto testcase=host->editor_test_run(actual,key);
        const auto report=lisp::list(testcase);
        std::erase_if(explorer_reports,[&](const lisp::Value& row){return lisp::list(row).at(0)==lisp::Value(key);});
        explorer_reports.insert(explorer_reports.begin(),lisp::List{key,report.at(0)});
        return result(e,lisp::IdeHost::json(lisp::List{true,std::move(testcase)}));
#else
        (void)token;(void)id;
        throw lisp::Error("Test Explorer needs the native Studio runtime");
#endif
    }catch(const std::exception& failure){
        return result(e,lisp::IdeHost::json(lisp::List{false,std::string(failure.what())}));
    }
}

extern "C" JNIEXPORT jbyteArray JNICALL Java_org_nativelisp_studio_StudioActivity_nativeRefreshRefactor(
    JNIEnv* e,jclass,jbyteArray focus,jbyteArray removed) {
    try {
#ifdef LAXIS_PORT_AOT
        if(!host||!focus||!removed||e->GetArrayLength(focus)>240||e->GetArrayLength(removed)>240)
            throw lisp::Error("Invalid undo refresh target");
        auto model=host->editor_refresh_refactor(bytes(e,focus),bytes(e,removed));
        return result(e,lisp::IdeHost::json(lisp::List{true,std::move(model)}));
#else
        (void)focus;(void)removed;
        throw lisp::Error("Project refactor refresh requires native Studio");
#endif
    }catch(const std::exception& failure){
        return result(e,lisp::IdeHost::json(lisp::List{false,std::string(failure.what())}));
    }
}


extern "C" JNIEXPORT jbyteArray JNICALL Java_org_nativelisp_studio_EditorTestExplorer_nativeFailedIds(
    JNIEnv* e,jclass,jlong token,jbyteArray program,jbyteArray image) {
    try {
#ifdef LAXIS_PORT_AOT
        if(!host||token<=0||token!=explorer_generation)
            throw lisp::Error("Refresh Test Explorer before rerunning failures");
        if(!explorer_policy){
            if(!program||e->GetArrayLength(program)>65536||!image||
               e->GetArrayLength(image)<=0||e->GetArrayLength(image)>4*1024*1024)
                throw lisp::Error("Missing or oversized native test selection policy");
            explorer_policy=std::make_unique<lisp::EditorRefactorService>(
                bytes(e,program),bytes(e,image),"editor-test-explorer-native.lxs");
        }
        auto ids=explorer_policy->failed_test_ids(explorer_rows,explorer_reports);
        return result(e,lisp::IdeHost::json(lisp::List{true,std::move(ids)}));
#else
        (void)token;(void)program;(void)image;
        throw lisp::Error("Rerunning failures needs the native Studio test service");
#endif
    }catch(const std::exception& failure){
        return result(e,lisp::IdeHost::json(lisp::List{false,std::string(failure.what())}));
    }
}

extern "C" JNIEXPORT jbyteArray JNICALL Java_org_nativelisp_studio_EditorLiveDiagnostics_nativeAnalyze(
    JNIEnv* e,jclass,jbyteArray path,jbyteArray source) {
    try {
#ifdef LAXIS_PORT_AOT
        if(!host||!path||e->GetArrayLength(path)>240||!source||e->GetArrayLength(source)>65536)
            throw lisp::Error("Live diagnostics support bounded editor source snapshots");
        const auto active=bytes(e,path), edited=bytes(e,source);
        lisp::List files;
        bool complete=true;
        try{
            const auto checked=lisp::list(lisp::list(host->editor_symbol_scope(active)).at(2));
            for(const auto& item:checked){
                auto row=lisp::list(item);
                if(row.at(0)==lisp::Value(active))row.at(1)=lisp::Value(edited);
                files.emplace_back(std::move(row));
            }
        }catch(const lisp::Error&){
            complete=false;
            files.clear();
            files.emplace_back(lisp::List{active,edited});
        }
        static thread_local std::istringstream input;
        static thread_local std::ostringstream output;
        static thread_local lisp::Runtime syntax_runtime(input,output);
        auto diagnostics=lisp::editor_live_diagnostics(files,active,
            lisp::NativePairTraceAccess::top_level(syntax_runtime),complete);
        return result(e,lisp::IdeHost::json(lisp::List{true,lisp::List{complete,std::move(diagnostics)}}));
#else
        (void)path;(void)source;
        throw lisp::Error("Live diagnostics require native Studio");
#endif
    }catch(const std::exception& failure){
        return result(e,lisp::IdeHost::json(lisp::List{false,std::string(failure.what())}));
    }
}

extern "C" JNIEXPORT jbyteArray JNICALL Java_org_nativelisp_studio_StudioActivity_nativeInlineSuggestion(
    JNIEnv* e,jclass,jbyteArray source,jint caret,jbyteArray indent) {
    try {
#ifdef LAXIS_PORT_AOT
        if(!source||e->GetArrayLength(source)>65536||caret<0||!indent||e->GetArrayLength(indent)>8)return nullptr;
        const auto candidate=lisp::editor_inline_suggestion(bytes(e,source),std::size_t(caret),{true,bytes(e,indent)});
        if(!candidate)return nullptr;
        return result(e,lisp::IdeHost::json(lisp::List{std::int64_t(candidate->caret_byte),
            candidate->insertion,std::int64_t(candidate->selection_from_byte),
            std::int64_t(candidate->selection_to_byte),candidate->label}));
#else
        (void)e;(void)source;(void)caret;(void)indent;
        return nullptr;
#endif
    }catch(const std::exception&){return nullptr;}
}

extern "C" JNIEXPORT jbyteArray JNICALL Java_org_nativelisp_studio_StudioActivity_nativeDictatedCode(
    JNIEnv* e,jclass,jbyteArray source,jbyteArray image,jbyteArray transcript) {
    try {
#ifdef LAXIS_PORT_AOT
        if(!source||e->GetArrayLength(source)>65536||!image||e->GetArrayLength(image)<=0||
           e->GetArrayLength(image)>4*1024*1024||!transcript||e->GetArrayLength(transcript)>8192)
            throw lisp::Error("Missing or oversized dictation preview");
        static thread_local std::unique_ptr<lisp::EditorRefactorService> policy;
        if(!policy)policy=std::make_unique<lisp::EditorRefactorService>(
            bytes(e,source),bytes(e,image),"editor-voice-code-native.lxs");
        auto text=lisp::editor_voice_code_result(policy->voice_code_facts(lisp::editor_voice_code_input(bytes(e,transcript))));
        return result(e,lisp::IdeHost::json(lisp::List{true,std::move(text)}));
#else
        (void)source;(void)image;(void)transcript;
        throw lisp::Error("Code dictation requires native Studio");
#endif
    }catch(const std::exception& failure){
        return result(e,lisp::IdeHost::json(lisp::List{false,std::string(failure.what())}));
    }
}

namespace {
#ifdef LAXIS_PORT_AOT
thread_local std::unique_ptr<lisp::EditorDebugger> source_debugger;
thread_local lisp::List debugger_launch_files;
lisp::List debugger_sources(const std::string& path,const std::string& edited){
    if(!host)throw lisp::Error("Open a named project to debug source");
    const auto scope=lisp::list(lisp::list(host->editor_symbol_scope(path)).at(2));
    lisp::List files;
    for(const auto& item:scope){
        auto row=lisp::list(item);
        if(row.size()==3&&row[2]==lisp::Value(std::string("test")))continue;
        if(row[0]==lisp::Value(path))row[1]=lisp::Value(edited);
        files.emplace_back(std::move(row));
    }
    return files;
}
bool debugger_active(){
    if(!source_debugger)return false;
    const auto state=source_debugger->snapshot();
    return state[0]==lisp::Value(std::string("paused"))||state[0]==lisp::Value(std::string("running"));
}
#endif
}
extern "C" JNIEXPORT jbyteArray JNICALL Java_org_nativelisp_studio_EditorSourceDebugger_nativeDebug(
    JNIEnv* e,jclass,jbyteArray action,jbyteArray path,jbyteArray source,
    jint line,jboolean flag,jobjectArray breakpoint_paths,jintArray breakpoint_lines) {
    try {
#ifdef LAXIS_PORT_AOT
        if(!action||e->GetArrayLength(action)>32)throw lisp::Error("Invalid source debug command");
        const auto command=bytes(e,action);
        lisp::Value response;
        if(command=="status"){
            response=source_debugger?lisp::Value(source_debugger->snapshot()):
                lisp::Value(lisp::List{std::string("idle"),std::string{},std::string{},std::int64_t(0),
                                     std::int64_t(0),lisp::List{},std::string{},std::string{}});
        }else if(command=="continue"||command=="step-into"||command=="step-over"||
                 command=="step-out"||command=="step-line"||command=="stop"){
            if(!source_debugger)throw lisp::Error("Start a source debug session first");
            response=source_debugger->resume(command);
        }else{
            if(!path||e->GetArrayLength(path)>240||!source||e->GetArrayLength(source)>65536)
                throw lisp::Error("Invalid debugger source snapshot");
            const auto active=bytes(e,path), edited=bytes(e,source);
            if(command=="sources"){
                if(debugger_active())throw lisp::Error("Stop the current debug session before starting another");
                debugger_launch_files=debugger_sources(active,edited);
                response=debugger_launch_files;
            }else if(command=="start"){
                const auto n=breakpoint_paths?e->GetArrayLength(breakpoint_paths):0;
                if(debugger_active()||!breakpoint_lines||e->GetArrayLength(breakpoint_lines)!=n||n>64)
                    throw lisp::Error("Invalid debugger start or breakpoint list");
                const auto files=debugger_sources(active,edited);
                if(files!=debugger_launch_files)throw lisp::Error("The project changed. Check source and start again.");
                lisp::List breakpoints;
                std::array<jint,64> nums{};
                if(n)e->GetIntArrayRegion(breakpoint_lines,0,n,nums.data());
                for(int i=0;i<n;++i){
                    auto file=static_cast<jbyteArray>(e->GetObjectArrayElement(breakpoint_paths,i));
                    if(!file||e->GetArrayLength(file)>240)throw lisp::Error("Invalid breakpoint path");
                    auto owned=bytes(e,file);
                    e->DeleteLocalRef(file);
                    breakpoints.emplace_back(lisp::List{std::move(owned),std::int64_t(nums[i])});
                }
                source_debugger=std::make_unique<lisp::EditorDebugger>(files,std::move(breakpoints),flag);
                debugger_launch_files.clear();
                response=source_debugger->snapshot();
            }else if(command=="breakpoint"){
                if(line<1)throw lisp::Error("Invalid source breakpoint line");
                if(debugger_active()){
                    response=source_debugger->set_breakpoint(active,line,flag,std::string_view(edited));
                }else if(!flag){
                    response=lisp::List{std::string("removed"),active,std::int64_t(line),std::int64_t(0),
                                       std::int64_t(0),false,std::string("Breakpoint removed")};
                }else{
                    response=lisp::EditorDebugger::verify_breakpoint(debugger_sources(active,edited),active,line);
                }
            }else throw lisp::Error("Unknown source debug command");
        }
        return result(e,lisp::IdeHost::json(lisp::List{true,std::move(response)}));
#else
        (void)action;(void)path;(void)source;(void)line;(void)flag;(void)breakpoint_paths;(void)breakpoint_lines;
        throw lisp::Error("Source debugging requires native Studio");
#endif
    }catch(const std::exception& failure){
        return result(e,lisp::IdeHost::json(lisp::List{false,std::string(failure.what())}));
    }
}

namespace {
#ifdef LAXIS_PORT_AOT
lisp::List standalone_app_plan(std::string_view trusted_policy,const std::string& descriptor,
        const lisp::Value& project,const lisp::Value& entry,const lisp::Value& sources,
        const lisp::Value& files) {
    // Program comes only from the installed Studio APK; the project manifest
    // is parsed with the stock reader and passed as data, never evaluated.
    std::istringstream input;
    std::ostringstream output;
    lisp::Runtime runtime(input,output);
    lisp::Reader reader(trusted_policy,"standalone-app-plan.lxs");
    while(auto form=reader.next())runtime.eval(*form);
    lisp::List call{lisp::Symbol{"standalone-app-plan"}};
    for(const auto& item:lisp::List{lisp::read_one(descriptor),project,entry,sources,files})
        call.emplace_back(lisp::List{lisp::Symbol{"quote"},item});
    auto fields=lisp::list(runtime.eval(lisp::Value(std::move(call))));
    if(fields.empty()||!std::holds_alternative<bool>(fields[0].data))
        throw lisp::Error("Invalid trusted APK planner result");
    if(!std::get<bool>(fields[0].data)){
        if(fields.size()!=2||!std::holds_alternative<lisp::Text>(fields[1].data))
            throw lisp::Error("Invalid APK project descriptor");
        throw lisp::Error(*std::get<lisp::Text>(fields[1].data).storage);
    }
    if(fields.size()!=7)throw lisp::Error("Incomplete trusted APK planner result");
    return fields;
}
#endif
}
extern "C" JNIEXPORT jbyteArray JNICALL Java_org_nativelisp_studio_StudioStandaloneExport_nativePrepare(
    JNIEnv* e,jclass,jbyteArray policy) {
    try {
#ifdef LAXIS_PORT_AOT
        if(!host||!policy||e->GetArrayLength(policy)>65536)
            throw lisp::Error("Missing or oversized standalone APK planner");
        const auto scope=lisp::list(host->standalone_export_scope());
        const auto& descriptor=*std::get<lisp::Text>(scope.at(5).data).storage;
        const auto& program=*std::get<lisp::Text>(scope.at(6).data).storage;
        auto plan=standalone_app_plan(bytes(e,policy),descriptor,scope[0],scope[2],scope[3],scope[4]);
        // A successful parse is not sufficient. Exercise the real app
        // interpreter and validate its initial model before offering an APK.
        (void)lisp::standalone_app_render(program,"init","","");
        plan.push_back(scope.at(1)); // owner-relative project prefix
        plan.push_back(scope.at(6)); // exact evaluated source snapshot
        return result(e,lisp::IdeHost::json(lisp::List{true,std::move(plan)}));
#else
        (void)policy;
        throw lisp::Error("Standalone APK export requires the native Studio host");
#endif
    }catch(const std::exception& failure){
        return result(e,lisp::IdeHost::json(lisp::List{false,std::string(failure.what())}));
    }
}

extern "C" JNIEXPORT jbyteArray JNICALL Java_org_nativelisp_studio_StudioStandaloneExport_nativeNewProject(
    JNIEnv* e,jclass,jbyteArray policy,jbyteArray project,jbyteArray descriptor,
    jbyteArray source,jbyteArray tests,jbyteArray previous) {
    try{
#ifdef LAXIS_PORT_AOT
        if(!host||!policy||e->GetArrayLength(policy)>65536||!project||e->GetArrayLength(project)>40||
           !descriptor||e->GetArrayLength(descriptor)>65536||!source||e->GetArrayLength(source)>65536||
           !tests||e->GetArrayLength(tests)>65536||!previous||e->GetArrayLength(previous)>1024*1024)
            throw lisp::Error("Incomplete or oversized Android app starter");
        const auto name=bytes(e,project), data=bytes(e,descriptor), entry=bytes(e,source);
        const auto path="projects/"+name+"/src/project-entry.lxs";
        (void)standalone_app_plan(bytes(e,policy),data,lisp::Value(name),lisp::Value(path),
                                  lisp::Value(lisp::List{path}),lisp::Value(lisp::List{}));
        (void)lisp::standalone_app_render(entry,"init","","");
        auto model=host->standalone_new_project(name,data,entry,bytes(e,tests),bytes(e,previous));
        return result(e,lisp::IdeHost::json(lisp::List{true,std::move(model)}));
#else
        (void)policy;(void)project;(void)descriptor;(void)source;(void)tests;(void)previous;
        throw lisp::Error("Creating an Android app requires native Studio");
#endif
    }catch(const std::exception& failure){
        return result(e,lisp::IdeHost::json(lisp::List{false,std::string(failure.what())}));
    }
}

extern "C" JNIEXPORT jbyteArray JNICALL Java_org_nativelisp_studio_StudioStandaloneExport_nativeCompile(
    JNIEnv* e,jclass,jbyteArray source) {
    try {
#ifdef LAXIS_PORT_AOT
        if(!source||e->GetArrayLength(source)<=0||e->GetArrayLength(source)>256*1024)
            throw lisp::Error("Native Release requires a bounded standalone app source bundle");
        auto image=lisp::standalone_app_compile_native(bytes(e,source));
        return result(e,std::string(1,'\1')+std::move(image));
#else
        (void)source;
        throw lisp::Error("Native Release requires the LAXIS compiler");
#endif
    }catch(const std::exception& failure){
        return result(e,std::string(1,'\0')+failure.what());
    }
}

extern "C" JNIEXPORT jstring JNICALL Java_org_nativelisp_studio_StudioUpgrade_nativeBoot(
    JNIEnv* env,jclass,jbyteArray source,jbyteArray image,jbyteArray build_root) {
    try {
#ifdef LAXIS_PORT_AOT
        const auto root=std::filesystem::path(bytes(env,build_root));
        auto program=bytes(env,source), saved=bytes(env,image);
        lisp::IdeHost::StartupCompanions companions;
        for(const auto* name:{"alien-git","math","sequence","editor","ui","bytecode"}) {
            auto relative=std::string("src/lib/")+name+".lxs";
            auto path=root/relative;
            if(!std::filesystem::is_regular_file(path)||std::filesystem::is_symlink(path)
                ||std::filesystem::file_size(path)>256*1024)throw lisp::Error("Invalid Studio startup companion");
            std::ifstream input(path,std::ios::binary);
            companions.emplace(relative,std::string(std::istreambuf_iterator<char>(input),{}));
        }
        const auto probe=root/"boot-check";
        lisp::IdeHost candidate(probe,program,{},{},{},std::string_view(saved),companions);
        const auto model=lisp::IdeHost::json(candidate.dispatch("init","(360 780 \"LAXIS Upgrade Check\")",""));
        if(model.empty()||model.find("IDE error during init")!=std::string::npos
            ||model.find("Invalid saved layout; using default")!=std::string::npos)throw lisp::Error("Candidate Studio or its layout did not start");
        return env->NewStringUTF("");
#else
        (void)source;(void)image;(void)build_root;
        return env->NewStringUTF("Updates require the native Studio compiler");
#endif
    }catch(const std::exception& failure){
        return env->NewStringUTF(failure.what());
    }
}

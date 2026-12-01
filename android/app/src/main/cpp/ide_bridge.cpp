#include <jni.h>
#include "ide_host.hpp"
#include "library_image.hpp"
#include "mobile_window.hpp"
#include <memory>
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
extern "C" JNIEXPORT jbyteArray JNICALL Java_org_nativelisp_studio_StudioActivity_nativeRequest(JNIEnv* e,jclass activity,jbyteArray root,jbyteArray program,jbyteArray event,jbyteArray argument,jbyteArray buffer){
    JniScope scope(e,activity);
    try{auto op=bytes(e,event);if(op=="init")host=std::make_unique<lisp::IdeHost>(bytes(e,root),bytes(e,program),network,std::function<void(const std::string&)>{},device);if(!host)throw lisp::Error("IDE is not initialized");auto model=host->dispatch(op,bytes(e,argument),bytes(e,buffer));return result(e,lisp::IdeHost::json(lisp::List{true,model}));}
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
        runtime.bind_host("platform-call",[&](lisp::Runtime&,lisp::Environment&,const lisp::List& a)->lisp::Value{
            auto request=result(e,lisp::IdeHost::json(lisp::Value(a)));
            auto response=static_cast<jbyteArray>(e->CallObjectMethod(callback,method,request));
            e->DeleteLocalRef(request);
            if(e->ExceptionCheck())throw lisp::Error("Platform service failed");
            if(!response)throw lisp::Error("Missing platform service result");
            auto value=bytes(e,response);e->DeleteLocalRef(response);
            return lisp::read_one(value);
        });
        lisp::execute_library(runtime,bytes(e,source),bytes(e,image));
        auto args=lisp::list(lisp::read_one(bytes(e,arguments)));
        if(args.empty())throw lisp::Error("Missing service function");
        auto name=as_text(args[0]);
        lisp::List call{lisp::Symbol{name},lisp::Symbol{"platform-call"}};
        for(size_t i=1;i<args.size();++i)call.emplace_back(lisp::List{lisp::Symbol{"quote"},args[i]});
        auto value=runtime.eval(lisp::Value(call));
        return result(e,lisp::IdeHost::json(lisp::List{true,value}));
    } catch(const std::exception& ex){if(e->ExceptionCheck())return nullptr;return result(e,lisp::IdeHost::json(lisp::List{false,std::string(ex.what())}));}
}

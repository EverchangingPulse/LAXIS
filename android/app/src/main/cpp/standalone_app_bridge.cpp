#include <jni.h>
#include "standalone_app.hpp"

namespace {
std::string bytes(JNIEnv* env,jbyteArray array,std::size_t limit,const char* description) {
    if(!array)throw lisp::Error(description);
    const auto length=env->GetArrayLength(array);
    if(length<0||static_cast<std::size_t>(length)>limit)throw lisp::Error(description);
    std::string result(static_cast<std::size_t>(length),'\0');
    if(length)env->GetByteArrayRegion(array,0,length,reinterpret_cast<jbyte*>(result.data()));
    if(env->ExceptionCheck())throw lisp::Error(description);
    return result;
}

jbyteArray response(JNIEnv* env,const std::string& json) {
    const auto length=static_cast<jsize>(json.size());
    const auto array=env->NewByteArray(length);
    if(!array)return nullptr;
    if(length)env->SetByteArrayRegion(array,0,length,reinterpret_cast<const jbyte*>(json.data()));
    return env->ExceptionCheck()?nullptr:array;
}

thread_local std::unique_ptr<lisp::standalone_app::Program> program;
}

extern "C" JNIEXPORT jbyteArray JNICALL Java_org_nativelisp_app_LaxisAppActivity_nativeRender(
    JNIEnv* env,jclass,jbyteArray source,jbyteArray event,jbyteArray argument,jbyteArray state) {
    using namespace lisp::standalone_app;
    try {
        const auto code=bytes(env,source,source_limit,"Invalid standalone source asset");
        const auto name=bytes(env,event,event_limit,"Invalid standalone event");
        const auto arg=bytes(env,argument,argument_limit,"Invalid standalone event argument");
        const auto previous=bytes(env,state,state_limit,"Invalid standalone stored state");
        if(!program||!program->matches(code))program=std::make_unique<Program>(code);
        return response(env,program->render(name,arg,previous).json());
    } catch (const std::exception& failure) {
        if(env->ExceptionCheck())return nullptr;
        return response(env,error_json(failure.what()));
    }
}

extern "C" JNIEXPORT jbyteArray JNICALL Java_org_nativelisp_app_LaxisAppActivity_nativeRenderCompiled(
    JNIEnv* env,jclass,jbyteArray source,jbyteArray image,jbyteArray event,jbyteArray argument,jbyteArray state) {
    using namespace lisp::standalone_app;
    try {
#ifdef LAXIS_PORT_AOT
        const auto code=bytes(env,source,source_limit,"Invalid standalone source asset");
        const auto native=bytes(env,image,native_image_limit,"Invalid standalone native image");
        const auto name=bytes(env,event,event_limit,"Invalid standalone event");
        const auto arg=bytes(env,argument,argument_limit,"Invalid standalone event argument");
        const auto previous=bytes(env,state,state_limit,"Invalid standalone stored state");
        static thread_local std::unique_ptr<NativeProgram> compiled;
        if(!compiled||!compiled->matches(code,native))compiled=std::make_unique<NativeProgram>(code,native);
        return response(env,compiled->render(name,arg,previous).json());
#else
        (void)source;(void)image;(void)event;(void)argument;(void)state;
        throw lisp::Error("Standalone Native Release is not supported by this runtime");
#endif
    } catch (const std::exception& failure) {
        if(env->ExceptionCheck())return nullptr;
        return response(env,error_json(failure.what()));
    }
}

#include <jni.h>
#include "mobile_window.hpp"
#include "unicode.hpp"
#include <sstream>
#include <memory>
namespace {
struct Session {
    std::istringstream input;
    std::ostringstream output;
    lisp::Runtime runtime{input,output};
};
thread_local std::unique_ptr<Session> session;
Session& get() { if (!session) session=std::make_unique<Session>(); return *session; }
std::string str(JNIEnv* env,jstring s) {
    if (!s) return {};
    const jchar* p=env->GetStringChars(s,nullptr);if(!p)throw lisp::Error("string allocation failed");
    std::string result;auto n=env->GetStringLength(s);
    try{for(jsize i=0;i<n;++i){uint32_t c=p[i];if(c>=0xd800&&c<=0xdbff){if(i+1>=n||p[i+1]<0xdc00||p[i+1]>0xdfff)throw lisp::Error("invalid UTF-16 surrogate");c=0x10000+((c-0xd800)<<10)+(p[++i]-0xdc00);}lisp::unicode::append(result,c);}}
    catch(...){env->ReleaseStringChars(s,p);throw;}env->ReleaseStringChars(s,p);return result;
}
jstring text(JNIEnv* env,const std::string& value) {
    std::vector<jchar> utf16;size_t pos=0;while(pos<value.size()){size_t start=pos;uint32_t c;try{c=lisp::unicode::next(value,pos);}catch(const std::runtime_error&){c=0xfffd;pos=start+1;}if(c<=0xffff)utf16.push_back(static_cast<jchar>(c));else{c-=0x10000;utf16.push_back(static_cast<jchar>(0xd800+(c>>10)));utf16.push_back(static_cast<jchar>(0xdc00+(c&1023)));}}return env->NewString(utf16.data(),static_cast<jsize>(utf16.size()));
}
std::string eval(const std::string& source) {
    auto& s=get(); s.output.str("");s.output.clear();
    std::istringstream input(source);
    try { auto v=s.runtime.execute(input); return s.output.str()+lisp::repr(v); }
    catch(const std::exception& e){ return s.output.str()+"Error: "+e.what(); }
}
}
#define API(name) Java_org_nativelisp_studio_MainActivity_##name
extern "C" JNIEXPORT jstring JNICALL API(nativeEval)(JNIEnv* e,jclass,jstring s) { try{return text(e,eval(str(e,s)));}catch(const std::exception& x){return text(e,x.what());} }
extern "C" JNIEXPORT jstring JNICALL API(nativeAssembly)(JNIEnv* e,jclass,jstring s) { try{std::ostringstream o;lisp::emit_arm64(lisp::read_one(str(e,s)),o);return text(e,o.str());}catch(const std::exception& x){return text(e,std::string("Error: ")+x.what());} }
extern "C" JNIEXPORT void JNICALL API(nativeReset)(JNIEnv*,jclass) { if(auto w=lisp::mobile_window()) w->close();session.reset(); }
extern "C" JNIEXPORT jintArray JNICALL API(nativeFrame)(JNIEnv* e,jclass) {
    auto w=lisp::mobile_window(); if(!w) return nullptr;
    const auto& c=w->canvas(); auto size=static_cast<jsize>(c.pixels.size()+2); auto a=e->NewIntArray(size); if(!a)return nullptr;
    jint header[]={c.width,c.height}; e->SetIntArrayRegion(a,0,2,header);
    std::vector<jint> pixels;pixels.reserve(c.pixels.size());for(auto p:c.pixels)pixels.push_back(static_cast<jint>(p|0xff000000u));
    e->SetIntArrayRegion(a,2,size-2,pixels.data());return a;
}
extern "C" JNIEXPORT jobjectArray JNICALL API(nativeButtons)(JNIEnv* e,jclass) {
    auto w=lisp::mobile_window(); auto cls=e->FindClass("java/lang/String"); auto a=e->NewObjectArray(w?static_cast<jsize>(w->buttons().size()*5):0,cls,nullptr);if(!a||!w)return a;
    int i=0;for(auto& b:w->buttons())for(auto& v:std::vector<std::string>{b.label,std::to_string(b.x),std::to_string(b.y),std::to_string(b.width),std::to_string(b.height)}){auto s=text(e,v);e->SetObjectArrayElement(a,i++,s);e->DeleteLocalRef(s);}return a;
}
extern "C" JNIEXPORT jstring JNICALL API(nativeTouch)(JNIEnv* e,jclass,jint action,jint x,jint y,jstring handler) {
    try{if(auto w=lisp::mobile_window())w->touch(action,x,y);auto h=str(e,handler);return text(e,(action==1||action==2)&&!h.empty()?eval(h):"");}catch(const std::exception& ex){return text(e,ex.what());}
}

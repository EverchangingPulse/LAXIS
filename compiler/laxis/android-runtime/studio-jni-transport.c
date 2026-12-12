/* Java passes bytes and an opaque session token. Studio logic and wire
 * encoding are in the linked LAXIS unit, never in the Android adapter. */
#include "studio-request-json.h"
#include <fcntl.h>
#include <inttypes.h>
#include <jni.h>
#include <pthread.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>

enum { INPUT_LIMIT=1048576, REPLY_LIMIT=8388608, PATH_LIMIT=4095, SESSIONS=16 };
struct slot { jlong token; struct laxis_studio_owner *owner; };
static struct slot slots[SESSIONS];
static pthread_mutex_t session_gate=PTHREAD_MUTEX_INITIALIZER;
static jlong next_token=1;

/* Borrow the current request's JNI handles. Never retain a local JNI
 * reference in the owner or hand it to another thread. */
struct memory_provider { JNIEnv *jni; jclass type; };
static _Thread_local const struct memory_provider *memory_provider;

__attribute__((visibility("hidden"))) int laxis_platform_read_memory(int64_t values[6]) {
    const struct memory_provider *provider=memory_provider;
    if (!provider) return 0;
    JNIEnv *jni=provider->jni;
    const jmethodID getter=(*jni)->GetStaticMethodID(jni,provider->type,"studioMemoryWords","()[J");
    jlongArray array=getter ? (*jni)->CallStaticObjectMethod(jni,provider->type,getter) : NULL;
    jlong words[6];
    int ok=!(*jni)->ExceptionCheck(jni) && array && (*jni)->GetArrayLength(jni,array)==6;
    if (ok) (*jni)->GetLongArrayRegion(jni,array,0,6,words);
    if ((*jni)->ExceptionCheck(jni)) { (*jni)->ExceptionClear(jni); ok=0; }
    if (array) (*jni)->DeleteLocalRef(jni,array);
    if (ok) for (int i=0;i<6;++i) values[i]=words[i];
    return ok;
}

static int read_bytes(JNIEnv *jni,jbyteArray input,jsize limit,struct laxis_studio_text *out) {
    if (!input) return -3;
    const jsize n=(*jni)->GetArrayLength(jni,input);
    if (n<0 || n>limit) return -3;
    unsigned char *p=malloc((size_t)n+1);
    if (!p) return -53;
    if (n) (*jni)->GetByteArrayRegion(jni,input,0,n,(jbyte*)p);
    if ((*jni)->ExceptionCheck(jni)) { free(p); return -3; }
    p[n]=0;
    *out=(struct laxis_studio_text){p,n};
    return 0;
}
static void release_bytes(struct laxis_studio_text text) { free((void*)text.data); }

static jbyteArray java_reply(JNIEnv *jni,const struct laxis_studio_json_buffer *out) {
    if ((*jni)->ExceptionCheck(jni) || !out->used || out->used>out->capacity) return NULL;
    jbyteArray result=(*jni)->NewByteArray(jni,(jsize)out->used);
    if (!result) return NULL;
    (*jni)->SetByteArrayRegion(jni,result,0,(jsize)out->used,(const jbyte*)out->data);
    return (*jni)->ExceptionCheck(jni) ? NULL : result;
}
static jbyteArray error_reply(JNIEnv *jni,int64_t phase,int64_t status) {
    if ((*jni)->ExceptionCheck(jni)) return NULL;
    char message[128];
    const int count=snprintf(message,sizeof message,
        "Compiled Studio request failed (phase %" PRId64 ", status %" PRId64 ")",phase,status);
    unsigned char data[256];
    struct laxis_studio_json_buffer out={data,sizeof data,0};
    if (count<1 || (size_t)count>=sizeof message ||
        laxis_studio_json_error(&out,(const unsigned char*)message,count)<0) return NULL;
    return java_reply(jni,&out);
}

JNIEXPORT jboolean JNICALL Java_org_nativelisp_studio_StudioActivity_requiresNativeStartup(
        JNIEnv *jni,jclass type) { (void)jni; (void)type; return JNI_TRUE; }

JNIEXPORT jbyteArray JNICALL Java_org_nativelisp_studio_StudioActivity_nativeStartLinked(
        JNIEnv *jni,jclass type,jbyteArray root,jbyteArray argument,jbyteArray edited,jlongArray token) {
    struct laxis_studio_text path={0},arg={0},buffer={0};
    struct laxis_studio_json_buffer out={0};
    struct laxis_studio_launch_result diagnostic={.phase=LAXIS_STUDIO_LAUNCH_SERVICES};
    struct laxis_studio_owner *candidate=NULL;
    int fd=-1,locked=0;
    int64_t status=-3;
    jbyteArray reply=NULL;
    if (!token || (*jni)->GetArrayLength(jni,token)!=1) goto done;
    jlong previous=0;
    (*jni)->GetLongArrayRegion(jni,token,0,1,&previous);
    if ((*jni)->ExceptionCheck(jni) || previous) goto done;
    if ((status=read_bytes(jni,root,PATH_LIMIT,&path))<0 ||
        (status=read_bytes(jni,argument,INPUT_LIMIT,&arg))<0 ||
        (status=read_bytes(jni,edited,INPUT_LIMIT,&buffer))<0) goto done;
    if (!path.length || path.data[0]!='/' || memchr(path.data,0,(size_t)path.length)) {
        status=-3; goto done;
    }
    fd=open((const char*)path.data,O_RDONLY|O_DIRECTORY|O_CLOEXEC|O_NOFOLLOW);
    if (fd<0) { status=-3; goto done; }
    if (pthread_mutex_trylock(&session_gate)!=0) { status=-50; goto done; }
    locked=1;
    size_t i=0;
    while (i<SESSIONS && slots[i].owner) ++i;
    if (i==SESSIONS || next_token==INT64_MAX) { status=-53; goto done; }
    out=(struct laxis_studio_json_buffer){malloc(REPLY_LIMIT),REPLY_LIMIT,0};
    if (!out.data) { status=-53; goto done; }
    const struct memory_provider provider={jni,type};
    memory_provider=&provider;
    status=laxis_studio_owner_start_json(fd,arg,buffer,&out,&candidate,&diagnostic);
    memory_provider=NULL;
    if (status<0) goto done;
    reply=java_reply(jni,&out);
    if (!reply) { status=-53; goto done; }
    const jlong key=next_token;
    (*jni)->SetLongArrayRegion(jni,token,0,1,&key);
    if ((*jni)->ExceptionCheck(jni)) { status=-3; goto done; }
    ++next_token;
    slots[i]=(struct slot){key,candidate};
    candidate=NULL;
 done:
    laxis_studio_owner_destroy(candidate);
    if (locked) pthread_mutex_unlock(&session_gate);
    if (fd>=0) close(fd);
    free(out.data);
    release_bytes(buffer);
    release_bytes(arg);
    release_bytes(path);
    return status<0 ? error_reply(jni,diagnostic.phase,status) : reply;
}

JNIEXPORT jbyteArray JNICALL Java_org_nativelisp_studio_StudioActivity_nativeRequestLinked(
        JNIEnv *jni,jclass type,jlong token,jbyteArray event,jbyteArray argument,jbyteArray edited) {
    struct laxis_studio_text op={0},arg={0},buffer={0};
    struct laxis_studio_json_buffer out={0};
    int64_t status=-3;
    int locked=0;
    jbyteArray reply=NULL;
    if (token<=0) goto done;
    if ((status=read_bytes(jni,event,256,&op))<0 ||
        (status=read_bytes(jni,argument,INPUT_LIMIT,&arg))<0 ||
        (status=read_bytes(jni,edited,INPUT_LIMIT,&buffer))<0) goto done;
    if (pthread_mutex_trylock(&session_gate)!=0) { status=-50; goto done; }
    locked=1;
    struct laxis_studio_owner *owner=NULL;
    for (size_t i=0;i<SESSIONS;++i) {
        if (slots[i].token==token) { owner=slots[i].owner; break; }
    }
    if (!owner) { status=-50; goto done; }
    out=(struct laxis_studio_json_buffer){malloc(REPLY_LIMIT),REPLY_LIMIT,0};
    if (!out.data) { status=-53; goto done; }
    const struct memory_provider provider={jni,type};
    memory_provider=&provider;
    status=laxis_studio_owner_request_json(owner,op,arg,buffer,&out);
    memory_provider=NULL;
    if (status>=0) {
        reply=java_reply(jni,&out);
        if (!reply) status=-53;
    }
 done:
    if (locked) pthread_mutex_unlock(&session_gate);
    free(out.data);
    release_bytes(buffer);
    release_bytes(arg);
    release_bytes(op);
    return status<0 ? error_reply(jni,LAXIS_STUDIO_LAUNCH_RUNNING,status) : reply;
}

JNIEXPORT void JNICALL Java_org_nativelisp_studio_StudioActivity_nativeCloseLinked(
        JNIEnv *jni,jclass type,jlong token) {
    (void)jni; (void)type;
    if (token<=0 || pthread_mutex_lock(&session_gate)!=0) return;
    struct laxis_studio_owner *owner=NULL;
    for (size_t i=0;i<SESSIONS;++i) {
        if (slots[i].token==token) {
            owner=slots[i].owner;
            slots[i]=(struct slot){0};
            break;
        }
    }
    pthread_mutex_unlock(&session_gate);
    laxis_studio_owner_destroy(owner);
}

JNIEXPORT jbyteArray JNICALL Java_org_nativelisp_studio_StudioActivity_nativeReadDiagnosticsLinked(
        JNIEnv *jni,jclass type,jlong token,jbyteArray path,jbyteArray source) {
    (void)type;
    struct laxis_studio_text file={0},text={0};
    struct laxis_studio_json_buffer out={0};
    int64_t status=-3;
    int locked=0;
    jbyteArray reply=NULL;
    if (token<=0) goto done;
    if ((status=read_bytes(jni,path,PATH_LIMIT,&file))<0 ||
        (status=read_bytes(jni,source,65536,&text))<0) goto done;
    if (pthread_mutex_trylock(&session_gate)!=0) { status=-50; goto done; }
    locked=1;
    struct laxis_studio_owner *owner=NULL;
    for (size_t i=0;i<SESSIONS;++i) {
        if (slots[i].token==token) { owner=slots[i].owner; break; }
    }
    if (!owner) { status=-50; goto done; }
    out=(struct laxis_studio_json_buffer){malloc(REPLY_LIMIT),REPLY_LIMIT,0};
    if (!out.data) { status=-53; goto done; }
    status=laxis_studio_owner_query_json(owner,file,text,&out);
    if (status>=0) {
        reply=java_reply(jni,&out);
        if (!reply) status=-53;
    }
 done:
    if (locked) pthread_mutex_unlock(&session_gate);
    free(out.data);
    release_bytes(text);
    release_bytes(file);
    return status<0 ? error_reply(jni,LAXIS_STUDIO_LAUNCH_RUNNING,status) : reply;
}

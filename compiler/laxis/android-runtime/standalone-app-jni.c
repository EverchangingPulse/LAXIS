#include "standalone-app-launch.h"
#include <jni.h>
#include <stdlib.h>
#include <string.h>

enum { EVENT_LIMIT=64, ARGUMENT_LIMIT=4096, STATE_LIMIT=65536, REPLY_LIMIT=524288 };
extern int64_t laxis_reader_studio_json_failure(struct laxis_app_wire*,const unsigned char*,int64_t);

static jbyteArray reply(JNIEnv *env,const struct laxis_app_wire *out) {
    if ((*env)->ExceptionCheck(env) || !out->used || out->used>REPLY_LIMIT) return NULL;
    jbyteArray bytes=(*env)->NewByteArray(env,(jsize)out->used);
    if (bytes) (*env)->SetByteArrayRegion(env,bytes,0,(jsize)out->used,(const jbyte*)out->data);
    return (*env)->ExceptionCheck(env) ? NULL : bytes;
}

static jbyteArray failure(JNIEnv *env,const char *message) {
    unsigned char storage[256];
    struct laxis_app_wire out={storage,sizeof storage,0};
    if ((*env)->ExceptionCheck(env)) return NULL;
    if (laxis_reader_studio_json_failure(&out,(const unsigned char*)message,(int64_t)strlen(message)))
        return NULL;
    return reply(env,&out);
}

JNIEXPORT jbyteArray JNICALL Java_org_nativelisp_app_LaxisAppActivity_nativeRenderLinked(
        JNIEnv *env,jclass type,jbyteArray event,jbyteArray argument,jbyteArray state) {
    (void)type;
    if (!event || !argument || !state) return failure(env,"Missing standalone request data.");
    const jsize ne=(*env)->GetArrayLength(env,event), na=(*env)->GetArrayLength(env,argument);
    const jsize ns=(*env)->GetArrayLength(env,state);
    if (ne<=0 || ne>EVENT_LIMIT || na>ARGUMENT_LIMIT || ns>STATE_LIMIT)
        return failure(env,"Standalone request exceeds its size limit.");
    unsigned char name[EVENT_LIMIT], arg[ARGUMENT_LIMIT];
    unsigned char *storage=malloc((size_t)ns+REPLY_LIMIT);
    if (!storage) return failure(env,"Native app memory is unavailable.");
    (*env)->GetByteArrayRegion(env,event,0,ne,(jbyte*)name);
    if (na && !(*env)->ExceptionCheck(env)) (*env)->GetByteArrayRegion(env,argument,0,na,(jbyte*)arg);
    if (ns && !(*env)->ExceptionCheck(env)) (*env)->GetByteArrayRegion(env,state,0,ns,(jbyte*)storage);
    if ((*env)->ExceptionCheck(env)) { free(storage); return NULL; }
    struct laxis_app_wire out={storage+ns,REPLY_LIMIT,0};
    const int64_t status=laxis_native_app_render(
        (struct laxis_app_bytes){name,(uint64_t)ne},(struct laxis_app_bytes){arg,(uint64_t)na},
        (struct laxis_app_bytes){storage,(uint64_t)ns},&out);
    const jbyteArray result=status==0 ? reply(env,&out) : NULL;
    free(storage);
    if (status==0) return result;
    if (status==-53) return failure(env,"Native app memory is unavailable.");
    if (status==-52) return failure(env,"Invalid standalone event or saved state.");
    return failure(env,"The compiled app could not produce a valid response.");
}

#include "standalone-app-launch.h"
#include <jni.h>
#include <stdlib.h>
#include <string.h>

#ifdef LAXIS_STANDALONE_SESSION_OWNER
#include <pthread.h>
#endif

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

typedef int64_t (*render_request)(void*,struct laxis_app_bytes,struct laxis_app_bytes,
                                  struct laxis_app_bytes,struct laxis_app_wire*);

static int64_t stateless_render(void *ignored,struct laxis_app_bytes event,struct laxis_app_bytes argument,
        struct laxis_app_bytes state,struct laxis_app_wire *out) {
    (void)ignored;
    return laxis_native_app_render(event,argument,state,out);
}

static jbyteArray render_bytes(JNIEnv *env,jbyteArray event,jbyteArray argument,jbyteArray state,
        render_request render,void *context) {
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
    const int64_t status=render(context,
        (struct laxis_app_bytes){name,(uint64_t)ne},(struct laxis_app_bytes){arg,(uint64_t)na},
        (struct laxis_app_bytes){storage,(uint64_t)ns},&out);
    const jbyteArray result=status==0 ? reply(env,&out) : NULL;
    free(storage);
    if (status==0) return result;
    if (status==-53) return failure(env,"Native app memory is unavailable.");
    if (status==-52) return failure(env,"Invalid standalone event or saved state.");
#ifdef LAXIS_STANDALONE_SESSION_OWNER
    if (status==-50) return failure(env,"Standalone session is unavailable.");
#endif
    return failure(env,"The compiled app could not produce a valid response.");
}


JNIEXPORT jbyteArray JNICALL Java_org_nativelisp_app_LaxisAppActivity_nativeRenderLinked(
        JNIEnv *env,jclass type,jbyteArray event,jbyteArray argument,jbyteArray state) {
    (void)type;
    return render_bytes(env,event,argument,state,stateless_render,NULL);
}

#ifdef LAXIS_STANDALONE_SESSION_OWNER
/* JNI ownership only. An opaque token is never a native address. Closing
 * retires it immediately; a render already in flight may finish only against
 * its original owner. The retired slot is unavailable until it can be freed. */
enum { LINKED_SESSION_LIMIT=4 };
struct linked_owner {
    struct laxis_app_owner *owner;
    jlong token;
    int rendering;
};
static struct linked_owner owners[LINKED_SESSION_LIMIT];
static pthread_mutex_t owners_lock=PTHREAD_MUTEX_INITIALIZER;
static jlong last_token;

static struct linked_owner *find_owner(jlong token) {
    if (token<=0) return NULL;
    for (size_t i=0;i<LINKED_SESSION_LIMIT;i++)
        if (owners[i].token==token) return &owners[i];
    return NULL;
}

JNIEXPORT jlong JNICALL Java_org_nativelisp_app_LaxisAppActivity_nativeCreateLinkedSession(
        JNIEnv *env,jclass type) {
    (void)type;
    if ((*env)->ExceptionCheck(env) || pthread_mutex_lock(&owners_lock)) return 0;
    jlong token=0;
    if (last_token<INT64_MAX) {
        for (size_t i=0;i<LINKED_SESSION_LIMIT;i++) {
            struct linked_owner *slot=&owners[i];
            if (!slot->owner) {
                if (laxis_native_app_owner_create(&slot->owner)==0)
                    token=slot->token=++last_token;
                break;
            }
        }
    }
    pthread_mutex_unlock(&owners_lock);
    return token;
}

JNIEXPORT jboolean JNICALL Java_org_nativelisp_app_LaxisAppActivity_nativeCloseLinkedSession(
        JNIEnv *env,jclass type,jlong token) {
    (void)env; (void)type;
    if (pthread_mutex_lock(&owners_lock)) return JNI_FALSE;
    struct linked_owner *slot=find_owner(token);
    if (slot) {
        slot->token=0;
        if (!slot->rendering) laxis_native_app_owner_close(&slot->owner);
    }
    pthread_mutex_unlock(&owners_lock);
    return slot ? JNI_TRUE : JNI_FALSE;
}

static int64_t owned_render(void *context,struct laxis_app_bytes event,struct laxis_app_bytes argument,
        struct laxis_app_bytes state,struct laxis_app_wire *out) {
    struct linked_owner *slot=context;
    if (pthread_mutex_lock(&owners_lock)) return -50;
    const int live=slot->token>0;
    pthread_mutex_unlock(&owners_lock);
    return live ? laxis_native_app_owner_render(slot->owner,event,argument,state,out) : -50;
}

JNIEXPORT jbyteArray JNICALL Java_org_nativelisp_app_LaxisAppActivity_nativeRenderLinkedSession(
        JNIEnv *env,jclass type,jlong token,jbyteArray event,jbyteArray argument,jbyteArray state) {
    (void)type;
    if ((*env)->ExceptionCheck(env)) return NULL;
    if (pthread_mutex_lock(&owners_lock)) return failure(env,"Standalone session is unavailable.");
    struct linked_owner *slot=find_owner(token);
    if (slot && !slot->rendering) slot->rendering=1;
    else slot=NULL;
    pthread_mutex_unlock(&owners_lock);
    if (!slot) return failure(env,"Standalone session is unavailable.");
    jbyteArray result=render_bytes(env,event,argument,state,owned_render,slot);
    pthread_mutex_lock(&owners_lock);
    slot->rendering=0;
    const int retired=!slot->token;
    if (retired) laxis_native_app_owner_close(&slot->owner);
    pthread_mutex_unlock(&owners_lock);
    if (!retired) return result;
    if (result) (*env)->DeleteLocalRef(env,result);
    return failure(env,"Standalone session is unavailable.");
}
#endif

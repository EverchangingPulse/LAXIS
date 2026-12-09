#include <jni.h>
#include <stddef.h>
_Static_assert(offsetof(struct JNINativeInterface,GetDirectBufferAddress)==230*8,"JNI address slot");
_Static_assert(offsetof(struct JNINativeInterface,GetDirectBufferCapacity)==231*8,"JNI capacity slot");
struct Buffer { unsigned char *bytes; jlong capacity; };
static int calls;
static jlong capacity(JNIEnv *env,jobject ref) {
    (void)env;
    return ((struct Buffer*)ref)->capacity;
}
static void *address(JNIEnv *env,jobject ref) {
    (void)env;
    return ((struct Buffer*)ref)->bytes;
}
static const struct JNINativeInterface table={
    .GetDirectBufferAddress=address,.GetDirectBufferCapacity=capacity
};
static JNIEnv env=&table;
jlong Java_org_nativelisp_proof_StudioTransport_request(JNIEnv*,jclass,jobject,jlong,jobject,jlong);
jlong laxis_studio_request(const unsigned char *in,jlong n,unsigned char *out,jlong cap) {
    ++calls;
    if (n>cap) return -7;
    if(n && in[0]==255) return cap+1;
    for(jlong i=0;i<n;++i) out[i]=in[i];
    return n;
}
#define CALL(a,n,b,k) Java_org_nativelisp_proof_StudioTransport_request(&env,0,(jobject)(a),(n),(jobject)(b),(k))
int test(void) {
    unsigned char src[5]={1,0,3,4,255},dst[4]={0};
    struct Buffer in={src,5},out={dst,4},not_direct={0,-1},no_address={0,4},overlap={src+1,4},bad_result={src+4,1};
    if(CALL(&in,4,&out,4)!=4 || dst[0]!=1 || dst[1]!=0 || dst[2]!=3 || dst[3]!=4 || calls!=1) return 1;
    if(CALL(&in,0,&out,0)!=0 || calls!=2) return 2;
    if(CALL(0,0,&out,4)!=-1 || CALL(&in,-1,&out,4)!=-1 || CALL(&in,6,&out,4)!=-1 ||
       CALL(&in,4,&out,5)!=-1 || CALL(&in,4,&out,-1)!=-1 || CALL(&in,0x1000001,&out,4)!=-1 ||
       CALL(&not_direct,0,&out,4)!=-1 || CALL(&in,4,&no_address,4)!=-1 ||
       CALL(&in,4,&overlap,4)!=-1 || calls!=2) return 3;
    if(CALL(&in,5,&out,4)!=-7 || calls!=3) return 4;
    if(CALL(&bad_result,1,&out,4)!=-1 || calls!=4) return 5;
    return 0;
}

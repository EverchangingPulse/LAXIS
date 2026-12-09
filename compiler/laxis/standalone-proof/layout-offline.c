#include <jni.h>
#include <stddef.h>
_Static_assert(offsetof(struct JNINativeInterface,GetDirectBufferAddress)==230*8,"JNI address slot");
_Static_assert(offsetof(struct JNINativeInterface,GetDirectBufferCapacity)==231*8,"JNI capacity slot");
struct Buffer { unsigned char *bytes; jlong capacity; };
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
#define CALL(a,n,b,k) Java_org_nativelisp_proof_StudioTransport_request(&env,0,(jobject)(a),(n),(jobject)(b),(k))
static const jlong sizes[][2]={
   {-9223372036854775807LL,480},{0,0},{599,480},{600,479},{600,480},{839,480},{840,479},
   {840,480},{841,481},{9223372036854775807LL,-1},{9223372036854775807LL,9223372036854775807LL}
};
#include "expected.h"
int test(void) {
   unsigned char answer[2]={255,71};
   struct Buffer out={answer,2};
   for(unsigned i=0;i<sizeof(sizes)/sizeof(sizes[0]);++i) {
       jlong input[2]={sizes[i][0],sizes[i][1]};
       struct Buffer in={(unsigned char*)input,16};
       if(CALL(&in,16,&out,1)!=1 || answer[0]!=expected[i] || answer[1]!=71) return i+1;
       if(CALL(&in,15,&out,1)!=-2 || CALL(&in,16,&out,0)!=-7 ||
          CALL(&in,17,&out,1)!=-1 || CALL(&in,16,&out,3)!=-1 ||
          CALL(&in,16,&in,1)!=-1 || answer[0]!=expected[i] || answer[1]!=71) return 20+i;
   }
   return 0;
}

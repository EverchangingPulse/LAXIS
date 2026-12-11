#include "runtime-bindings.h"
#include <stddef.h>
#include <stdint.h>
#include <stdlib.h>

#define INTERNAL __attribute__((visibility("hidden")))
enum { SOURCE_LIMIT=32768, SLOTS=8192, TEXT_LIMIT=32768 };
struct text_view { const unsigned char *data; uint64_t length; };
struct layout_cursor { const uint16_t *tokens; size_t count,position; };
struct layout_pack {
    const unsigned char *source;
    const uint16_t *events;
    size_t bytes;
    uint16_t *tokens;
    size_t capacity,count;
    void *arena;
};
extern struct text_view laxis_arena_text_view(void*,int64_t);
extern int64_t laxis_arena_init(void*,size_t,size_t,size_t);
extern int64_t laxis_layout_lex(const unsigned char*,size_t,uint16_t*,size_t);
extern int64_t laxis_reader_pack_layout(struct layout_pack*);
extern int64_t laxis_reader_layout_tree(void*,struct layout_cursor*);
extern int64_t laxis_reader_layout_one_datum(void*,struct layout_cursor*);
extern int64_t laxis_reader_studio_chat_token_budget(void*,int64_t);
extern int64_t laxis_reader_studio_chat_optimization(void*,int64_t);
extern int64_t laxis_reader_studio_layout_preferences(void*,int64_t);
extern int64_t laxis_reader_studio_chat_budget_expanded(void*,int64_t);
extern int64_t laxis_native_startup_bool(struct laxis_environment*,int64_t);
extern int64_t laxis_native_studio_workspace_read(struct laxis_environment*,int64_t);
extern int64_t laxis_arena_text(void*,const unsigned char*,int64_t);
extern int64_t laxis_native_box_i64(struct laxis_environment*,int64_t);

/* The policy/reader touch a scratch arena only. Invalid saved data leaves the
 * long-lived application arena unchanged, including all its symbol bindings. */
typedef int64_t (*preference_projection)(void *,int64_t);
typedef int64_t (*preference_reader)(void *,struct layout_cursor *);

static int64_t read_preference_document(struct laxis_environment *env,int64_t text,
        preference_reader read,int admit_nil,void **scratch,int64_t *datum) {
    if (!env || !env->arena || env->open) return -3;
    const struct text_view source=laxis_arena_text_view(env->arena,text);
    if (!source.data) return -52;
    if (!source.length || source.length>SOURCE_LIMIT) return 0;
    const size_t arena_bytes=32+SLOTS*32+TEXT_LIMIT;
    void *work=malloc(arena_bytes+2*source.length*sizeof(uint16_t));
    if (!work) return -53;
    uint16_t *events=(uint16_t*)((unsigned char*)work+arena_bytes);
    uint16_t *tokens=events+source.length;
    if (laxis_arena_init(work,arena_bytes,SLOTS,TEXT_LIMIT)==0 &&
        laxis_layout_lex(source.data,source.length,events,source.length)>=0) {
        struct layout_pack pack={source.data,events,source.length,tokens,source.length,0,work};
        if (laxis_reader_pack_layout(&pack)==0) {
            struct layout_cursor cursor={tokens,pack.count,0};
            const int64_t tree=read(work,&cursor);
            if (tree>0 || (admit_nil && tree==0)) {
                *scratch=work;
                *datum=tree;
                return 1;
            }
        }
    }
    free(work);
    return 0;
}

static int64_t decode_preferences(struct laxis_environment *env,int64_t text,
        preference_reader read,preference_projection project) {
    void *scratch=NULL;
    int64_t datum=0;
    const int64_t parsed=read_preference_document(env,text,read,0,&scratch,&datum);
    if (parsed<=0) return parsed;
    const int64_t result=project(scratch,datum);
    free(scratch);
    return result;
}

extern int64_t laxis_reader_studio_agent_data(struct laxis_environment*,void*,int64_t,int64_t);
extern int64_t laxis_arena_kind(void*,int64_t);
extern int64_t laxis_arena_scalar_payload(void*,int64_t);
INTERNAL int64_t laxis_native_agent_data_read(struct laxis_environment *env,int64_t text,int64_t registry) {
    if (!env || !env->arena || laxis_arena_kind(env->arena,registry)!=4) return -52;
    const int64_t mode=laxis_arena_scalar_payload(env->arena,registry);
    void *scratch=NULL;
    int64_t datum=0;
    const int64_t parsed=read_preference_document(env,text,laxis_reader_layout_tree,0,&scratch,&datum);
    if (parsed<=0) return parsed;
    const int64_t value=laxis_reader_studio_agent_data(env,scratch,datum,mode);
    free(scratch);
    return value==-1 ? 0 : value;
}

INTERNAL int64_t laxis_native_layout_preferences(struct laxis_environment *env,int64_t text) {
    const int64_t code=decode_preferences(env,text,laxis_reader_layout_tree,laxis_reader_studio_layout_preferences);
    return code>0 ? laxis_native_box_i64(env,code) : code;
}
INTERNAL int64_t laxis_native_chat_budget_expanded(struct laxis_environment *env,int64_t text) {
    const int64_t code=decode_preferences(env,text,laxis_reader_layout_tree,laxis_reader_studio_chat_budget_expanded);
    return code<0 ? code : laxis_native_startup_bool(env,code!=0);
}
INTERNAL int64_t laxis_native_chat_token_budget(struct laxis_environment *env,int64_t text) {
    const int64_t code=decode_preferences(env,text,laxis_reader_layout_one_datum,laxis_reader_studio_chat_token_budget);
    return code<0 ? code : laxis_native_box_i64(env,code);
}
INTERNAL int64_t laxis_native_chat_optimization(struct laxis_environment *env,int64_t text) {
    const int64_t code=decode_preferences(env,text,laxis_reader_layout_tree,laxis_reader_studio_chat_optimization);
    return code<0 ? code : laxis_native_box_i64(env,code);
}
INTERNAL int64_t laxis_studio_preference_load(struct laxis_environment *env) {
    static const unsigned char path[]="ide/layout-preferences.lxd";
    const int64_t name=laxis_arena_text(env->arena,path,sizeof path-1);
    if (name<0) return -53;
    const int64_t text=laxis_native_studio_workspace_read(env,name);
    if (text==-62) return 0; /* Workspace path absent. */
    return text<0 ? text : decode_preferences(env,text,laxis_reader_layout_tree,laxis_reader_studio_layout_preferences);
}
static int64_t bind_preference(struct laxis_environment *env,const unsigned char *name,int64_t length,
        int64_t value) {
    if (value<0) return value;
    const int64_t key=laxis_environment_intern(env,name,length);
    return key<0 ? key : laxis_environment_define(env,0,key,value);
}
static int64_t layout_mode_symbol(struct laxis_environment *env,int64_t mode) {
    const char *names[]={"auto","compact","wide","expanded","legacy"};
    const int64_t lengths[]={4,7,4,8,6};
    if (mode<1 || mode>5) return -3;
    extern int64_t laxis_native_intern_build_symbol(struct laxis_environment *,const unsigned char *,int64_t);
    return laxis_native_intern_build_symbol(env,(const unsigned char*)names[mode-1],lengths[mode-1]);
}
INTERNAL int64_t laxis_studio_preference_bind_mode(struct laxis_environment *env,int64_t mode) {
    static const unsigned char key[]="layout-mode-override";
    return bind_preference(env,key,sizeof key-1,layout_mode_symbol(env,mode));
}
INTERNAL int64_t laxis_studio_preference_bind_accessory(struct laxis_environment *env,int64_t enabled) {
    static const unsigned char key[]="layout-accessory-enabled";
    return bind_preference(env,key,sizeof key-1,laxis_native_startup_bool(env,enabled));
}

/* Scratch-only scan of a Wiki catalogue. It retains the existing grammar
 * and token-count cap; only the input byte and scratch text budgets differ. */
extern int64_t laxis_catalogue_lex(const unsigned char *,size_t,uint16_t *,size_t);
extern int64_t laxis_reader_studio_wiki_datum(struct laxis_environment *,void *,int64_t);
extern int64_t laxis_native_intern_build_symbol(struct laxis_environment *,const unsigned char *,int64_t);

INTERNAL int64_t laxis_native_wiki_catalogue_symbol(struct laxis_environment *env,
        void *scratch,int64_t key) {
    const struct text_view name=laxis_arena_text_view(scratch,key);
    if (!env->open || !name.data || !name.length || name.length>128) return -52;
    return laxis_native_intern_build_symbol(env,name.data,(int64_t)name.length);
}

INTERNAL int64_t laxis_native_wiki_read_data(struct laxis_environment *env,int64_t text) {
    enum { WIKI_SOURCE_LIMIT=262144, WIKI_TOKEN_LIMIT=32768 };
    if (!env || !env->arena || env->open) return -50;
    const struct text_view source=laxis_arena_text_view(env->arena,text);
    if (!source.data || !source.length) return -52;
    if (source.length>WIKI_SOURCE_LIMIT) return -53;
    const size_t token_cap=source.length<WIKI_TOKEN_LIMIT ? (size_t)source.length : WIKI_TOKEN_LIMIT;
    const size_t arena_bytes=32+SLOTS*32+WIKI_SOURCE_LIMIT;
    void *work=malloc(arena_bytes+((size_t)source.length+token_cap)*sizeof(uint16_t));
    if (!work) return -53;
    uint16_t *events=(uint16_t *)((unsigned char *)work+arena_bytes);
    uint16_t *tokens=events+source.length;
    int64_t value=-52;
    if (laxis_arena_init(work,arena_bytes,SLOTS,WIKI_SOURCE_LIMIT)==0 &&
            laxis_catalogue_lex(source.data,source.length,events,source.length)>=0) {
        struct layout_pack pack={source.data,events,source.length,tokens,token_cap,0,work};
        if (laxis_reader_pack_layout(&pack)==0) {
            struct layout_cursor cursor={tokens,pack.count,0};
            const int64_t root=laxis_reader_layout_tree(work,&cursor);
            if (root>0) {
                value=laxis_environment_begin(env);
                if (value>=0) {
                    value=laxis_reader_studio_wiki_datum(env,work,root);
                    const int64_t status=value<0 ? value : laxis_environment_commit(env);
                    if (status<0) {
                        (void)laxis_environment_rollback(env);
                        value=status;
                    }
                }
            }
        }
    }
    free(work);
    return value;
}

extern int64_t laxis_native_startup_pair(struct laxis_environment *,int64_t,int64_t);
extern int64_t laxis_reader_studio_layout_panel_data(struct laxis_environment *,void *,int64_t);

INTERNAL int64_t laxis_native_layout_preference_values(struct laxis_environment *env,int64_t text) {
    const int64_t code=decode_preferences(env,text,laxis_reader_layout_tree,laxis_reader_studio_layout_preferences);
    if (code<=0) return code;
    const int64_t mode=(code-2)/2;
    const int64_t key=mode ? layout_mode_symbol(env,mode) : 0;
    if (key<0) return key;
    const int64_t accessory=laxis_native_startup_bool(env,code&1);
    if (accessory<0) return accessory;
    const int64_t tail=laxis_native_startup_pair(env,accessory,0);
    return tail<0 ? tail : laxis_native_startup_pair(env,key,tail);
}

INTERNAL int64_t laxis_native_layout_panel_values(struct laxis_environment *env,int64_t text) {
    void *scratch=NULL;
    int64_t root=0;
    const int64_t parsed=read_preference_document(env,text,laxis_reader_layout_tree,0,&scratch,&root);
    if (parsed<=0) return parsed;
    int64_t result=laxis_environment_begin(env);
    if (result>=0) {
        result=laxis_reader_studio_layout_panel_data(env,scratch,root);
        if (result<1) (void)laxis_environment_rollback(env);
        else {
            const int64_t status=laxis_environment_commit(env);
            if (status<0) {
                (void)laxis_environment_rollback(env);
                result=status;
            }
        }
    }
    free(scratch);
    return result;
}

extern int64_t laxis_reader_studio_layout_datum(struct laxis_environment *,void *,int64_t);

static int64_t layout_read_reply(struct laxis_environment *env,int ok,int64_t value) {
    if (value<0) return value;
    const int64_t flag=laxis_native_startup_bool(env,ok);
    if (flag<0) return flag;
    const int64_t tail=laxis_native_startup_pair(env,value,0);
    return tail<0 ? tail : laxis_native_startup_pair(env,flag,tail);
}

extern int64_t laxis_reader_layout_schema(void *,int64_t);
static int64_t read_layout_value(struct laxis_environment *env,int64_t text,int validate) {
    if (!env || !env->arena || env->open) return -3;
    void *scratch=NULL;
    int64_t root=0;
    const int64_t parsed=read_preference_document(env,text,laxis_reader_layout_one_datum,1,&scratch,&root);
    if (parsed<0 && parsed!=-52) return parsed;
    if (parsed>0 && validate) {
        root=laxis_reader_layout_schema(scratch,root);
        if (root<0) { free(scratch); scratch=NULL; }
    }
    if (scratch) {
        int64_t value=laxis_environment_begin(env);
        if (value<0) { free(scratch); return value; }
        value=laxis_reader_studio_layout_datum(env,scratch,root);
        free(scratch);
        const int64_t reply=layout_read_reply(env,1,value);
        const int64_t status=reply<0 ? reply : laxis_environment_commit(env);
        if (status>=0) return reply;
        (void)laxis_environment_rollback(env);
        if (status!=-52) return status;
    }
    const struct text_view source=laxis_arena_text_view(env->arena,text);
    static const unsigned char oversized[]="layout exceeds 32 KiB";
    static const unsigned char not_text[]="Expected layout source text";
    static const unsigned char invalid[]="Expected one valid layout datum";
    static const unsigned char invalid_layout[]="Invalid layout document; see layout schema";
    const int64_t status=laxis_environment_begin(env);
    if (status<0) return status;
    const int64_t message=!source.data ? laxis_arena_text(env->arena,not_text,sizeof not_text-1) :
        source.length>SOURCE_LIMIT ? laxis_arena_text(env->arena,oversized,sizeof oversized-1) :
        validate && parsed>0 ? laxis_arena_text(env->arena,invalid_layout,sizeof invalid_layout-1) :
        laxis_arena_text(env->arena,invalid,sizeof invalid-1);
    const int64_t result=layout_read_reply(env,0,message);
    const int64_t committed=result<0 ? result : laxis_environment_commit(env);
    if (committed<0) { (void)laxis_environment_rollback(env); return committed; }
    return result;
}


INTERNAL int64_t laxis_native_studio_layout_read(struct laxis_environment *env,int64_t text) {
    return read_layout_value(env,text,0);
}

INTERNAL int64_t laxis_native_studio_layout_validate(struct laxis_environment *env,int64_t text) {
    return read_layout_value(env,text,1);
}

extern int64_t laxis_reader_layout_envelope(void *,int64_t);
extern int64_t laxis_reader_studio_layout_same_datum(void *,int64_t,void *,int64_t,int64_t);

INTERNAL int64_t laxis_native_studio_layout_matches(struct laxis_environment *env,
        int64_t source,int64_t stock,int64_t legacy) {
    if (!env || !env->arena || env->open || (legacy!=0 && legacy!=1)) return -3;
    void *a=NULL,*b=NULL;
    int64_t x=0,y=0;
    const int64_t left=read_preference_document(env,source,laxis_reader_layout_one_datum,1,&a,&x);
    if (left<=0) return left==-53 ? left : laxis_native_startup_bool(env,0);
    if (legacy) x=laxis_reader_layout_envelope(a,x);
    const int64_t right=x<0 ? 0 :
        read_preference_document(env,stock,laxis_reader_layout_one_datum,1,&b,&y);
    const int64_t equal=right>0 && laxis_reader_studio_layout_same_datum(a,x,b,y,0);
    free(b);
    free(a);
    return right==-53 ? right : laxis_native_startup_bool(env,equal);
}

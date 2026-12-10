#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

struct Wire { char *bytes; size_t capacity, used; };
struct Files {
    const char *source, *previous, *active, *marker;
    int seen[128], equal[128], writes[16], count, fail;
    char revision[96];
};

int64_t laxis_reader_boot_override(struct Files *, const char *, size_t, struct Wire *);
int64_t laxis_boot_source_byte(const unsigned char *source, size_t index) { return source[index]; }

static char leaf[80];
static struct Wire leaf_wire={leaf,sizeof leaf-1,0};
struct Wire *laxis_boot_name_wire(struct Files *files) { (void)files; leaf_wire.used=0; return &leaf_wire; }
int64_t laxis_boot_file(struct Files *files, int64_t event, const struct Wire *name, const struct Wire *wire) {
    if(name->used>=sizeof leaf)abort();
    leaf[name->used]=0;
    int slot=-3;
    if(!strcmp(leaf,"studio-active-v239.lxs"))slot=-1;
    else if(!strcmp(leaf,".laxis-native-bundle-id.lxd"))slot=-2;
    else if(sscanf(leaf,"studio-active-before-native-upgrade-%d.lxs",&slot)!=1)abort();
    if(slot<-2 || slot>=128 || event<0 || event>7)abort();
    if(files->fail==event)return -1;
    switch(event) {
    case 0:
        if(slot==-1)return files->active!=NULL;
        if(slot==-2)return files->marker!=NULL;
        return files->seen[slot];
    case 1:return strcmp(files->source,files->active)==0;
    case 2:files->previous=files->active;return 0;
    case 3:return files->equal[slot];
    case 4:
        if(slot<0||files->seen[slot]||!files->previous)abort();
        files->seen[slot]=1;
        files->equal[slot]=1;
        break;
    case 5:files->active=files->source;break;
    case 6:return strlen(files->marker)==wire->used && !memcmp(files->marker,wire->bytes,wire->used);
    case 7:
        if(wire->used>=sizeof files->revision)abort();
        memcpy(files->revision,wire->bytes,wire->used);
        files->revision[wire->used]=0;
        files->marker=files->revision;
        break;
    }
    if(files->count>=16)abort();
    files->writes[files->count++]=(int)event;
    return 0;
}

static int64_t migrate(struct Files *files,size_t capacity) {
    char text[96];
    struct Wire wire={text,capacity,0};
    return laxis_reader_boot_override(files,files->source,strlen(files->source),&wire);
}
#define CHECK(x) do { if (!(x)) { fprintf(stderr,"boot override test line %d failed\n",__LINE__);return 1; } } while(0)
int main(int argc,char **argv) {
    CHECK(argc==3);
    FILE *asset=fopen(argv[1],"rb");
    CHECK(asset);
    static char studio[1048577];
    size_t size=fread(studio,1,sizeof studio,asset);
    CHECK(size>0&&size<sizeof studio&&feof(asset)&&!ferror(asset));
    CHECK(!fclose(asset));
    const char *previous="(def old-release-declaration 1)\n";
    struct Files files={.source=studio,.fail=-1};
    CHECK(migrate(&files,96)==0 && files.count==0); // fresh workspace
    files.active=studio;
    CHECK(migrate(&files,96)==0 && files.count==1 && files.writes[0]==7);
    CHECK(!strcmp(files.revision,argv[2]));
    files.active=previous;
    CHECK(migrate(&files,96)==0 && files.count==1 && files.active==previous); // current custom override

    files=(struct Files){.source=studio,.active=previous,.marker="stale",.fail=-1};
    files.seen[0]=1; files.seen[1]=2;
    CHECK(migrate(&files,96)==0 && files.count==3 && files.previous==previous && files.active==studio);
    CHECK(files.writes[0]==4 && files.writes[1]==5 && files.writes[2]==7 && files.equal[2]);
    CHECK(!strcmp(files.revision,argv[2]));
    CHECK(migrate(&files,96)==0 && files.count==3); // idempotent retry

    files=(struct Files){.source=studio,.active=previous,.marker="stale",.fail=-1};
    files.seen[0]=files.equal[0]=1;
    CHECK(migrate(&files,96)==0 && files.count==2 && files.writes[0]==5 && files.writes[1]==7);

    files=(struct Files){.source=studio,.active=previous,.marker="stale",.fail=-1};
    for(size_t i=0;i<128;++i)files.seen[i]=1;
    CHECK(migrate(&files,96)==-2 && files.count==0 && files.active==previous && !strcmp(files.marker,"stale"));
    CHECK(migrate(&files,1)==-1 && files.count==0 && files.active==previous);
    for(int failure=0;failure<=7;++failure) {
        files=(struct Files){.source=studio,.active=previous,.marker="stale",.fail=failure};
        files.seen[0]=1;
        CHECK(migrate(&files,96)==-1);
        CHECK(!strcmp(files.marker,"stale"));
        if(failure!=7)CHECK(files.active==previous);
        if(failure==5)CHECK(files.count==1 && files.equal[1]); // preserved before active write
    }
    return 0;
}

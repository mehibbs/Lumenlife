#ifndef LL_FOOD_CATALOGUE_H
#define LL_FOOD_CATALOGUE_H

// Value-only contract for solitary lights. No engine state or random stream.
// All weights and component A fractions are in thousandths. IDs are stable,
// nonzero keys in separate source and profile namespaces. Pattern is artwork.
#include <stdint.h>
#include <string.h>

enum { LL_FOOD_VERSION=110001, LL_FOOD_CAP=8, LL_FOOD_ONE=1000, LL_FOOD_SLOTS=320 };
typedef struct { uint16_t id,partA; uint32_t pattern; } LLFoodProfile;
typedef struct { uint16_t profile,weight; } LLFoodChoice;
typedef struct {
    uint16_t id,low,high,count;
    LLFoodChoice choice[LL_FOOD_CAP];
} LLFoodSource;
typedef struct {
    uint32_t version,reverseAt; // zero keeps the two regional distributions fixed
    uint16_t profiles,sources;
    LLFoodProfile profile[LL_FOOD_CAP];
    LLFoodSource source[LL_FOOD_CAP];
} LLFoodCatalogue;
typedef struct { uint32_t version,seed,rules,catalogue; } LLFoodWorld;
typedef struct { LLFoodWorld world; LLFoodCatalogue table; } LLFoodBook;

// Only the tag would accompany a live slot. The Working Shore slot (one
// based), birth tick and generation already exist. Keep exact arrival XY
// in an allocation receipt, outside the rewind ring. Never derive them from
// a later position. A reset of the animal population leaves the tag intact.
typedef struct { uint32_t era; uint16_t source,profile; } LLFoodTag;
typedef struct {
    LLFoodWorld world;
    LLFoodTag tag;
    uint32_t slot,born,generation;
    float originX,originY;
} LLFoodItem;

// Run is an observer identity, separate from deterministic world keys.
// An eater can belong to a later era than the light. Founder birth can be
// negative. Version zero means missing, including for an unobserved meal.
typedef struct {
    LLFoodWorld world;
    uint32_t run,era,tick,actor;
    int32_t birth;
} LLFoodEvent;
enum { LL_FOOD_UNKNOWN=0, LL_FOOD_ABSENT, LL_FOOD_REMAINS, LL_FOOD_MASKED, LL_FOOD_SENT };
typedef struct {
    LLFoodEvent decision;
    LLFoodItem nearest; // may be displaced by remains
    uint32_t state;
    float attenuation,signal; // signal is meaningful only for SENT
} LLFoodCue;
typedef struct {
    float gross,base,ceiling,ordinary,offered,absorbed,saturation,unconverted;
} LLFoodEnergy;
typedef struct {
    LLFoodEvent contact;
    LLFoodItem item;
    float x,y,before,after,habitatDebit;
    LLFoodEnergy energy;
} LLFoodMeal;

static inline const LLFoodProfile *ll_food_profile(const LLFoodCatalogue *table,uint16_t id){
    if(!table||table->version!=LL_FOOD_VERSION||table->profiles>LL_FOOD_CAP)return NULL;
    for(unsigned i=0;i<table->profiles;i++)if(table->profile[i].id==id)return table->profile+i;
    return NULL;
}

// Admit once at creation or verified replay, then keep the result immutable.
// Canonical ID order fixes both weighted draws and the local metadata hash.
// Hashes are diagnostics. Compare the full canonical record on restoration.
static inline int ll_food_open(LLFoodBook *out,uint32_t seed,uint32_t rules,const LLFoodCatalogue *input){
    if(!out||!rules||!input||input->version!=LL_FOOD_VERSION||input->reverseAt>2000000000u||
       !input->profiles||input->profiles>LL_FOOD_CAP||!input->sources||input->sources>LL_FOOD_CAP)return 0;
    LLFoodBook book;
    memset(&book,0,sizeof book);
    LLFoodCatalogue *t=&book.table;
    t->version=input->version;t->reverseAt=input->reverseAt;
    t->profiles=input->profiles;t->sources=input->sources;
    for(unsigned i=0;i<t->profiles;i++){
        LLFoodProfile p=input->profile[i];
        if(!p.id||p.partA>LL_FOOD_ONE)return 0;
        unsigned j=i;
        while(j&&t->profile[j-1].id>p.id){t->profile[j]=t->profile[j-1];j--;}
        if(j&&t->profile[j-1].id==p.id)return 0;
        t->profile[j]=p;
    }
    unsigned low=0,high=0;
    for(unsigned i=0;i<t->sources;i++){
        const LLFoodSource *supply=input->source+i;
        if(!supply->id||!supply->low||!supply->high||!supply->count||supply->count>t->profiles)return 0;
        unsigned j=i;
        while(j&&t->source[j-1].id>supply->id){t->source[j]=t->source[j-1];j--;}
        if(j&&t->source[j-1].id==supply->id)return 0;
        LLFoodSource *dest=t->source+j;
        memset(dest,0,sizeof *dest);
        dest->id=supply->id;dest->count=supply->count;
        dest->low=supply->low;dest->high=supply->high;
        low+=dest->low;high+=dest->high;
        unsigned total=0;
        for(unsigned k=0;k<dest->count;k++){
            LLFoodChoice c=supply->choice[k];
            if(!c.weight||!ll_food_profile(t,c.profile))return 0;
            unsigned n=k;
            while(n&&dest->choice[n-1].profile>c.profile){dest->choice[n]=dest->choice[n-1];n--;}
            if(n&&dest->choice[n-1].profile==c.profile)return 0;
            dest->choice[n]=c;total+=c.weight;
        }
        if(total!=LL_FOOD_ONE)return 0;
    }
    if(low!=LL_FOOD_ONE||high!=LL_FOOD_ONE)return 0;
    const unsigned char *bytes=(const unsigned char *)t;
    uint32_t checksum=2166136261u;
    for(size_t j=0;j<sizeof *t;j++)checksum=(checksum^bytes[j])*16777619u;
    book.world.version=t->version;book.world.seed=seed;
    book.world.rules=rules;book.world.catalogue=checksum;
    *out=book;
    return 1;
}

static inline uint32_t ll_food_mix(uint32_t x){
    x^=x>>16;x*=0x7feb352du;x^=x>>15;x*=0x846ca68bu;return x^(x>>16);
}

// Broad overlapping patches. The sea sets the axis, direction and centre.
// Interpolate across half its length. A uniform table ignores the map.
// Reverse only when assigning a fresh light, never when reading an old one.
static inline unsigned ll_food_region(const LLFoodBook *book,uint32_t born,float x,float y){
    uint32_t key=ll_food_mix(book->world.seed^LL_FOOD_VERSION^0x4d415031u);
    float u=(key&1)?y/1170.f:x/1800.f;
    int start=125+(int)((key>>2)%251u);
    int f=2*((int)(u*LL_FOOD_ONE)-start);
    unsigned high=f<=0?0:f>=LL_FOOD_ONE?LL_FOOD_ONE:(unsigned)f;
    int reverse=book->table.reverseAt&&born>=book->table.reverseAt;
    return ((key&2)!=0)!=reverse?LL_FOOD_ONE-high:high;
}

// Same conservative generation bound as Working Shore, including initial
// paused nudges. Reject invalid coordinates before quantising the map.
static inline int ll_food_placement(uint32_t era,uint32_t slot,uint32_t born,uint32_t generation,float x,float y){
    return slot&&slot<=LL_FOOD_SLOTS&&born<=2000000000u&&era&&era<=born+1&&
           generation&&generation<=4u+2u*born&&x>=0&&x<=1800&&y>=0&&y<=1170;
}

// Only after successful placement of a type 1 light, with its new native
// generation. No rule, profile ID, appearance or actor enters this stream.
static inline int ll_food_assign(const LLFoodBook *book,uint32_t era,uint32_t slot,uint32_t born,
                                 uint32_t generation,float x,float y,LLFoodItem *out){
    if(!book||!out||book->world.version!=LL_FOOD_VERSION||book->table.version!=LL_FOOD_VERSION||
       book->table.sources>LL_FOOD_CAP||!ll_food_placement(era,slot,born,generation,x,y))return 0;
    uint32_t key=ll_food_mix(book->world.seed^LL_FOOD_VERSION^0x464f4f44u);
    key=ll_food_mix(ll_food_mix(key^era)^slot);
    key=ll_food_mix(ll_food_mix(key^born)^generation);
    uint32_t draw=(uint32_t)(((uint64_t)ll_food_mix(key^0x53524331u)*LL_FOOD_ONE*LL_FOOD_ONE)>>32);
    unsigned high=ll_food_region(book,born,x,y);
    for(unsigned i=0;i<book->table.sources;i++){
        const LLFoodSource *supply=book->table.source+i;
        uint32_t weight=supply->low*(LL_FOOD_ONE-high)+supply->high*high;
        if(draw>=weight){draw-=weight;continue;}
        if(supply->count>LL_FOOD_CAP)return 0;
        draw=(uint32_t)(((uint64_t)ll_food_mix(key^0x50524631u)*LL_FOOD_ONE)>>32);
        for(unsigned j=0;j<supply->count;j++){
            LLFoodChoice c=supply->choice[j];
            if(draw>=c.weight){draw-=c.weight;continue;}
            LLFoodTag tag={era,supply->id,c.profile};
            LLFoodItem item={book->world,tag,slot,born,generation,x,y};
            *out=item;
            return 1;
        }
        return 0;
    }
    return 0;
}

// Resolve a receipt against the caller's *current* live slot, or the exact
// archived slot at that tick. No draw on movement, sensing or consumption.
static inline const LLFoodProfile *ll_food_resolve(const LLFoodBook *book,const LLFoodItem *item,
                                                   uint32_t slot,uint32_t born,uint32_t generation,LLFoodTag tag){
    if(!book||!item||book->world.version!=LL_FOOD_VERSION||
       !ll_food_placement(tag.era,slot,born,generation,item->originX,item->originY)||
       memcmp(&item->world,&book->world,sizeof item->world)||memcmp(&item->tag,&tag,sizeof tag)||
       item->slot!=slot||item->born!=born||item->generation!=generation||
       book->table.sources>LL_FOOD_CAP)return NULL;
    for(unsigned i=0;i<book->table.sources;i++){
        const LLFoodSource *source=book->table.source+i;
        if(source->id!=tag.source)continue;
        if(source->count>LL_FOOD_CAP)return NULL;
        for(unsigned j=0;j<source->count;j++)
            if(source->choice[j].profile==tag.profile)return ll_food_profile(&book->table,tag.profile);
        break;
    }
    return NULL;
}

// Account for an actual native gain. Base includes habitat, ceiling is the
// available bound after habitat. Do not infer gain by subtracting rounded
// balances. Neither saturation nor unconverted headroom creates fertility.
static inline int ll_food_account(LLFoodEnergy *out,float gross,float base,float ceiling,
                                  float ordinary,float offered,float absorbed){
    if(!out||!(gross>0&&gross<=15&&base>0&&base<=15*1.24f&&ceiling>=base&&ceiling<=base*1.21f&&
       ordinary>=0&&ordinary<=ceiling&&offered>=0&&offered<=ceiling&&absorbed>=0&&absorbed<=offered))return 0;
    LLFoodEnergy energy={gross,base,ceiling,ordinary,offered,absorbed,offered-absorbed,ceiling-offered};
    *out=energy;
    return 1;
}

#endif

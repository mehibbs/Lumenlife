#ifndef LL_TIP_LINE_H
#define LL_TIP_LINE_H

// Projected study only. The caller owns the rows and the disposable rule
// 110 replay. No observer state belongs in the world or its checkpoints.
#include "../../Source/ThirdParty/Lumen/LumeBlueprint.h"
#include "../../Source/ThirdParty/Lumen/LumeLives.h"
#include <stdint.h>
#include <string.h>

#ifdef __cplusplus
extern "C" {
#endif

enum { LL_TIP_LINE_ABI=111001, LL_TIP_LINE_MUTABLE=1, LL_TIP_LINE_DUPLICATE=2 };
enum { LL_TIP_LINE_NONE=0, LL_TIP_LINE_SPLIT=1, LL_TIP_LINE_LOSS=2 };

// Indexed by serial minus one. One front root per founder. Terminal origin
// is (epoch, key, terminal operation 1), distinct from root operation 0.
// Its source, when copied, is key[0] in the row that introduced key[1].
typedef struct {
    int32_t epoch,admitted,death,parent,root,key[2];
    uint16_t entryAge;
    int8_t halfSpread;
    uint8_t count;
} LLTipLife;

typedef struct {
    uint32_t version,seed,run;
    int arm,capacity,size,alive,epoch,last,through;
    LLTipLife *rows;
} LLTipLine;
typedef struct { LLTipLine *line; const void *world; } LLTipLineWatch;

// Death is exclusive, zero while unknown at this cursor. The two keys and
// signed halfSpread (eighths of radius) are in contact order. The step is
// the eligible dimension proposal before reflection. Silent describes only
// accepted topology with coincident centres, never measured performance.
typedef struct {
    uint32_t version,seed,run,topologyKey,spreadKey;
    int arm,epoch,id,parent,birth,admitted,death,root,pair;
    int count,key[2],copiedFrom[2],halfSpread;
    int proposal,accepted,rejected,lostKey,inherited,step,silent,separationChanged;
} LLTipLineEvent;

static inline int ll_tip_line_init(LLTipLine *line,LLTipLife *rows,int capacity,
                                   uint32_t seed,uint32_t run,int arm){
    if(!line||!rows||capacity<1||!run||
       (arm!=LL_TIP_LINE_MUTABLE&&arm!=LL_TIP_LINE_DUPLICATE))return 0;
    LLTipLine fresh={LL_TIP_LINE_ABI,seed,run,arm,capacity,0,0,0,-1,-1,rows};
    *line=fresh;
    return 1;
}

static inline uint32_t ll_tip_line_mix(uint32_t x){
    x=(x^(x>>16))*0x7feb352du;
    x=(x^(x>>15))*0x846ca68bu;
    return x^(x>>16);
}

// Only immutable birth inputs enter TIP/1. Ordinals 0 and 1 are drawn on
// every bud regardless of the arm, cap, eligibility or previous rejections.
static inline void ll_tip_line_edit(LLTipLineEvent *e){
    uint32_t h=ll_tip_line_mix(e->seed^0x54495001u);
    h=ll_tip_line_mix(h^(uint32_t)e->epoch);
    h=ll_tip_line_mix(h^(uint32_t)e->parent);
    h=ll_tip_line_mix(h^(uint32_t)e->id);
    e->topologyKey=ll_tip_line_mix(h);
    e->spreadKey=ll_tip_line_mix(h^1u);
    uint32_t proposal=e->topologyKey&63u;
    if(proposal==0){
        e->proposal=LL_TIP_LINE_SPLIT;
        if(e->count==1){
            e->key[1]=e->id;
            e->count=2;
            e->accepted=1;
        }else e->rejected=1;
    }else if(proposal==1){
        e->proposal=LL_TIP_LINE_LOSS;
        if(e->count==2){
            unsigned removed=(e->topologyKey>>6)&1u;
            e->lostKey=e->key[removed];
            e->key[0]=e->key[1u-removed];
            e->key[1]=0;
            e->count=1;
            e->accepted=1;
        }else e->rejected=1;
    }
    if(e->count==2&&!(e->accepted&&e->arm==LL_TIP_LINE_DUPLICATE)){
        uint32_t draw=e->spreadKey&15u;
        e->step=draw==0?-1:draw==1?1:0;
        int next=e->inherited+e->step;
        e->halfSpread=next>4||next< -4?e->inherited-e->step:next;
    }
    e->separationChanged=e->halfSpread!=e->inherited;
    e->silent=e->accepted&&!e->separationChanged;
}

// Derive the birth result from its direct parent and original source rows.
// Never walk a lineage or look at the parent's status after this birth.
static inline int ll_tip_line_project(const LLTipLine *line,int id,const LLTipLife *life,
                                      LLTipLineEvent *e){
    memset(e,0,sizeof *e);
    e->version=line->version;e->seed=line->seed;e->run=line->run;e->arm=line->arm;
    e->epoch=life->epoch;e->id=id;e->parent=life->parent;e->pair=1;
    e->admitted=life->admitted;e->birth=life->admitted-life->entryAge;
    if(!e->parent){
        e->root=e->key[0]=id;
        e->count=1;
        return 1;
    }
    if(e->parent<1||e->parent>=id||life->entryAge)return 0;
    const LLTipLife *p=&line->rows[e->parent-1];
    if(p->epoch!=e->epoch||p->admitted>=e->admitted||(p->death&&p->death<=e->admitted)||
       p->root<1||p->root>e->parent||p->key[0]<p->root||p->key[0]>e->parent||
       p->halfSpread< -4||p->halfSpread>4||
       !(p->count==1?(!p->key[1]&&!p->halfSpread):
         (p->count==2&&p->key[0]<p->key[1]&&p->key[1]<=e->parent)))return 0;
    e->root=p->root;e->count=p->count;e->inherited=p->halfSpread;
    e->key[0]=p->key[0];e->key[1]=p->key[1];
    ll_tip_line_edit(e);
    for(int i=0;i<e->count;i++){
        int key=e->key[i];
        if(key==id)e->copiedFrom[i]=p->key[0];
        else if(key!=e->root){
            const LLTipLife *origin=&line->rows[key-1];
            if(origin->epoch!=e->epoch||origin->root!=e->root||origin->admitted>=e->admitted||
               origin->count!=2||origin->key[1]!=key||origin->key[0]<e->root||origin->key[0]>=key)return 0;
            e->copiedFrom[i]=origin->key[0];
        }
    }
    return 1;
}

static inline int ll_tip_line_admit(LLTipLine *line,int tick,const LLBlueprintBirth *b){
    if(!line||line->version!=LL_TIP_LINE_ABI||!b||b->version!=LL_BLUEPRINT_ABI||
       b->rules!=LL_RULE_BLUEPRINT||b->seed!=line->seed||line->size>=line->capacity||
       b->id!=line->size+1||line->alive>=LL_LIVES_SLOTS||tick<=line->through||tick<line->last||
       tick>2000000000||b->birth>tick||b->birth<=tick-24*LL_SHORE_HZ)return 0;
    if(!b->parent){
        // A new era starts on an empty sea. Its founders all enter together.
        if(b->epoch==line->epoch+1){
            if(line->alive||tick==line->last||(!line->size&&tick))return 0;
        }else if(!line->size||b->epoch!=line->epoch||tick!=line->last||
                 line->rows[line->size-1].parent||line->rows[line->size-1].admitted!=tick)return 0;
    }else if(b->epoch!=line->epoch||b->birth!=tick)return 0;
    LLTipLife life={b->epoch,tick,0,b->parent,0,{0,0},(uint16_t)(tick-b->birth),0,0};
    LLTipLineEvent e;
    if(!ll_tip_line_project(line,b->id,&life,&e))return 0;
    life.root=e.root;life.count=(uint8_t)e.count;life.halfSpread=(int8_t)e.halfSpread;
    life.key[0]=e.key[0];life.key[1]=e.key[1];
    line->rows[line->size++]=life;
    line->alive++;line->epoch=b->epoch;line->last=tick;
    return 1;
}

static inline int ll_tip_line_death(LLTipLine *line,int tick,int id){
    if(!line||line->version!=LL_TIP_LINE_ABI||id<1||id>line->size||tick<=line->through||
       tick<line->last||tick>2000000000)return 0;
    LLTipLife *life=&line->rows[id-1];
    if(life->death||life->admitted>=tick||life->epoch!=line->epoch)return 0;
    life->death=tick;line->alive--;line->last=tick;
    return 1;
}

// Pass LLTipLineWatch to ll_lives_init and ll_lives_step. Use finish only
// after a successful call. On interrupted collection discard the partial run.
static inline int ll_tip_line_sink(void *user,int tick,int id,const LLEntry *entry){
    LLTipLineWatch *watch=(LLTipLineWatch *)user;
    if(!watch||!watch->world)return 0;
    if(!entry)return ll_tip_line_death(watch->line,tick,id);
    LLBlueprintBirth b;
    return ll_blueprint_birth(watch->world,id,&b)&&b.id==id&&entry->epoch==b.epoch&&
        entry->parent==b.parent&&entry->birth==b.birth&&ll_tip_line_admit(watch->line,tick,&b);
}

static inline int ll_tip_line_finish(LLTipLine *line,const LLHistory *history){
    if(!line||line->version!=LL_TIP_LINE_ABI||!history||!line->size||
       history->tick<line->last||history->tick<line->through||history->tick>2000000000||
       history->epoch!=line->epoch||history->serial!=line->size||history->count!=line->alive||
       history->deaths!=line->size-line->alive)return 0;
    line->through=history->tick;
    return 1;
}

// IDs 1 through this count are available, including dead lines. Negative
// means unavailable. Internal storage may extend past the requested cursor.
static inline int ll_tip_line_count(const LLTipLine *line,uint32_t run,int cursor){
    if(!line||line->version!=LL_TIP_LINE_ABI||run!=line->run||cursor<0||cursor>line->through)return -1;
    int low=0,high=line->size;
    while(low<high){
        int mid=low+(high-low)/2;
        if(line->rows[mid].admitted<=cursor)low=mid+1;
        else high=mid;
    }
    return low;
}

static inline int ll_tip_line_query(const LLTipLine *line,uint32_t run,int cursor,int id,
                                    LLTipLineEvent *out){
    if(!out)return 0;
    memset(out,0,sizeof *out);
    if(!line||line->version!=LL_TIP_LINE_ABI||run!=line->run||cursor<0||cursor>line->through||
       id<1||id>line->size)return 0;
    const LLTipLife *life=&line->rows[id-1];
    LLTipLineEvent e;
    if(life->admitted>cursor||!ll_tip_line_project(line,id,life,&e)||life->root!=e.root||
       life->count!=e.count||life->key[0]!=e.key[0]||life->key[1]!=e.key[1]||
       life->halfSpread!=e.halfSpread)return 0;
    if(life->death&&life->death<=cursor)e.death=life->death;
    *out=e;
    return 1;
}

#ifdef __cplusplus
}
#endif
#endif

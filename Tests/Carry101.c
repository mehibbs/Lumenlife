// Find a reproducible observation without steering the animal. Require a
// living release, an earlier free hand and two recorded ancestors. The first
// eligible example is illustrative. No test here attributes selection.
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <math.h>
#include "../Source/ThirdParty/Lumen/LumenCore.h"
#include "../Source/ThirdParty/Lumen/LumeLives.h"

enum { LIMIT=28800, MAX_LIVES=65536 };
typedef struct {
    int parent,entered,death,lastFree;
    LLShoreBirth birth;
} Life;
static Life lives[MAX_LIVES];
static LLHistory notes;
static LLLifeWatch watch;
static LLPicture frame;
static int admit(void *user,int tick,int id,const LLEntry *e){
    (void)user;
    assert(id>0&&id<MAX_LIVES);
    Life *r=lives+id;
    if(!e){r->death=tick;return 1;}
    assert(e->shore.version==LL_SHORE_BODY_ABI&&e->shore.hasBias);
    r->parent=e->parent;r->entered=tick;r->birth=e->shore;
    return 1;
}
static void dump(int id){
    Life *r=lives+id;
    printf("life %d parent %d entered %d reach %.8g power %.8g bias %.8g\n",
        id,r->parent,r->entered,r->birth.reach,r->birth.power,r->birth.bias);
}
int main(void){
    void *world=calloc(1,ll_size()),*copy=calloc(1,ll_size());
    assert(world&&copy&&ll_init_rules(world,709,LL_RULE_WORKING_SHORE_V2));
    assert(ll_lives_init(world,&notes,&watch,admit,NULL));
    int seen=0,nonfront=0,tilted=0;
    for(int tick=1;tick<=LIMIT;tick++){
        assert(ll_lives_step(world,&notes,1,&watch,admit,NULL));
        if(!ll_materials(world)->count)continue;
        ll_view(world,&frame);
        if(frame.epoch!=1)break;
        for(int i=0;i<frame.count;i++){
            LLActor *a=frame.actors+i;
            Life *r=lives+a->id;
            if(!a->holding){r->lastFree=tick;continue;}
            int parent=r->parent,grand=lives[parent].parent;
            const LLFrond *p=frame.materials.pieces+a->holding-1;
            if(!grand||p->grabTick!=tick-4||r->lastFree!=p->grabTick-1)continue;
            LLShoreBody b;
            assert(ll_shore_body(world,a->id,&b)&&b.poseValid&&b.scope.complete);
            int otherPair=!nonfront&&b.grip.activePair>=2;
            int visibleTilt=!tilted&&b.supportCount==1&&fabsf(b.tilt)>=.25f;
            if((!otherPair&&!visibleTilt)||b.load<=0)continue;
            ++seen;
            memcpy(copy,world,ll_size());
            for(int dt=1;dt<=LL_SHORE_OUTCOME_TICKS;dt++){
                ll_step(copy,1);
                LLShoreBody next;
                if(!ll_shore_body(copy,a->id,&next))break;
                if(next.grip.activePair){
                    assert(next.grip.reed.slot==a->holding&&next.grip.activePair==b.grip.activePair);
                    continue;
                }
                assert(!next.load&&ll_valid(copy)&&ll_valid(world));
                if(!otherPair&&fabsf(next.tilt-b.tilt)<.25f)break;
                printf("709 tick %d actor %d pair %d/%d reed %d free %d release %d world %u tide %u\n",
                    tick,a->id,b.grip.activePair,b.grip.pairs,a->holding,r->lastFree,tick+dt,
                    ll_hash(world),ll_tide_hash(world));
                printf("load %.8g tilt %.8g support %.8g slip %.8g after tilt %.8g\n",
                    b.load,b.tilt,b.support,b.slip,next.tilt);
                dump(grand);dump(parent);dump(a->id);
                assert(r->birth.bias==b.birth.bias&&r->birth.bias==next.birth.bias);
                nonfront|=otherPair;
                tilted|=visibleTilt&&fabsf(next.tilt-b.tilt)>=.25f;
                if(nonfront&&tilted){free(copy);free(world);return 0;}
                break;
            }
        }
    }
    fprintf(stderr,"No complete illustration, %d candidates\n",seen);
    return 1;
}

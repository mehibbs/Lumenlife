// Serial native controls. Include the implementation to inspect disabled
// storage, force slot reuse and check the exact historical byte boundaries.
#include <assert.h>
#include <stdio.h>
#include "../../Bridge/LumenCore.c"

static LLContext first,second,copy;
static LLHistory notes,checkpoint;
enum { OLD_CONTEXT=2830716, OLD_HISTORY=53660, STAMPS=32 };
_Static_assert(sizeof(World)==2607084 && sizeof(Mote)==9828,"Historical save layout");
_Static_assert(sizeof(LLHistory)==OLD_HISTORY && sizeof(LLPicture)==178180,"Observer layout");
_Static_assert(offsetof(LLContext,shore)==OLD_CONTEXT,"Historical context prefix");
_Static_assert(LL_SHORE_HZ==HZ && LL_SHORE_OUTCOME_TICKS==6*HZ,"Shore time units");

static void disabled(const LLContext *ctx,unsigned int rules){
    LLShoreHashes hashes={1,2,3};
    const LLContext *active=activeContext;
    assert(ll_rules(ctx)==rules&&ll_shore_hashes(ctx,&hashes));
    assert(!hashes.rules&&!hashes.body&&!hashes.lights);
    assert(active==activeContext);
}

static void rejected(LLContext *ctx){
    LLShoreHashes hashes={1,2,3};
    assert(!ll_valid(ctx)&&ll_rules(ctx)==LL_RULE_UNKNOWN);
    assert(!ll_shore_hashes(ctx,&hashes)&&!hashes.rules&&!hashes.body&&!hashes.lights);
}

static void rules_and_resets(void){
    const unsigned int rules[]={LL_RULE_SOCIAL,LL_RULE_REFERENCE,LL_RULE_WILD,LL_RULE_SHORE};
    void (*initMode[])(void *,unsigned int)={ll_init_social,ll_init,ll_init_wild,ll_init_shore};
    assert(!ll_init_rules(NULL,709,LL_RULE_WILD)&&!ll_rules(NULL)&&!ll_rules(&first));
    assert(!ll_shore_hashes(&first,NULL));
    memset(&first,0xff,sizeof first); // caller storage can include dirty alignment bytes
    for(int i=0;i<4;i++){
        memset(&first.shore,0xff,sizeof first.shore);
        assert(ll_init_rules(&first,709,rules[i]));
        initMode[i](&second,709);
        assert(!memcmp(&first,&second,sizeof first)&&ll_valid(&first));
        disabled(&first,rules[i]);
        ll_step(&first,12);
        copy=first;
        assert(!ll_init_rules(&first,306,LL_RULE_WORKING_SHORE_V1));
        assert(!ll_init_rules(&first,306,LL_RULE_UNKNOWN));
        assert(!ll_init_rules(&first,306,LL_SHORE_ABI));
        assert(!memcmp(&first,&copy,sizeof first));
        first.shore.rules=LL_RULE_WORKING_SHORE_V1;
        rejected(&first);
        first=copy;
        first.shore.pair[MAX-1]=1;
        rejected(&first);
        first=copy;
        first.shore.generation[FOOD-1]=1;
        rejected(&first);
        // A legacy checksum alone cannot vouch for a disabled extension.
        assert(ll_hash(&first)==ll_hash(&copy)&&ll_tide_hash(&first)==ll_tide_hash(&copy));
        assert(ll_social_hash(&first)==ll_social_hash(&copy));
    }
    puts("PASS four legacy resets, unsupported rule leaves bytes intact, corrupt disabled state rejected");
}

static void lifecycle(void){
    ll_init_wild(&first,709);
    ll_history_init(&first,&notes);
    // A birth in the last slot, then a death moves the newborn into slot 5.
    first.state.life[29].breed=0;
    first.state.life[29].energy=140;
    first.state.life[5].ageLimit=0;
    ll_history_step(&first,&notes,1);
    assert(first.state.n==30&&first.state.life[5].id==31&&notes.people[5].id==31);
    assert(notes.people[5].parent==30&&notes.births==1&&notes.deaths==1);
    disabled(&first,LL_RULE_WILD);
    for(int i=0;i<first.state.n;i++)first.state.life[i].ageLimit=0;
    ll_history_step(&first,&notes,48);
    assert(!notes.count&&notes.epoch==1);
    ll_history_step(&first,&notes,1);
    assert(notes.epoch==2&&notes.count==30&&notes.people[0].id==32&&ll_valid(&first));
    disabled(&first,LL_RULE_WILD);

    // Leave exactly one single among pearls. Blight removes it, bloom must
    // reuse the same slot at the same tick. Slot and birth alone collide.
    ll_init_wild(&first,709);
    for(int i=0;i<FOOD;i++)first.state.lights[i]=(Light){100,100,2,0};
    Light *one=first.state.lights+FOOD-1;
    one->type=1;
    const Light original=*one;
    assert(ll_nudge(&first,3,100,100)&&!one->type);
    assert(ll_nudge(&first,1,100,100)&&one->type==1&&one->birth==original.birth);
    assert(one->x!=original.x||one->y!=original.y);
    disabled(&first,LL_RULE_WILD);
    puts("PASS simultaneous birth and compaction, extinction and reseed, paused light slot and birth collision");
}

static void controls(void){
    ll_init(&first,306);
    ll_step(&first,3500);
    assert(ll_hash(&first)==2260479629u);
    ll_init_shore(&first,306);
    ll_step(&first,9600);
    assert(ll_hash(&first)==539607571u&&ll_valid(&first));
    assert(ll_init_rules(&first,709,LL_RULE_WILD));
    assert(ll_init_rules(&second,709,LL_RULE_SOCIAL));
    ll_history_init(&first,&notes);
    for(int t=1;t<=9600;t++){
        ll_history_step(&first,&notes,1);
        ll_step(&second,1);
        if(t==9440){copy=first;checkpoint=notes;}
    }
    disabled(&first,LL_RULE_WILD);
    disabled(&second,LL_RULE_SOCIAL);
    assert(ll_valid(&first)&&ll_valid(&second));
    assert(ll_hash(&first)==3312381551u&&ll_tide_hash(&first)==3506400662u&&!ll_social_hash(&first));
    assert(ll_hash(&second)==2582052840u&&ll_tide_hash(&second)==2560111041u&&ll_social_hash(&second)==1353585997u);
    ll_history_step(&copy,&checkpoint,160);
    assert(!memcmp(&copy,&first,sizeof copy)&&!memcmp(&checkpoint,&notes,sizeof notes));
    puts("PASS 306 reference and shore, alternating 709 wild and social hashes at 9600, exact 160-tick replay");
}

int main(void){
    rules_and_resets();
    lifecycle();
    controls();
    assert(ll_size()==sizeof(LLContext)&&ll_state_size()==sizeof(World));
    size_t added=ll_size()-OLD_CONTEXT;
    printf("Context %u (+%zu), history %zu, %d rewind payloads %zu (+%zu) bytes\n",
        ll_size(),added,sizeof(LLHistory),STAMPS,STAMPS*(ll_size()+sizeof(LLHistory)),STAMPS*added);
    return 0;
}

// Fixed pilot and two historical blocks. Follow the rule 100 history in both contexts. A
// one-step enabled fork is discarded before the next opportunity.
#include <assert.h>
#include <stdio.h>
#include "../../LumenCore/LumenCore.c"
#ifdef NDEBUG
#error Assertions required
#endif
static LLContext plain,off,on;
static LLRenewalTick bypass,enabled;
static FILE *summary,*turns;
enum { NONE,UNAVAILABLE,DAMAGED,UNKNOWN,OLD,NEW,STAGES };
static const char *stageName[]={"noUnheldTouch","unavailable","damaged","unknown","alreadyTouching","fresh"};
typedef struct {
    int releases,translations,shortTip,candidates,stage[STAGES],sockets,loose,alive,multiple,forks,bound,interference;
} Census;

static int qualifies(const LLRelease *r){
    return r->center2<sq(LL_RENEWAL_TRAVEL)&&r->tip2>=sq(LL_RENEWAL_TRAVEL);
}
static int linked_to(const LLFrond *p,int slot){
    return p->links[0]==slot||p->links[1]==slot||p->links[2]==slot;
}
static void same_path(void){
    assert(off.shore.rules==LL_RULE_RENEWAL&&plain.shore.rules==LL_RULE_WORKING_SHORE_V1);
    off.shore.rules=LL_RULE_WORKING_SHORE_V1;
    assert(!memcmp(&plain,&off,sizeof plain));
    off.shore.rules=LL_RULE_RENEWAL;
}

// Recover the eligibility state at this release, not after the break
// pass. A peer released later this tick was still held. For unheld
// peers the final pose is correct, but sockets and wear may have changed.
static void at_release(int index,LLFrond *parts){
    const LLMaterials *before=&plain.state.materials,*after=&off.state.materials;
    const LLRelease *r=bypass.release+index;
    for(int j=0;j<after->count;j++){
        LLFrond *p=parts+j;
        *p=after->pieces[j];
        const LLFrond *old=before->pieces+j;
        if(old->born==p->born){
            memcpy(p->links,old->links,sizeof p->links);
            p->broken=old->broken;
        }else{
            memset(p->links,0,sizeof p->links);
            p->broken=0;
        }
    }
    for(int i=index+1;i<bypass.releases;i++)
        parts[bypass.release[i].reed.slot-1].owner=bypass.release[i].mover;
    for(int i=0;i<r->firstLink;i++){
        const LLRenewalLink *l=bypass.link+i;
        assert(l->kind==LL_RENEWAL_JOIN);
        LLFrond *p=parts+l->reed.slot-1,*q=parts+l->peer.slot-1;
        for(int k=0;k<MAT_LINKS;k++)if(!p->links[k]){p->links[k]=l->peer.slot;break;}
        for(int k=0;k<MAT_LINKS;k++)if(!q->links[k]){q->links[k]=l->reed.slot;break;}
    }
    for(int i=bypass.links-1;i>=r->firstLink;i--){
        const LLRenewalLink *l=bypass.link+i;
        parts[l->reed.slot-1].wear=l->wearBefore;
        parts[l->peer.slot-1].wear=l->peerWearBefore;
    }
}
static void inspect(Census *c,int index){
    LLFrond parts[MAT_MAX];
    at_release(index,parts);
    const LLRelease *r=bypass.release+index,*actual=enabled.release+index;
    const LLFrond *p=parts+r->reed.slot-1;
    assert(p->born==r->reed.born&&p->wear==r->wear&&p->angle==r->end.angle&&!p->owner);
    assert(actual->reed.slot==r->reed.slot&&actual->reed.born==r->reed.born&&actual->mover==r->mover);
    assert(actual->tip2==r->tip2&&actual->center2==r->center2&&actual->tipBound==actual->tipEligible);
    LLFrond lift=*p;
    lift.x=r->initial.x;lift.y=r->initial.y;lift.angle=r->initial.angle;
    int best=NONE,n=0,peers[MAT_LINKS]={0};
    const int degree=mat_degree(p);
    for(int j=0;j<off.state.materials.count;j++){
        const LLFrond *q=parts+j;
        float radius=(p->width+q->width)*.5f+2;
        if(p==q||q->owner||!mat_touch(p,q,radius))continue;
        int stage;
        if(p->wet+q->wet<.5f||degree==MAT_LINKS||mat_degree(q)==MAT_LINKS||linked_to(p,j+1))stage=UNAVAILABLE;
        else if(p->broken||q->broken||p->wear>=1||q->wear>=1)stage=DAMAGED;
        else if(q->born>r->heldSince||q->grabTick>q->placed||(q->placed&&q->placed>=r->heldSince))stage=UNKNOWN;
        else if(mat_touch(&lift,q,radius))stage=OLD;
        else{
            stage=NEW;
            if(n<MAT_LINKS-degree)peers[n++]=j+1;
        }
        if(stage>best)best=stage;
    }
    assert(r->tipEligible==n&&!r->tipBound&&!r->joins&&r->oldRevision==r->newRevision);
    int interference=n!=actual->tipBound;
    for(int i=0;i<actual->tipBound;i++){
        const LLRenewalLink *l=enabled.link+actual->firstLink+i;
        assert(l->kind==LL_RENEWAL_JOIN&&!l->repair&&l->wearBefore==l->wearAfter&&l->peerWearBefore==l->peerWearAfter);
        interference|=peers[i]!=l->peer.slot;
    }
    assert(!interference||bypass.releases>1);
    int alive=!(r->flags&(LL_RELEASE_AGE|LL_RELEASE_STARVED));
    c->candidates++;c->stage[best]++;c->sockets+=n;c->multiple+=bypass.releases>1;
    c->loose+=!degree;c->alive+=alive;c->bound+=actual->tipBound>0;c->interference+=interference;
    fprintf(turns,"%u,%d,%d,%d,%d,%d,%d,%d,%d,%d,%u,%.9g,%.9g,%d,%s,%d,%d,%d,%d,%d,%d,%d\n",
        off.seed,off.state.epoch,off.state.tick,r->mover,r->birth,r->reed.slot,r->reed.born,r->oldRevision,
        r->heldSince,degree,r->flags,sqrtf(r->center2),sqrtf(r->tip2),alive,stageName[best],n,peers[0],peers[1],
        peers[2],bypass.releases,actual->tipBound,interference);
}
static void snapshot(const Census *c){
    same_path();
    const World *w=&plain.state;
    LLShoreHashes h;
    assert(ll_valid(&plain)&&ll_valid(&off)&&ll_shore_hashes(&plain,&h));
    assert(c->translations==w->materials.placements&&c->releases==c->translations+c->shortTip+c->candidates);
    int n=0;
    for(int i=0;i<STAGES;i++)n+=c->stage[i];
    assert(n==c->candidates);
    fprintf(summary,"%u,%d,%d,%u,%u,%u,%u,%u,%u,%u,%d,%d,%d,%d,%d,%d,%d,%d,%d,%d,%d,%d,%d,%d,%d,%d,%d,%d,%d\n",
        plain.seed,w->tick,w->epoch,ll_hash(&plain),ll_tide_hash(&plain),ll_social_hash(&plain),
        h.rules,h.body,h.lights,w->rng,w->materials.grips,c->releases,c->translations,c->shortTip,c->candidates,
        c->alive,c->loose,c->stage[NONE],c->stage[UNAVAILABLE],c->stage[DAMAGED],c->stage[UNKNOWN],c->stage[OLD],
        c->stage[NEW],c->sockets,c->forks,c->multiple,c->bound,c->interference,w->materials.repairs);
}
static void pilot(unsigned seed){
    assert(ll_init_rules(&plain,seed,LL_RULE_WORKING_SHORE_V1)&&ll_init_rules(&off,seed,LL_RULE_RENEWAL));
    same_path();
    Census c={0};
    for(int t=1;t<=28800;t++){
        assert(ll_renewal_bypass_step(&off,&bypass)&&bypass.scope.complete&&bypass.scope.tick==t);
        int fork=0;
        for(int i=0;i<bypass.releases;i++){
            const LLRelease *r=bypass.release+i;
            c.releases++;
            if(qualifies(r))fork=1;
            else if(r->center2>=sq(LL_RENEWAL_TRAVEL))c.translations++;
            else c.shortTip++;
        }
        if(fork){
            c.forks++;
            on=plain;
            on.shore.rules=LL_RULE_RENEWAL;
            assert(ll_renewal_step(&on,&enabled)&&enabled.scope.complete&&enabled.scope.tick==t);
            assert(enabled.releases==bypass.releases&&off.state.rng==on.state.rng);
            int added=0;
            for(int i=0;i<bypass.releases;i++)if(qualifies(bypass.release+i)){
                inspect(&c,i);
                added+=enabled.release[i].tipBound;
            }
            if(!added)assert(!memcmp(&on,&off,sizeof on));
        }
        ll_step(&plain,1);
        assert(off.state.rng==plain.state.rng&&off.state.epoch==plain.state.epoch);
        if(t==1920||t==9600||t==11520||t==28800)snapshot(&c);
    }
    printf("Sea %u releases %d tip candidates %d no unheld touch %d fresh %d enabled %d conflicts %d\n",
        seed,c.releases,c.candidates,c.stage[NONE],c.stage[NEW],c.bound,c.interference);
    fflush(stdout);
}
int main(int argc,char **argv){
    const char *blocks[]={"development1","development2","repeat1","repeat2"};
    int block=-1;
    if(argc==2)for(int i=0;i<4;i++)if(!strcmp(argv[1],blocks[i]))block=i;
    assert(argc==1||block>=0);
    assert(!fopen_s(&summary,"Pilot.csv","w")&&summary);
    assert(!fopen_s(&turns,"Turns.csv","w")&&turns);
    fprintf(summary,"seed,tick,epoch,hash,tideHash,socialHash,ruleHash,bodyHash,lightHash,rng,grips,releases,translations,shortTip,candidates,alive,loose,noUnheldTouch,unavailable,damaged,unknown,alreadyTouching,fresh,sockets,forks,multiple,bound,interference,repairs\n");
    fprintf(turns,"seed,epoch,tick,mover,birth,piece,born,revision,heldSince,degree,flags,center,tip,alive,stage,sockets,peer1,peer2,peer3,releases,bound,interference\n");
    const unsigned seeds[]={709,71001,71002,71003,71004};
    if(block<0)for(int i=0;i<5;i++)pilot(seeds[i]);
    else{
        const unsigned first[]={71005,71015,71025,71037,71049};
        for(unsigned seed=first[block];seed<first[block+1];seed++)pilot(seed);
    }
    assert(!ferror(summary)&&!fclose(summary)&&!ferror(turns)&&!fclose(turns));
    return 0;
}

// Completed ordinary ticks. Read actors by serial, including the loss beat
// when the last live slot has already been filled by a different animal.
#include <assert.h>
#include <stdio.h>
#include "../../LumenCore/LumenCore.c"
#ifdef NDEBUG
#error Assertions required
#endif

static LLContext sea,control;
static FILE *timeline,*changes;
static LLRenewalTick history;
typedef struct {int birth,gen,parent;} Life;
static Life lives[256];
typedef struct {int tick,id,p,q;const char *kind;} Stop;
static const Stop finn[]={
    {4968,49,27,115,"placement"},{8267,49,27,115,"death"},
    {9410,105,118,115,"grip"},{10132,105,27,115,"guest"},{10638,105,27,115,"return"},
    {12585,105,118,115,"death"},{12585,105,27,115,"anchor"},
    {12917,148,118,115,"birth"},{13881,148,118,115,"exposure"},{13894,148,118,115,"guest"}
};
static const Stop rejoin[]={
    {7357,52,124,130,"placement"},{7662,52,124,130,"death"},
    {7938,61,130,45,"join"},{7980,61,130,45,"placement"},
    {8686,64,130,45,"guest"},{9853,62,130,45,"guest"},{10632,61,130,45,"death"},
    {10885,98,130,45,"birth"},{11397,98,130,45,"placement"},{11773,109,130,45,"guest"},
    {11856,114,130,45,"placement"},{11995,98,130,45,"break"},{12243,98,130,45,"placement"},
    {12249,98,130,45,"grip"},{12508,109,154,45,"join"},{12561,124,130,45,"birth"},{12613,109,154,45,"death"},
    {12687,98,130,45,"rejoin"},{13210,124,130,45,"exposure"},{13216,124,130,45,"guest"}
};
static Mote *actor(int id){
    for(int i=0;i<s.n;i++)if(s.life[i].id==id)return s.life+i;
    return NULL;
}
static int link_to(const LLFrond *p,int id){
    return p->links[0]==id||p->links[1]==id||p->links[2]==id;
}
static const LLRenewalShade *benefit(int id,int piece){
    for(int i=0;i<history.shades;i++){
        const LLRenewalShade *v=history.shade+i;
        if(v->user==id&&v->reed.slot==piece)return v;
    }
    return NULL;
}
#include "Shade.inc"
static void change(const LLRelease *r,const LLRenewalLink *l){
    const LLShoreReed piece=r?r->reed:l->reed;
    fprintf(changes,"%u,%d,%s,%d,%d,%d,%d,%u,%d,%d,%d,%d,%d,%d,%d,%d,%.9g,%.9g,%.9g,%.9g,%.9g,%.9g\n",
        sea.seed,s.tick,r?l?"join":"release":"break",r?r->mover:0,r?r->birth:0,r?r->heldSince:0,
        r?r->decisionTick:0,r?r->flags:0,piece.slot,piece.born,r?r->priorMaker:0,r?r->oldRevision:l->revision,
        r?r->newRevision:l->revision,l?l->peer.slot:0,l?l->peer.born:0,l?l->peerRevision:0,
        r?r->center2:0,r?r->tip2:0,l?l->wearBefore:r->wear,l?l->wearAfter:r->wear,
        l?l->peerWearBefore:0,l?l->peerWearAfter:0);
}
static void check_changes(const Stop *e){
    int join=!strcmp(e->kind,"join")||!strcmp(e->kind,"rejoin")||(sea.seed==71003&&e->tick==12585&&e->p==118);
    int broken=!strcmp(e->kind,"break");
    if(!join&&!broken&&strcmp(e->kind,"placement"))return;
    const LLFrond *p=s.materials.pieces+e->p-1,*q=s.materials.pieces+e->q-1;
    int found=0;
    for(int i=0;i<history.releases;i++){
        const LLRelease *r=history.release+i;
        if(r->reed.slot!=e->p)continue;
        assert(!broken&&r->mover==e->id&&r->birth==lives[e->id].birth);
        assert(r->reed.born==p->born&&r->newRevision==p->revision&&r->oldRevision+1==p->revision);
        assert(r->end.x==p->x&&r->end.y==p->y&&r->end.angle==p->angle);
        assert(!r->tipBound&&!r->tipEligible);
        if(sea.seed==71003&&s.tick==12585)
            assert(r->flags==(LL_RELEASE_AGE|LL_RELEASE_REJOIN)&&r->decisionTick==12584&&r->heldSince==9410);
        if(sea.seed==71012&&s.tick==12687)
            assert(r->flags==(LL_RELEASE_MOTOR|LL_RELEASE_REJOIN)&&r->decisionTick==12687&&r->heldSince==12249);
        if(!r->joins)change(r,NULL);
        assert(r->firstLink>=0&&r->firstLink+r->joins<=history.links);
        for(int k=0;k<r->joins;k++){
            const LLRenewalLink *l=history.link+r->firstLink+k;
            assert(l->kind==LL_RENEWAL_JOIN&&l->mover==r->mover&&l->birth==r->birth);
            assert(l->reed.slot==e->p&&l->reed.born==p->born&&l->revision==p->revision);
            change(r,l);
        }
        found++;
    }
    assert(found==!broken);
    if(!join&&!broken)return;
    found=0;
    for(int i=0;i<history.links;i++){
        const LLRenewalLink *l=history.link+i;
        int reverse=l->reed.slot==e->q&&l->peer.slot==e->p;
        if(!reverse&&(l->reed.slot!=e->p||l->peer.slot!=e->q))continue;
        assert(l->reed.born==p->born&&l->peer.born==q->born);
        assert((reverse?l->peerRevision:l->revision)==p->revision);
        assert((reverse?l->revision:l->peerRevision)==q->revision);
        if(broken){
            assert(l->kind==LL_RENEWAL_BREAK&&!l->mover);
            change(NULL,l);
        }
        else{
            assert(l->kind==LL_RENEWAL_JOIN&&l->mover==e->id&&l->repair&&!reverse);
            assert(l->wearAfter==l->wearBefore*.79f&&l->peerWearAfter==l->peerWearBefore*.79f);
        }
        found++;
    }
    assert(found==1);
}
static void note(const Stop *e,int before){
    const LLFrond *p=s.materials.pieces+e->p-1,*q=s.materials.pieces+e->q-1;
    Mote *a=actor(e->id);
    const LLBeat *loss=NULL;
    for(int k=1;k<=sea.tide.count;k++){
        const LLBeat *b=sea.tide.beats+(sea.tide.head+LL_BEATS-k)%LL_BEATS;
        if(b->tick!=s.tick)break;
        if(b->a==e->id&&b->kind==LL_LOSS)loss=b;
    }
    const LLExposure *v=a?s.materials.visits+slot(a):NULL;
    const int paid=v&&v->actor==e->id&&v->visited==e->p&&v->visitTick==s.tick;
    Life *life=lives+e->id;
    if(a)*life=(Life){a->birth,a->gen,a->parent};
    assert(s.tick==e->tick-before&&s.epoch==1&&ll_valid(&sea));
    assert(p->born==q->born&&link_to(p,e->q)==link_to(q,e->p));
    assert(a||loss||(before&&!strcmp(e->kind,"birth")&&!life->gen));
    if(loss)assert(life->birth>0&&life->birth<s.tick);
    if(!strcmp(e->kind,"break"))assert(link_to(p,e->q)==before&&p->owner==e->id);
    if(!strcmp(e->kind,"join")||!strcmp(e->kind,"rejoin"))assert(link_to(p,e->q)!=before);
    if(!before){
        check_changes(e);
        if(paid){
            const LLRenewalShade *b=benefit(e->id,e->p);
            assert(b&&b->guest&&b->qualified&&b->birth==life->birth&&b->reed.born==p->born&&b->revision==p->revision);
            assert(b->increment==a->assist&&b->accumulated==v->energy&&b->maker==p->maker);
        }
        if(!strcmp(e->kind,"guest")||!strcmp(e->kind,"return"))assert(paid&&v->visitRevision==p->revision);
        if(!strcmp(e->kind,"death"))assert(loss&&!a);
        if(!strcmp(e->kind,"grip"))assert(p->owner==e->id&&a->holding==e->p&&p->grabTick==s.tick);
        if(!strcmp(e->kind,"birth"))assert(a->birth==s.tick);
        if(!strcmp(e->kind,"placement")||!strcmp(e->kind,"join")||!strcmp(e->kind,"rejoin"))
            assert(!p->owner&&p->placed==s.tick&&p->maker==e->id);
    }
    fprintf(timeline,"%u,%u,%d,%d,%s,%d,%d,%d,%d,%s,%.9g,%.9g,%d,%d,%d,%d,%d,%d,%.9g,%.9g,%.9g,%d,%d,%d,%.9g,%.9g,%d,%d,%.9g,%u,%u\n",
        sea.seed,ll_rules(&sea),s.epoch,s.tick,before?"before":e->kind,e->id,life->birth,life->gen,life->parent,
        a?"alive":loss?(loss->value?"age":"energy"):"absent",
        a?a->x:loss?loss->x:0,a?a->y:loss?loss->y:0,e->p,p->born,p->revision,p->placed,p->maker,p->owner,
        p->x,p->y,p->angle,e->q,q->born,q->revision,q->x,q->y,link_to(p,e->q),paid,
        v&&v->actor==e->id&&v->tick==s.tick&&v->piece==e->p?a->assist:0,ll_hash(&sea),ll_tide_hash(&sea));
}
static void observe(unsigned seed,const Stop *list,int count){
    ll_init_wild(&sea,seed);
    memset(lives,0,sizeof lives);
    double credit=0;
    int first=seed==71003?13881:13210;
    const int release=seed==71003?12585:12687;
    const Stop *last=list+count-1;
    for(int t=1;t<=list[count-1].tick;t++){
        int gap=seed==71012&&t==release-1;
        if(t==release)passive=sea;
        if(gap||t>=first)testStep=sea;
        assert(ll_renewal_step(&sea,&history)&&history.scope.complete);
        age_partner(last->q,release);
        if(gap||t>=first)fixed_step(gap?98:last->id,last->p,last->q,gap);
        assert(history.scope.version==LL_RENEWAL_ABI&&history.scope.seed==seed&&history.scope.rules==LL_RULE_WILD);
        assert(history.scope.tick==t&&history.scope.epoch==1&&history.links==history.joins+history.breaks);
        if(seed==71012&&t>=7938){
            const LLFrond *p=s.materials.pieces+129,*q=s.materials.pieces+44;
            assert(p->born==3953&&q->born==3953&&link_to(p,45)==link_to(q,130));
            assert(link_to(p,45)==(t<11995||t>=12687));
            if(t>=12508)assert(link_to(q,154)&&link_to(s.materials.pieces+153,132));
            if(t>=12687)assert(!p->owner&&p->maker==98&&p->placed==12687&&p->revision==6);
        }
        if(seed==71003&&t>=9410){
            const LLFrond *p=s.materials.pieces+117;
            if(t<12585)assert(actor(105)->holding==118&&p->owner==105&&p->grabTick==9410);
            else assert(!actor(105)&&!p->owner&&p->maker==105&&p->placed==12585&&p->revision==2&&link_to(p,115));
        }
        if(t>=first){
            const Stop *e=list+count-1;
            Mote *a=actor(e->id);
            assert(a&&a->assist>0);
            const LLExposure *v=s.materials.visits+slot(a);
            assert(v->actor==e->id&&v->piece==e->p&&v->tick==t&&v->revision==s.materials.pieces[e->p-1].revision);
            const LLRenewalShade *b=benefit(e->id,e->p);
            assert(b&&b->guest&&b->increment==a->assist&&b->qualified==(t==e->tick));
            credit+=a->assist;
            assert((v->visitTick==t)==(t==e->tick)&&(credit>=.056)==(t==e->tick));
        }
        for(int k=0;k<count;k++)if(t==list[k].tick||t==list[k].tick-1)note(list+k,t<list[k].tick);
    }
    ll_init_wild(&control,seed);
    ll_step(&control,ll_tick(&sea));
    assert(!memcmp(&sea,&control,sizeof sea));
    printf("PASS %u guest #%d cumulative incremental credit %.9f, identical unobserved copy\n",seed,list[count-1].id,credit);
}
int main(void){
    assert(!fopen_s(&timeline,"Timeline.csv","w")&&timeline);
    assert(!fopen_s(&shade,"Shade.csv","w")&&shade);
    assert(!fopen_s(&changes,"Changes.csv","w")&&changes);
    fprintf(changes,"seed,tick,event,mover,birth,heldSince,decisionTick,flags,piece,born,priorMaker,oldRevision,newRevision,peer,peerBorn,peerRevision,center2,tip2,wearBefore,wearAfter,peerWearBefore,peerWearAfter\n");
    fprintf(shade,"seed,tick,actor,piece,peer,x,y,winner,baseCost,raw,increment,offWinner,offShade,priorWinner,priorShade,overOff,overPrior\n");
    fprintf(timeline,"seed,rules,epoch,tick,event,actor,birth,generation,parent,state,actorX,actorY,piece,born,revision,placed,maker,owner,x,y,angle,peer,peerBorn,peerRevision,peerX,peerY,linked,paid,increment,world,tide\n");
    observe(71003,finn,sizeof finn/sizeof *finn);
    observe(71012,rejoin,sizeof rejoin/sizeof *rejoin);
    assert(!ferror(timeline)&&!fclose(timeline));
    assert(!ferror(shade)&&!fclose(shade));
    assert(!ferror(changes)&&!fclose(changes));
    puts("PASS ordinary timeline checkpoints");
    return 0;
}

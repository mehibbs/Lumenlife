// Completed ordinary ticks. Read actors by serial, including the loss beat
// when the last live slot has already been filled by a different animal.
#include <assert.h>
#include <stdio.h>
#include "../../Bridge/LumenCore.c"
#ifdef NDEBUG
#error Assertions required
#endif

static LLContext sea,control;
static FILE *timeline;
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
    for(int t=1;t<=list[count-1].tick;t++){
        ll_step(&sea,1);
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
    fprintf(timeline,"seed,rules,epoch,tick,event,actor,birth,generation,parent,state,actorX,actorY,piece,born,revision,placed,maker,owner,x,y,angle,peer,peerBorn,peerRevision,peerX,peerY,linked,paid,increment,world,tide\n");
    observe(71003,finn,sizeof finn/sizeof *finn);
    observe(71012,rejoin,sizeof rejoin/sizeof *rejoin);
    assert(!ferror(timeline)&&!fclose(timeline));
    puts("PASS ordinary timeline checkpoints");
    return 0;
}

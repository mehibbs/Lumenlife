// Follow the 9.0 social sea. Only the swap replay writes a different memory.
#ifdef NDEBUG
#error Assertions are required
#endif
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include "LumenCore/LumenCore.c"

enum { LIMIT=1024, STOP=30*60*HZ, WINDOW=6*HZ };
enum { IDLE, OBSERVE, REPLAY, SWAP };
enum { GAVE=1, RECEIVED=2, SHARED=4, TOOK=8, LOST=16 };
typedef struct {
    int last,kind,previous,away,seen;
    float x,y;
} Pair;
typedef struct {
    int epoch,tick,id,peer,donor,relation,young;
    Pair past;
    float x,y,ex,ey,distance,energy,reserve,affinity;
    LLSocialMemory own,other;
} Scene;
typedef struct {
    float turn,tap,closest,forward,given,received,taken,lost,food,peerFood,energy,peerEnergy;
    int meals,alive,peerAlive;
} Outcome;
typedef struct {int returns,retained,tested;} Tally;
static LLContext sea,twin,branch;
static Pair pairs[LIMIT][LIMIT];
static Scene pending[MAX],scene;
static Tally group[2];
static Outcome outcome;
static int mode,enrolled,entered,acted,exchanges;
static FILE *open_csv(uint seed,const char *label,const char *header){
    char name[64];FILE *file=NULL;
    sprintf_s(name,sizeof name,"%s-%u.csv",label,seed);
    assert(!fopen_s(&file,name,"w")&&file);
    fprintf(file,"%s\n",header);
    return file;
}
static Mote *living(int id){
    for(int i=0;i<s.n;i++)if(s.life[i].id==id)return s.life+i;
    return NULL;
}
#include "Places.h"

static void note(int id,int peer,int kind,LLBeat e){
    assert(id>0&&peer>0&&id<LIMIT&&peer<LIMIT&&id!=peer);
    Pair *p=&pairs[id][peer];
    if(p->last!=s.tick){
        p->previous=p->kind;
        p->kind=0;
    }
    p->last=s.tick;p->kind|=kind;p->away=0;p->x=e.x;p->y=e.y;
}
static void observe(int head){
    Tide *t=&sea.tide;
    for(int i=head;i!=t->head;i=(i+1)%LL_BEATS){
        LLBeat e=t->beats[i];assert(e.tick==s.tick);
        int kind,reverse;
        if(e.kind==LL_SHARE)kind=reverse=SHARED;
        else if(e.kind==LL_GIVE){kind=GAVE;reverse=RECEIVED;}
        else if(e.kind==LL_TAKE||e.kind==LL_PURSUIT){kind=TOOK;reverse=LOST;}
        else continue;
        note(e.a,e.b,kind,e);note(e.b,e.a,reverse,e);
        remember_site(e);
        exchanges++;
    }
    if(s.tick%(HZ/2))return;
    for(int i=0;i<s.n;i++)for(int j=i+1;j<s.n;j++){
        Mote *a=s.life+i,*b=s.life+j;
        Pair *p=&pairs[a->id][b->id];
        if(!p->last||s.tick<=p->last||d2(a->x,a->y,b->x,b->y)<=sq(300))continue;
        if(!p->away)p->away=pairs[b->id][a->id].away=s.tick;
        offer_site(a,b,p);offer_site(b,a,p);
    }
    follow_sites();
}
static int focal(Mote *a){
    return mode>=REPLAY&&s.tick==scene.tick&&a->id==scene.id&&s.epoch==scene.epoch;
}
static void inspect(Mote *a,LLSocialMemory *m){
    SocialBody *body=social_body(a);
    if(focal(a)){
        assert(!entered++&&m->id==scene.peer&&!memcmp(m,&scene.own,sizeof *m));
        assert(a->energy==scene.energy&&a->x==scene.x&&a->y==scene.y);
        assert(affinity(a,m->id)==scene.affinity);
        int i=0;
        while(i<LL_SOCIAL_SLOTS&&body->peers[i].id!=scene.donor)i++;
        assert(i<LL_SOCIAL_SLOTS);
        LLSocialMemory *other=body->peers+i;
        assert(!memcmp(other,&scene.other,sizeof *other));
        // Retain keys, sighting counters, actual receipts and old affinity.
        // Exchange the outcome traces once. Both records then update normally.
        if(mode==SWAP)for(int j=LL_RECEIVED;j<=LL_TOGETHER;j++){
            float tmp=m->trace[j];m->trace[j]=other->trace[j];other->trace[j]=tmp;
        }
        return;
    }
    if(mode!=OBSERVE)return;
    assert(a->id<LIMIT&&m->id<LIMIT);
    Pair *p=&pairs[a->id][m->id];
    if(!p->away||p->seen||s.tick-p->last<10*HZ)return;
    Mote *peer=living(m->id);assert(peer);
    float dx=peer->x-a->x,dy=peer->y-a->y,d=sq(dx)+sq(dy);
    if(d<sq(40)||d>sq(100))return;
    assert(p->last&&p->last<p->away&&p->away<s.tick);
    int relation=peer->parent==a->id?1:a->parent==peer->id?-1:0;
    Mote *child=relation>0?peer:a;
    Tally *t=group+(relation!=0);
    p->seen=1;t->returns++;
    if(m->lastContact!=p->last)return;
    t->retained++;
    const LLSocialMemory *other=NULL;
    float best=2;
    for(int i=0;i<LL_SOCIAL_SLOTS;i++){
        const LLSocialMemory *v=body->peers+i;
        if(v==m||!v->id||!v->lastContact)continue;
        float gap=fabsf(v->trace[LL_FAMILIAR]-m->trace[LL_FAMILIAR]);
        if(!other||gap<best||(gap==best&&hash(v->id)<hash(other->id))){
            best=gap;other=v;
        }
    }
    if(!other)return;
    t->tested++;
    assert(enrolled<MAX);
    Scene *q=pending+enrolled++;
    *q=(Scene){s.epoch,s.tick,a->id,peer->id,other->id,relation,
        relation&&s.tick-child->birth<maturity(child),*p,a->x,a->y,dx,dy,root(d),
        a->energy,peer->energy,affinity(a,peer->id),*m,*other};
}
static void motor(Mote *a){
    if(!focal(a))return;
    assert(entered==1&&!acted++);
    const float *input=social_body(a)->input;
    assert(input[LL_FAMILIAR]==scene.own.trace[LL_FAMILIAR]);
    for(int j=LL_RECEIVED;j<=LL_TOGETHER;j++)
        assert(input[j]==(mode==SWAP?scene.other.trace[j]:scene.own.trace[j]));
    outcome.turn=a->motor[0];outcome.tap=a->motor[2];
}
// Read amounts at the actual transaction. The event ring reports a drain's
// absorbed credit and only the first eater's share, not both debits and meals.
static void receipt(Mote *a,Mote *b,float amount,int gift){
    if(mode<REPLAY||s.epoch!=scene.epoch)return;
    if(a->id==scene.id&&b->id==scene.peer){
        if(gift)outcome.given+=amount;else outcome.taken+=amount;
    }
    if(b->id==scene.id&&a->id==scene.peer){
        if(gift)outcome.received+=amount;else outcome.lost+=amount;
    }
}
static void meal(Mote *a,Mote *b,float credit){
    if(mode<REPLAY||s.epoch!=scene.epoch)return;
    if(a->id==scene.id&&b->id==scene.peer){outcome.food+=credit;outcome.meals++;}
    if(b->id==scene.id&&a->id==scene.peer)outcome.peerFood+=credit;
}
static Outcome trial(int arm){
    assert(twin.state.tick+1==scene.tick);
    branch=twin;
    mode=arm;entered=acted=0;outcome=(Outcome){0};
    outcome.closest=scene.distance;
    for(int k=0;k<WINDOW;k++){
        ll_step(&branch,1);
        if(!k){
            assert(entered==1&&acted==1);
            if(arm==REPLAY)assert(!memcmp(&branch,&sea,sizeof sea));
        }
        Mote *a=living(scene.id),*peer=living(scene.peer);
        if(a&&peer)outcome.closest=mn(outcome.closest,root(d2(a->x,a->y,peer->x,peer->y)));
        if(k<6&&a)outcome.forward=((a->x-scene.x)*scene.ex+(a->y-scene.y)*scene.ey)/scene.distance;
        if(k==WINDOW-1){
            if(a){outcome.alive=1;outcome.energy=a->energy;}
            if(peer){outcome.peerAlive=1;outcome.peerEnergy=peer->energy;}
        }
    }
    mode=IDLE;
    return outcome;
}
static void write_scene(FILE *rows,uint seed){
    const Scene *q=&scene;
    for(int arm=REPLAY;arm<=SWAP;arm++){
        Outcome v=trial(arm);
        fprintf(rows,"%u,%d,%d,%d,%d,%d,%d,%d,%d,%d,%d,%d,%.9g,%.9g,%.9g,%.9g,%.9g,%.9g,",
            seed,q->epoch,q->tick,q->id,q->peer,q->donor,q->relation,q->young,q->past.last,
            q->past.kind,q->past.previous,q->past.away,q->x,q->y,q->distance,q->energy,q->reserve,q->affinity);
        for(int i=0;i<LL_SOCIAL_INPUTS;i++)fprintf(rows,"%.9g,",q->own.trace[i]);
        for(int i=0;i<LL_SOCIAL_INPUTS;i++)fprintf(rows,"%.9g,",q->other.trace[i]);
        fprintf(rows,"%d,%.9g,%.9g,%.9g,%.9g,%.9g,%.9g,%.9g,%.9g,%d,%.9g,%.9g,%d,%d,%.9g,%.9g\n",
            arm==SWAP,v.turn,v.tap,v.forward,q->distance-v.closest,v.given,v.received,v.taken,v.lost,
            v.meals,v.food,v.peerFood,v.alive,v.peerAlive,v.energy,v.peerEnergy);
    }
}
int main(int argc,char **argv){
    assert(argc==2&&LL_SOCIAL_INPUTS==4);
    uint seed=(uint)strtoul(argv[1],NULL,10);
    assert(seed>=71001&&seed<=71048);
    FILE *rows=open_csv(seed,"Scenes","seed,epoch,tick,id,peer,donor,relation,young,last,kind,previous,away,"
        "x,y,distance,startEnergy,startPeer,affinity,familiar,gift,loss,shared,otherFamiliar,otherGift,otherLoss,otherShared,"
        "swap,turn,tap,forward,closing,given,received,taken,lost,meals,food,peerFood,alive,peerAlive,energy,peerEnergy");
    ll_init_social(&twin,seed);ll_init_social(&sea,seed);
    for(int tick=1;tick<=STOP;tick++){
        int head=sea.tide.head;
        mode=OBSERVE;enrolled=0;
        ll_step(&sea,1);
        mode=IDLE;assert(s.serial<LIMIT);
        observe(head);
        for(int i=0;i<enrolled;i++){scene=pending[i];write_scene(rows,seed);}
        ll_step(&twin,1);
    }
    assert(!fclose(rows)&&ll_valid(&sea)&&ll_valid(&twin)&&!memcmp(&sea,&twin,sizeof sea));
    assert(exchanges==s.gifts+s.raids+s.joins);
    write_sites(seed);
    FILE *f=open_csv(seed,"Audit","seed,tick,epoch,population,births,deaths,exchanges,returns,retained,tested,"
        "familyReturns,familyRetained,familyTested,places,hash,tideHash,socialHash");
    fprintf(f,"%u,%d,%d,%d,%d,%d,%d,",seed,s.tick,s.epoch,s.n,s.births,s.deaths,exchanges);
    for(int i=0;i<2;i++)fprintf(f,"%d,%d,%d,",group[i].returns,group[i].retained,group[i].tested);
    fprintf(f,"%d,%u,%u,%u\n",siteCount,ll_hash(&sea),ll_tide_hash(&sea),ll_social_hash(&sea));
    assert(!fclose(f));
    printf("Sea %u: %d other and %d family swaps, %d place pairs\n",
        seed,group[0].tested,group[1].tested,siteCount);
    return 0;
}

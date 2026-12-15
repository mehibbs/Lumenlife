// Observe unmodified ordinary steps, including the first haul of a new grip.
// No lab flags, engine hooks, replay forks, nudges or observer-generated draws.
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#define WIN32_LEAN_AND_MEAN
#define NOMINMAX
#include <windows.h>
#undef IN
#undef near
#undef far
#include "../../LumenCore/LumenCore.c"
#ifdef NDEBUG
#error This reader requires assertions
#endif

enum { BAND=14, END_TICK=28800 };
static LLContext sea;
static FILE *checks,*pairs,*feeds;
static LLFrond before[MAT_MAX];
static Light prior[FOOD];
typedef struct {
    int seed,epoch,tick,actor,actorBirth,reed,born,revision,grab,light,birth;
    float x0,y0,a0,x1,y1,a1,half,width,offset,x,y,hx,hy,reach;
} Pair;
static Pair pending[MAT_MAX*FOOD];
static int queued;

// The broad phase has deliberately more room than any of the reported
// scales. Check a cell query against an exhaustive centre-path disk test.
// A rotating segment is always inside its half-length disk.
static int head[CELLS],nextLight[FOOD];
static int index_singles(void){
    int count=0;
    memset(head,-1,sizeof head);
    for(int i=0;i<FOOD;i++){
        const Light *p=s.lights+i;
        if(p->type!=1)continue;
        int z=grid(p->x,p->y);
        nextLight[i]=head[z];head[z]=i;count++;
    }
    return count;
}
static int in_disk(double x,double y,double u,double v,double radius,const Light *p){
    double dx=u-x,dy=v-y,r=p->x-x,q=p->y-y,den=dx*dx+dy*dy;
    double t=den?fmin(1,fmax(0,(r*dx+q*dy)/den)):0;
    r-=t*dx;q-=t*dy;
    return r*r+q*q<=radius*radius;
}
static int candidates(float x,float y,const LLFrond *p,byte *found){
    const double bound=p->half+.5*p->width+BAND;
    int lo=grid((float)(fmin(x,p->x)-bound),(float)(fmin(y,p->y)-bound));
    int hi=grid((float)(fmax(x,p->x)+bound),(float)(fmax(y,p->y)+bound));
    memset(found,0,FOOD);
    for(int cy=lo/15;cy<=hi/15;cy++)for(int cx=lo%15;cx<=hi%15;cx++)
        for(int i=head[cy*15+cx];i>=0;i=nextLight[i]){
            assert(!found[i]);found[i]=1;
        }
    int count=0;
    for(int i=0;i<FOOD;i++){
        const Light *q=s.lights+i;
        int inside=q->type==1&&in_disk(x,y,p->x,p->y,bound,q);
        assert(!inside||found[i]);
        found[i]=(byte)inside;
        count+=inside;
    }
    return count;
}
static int expires(int birth,int tick){
    return tick%HZ==0&&tick-birth>86*HZ;
}
// In a wild sea a feed clears type only. Supply comes before contact,
// and no death can refill a light slot after contact. Never guess between
// two coincident consumed lights. Slot numbers in all files are one based.
static int consumed(const LLBeat *e){
    int match=0;
    for(int i=0;i<FOOD;i++){
        const Light *p=s.lights+i;
        if(p->type||p->x!=e->x||p->y!=e->y)continue;
        if(p->birth!=s.tick&&(prior[i].type!=1||expires(p->birth,s.tick)))continue;
        if(match)return 0;
        match=i+1;
    }
    return match;
}
static Mote *living(int id){
    for(int i=0;i<s.n;i++)if(s.life[i].id==id)return s.life+i;
    return NULL;
}

typedef struct {
    int bodyTicks,empty,freeTicks,ready,readyPairs,passedPairs,heldPairs,directPairs;
    int held,still,releases,newHauls,withCandidate,lightTicks,meals,unknownMeals,capped;
    long long comparisons,broad;
    double absorbed,pressure,carry;
    int loads,peakLoad;
} Counts;
static Counts c;
static int freePairs[MAX],freeId[MAX],serial;
// Founders and buds have monotonically increasing serial numbers in wild.
static int haulTicks[65536],peakActor;

// A separate opportunity denominator, frozen at the preceding completed
// tick. Include *every* reachable free reed, even if no grip follows.
// No attempt to infer the hand's choice after movement or competition.
static void enrol(void){
    serial=s.serial;
    c.bodyTicks+=s.n;
    memset(freePairs,0,sizeof freePairs);
    for(int j=0;j<s.n&&s.materials.count;j++){
        Mote *a=s.life+j;
        float x,y;mat_hand(a,&x,&y);
        int any=0;
        if(!a->holding)c.freeTicks++;
        freeId[j]=a->id;
        for(int i=0;i<s.materials.count;i++){
            const LLFrond *p=s.materials.pieces+i;
            if(a->holding){
                if(a->holding!=i+1)continue;
            }else{
                float reach=6.f+9.f*a->reach;
                if(p->owner||d2(p->x,p->y,x,y)>sq(p->half+reach)||
                   mat_separation(x,y,p)>=sq(reach))continue;
                any=1;
            }
            for(int k=0;k<FOOD;k++){
                const Light *q=s.lights+k;
                if(q->type!=1||d2(p->x,p->y,q->x,q->y)>sq(p->half+p->width*.5f+BAND)||
                   mat_separation(q->x,q->y,p)>sq(p->width*.5f+BAND))continue;
                if(a->holding)c.heldPairs++;
                else {c.readyPairs++;freePairs[j]++;}
                c.directPairs+=d2(a->x,a->y,q->x,q->y)<sq(rBody(a)+7);
            }
        }
        c.ready+=any;
    }
}
static void harvest(int n,int oldHead){
    // A full lap would make the ring ambiguous, even if the head repeated.
    assert(sea.tide.beats[sea.tide.head].tick!=s.tick);
    for(int j=0;j<n;j++)if(freePairs[j]){
        const Mote *a=living(freeId[j]);
        if(!a||!a->holding)c.passedPairs+=freePairs[j];
    }
    c.empty+=!s.n;
    for(int i=oldHead;i!=sea.tide.head;i=(i+1)%LL_BEATS){
        const LLBeat *e=sea.tide.beats+i;
        assert(e->tick==s.tick);
        if(e->kind!=LL_FEED)continue;
        int slotId=consumed(e);
        c.meals++;c.unknownMeals+=!slotId;c.capped+=e->value==0;
        c.absorbed+=e->value;
        fprintf(feeds,"%u,%d,%d,%d,%d,%d,%.9g,%.9g,%.9g\n",sea.seed,s.epoch,s.tick,
            slotId,slotId?s.lights[slotId-1].birth:0,e->a,e->x,e->y,e->value);
    }
}
// The following tick supplies geometry only. Exclude newborns of this step,
// who never had a turn, and flag deaths, expiry and the study boundary.
// An eater is established independently by the native feeding record.
static void flush_pairs(int observed,int losses){
    for(int i=0;i<queued;i++){
        const Pair *p=pending+i;
        int present=observed&&!expires(p->birth,p->tick+1);
        int holder=0,others=0,inReach=0;
        float gap=0,x=0,y=0,radius=0;
        if(present){
            assert(p->tick+1==s.tick);
            for(int j=0;j<s.n;j++){
                Mote *a=s.life+j;
                if(a->id>serial)continue;
                float r=rBody(a)+7,d=d2(p->x,p->y,a->x,a->y);
                if(a->id==p->actor){
                    holder=1;gap=root(d)-r;inReach=d<sq(r);
                    x=a->x;y=a->y;radius=r;
                }else others+=d<sq(r);
            }
        }
        fprintf(pairs,"%d,%d,%d,%d,%d,%d,%d,%d,%d,%d,%d,"
            "%.9g,%.9g,%.9g,%.9g,%.9g,%.9g,%.9g,%.9g,%.9g,%.9g,%.9g,%.9g,%.9g,%.9g,"
            "%d,%d,%d,%.9g,%d,%d,%d,%.9g,%.9g,%.9g\n",
            p->seed,p->epoch,p->tick,p->actor,p->actorBirth,p->reed,p->born,p->revision,
            p->grab,p->light,p->birth,p->x0,p->y0,p->a0,p->x1,p->y1,p->a1,p->half,p->width,
            p->offset,p->x,p->y,p->hx,p->hy,p->reach,observed,present,holder,gap,others,losses,
            inReach,x,y,radius);
    }
    queued=0;
}
static void sweeps(int previousHolds,int grips){
    int live=index_singles(),held=0;
    c.lightTicks+=live;
    for(int i=0;i<s.materials.count;i++){
        const LLFrond *p=s.materials.pieces+i;
        if(!p->owner)continue;
        Mote *a=living(p->owner);
        assert(a&&a->holding==i+1);
        int fresh=p->grabTick==s.tick;
        const LLFrond *old=before+i;
        assert(fresh||(p->born==old->born&&old->owner==a->id&&p->grabTick==old->grabTick));
        float x=fresh?p->liftX:old->x,y=fresh?p->liftY:old->y,angle=fresh?p->liftAngle:old->angle;
        c.newHauls+=fresh;held++;
        assert(a->id>0&&a->id<sizeof haulTicks/sizeof *haulTicks);
        if(++haulTicks[a->id]>haulTicks[peakActor])peakActor=a->id;
        c.still+=x==p->x&&y==p->y&&angle==p->angle;
        // Exact additive load terms for retained hauls, before links change.
        int degree=p->born==s.tick?0:mat_degree(old);
        c.pressure+=.011f*sq(mx(0.f,a->grip))/HZ;
        c.carry+=(.028f+.022f*degree)/(HZ*(.66f+.58f*a->power));
        c.loads+=degree;
        byte found[FOOD];
        int count=candidates(x,y,p,found);
        c.broad+=count;c.withCandidate+=count>0;
        for(int j=0;j<FOOD;j++)if(found[j]){
            const Light *q=s.lights+j;
            assert(queued<MAT_MAX*FOOD);
            pending[queued++]=(Pair){(int)sea.seed,s.epoch,s.tick,a->id,a->birth,i+1,p->born,p->revision,
                p->grabTick,j+1,q->birth,x,y,angle,p->x,p->y,p->angle,p->half,p->width,
                p->grabOffset,q->x,q->y,a->x,a->y,rBody(a)+7};
        }
    }
    assert(previousHolds+grips>=held);
    c.releases+=previousHolds+grips-held;
    c.held+=held;c.comparisons+=(long long)held*live;
    if(held>c.peakLoad)c.peakLoad=held;
}
static void checkpoint(void){
    assert(ll_valid(&sea)&&!ll_social_hash(&sea)&&!s.handControl&&!s.materials.controls);
    double energy=0,squares=0;
    int onHand=0;
    for(int i=0;i<s.n;i++){
        double e=s.life[i].energy;
        energy+=e;squares+=e*e;
        onHand+=s.life[i].holding!=0;
    }
    assert(c.releases+onHand==s.materials.grips);
    fprintf(checks,"%u,%d,%u,%u,%u,%d,%d,%d,%d,%d,%d,%d,%d,%d,%d,%d,%d,%d,%d,"
        "%d,%d,%d,%d,%d,%d,%d,%lld,%lld,%d,%d,%d,%.12g,%.12g,%.12g,%d,%d,%.12g,%.12g,%d,%d\n",
        sea.seed,s.tick,ll_hash(&sea),ll_tide_hash(&sea),ll_social_hash(&sea),s.epoch,s.n,
        s.births,s.deaths,c.bodyTicks,c.empty,s.materials.grips,c.freeTicks,c.ready,c.readyPairs,
        c.passedPairs,c.heldPairs,c.directPairs,c.held,c.still,c.releases,onHand,c.newHauls,
        c.withCandidate,c.lightTicks,s.materials.placements,c.comparisons,c.broad,c.meals,
        c.unknownMeals,c.capped,c.absorbed,c.pressure,c.carry,c.loads,c.peakLoad,energy,squares,
        peakActor,haulTicks[peakActor]);
}
static void survey(unsigned seed){
    ll_init_wild(&sea,seed);
    memset(&c,0,sizeof c);
    memset(haulTicks,0,sizeof haulTicks);peakActor=0;
    assert(!queued);
    for(int tick=1;tick<=END_TICK;tick++){
        int n=s.n,head0=sea.tide.head,deaths=s.deaths,grips=s.materials.grips;
        int held=grips-c.releases;
        enrol();
        memcpy(before,s.materials.pieces,sizeof before);
        memcpy(prior,s.lights,sizeof prior);
        ll_step(&sea,1);
        assert(s.tick==tick&&wild_sea());
        harvest(n,head0);
        flush_pairs(1,s.deaths-deaths);
        sweeps(held,s.materials.grips-grips);
        if(tick==1920||tick==9600||tick==11520||tick==END_TICK)checkpoint();
    }
    flush_pairs(0,0);
    printf("Wild %u   %d retained hauls, %lld single-light pairs, %lld inside disk, hashes %u %u\n",
           seed,c.held,c.comparisons,c.broad,ll_hash(&sea),ll_tide_hash(&sea));
}
static FILE *table(const char *name,const char *header){
    FILE *out=NULL;
    assert(!fopen_s(&out,name,"w")&&out);
    fprintf(out,"%s\n",header);
    return out;
}
static void fixtures(void){
    activeContext=&sea;
    s.tick=1600;
    LLFrond reed={.x=120,.y=120,.half=20,.width=8};
    s.lights[0]=(Light){82,120,1,400};
    s.lights[1]=(Light){158,120,1,400};
    s.lights[2]=(Light){158.01f,120,1,400};
    s.lights[3]=(Light){120,120,2,400};
    s.lights[4]=(Light){120,120,0,400};
    s.lights[5]=(Light){120,120,1,400};
    byte take[FOOD];
    assert(index_singles()==4&&candidates(120,120,&reed,take)==3);
    assert(take[0]&&take[1]&&!take[2]&&!take[3]&&!take[4]&&take[5]);
    s.lights[6]=(Light){410,119,1,400};
    assert(index_singles()==5&&candidates(410,119,&reed,take)==5&&take[6]);
    LLBeat e={.x=120,.y=120};
    prior[4]=(Light){120,120,1,400};
    assert(consumed(&e)==5);
    prior[7]=prior[4];s.lights[7]=s.lights[4];
    assert(!consumed(&e));
    s.lights[7]=(Light){120,120,1,1600};
    assert(consumed(&e)==5);
    assert(!expires(0,1376)&&!expires(0,1391)&&expires(0,1392));
    puts("PASS native cells, both ends, transit, exclusion, coincident feeds, slot reuse and expiry");
}
int main(int argc,char **argv){
    assert(argc==2);
    if(!strcmp(argv[1],"Fixtures")){fixtures();return 0;}
    assert(!strcmp(argv[1],"Pilot"));
    SetPriorityClass(GetCurrentProcess(),BELOW_NORMAL_PRIORITY_CLASS);
    ll_init_wild(&sea,709);ll_step(&sea,9600);
    assert(ll_valid(&sea)&&ll_hash(&sea)==3312381551u&&ll_tide_hash(&sea)==3506400662u&&!ll_social_hash(&sea));
    puts("PASS ordinary 709 tick 9600   3312381551 3506400662 0");
    checks=table("Checks.csv","seed,tick,hash,tideHash,socialHash,epoch,population,births,deaths,bodyTicks,emptyTicks,grips,"
        "freeTicks,ready,readyPairs,passedPairs,heldPairs,directPairs,held,still,releases,onHand,newHauls,withCandidate,"
        "lightTicks,placements,comparisons,broad,meals,unknownMeals,zeroValue,absorbed,pressure,carry,links,peakHeld,"
        "energy,squares,peakActor,peakTicks");
    pairs=table("Pairs.csv","seed,epoch,tick,actor,actorBirth,reed,born,revision,grab,light,birth,"
        "x0,y0,a0,x1,y1,a1,half,width,offset,x,y,hx,hy,reach,observed,present,holder,gap,others,losses,"
        "inReach,nextX,nextY,nextReach");
    feeds=table("Feeds.csv","seed,epoch,tick,light,birth,actor,x,y,value");
    for(unsigned seed=71001;seed<=71004;seed++)survey(seed);
    assert(!ferror(checks)&&!fclose(checks));
    assert(!ferror(pairs)&&!fclose(pairs));
    assert(!ferror(feeds)&&!fclose(feeds));
    return 0;
}

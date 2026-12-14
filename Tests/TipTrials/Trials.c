// Run.ps1 prepares a private build with a guarded post-turn hook.
#include <assert.h>
#include <stdio.h>
#include "LumenCore.c"
#include "Core/tip_contact.h"
#ifdef NDEBUG
#error Enable assertions
#endif

enum { TICKS=16, PER_SEA=6, LAST_START=4700, UNITS=9 };
_Static_assert(HZ==TICKS&&UNITS==1+2*LL_BLUEPRINT_LIMIT,"Review the frozen grid");

typedef struct {
    LLBlueprintBody body;
    float pressure,wet,wear;
    int links,died;
    LLShoreEffort paid;
    LLFrond shaft;
} Frame;
typedef struct {
    int number,frames,side;
    LLBlueprintPickup start;
    LLBlueprintTest single[UNITS];
    Frame path[TICKS];
} Input;
static LLContext sea,prior,copy,plain,frozen;
static LLShoreTick ledger;
static Input recording;
static FILE *poses;

static FILE *table(const char *name,const char *columns){
    FILE *out=NULL;
    assert(!fopen_s(&out,name,"wb"));
    assert(fputs(columns,out)>=0);
    return out;
}
static void finish(FILE *file){assert(!ferror(file)&&!fclose(file));}

// ll_blueprint_step supplies the pose. Also retain every available shaft,
// including owners that can change between the step boundary and this turn.
static struct { int id,reed,frame,seen; } capture;
static void trials_observe(Mote *a){
    if(capture.id!=a->id)return;
    assert(activeContext==&copy&&!capture.seen++);
    assert(capture.reed>0&&capture.reed<=s.materials.count);
    if(!capture.frame)frozen=copy;
    const LLFrond *p=s.materials.pieces+capture.reed-1;
    Frame *f=recording.path+capture.frame;
    f->links=mat_degree(p);
    f->wet=p->wet;
    f->wear=p->wear;
    f->pressure=a->grip;
}

static LLShoreEffort charge(int id,int slotNumber,float pressure,int links,float power){
    float positive=pressure>0?pressure:0;
    float grip=.011f*(positive*positive)/16;
    float carry=slotNumber?(.028f+.022f*links)/(16*(.66f+.58f*power)):0;
    return (LLShoreEffort){id,slotNumber,!!slotNumber,grip,carry};
}
static LLShoreEffort payment(const LLShoreTick *tick,int id){
    const LLShoreEffort *found=NULL;
    for(int i=0;i<tick->efforts;i++)if(tick->effort[i].id==id){
        assert(!found);
        found=tick->effort+i;
    }
    assert(found);
    return *found;
}
static const LLShoreHaul *haul(const LLShoreTick *tick,int id){
    for(int i=0;i<tick->hauls;i++)if(tick->haul[i].holder==id)return tick->haul+i;
    return NULL;
}

static void reference(int id,int piece){
    copy=plain=prior;
    for(int j=0;j<TICKS;j++){
        LLBlueprintPickup p;
        Frame *f=recording.path+j;
        capture.id=id;capture.reed=piece;capture.frame=j;capture.seen=0;
        assert(ll_blueprint_step(&copy,id,piece,NULL,&p,&ledger));
        capture.id=0;
        ll_step(&plain,1);
        assert(!memcmp(&copy,&plain,sizeof copy)&&ll_valid(&copy));
        assert(p.observed&&p.scope.complete&&p.scope.rules==110&&p.scope.seed==sea.seed);
        assert(p.scope.tick==ll_tick(&sea)+j&&p.scope.epoch==s.epoch);
        assert(ledger.scope.complete&&ledger.scope.tick==p.scope.tick);
        assert(capture.seen==1&&f->pressure==p.grip&&p.shaft.reed.slot==piece);
        f->paid=payment(&ledger,id);
        f->shaft=s.materials.pieces[piece-1];
        if(!j){
            recording.start=p;
            assert(!memcmp(&copy,&sea,sizeof copy));
            assert(!p.holding&&!p.disabled&&p.grip>.15f&&!p.shaft.owner);
            assert(p.actual.body.pair==1&&p.actual.winner==p.picked);
            assert(!p.picked||p.picked==piece);
            LLBlueprintBirth birth;
            assert(ll_blueprint_birth(&copy,id,&birth)&&birth.applied==32*p.actual.body.d);
            const LLFrond *target=frozen.state.materials.pieces+piece-1;
            assert(p.shaft.x==target->x&&p.shaft.y==target->y&&p.shaft.angle==target->angle);
            assert(target->born==p.shaft.reed.born&&target->revision==p.shaft.revision);
            if(p.picked){
                const LLShoreHaul *h=haul(&ledger,id);
                assert(h&&h->release==LL_SHORE_HELD&&h->pair==1&&h->reed.slot==piece);
                assert(h->grabOffset==p.actual.offset&&h->before.x==target->x&&h->before.y==target->y);
                assert(f->shaft.grabTick==p.scope.tick&&f->shaft.owner==id);
            }
        }
        if(!f->paid.piece||f->paid.piece==piece){
            LLShoreEffort bill=charge(id,f->paid.piece,p.grip,f->links,p.actual.body.power);
            assert(!memcmp(&bill,&f->paid,sizeof bill));
        }
        f->died=!ll_blueprint_body(&copy,id,&f->body);
        recording.frames++;
        if(f->died){
            assert(ll_valid(&copy));
            f->body=p.actual.body;
            break;
        }
        assert(f->body.birth==p.actual.body.birth&&f->body.angle==p.actual.body.angle);
        assert(f->body.radius==p.actual.body.radius&&f->body.stage==p.actual.body.stage);
    }

    for(int i=0;i<UNITS;i++){
        LLBlueprintSwap swap={LL_BLUEPRINT_GROWTH,(i-4)/32.f};
        LLBlueprintPickup p;
        copy=prior;
        assert(ll_blueprint_step(&copy,id,piece,&swap,&p,NULL));
        assert(p.scope.complete&&p.observed&&p.compared&&!memcmp(&copy,&sea,sizeof sea));
        assert(!memcmp(&p.actual,&recording.start.actual,sizeof p.actual));
        recording.single[i]=p.comparison;
    }
}

static void save_pose(const Input *r){
    const LLBlueprintPickup *p=&r->start;
    const LLBlueprintBody *b=&p->actual.body;
    const LLBlueprintShaft *a=&p->shaft;
    const Frame *f=r->path;
    fprintf(poses,"%d,%u,%u,%d,%d,%d,%d,%d,%d,%d,%d,%d,%d,%d,%d,%d,%d,",
        r->number,p->scope.seed,p->scope.rules,p->scope.epoch,b->id,b->birth,p->scope.tick,
        a->reed.slot,a->reed.born,a->revision,p->picked?p->scope.tick:0,b->pair,p->sensedThisTick,
        p->sensed,p->picked,r->frames,f->links);
    fprintf(poses,"%.9g,%.9g,%.9g,%.9g,%.9g,%.9g,%.9g,%.9g,%.9g,%.9g,%.9g,%.9g,",
        b->x,b->y,b->angle,b->radius,b->stage,b->reach,b->power,b->d,b->targetX,b->targetY,b->pickupRadius,p->grip);
    fprintf(poses,"%.9g,%.9g,%.9g,%.9g,%.9g,%.9g,%.9g,%.9g,%.9g\n",
        a->x,a->y,a->angle,a->half,a->width,p->actual.gap,p->actual.offset,f->paid.grip,f->paid.carry);
}

#include "Layouts.inc"
#include "Mechanics.inc"
#include "Free.inc"
#include "Sweep.inc"

static int enrolled,known;
static void enrol(int id,int piece){
    int delta=ll_tick(&sea)-1-ll_tick(&prior);
    assert(delta>=0);
    if(delta)ll_step(&prior,delta);
    memset(&recording,0,sizeof recording);
    recording.number=++enrolled;
    reference(id,piece);
    const LLBlueprintPickup *p=&recording.start;
    if(sea.seed==71038&&p->scope.tick==3857&&id==47){
        assert(piece==157&&p->picked==157&&p->actual.body.d==.0625f&&!recording.single[4].winner);
        adult=p->actual.body;
        known++;
    }else if(sea.seed==71038&&p->scope.tick==4699&&id==52){
        assert(piece==111&&!p->picked&&p->actual.body.d==.0625f&&recording.single[4].winner==111);
        known++;
    }else assert(p->picked==piece);
    save_pose(&recording);
    sweep(&recording,frozen.state.materials.pieces,frozen.state.materials.count,HELD);
    sweep(&recording,frozen.state.materials.pieces,frozen.state.materials.count,FREE);
}

static const struct { uint seed,world,tide,lights,rng; } stops[]={
    {71038,560685661u,3476528419u,3210014819u,1715961374u},
    {71001,3315454273u,771948649u,3968608291u,196679223u},
    {71013,4095762527u,1601869732u,2241990727u,1452167653u}
};
static void observe(int index){
    static LLShoreTick survey;
    uint seed=stops[index].seed;
    assert(ll_init_rules(&sea,seed,LL_RULE_BLUEPRINT));
    ll_step(&sea,1920);
    LLShoreHashes hashes;
    assert(ll_shore_hashes(&sea,&hashes)&&hashes.lights==stops[index].lights);
    assert(ll_hash(&sea)==stops[index].world&&ll_tide_hash(&sea)==stops[index].tide);
    assert(sea.state.rng==stops[index].rng&&!sea.state.materials.grips);
    prior=sea;
    int retained=0,previous=enrolled;
    for(int t=1921;t<=LAST_START;t++){
        assert(ll_shore_step(&sea,&survey)&&survey.scope.complete&&survey.scope.tick==t);
        int extra=seed==71038&&t==3857;
        for(int i=0;i<survey.hauls&&retained<PER_SEA;i++){
            const LLShoreHaul h=survey.haul[i];
            if(h.release!=LL_SHORE_HELD||sea.state.materials.pieces[h.reed.slot-1].grabTick!=t)continue;
            if(h.holder==47)extra=0;
            enrol(h.holder,h.reed.slot);
            retained++;
        }
        if(extra)enrol(47,157);
        if(seed==71038&&t==4699)enrol(52,111);
    }
    printf("PASS rule 110 sea %u, native stop, %d retained starts, %d additional cases\n",
        seed,retained,enrolled-previous-retained);
}

int main(int argc,char **argv){
    assert(argc==1||(argc==2&&!strcmp(argv[1],"reserved")));
    int reserved=argc==2;
    open_results(reserved);
    begin_turns();
    poses=table("Poses.csv","case,seed,rules,era,id,birth,tick,piece,born,revision,gripTick,pair,"
        "sensedThisTick,sensed,picked,frames,links,x,y,angle,radius,stage,reach,power,d,targetX,targetY,"
        "pickupRadius,pressure,shaftX,shaftY,shaftAngle,half,width,gap,offset,grip,carry\n");
    for(int i=0;i<3;i++)observe(i);
    assert(known==2&&enrolled<=20);
    finish(poses);
    end_turns();
    printf("PASS %d poses, nine growth swaps each, every recorded step byte-identical\n",enrolled);
    physical_cases(reserved);
    finish(results);
    return 0;
}

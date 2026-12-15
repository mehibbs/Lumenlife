// Controlled hand targets, native grip, haul, release, binding and guest
// costs. No reed pose or link is assigned after the loose start.
#include <assert.h>
#include <stdio.h>
#include "../../LumenCore/LumenCore.c"
#ifdef NDEBUG
#error Assertions required
#endif
enum { NORMAL=100, ROTATE=105, BYPASS=1, TRANSLATE=0, TURN=1, STRAIGHT=2 };
static LLContext sea,previous,reference;
static LLRenewalTick seen;
static FILE *table;
static int mode,sensed;
static float linkInput;

static void loose(int arm,int farSide,int rocking){
    mode=arm;
    assert(ll_init_rules(&sea,709,arm==NORMAL?LL_RULE_WORKING_SHORE_V1:LL_RULE_RENEWAL));
    s.tick=8192;s.firstLand=3300;s.n=2;s.deaths=s.serial-s.n;
    memset(s.life,0,sizeof s.life);
    memset(s.lights,0,sizeof s.lights);
    memset(sea.tide.bodies,0,sizeof sea.tide.bodies);
    memset(sea.shore.generation,0,sizeof sea.shore.generation);
    memset(sea.shore.pair,0,sizeof sea.shore.pair);
    memset(topo,coast(),sizeof topo);
    for(int i=0;i<s.n;i++){
        Mote *a=s.life+i;
        a->id=i+1;a->gen=1;a->birth=4100;a->energy=70;a->think=20000;a->ageLimit=20000;
        a->gene[0]=a->gene[2]=a->gene[5]=a->power=a->reach=.5f;
        a->motor[1]=-1;a->x=100+100*i;a->y=100;
        sea.shore.pair[i]=1;
    }
    s.materials.count=3;
    for(int i=0;i<3;i++){
        LLFrond *p=s.materials.pieces+i;
        p->x=p->originX=i==0?500:i==1?464:farSide?428:536;
        p->y=p->originY=i==0?500:i==1?540:rocking?510.5f:520;
        p->half=i==2?22:18;p->width=7;p->wet=1;p->wear=.2f;p->born=4300+i;
        for(int j=0;j<i;j++)assert(!mat_touch(p,s.materials.pieces+j,9));
    }
    assert(!s.materials.links&&!s.materials.placements&&ll_valid(&sea));
}
static void advance_fixture(void){
    // Equal empty supply and fixed movement commands in every copy.
    s.rain=0;
    LLContext *ctx=activeContext;
    int tick=s.tick;
    assert(mode==BYPASS?ll_renewal_bypass_step(ctx,&seen):ll_renewal_step(ctx,&seen));
    assert(seen.scope.complete&&seen.scope.tick==tick+1&&seen.scope.rules==ll_rules(ctx));
    assert(!seen.breaks&&s.n==2&&!s.life[1].meals&&ll_valid(ctx));
}
static void at(Mote *a,float x,float y){
    a->x=x;a->y=y;a->vx=a->vy=0;
}
static void hand(float x,float y,float grip){
    Mote *a=s.life;
    at(a,x-rBody(a)*(1.06f+.52f*a->reach),y);
    a->grip=grip;
    advance_fixture();
}
static LLRelease pull(int piece,int tip,int farSide,int omit){
    const LLFrond *p=s.materials.pieces+piece-1;
    float x=p->x+(tip?(farSide?1:-1)*p->half:0),y=p->y;
    float goal=piece==2||tip?500:507;
    float arc=tip==TURN?(farSide?-4.5f:4.5f):0;
    const int steps=piece==2?32:16;
    for(int i=0;i<=steps+12;i++){
        float t=mn(1,i/(float)steps);
        hand(x+arc*t*t,y+(goal-y)*t,omit?0:.85f);
        assert(s.life[0].holding==(omit?0:piece)&&!seen.releases);
        if(!omit)assert(p->owner==1);
    }
    if(!omit){
        // The nearest shaft at the hand need not be the held piece.
        float local[8],dx,dy;
        materials_sense(s.life,local);
        sensed=1+mat_nearest(s.life,92,&dx,&dy);
        linkInput=local[4];
        assert(!mat_degree(p)&&local[5]==1&&sensed>0&&linkInput==mat_degree(s.materials.pieces+sensed-1)/3.f);
    }
    hand(x+arc,goal,-.8f);
    assert(!s.life[0].holding&&!p->owner&&seen.releases==!omit);
    if(omit)return (LLRelease){0};
    const LLRelease r=seen.release[0];
    assert(r.mover==1&&r.reed.slot==piece&&r.reed.born==p->born&&r.flags==LL_RELEASE_MOTOR);
    assert(!s.materials.repairs&&r.breaks==0);
    return r;
}
typedef struct {double credit,first16;float cost;int qualified;} Visit;
static Visit visit(int piece,float x,float y,int ticks){
    Mote *guest=s.life+1;
    Visit v={0};
    float start=guest->energy;
    at(s.life,100,100);
    for(int i=0;i<ticks;i++){
        at(guest,x+.5f*i,y);
        advance_fixture();
        for(int j=0;j<seen.shades;j++){
            const LLRenewalShade *g=seen.shade+j;
            if(g->user!=guest->id||g->reed.slot!=piece)continue;
            assert(g->maker==1&&g->guest&&g->revision==1&&g->birth==guest->birth);
            v.credit+=g->increment;
            if(g->qualified){assert(!v.qualified);v.qualified=s.tick;}
        }
        if(i==15)v.first16=v.credit;
    }
    v.cost=start-guest->energy;
    assert((v.credit>=.056)==!!v.qualified);
    at(guest,200,100);
    return v;
}
typedef struct {
    LLRelease work;
    Visit first,added,earlier;
    unsigned world,tide;
    int contacts,peer,nearest;
    float channel;
} Trial;
static Trial trial(int arm,int tip,int farSide){
    loose(arm,farSide,0);
    LLRelease first=pull(2,0,0,0);
    assert(first.joins==1&&seen.link[0].peer.slot==1&&s.materials.links==1);
    Visit firstUse=visit(2,460,497,16);
    assert(firstUse.qualified);
    previous=sea;
    LLRelease work=pull(3,tip,farSide,0);
    const LLFrond *piece=s.materials.pieces+2,*peer=s.materials.pieces+farSide;
    LLFrond lift=*piece;
    lift.x=work.initial.x;lift.y=work.initial.y;lift.angle=work.initial.angle;
    int contacts=0;
    for(int j=0;j<2;j++){
        const LLFrond *q=s.materials.pieces+j;
        assert(!q->owner&&piece->wet+q->wet>=.5f&&!q->broken&&!mat_touch(&lift,q,9));
        contacts+=mat_touch(piece,q,9);
    }
    assert(contacts==1&&mat_touch(piece,peer,9));
    const int angular=tip==TURN,join=!angular||arm==ROTATE;
    assert((work.center2<sq(LL_RENEWAL_TRAVEL))==angular&&(!angular||work.tip2>=sq(LL_RENEWAL_TRAVEL)));
    assert(work.tipEligible==(angular&&arm!=NORMAL)&&work.tipBound==(angular&&join));
    assert(work.joins==join&&work.newRevision==join&&s.materials.links==1+join&&s.materials.placements==1+join);
    if(join){
        assert(seen.link[0].peer.slot==1+farSide&&!seen.link[0].repair);
        assert(seen.link[0].wearBefore==seen.link[0].wearAfter&&seen.link[0].peerWearBefore==seen.link[0].peerWearAfter);
    }
    if(angular){
        LLFrond flat=*piece;
        flat.angle=lift.angle;
        assert(!mat_touch(&flat,peer,9));
    }
    Visit added=visit(3,534,503,32);
    assert(!!added.qualified==(join&&!farSide));
    activeContext=&previous;
    pull(3,tip,farSide,1);
    Visit earlier=visit(3,534,503,32);
    assert(s.materials.links==1&&!earlier.credit&&s.rng==sea.state.rng);
    activeContext=&sea;
    assert(farSide?earlier.cost==added.cost:earlier.cost>added.cost);
    if(arm==NORMAL)reference=sea;
    else if(arm==BYPASS||!angular){
        reference.shore.rules=LL_RULE_RENEWAL;
        assert(!memcmp(&sea,&reference,sizeof sea));
    }
    return (Trial){work,firstUse,added,earlier,ll_hash(&sea),ll_tide_hash(&sea),contacts,1+farSide,sensed,linkInput};
}
static void rocking(void){
    loose(ROTATE,0,1);
    LLFrond *p=s.materials.pieces+2,*q=s.materials.pieces;
    double travel=0;
    int touches=0;
    for(int i=0;i<24;i++){
        float x=p->x-p->half*cs(p->angle),y=p->y-p->half*sn(p->angle);
        float goal=i%2?510.5f:504.5f;
        for(int k=0;k<=12;k++){
            float w=p->wear,u=q->wear;
            hand(x+(514-x)*mn(1,k/6.f),y+(goal-y)*mn(1,k/6.f),k<12?.8f:-.8f);
            assert(s.life[0].holding==(k<12?3:0)&&p->wear>=w&&q->wear>=u);
            assert(!s.materials.placements&&!s.materials.joins&&!s.materials.repairs&&!s.materials.saved);
        }
        const LLRelease *r=seen.release;
        assert(seen.releases==1&&r->reed.slot==3&&!r->newRevision&&!r->tipEligible&&!r->tipBound);
        assert(r->tip2<100&&r->center2<100);
        travel+=sqrtf(r->tip2);
        touches+=mat_touch(p,q,9);
    }
    assert(touches==12&&travel>70&&p->wear>.2f);
    printf("PASS 24 small releases, %d touching, summed tip travel %.4f, wear %.6f, zero placements and repairs\n",touches,travel,p->wear);
}
int main(void){
    assert(!fopen_s(&table,"Placement.csv","w")&&table);
    fprintf(table,"motion,side,arm,contacts,peer,nearest,linkInput,center,tip,eligible,bound,joins,firstCredit,firstPaid,credit16,credit32,paid,priorCost,cost,overPrior,overBypass,world,tide\n");
    rocking();
    for(int tip=TRANSLATE;tip<=STRAIGHT;tip++)for(int farSide=0;farSide<2;farSide++){
        Trial rows[3];
        rows[0]=trial(NORMAL,tip,farSide);
        rows[1]=trial(BYPASS,tip,farSide);
        rows[2]=trial(ROTATE,tip,farSide);
        const char *label=tip==TRANSLATE?"center":tip==TURN?"arc":"straight";
        for(int i=0;i<3;i++){
            Trial v=rows[i];
            LLRelease r=v.work;
            assert(r.center2==rows[0].work.center2&&r.tip2==rows[0].work.tip2&&v.earlier.cost==rows[0].earlier.cost);
            float delta=rows[1].added.cost-v.added.cost;
            if(tip==TURN&&!farSide&&i==2)assert(delta>0&&delta<.056f);
            else assert(!delta);
            fprintf(table,"%s,%s,%s,%d,%d,%d,%.9g,%.9g,%.9g,%d,%d,%d,%.9g,%d,%.9g,%.9g,%d,%.9g,%.9g,%.9g,%.9g,%u,%u\n",
                label,farSide?"far":"near",i==0?"100":i==1?"bypass":"105",v.contacts,v.peer,v.nearest,v.channel,sqrtf(r.center2),sqrtf(r.tip2),
                r.tipEligible,r.tipBound,r.joins,v.first.credit,v.first.qualified,v.added.first16,v.added.credit,v.added.qualified,
                v.earlier.cost,v.added.cost,v.earlier.cost-v.added.cost,delta,v.world,v.tide);
        }
    }
    assert(!ferror(table)&&!fclose(table));
    puts("PASS sequential additions, translation, tip bypass, mirrored contact, earlier structure and fixed guest route");
    return 0;
}

// Run.ps1 builds this against a private copy of the native core. Only the
// source of the hand coordinates varies. The policy and all mechanics run
// through the same code as an ordinary sea.
#include <assert.h>
#include <stdio.h>
#include "LumenCore.c"
#include "Core/shore_body.h"
#ifdef NDEBUG
#error Body checks require assertions
#endif

static LLContext sea,control;
static int callsChecked;
// Test-only binding scoped to one life in sea. Replaying this fixture needs
// both the native checkpoint and the binding. The control always uses 1.
typedef struct {int epoch,id,birth,pair;} Binding;
static Binding binding;
static int bound_pair(const Mote *a){
    if(activeContext==&sea&&binding.epoch==s.epoch&&binding.id==a->id&&binding.birth==a->birth)
        return binding.pair;
    return SHORE_FRONT_PAIR;
}

static void mat_hand(const Mote *a,float *x,float *y){
    if(activeContext==&control){
        reference_hand(a,x,y);
        return;
    }
    ShoreBodyMap map;
    assert(shore_body_map(a,bound_pair(a),&map));
    *x=map.targetX;
    *y=map.targetY;
    if(map.gripPair!=SHORE_FRONT_PAIR)return;
    float u,v;
    reference_hand(a,&u,&v);
    assert(!memcmp(x,&u,sizeof u)&&!memcmp(y,&v,sizeof v));
    callsChecked++;
}

static void geometry(void){
    ll_init_wild(&sea,709);
    Mote *a=s.life;
    s.tick=51*HZ;
    float angles[]={-PI,-1.2f,0,.77f,PI};
    float reach[]={.03f,.5f,.97f};
    for(int count=2;count<=4;count++){
        a->gene[2]=a->gene[5]=.2f+.3f*(count-2);
        int adult=maturity(a);
        int age[]={0,adult/2,adult-1,adult,adult+1};
        for(int i=0;i<5;i++)for(int j=0;j<5;j++)for(int k=0;k<3;k++){
            a->birth=s.tick-age[i];
            a->angle=angles[j];
            a->reach=reach[k];
            ShoreBodyMap map;
            assert(shore_body_map(a,SHORE_FRONT_PAIR,&map));
            assert(map.version==SHORE_BODY_VERSION&&map.pairs==count&&map.gripPair==1);
            assert(map.radius==shoreRadius(a)&&map.pickupRadius==6.f+9.f*a->reach);
            assert(map.hip[0].forward==.49f+.105f*a->gene[0]&&map.hip[0].side==.53f);
            assert(map.hip[count-1].forward==-map.hip[0].forward);
            for(int n=1;n<count;n++){
                ShoreBodyMap other;
                assert(shore_body_map(a,n+1,&other)&&other.gripPair==n+1);
                assert(map.hip[n].forward<map.hip[n-1].forward);
                float shift=map.radius*(map.hip[n].forward-map.hip[0].forward);
                assert(fabsf(other.targetX-map.targetX-shift*cs(a->angle))<.0002f);
                assert(fabsf(other.targetY-map.targetY-shift*sn(a->angle))<.0002f);
            }
            for(int n=count;n<4;n++)assert(!map.hip[n].forward&&!map.hip[n].side);
            float x,y;
            mat_hand(a,&x,&y);
            assert(map.targetX==x&&map.targetY==y);
        }
        ShoreBodyMap map,empty={0};
        assert(!shore_body_map(a,0,&map)&&!memcmp(&map,&empty,sizeof map));
        assert(!shore_body_map(a,count+1,&map)&&!memcmp(&map,&empty,sizeof map));
    }
    ShoreBodyMap map;
    a->gene[2]=a->gene[5]=1.f;
    assert(!shore_body_map(a,1,&map));  // count would exceed the available pairs
    a->gene[5]=NAN;
    assert(!shore_body_map(a,1,&map));
    puts("PASS 225 front and 450 alternate targets across 2-4 pairs, growth, reach and heading");
}

static void historical(void (*start)(void *,uint),uint seed,uint world,uint tide,uint social){
    start(&sea,seed);
    callsChecked=0;
    ll_step(&sea,9594);
    control=sea;
    ll_step(&control,6);
    ll_step(&sea,6);
    assert(callsChecked>0&&ll_valid(&sea)&&!memcmp(&sea,&control,sizeof sea));
    for(int i=0;i<s.n;i++){
        const Mote *a=s.life+i;
        ShoreBodyPose pose;
        assert(shore_body_pose(a,SHORE_FRONT_PAIR,&pose));
        assert(pose.piece==a->holding&&pose.activePair==!!a->holding);
        assert(pose.grip==a->grip&&pose.decisionTick==(a->palm.decisions?a->think-6:0));
        assert(!memcmp(pose.local,a->palm.local,sizeof pose.local));
    }
    assert(!memcmp(&sea,&control,sizeof sea));
    assert(ll_hash(&sea)==world&&ll_tide_hash(&sea)==tide&&ll_social_hash(&sea)==social);
    printf("PASS %u tick 9600, %d hand calls, hashes %u %u %u\n",seed,callsChecked,world,tide,social);
}

// Fixed controls and a single vertical reed. All comparisons start on
// identical geometry unless the test explicitly changes a coordinate.
static Mote *arrange(float x,float y){
    ll_init_wild(&sea,709);
    binding=(Binding){0};
    s.tick=50*HZ+1;
    s.firstLand=HZ;
    s.n=1;
    memset(s.lights,0,sizeof s.lights);
    Mote *a=s.life;
    a->gene[0]=a->gene[2]=a->gene[5]=.5f;
    a->reach=a->power=.5f;
    a->x=480;a->y=360;a->angle=0;
    a->energy=64;a->birth=0;a->think=s.tick+6;
    a->grip=.8f;a->motor[1]=.8f;
    s.materials.count=1;
    LLFrond *p=s.materials.pieces;
    p->x=x;p->y=y;p->half=20;p->width=8;p->wet=.7f;p->angle=.5f*PI;
    p->born=s.tick;
    materials_begin();
    return a;
}

static void pickup(void){
    Mote *a=arrange(504,360);
    a->birth=s.tick;
    assert(materials_drag(a)==1&&!a->holding);
    a->birth=s.tick-maturity(a);
    a->reach=.03f;
    assert(materials_drag(a)==1&&!a->holding);
    a->reach=.5f;
    assert(materials_drag(a)<1&&a->holding);

    a=arrange(496,370.5f);
    LLFrond *p=s.materials.pieces;
    p->angle=0;
    assert(materials_drag(a)==1&&!a->holding);  // exactly at the pickup radius
    p->y-=.01f;
    a->grip=.15f;
    assert(materials_drag(a)==1&&!a->holding);
    a->grip=.151f;
    assert(materials_drag(a)<1&&a->holding);
    a->grip=-.14f;
    materials_end();
    assert(a->holding);
    s.tick++;materials_begin();
    a->grip=-.141f;
    materials_end();
    assert(!a->holding&&!p->owner);
    puts("PASS juvenile miss, mature pickup, short reach and strict grip boundaries");
}

static void pull(void){
    float drag[2],slip[2],cost[2];
    for(int i=0;i<2;i++){
        Mote *a=arrange(504,360);
        LLFrond *p=s.materials.pieces;
        a->power=i?.97f:.03f;
        drag[i]=materials_drag(a);
        ShoreBodyPose pose;
        assert(shore_body_pose(a,1,&pose)&&pose.activePair==1&&pose.piece==1);
        assert(drag[i]==1.f/(1+.135f*pose.load));
        cost[i]=materials_cost(a,0);
        a->x+=12;
        materials_end();
        assert(a->holding&&p->slipX>0);
        slip[i]=p->slipX;
        s.tick++;materials_begin();
        a->x+=30;
        materials_end();
        assert(shore_body_pose(a,1,&pose)&&pose.activePair==i);
        assert(!!p->owner==i);  // only the stronger grasp survives the same stretch
    }
    assert(drag[1]>drag[0]&&slip[1]>slip[0]&&cost[1]<cost[0]);
    printf("PASS power .03/.97 speed factors %.6f/%.6f, haul %.6f/%.6f, weak grasp lost\n",
           drag[0],drag[1],slip[0],slip[1]);
}

static void invalid_contact(void){
    Mote *a=arrange(504,360);
    LLFrond *p=s.materials.pieces;
    p->born=0;
    assert(materials_drag(a)<1);
    materials_end();
    ShoreBodyPose pose,empty={0};
    assert(shore_body_pose(a,1,&pose)&&pose.piece==1&&pose.born==0);
    p->owner++;
    assert(!shore_body_pose(a,1,&pose)&&!memcmp(&pose,&empty,sizeof pose));
    p->owner=a->id;
    p->born=++s.tick; // same slot after the recorded pickup
    assert(!shore_body_pose(a,1,&pose));
    p->born=0;
    p->slipY=NAN;
    assert(!shore_body_pose(a,1,&pose));
    p->slipY=0;
    p->grabOffset=p->half+1;
    assert(!shore_body_pose(a,1,&pose));
    p->grabOffset=0;
    a->holding=MAT_MAX+1;
    assert(!shore_body_pose(a,1,&pose));
    puts("PASS birth tick zero, stale owner, replaced reed, invalid slip, offset and slot");
}

static void alternate(void){
    static struct {LLContext world; Binding binding;} saved;
    Mote *first=arrange(484,367);
    Mote *a=s.life+1;
    s.n=2;
    *a=*first;
    a->id=2;
    first->x=120;first->y=120;first->energy=0;first->grip=0;
    // Keep the same initial drive in both copies. At the next real decision
    // the holding sensor alone supplies a negative grip preference.
    memset(&a->palm,0,sizeof a->palm);
    a->palm.policy[0][5]=a->palm.origin[0][5]=-2;
    binding=(Binding){s.epoch,a->id,a->birth,2};
    control=sea;
    float middle[8],front[8];
    materials_sense(a,middle);
    ll_step(&control,0);
    materials_begin();
    materials_sense(s.life+1,front);
    assert(front[6]==0&&middle[6]>0&&middle[0]>front[0]);
    ll_step(&control,1);
    assert(s.n==1&&s.life[0].id==2&&!s.life[0].holding);
    ll_step(&sea,1);
    a=s.life;
    assert(s.n==1&&a->id==2&&bound_pair(a)==2&&ll_valid(&sea));
    assert(a->x>480&&a->x<control.state.life[0].x&&s.rng==control.state.rng);
    LLFrond *p=s.materials.pieces;
    ShoreBodyPose held,replay;
    assert(shore_body_pose(a,bound_pair(a),&held));
    assert(held.map.pairs==3&&held.map.hip[1].forward==0&&held.map.hip[1].side==.53f+.07f);
    assert(held.activePair==2&&held.piece==1&&p->owner==2&&held.born==p->born);
    assert(held.grabTick==s.tick&&held.offset<0&&held.offset==p->grabOffset);
    assert(held.slipX==p->slipX&&held.slipX>0&&held.slipY==p->slipY&&p->torque!=0);
    assert(held.x==p->x+p->grabOffset*cs(p->angle)&&held.x!=held.map.targetX);
    assert(held.y==p->y+p->grabOffset*sn(p->angle));
    saved.world=sea;saved.binding=binding;
    ll_step(&sea,5);
    assert(ll_valid(&sea)&&a->x>saved.world.state.life[0].x);
    ShoreBodyPose released;
    assert(shore_body_pose(a,bound_pair(a),&released));
    assert(released.map.gripPair==2&&!released.activePair&&!released.piece&&!p->owner);
    assert(!released.x&&!released.y&&!released.load&&!released.offset);
    assert(released.decisionTick==s.tick&&released.local[5]==1&&released.grip<-.14f);
    control=sea;
    binding=(Binding){0};
    assert(bound_pair(a)==SHORE_FRONT_PAIR);
    sea=saved.world;binding=saved.binding;
    assert(shore_body_pose(a,bound_pair(a),&replay)&&!memcmp(&held,&replay,sizeof held));
    for(int i=0;i<5;i++)ll_step(&sea,1);
    assert(!memcmp(&sea,&control,sizeof sea));
    assert(shore_body_pose(a,bound_pair(a),&replay)&&!memcmp(&released,&replay,sizeof released));
    printf("PASS pair 2 held at (%.4f, %.4f), target (%.4f, %.4f), pair 1 missed, identical replay through release\n",
           held.x,held.y,held.map.targetX,held.map.targetY);
}

int main(void){
    geometry();
    historical(ll_init_shore,306,539607571u,0,0);
    historical(ll_init_wild,709,3312381551u,3506400662u,0);
    historical(ll_init_social,709,2582052840u,2560111041u,1353585997u);
    pickup();
    pull();
    invalid_contact();
    alternate();
    printf("Derived map %zu bytes, pose %zu bytes\n",sizeof(ShoreBodyMap),sizeof(ShoreBodyPose));
    return 0;
}

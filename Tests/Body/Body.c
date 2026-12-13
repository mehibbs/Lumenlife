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

static void mat_hand(const Mote *a,float *x,float *y){
    if(activeContext==&control){
        reference_hand(a,x,y);
        return;
    }
    ShoreBodyMap map;
    assert(shore_body_map(a,SHORE_FRONT_PAIR,&map));
    *x=map.targetX;
    *y=map.targetY;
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
            for(int n=1;n<count;n++)assert(map.hip[n].forward<map.hip[n-1].forward);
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
    puts("PASS 225 front targets across 2-4 pairs, growth, reach and heading");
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

int main(void){
    geometry();
    historical(ll_init_shore,306,539607571u,0,0);
    historical(ll_init_wild,709,3312381551u,3506400662u,0);
    historical(ll_init_social,709,2582052840u,2560111041u,1353585997u);
    printf("Derived map %zu bytes, pose %zu bytes\n",sizeof(ShoreBodyMap),sizeof(ShoreBodyPose));
    return 0;
}

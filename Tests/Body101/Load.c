#include <assert.h>
#include <stdio.h>
#include "../../Bridge/LumenCore.c"
#include "../../Bridge/Core/shore_load.h"
#ifdef NDEBUG
#error Enable assertions for the load fixtures
#endif

static LLContext sea;
static int close_enough(float x,float y){return fabsf(x-y)<.00001f;}

static ShoreLoadBody make_body(int pairs,float bias,float juvenile){
    Mote *a=s.life;
    a->x=480;a->y=360;a->angle=0;
    a->reach=a->power=.5f;
    a->gene[0]=a->gene[2]=.5f;
    a->gene[5]=.5f+.4f*(pairs-3);
    a->birth=s.tick-(int)((1-juvenile)*maturity(a));
    ShoreBodyMap map;
    ShoreLoadBody b;
    assert(shore_body_map(a,1,&map)&&map.pairs==pairs);
    assert(shore_load_build(a,&map,bias,tide_juvenile(a),&b));
    return b;
}
static LLFrond shaft(const ShoreLoadBody *b,int key){
    LLFrond p={0};
    p.x=b->pair[key-1].targetX;p.y=b->pair[key-1].targetY;
    p.half=20;p.width=8;p.angle=PI*.5f;p.owner=b->id;
    return p;
}

static void allocation(void){
    for(int n=2;n<=4;n++){
        ShoreLoadBody neutral=make_body(n,0,0);
        ShoreLoadBody front=make_body(n,1,0),rear=make_body(n,-1,0);
        for(int i=0;i<n;i++){
            ShoreBodyMap old;
            assert(shore_body_map(s.life,i+1,&old));
            assert(neutral.pair[i].targetX==old.targetX&&neutral.pair[i].targetY==old.targetY);
            assert(neutral.pair[i].pickupRadius==old.pickupRadius);
            assert(close_enough(front.pair[i].share,rear.pair[n-i-1].share));
            assert(close_enough(front.pair[i].strength,rear.pair[n-i-1].strength));
        }
        assert(front.pair[0].span>rear.pair[0].span&&front.pair[n-1].span<rear.pair[n-1].span);
        for(int k=-4;k<=4;k++){
            ShoreLoadBody b=make_body(n,.25f*k,0);
            float total=0;
            for(int i=0;i<n;i++){
                const ShoreLoadPair *pair=b.pair+i;
                assert(pair->share>0&&pair->share<1);
                total+=pair->share;
                LLFrond p=shaft(&b,i+1);
                ShoreLoadPose pose;
                assert(shore_load_pose(&b,i+1,&p,.6f,0,0,&pose));
                assert(!pose.foot[i].support&&!pose.foot[i].stroke);
                assert(close_enough(pose.support+pose.stroke+pair->share,1));
                assert(pose.propulsion>0&&pose.propulsion<=1-pair->share);
            }
            assert(close_enough(total,1));
        }
    }
    puts("PASS 2-4 pairs, constant capacity, mirrored allocation, neutral adult targets, held-pair exclusion");
}

static void contacts(void){
    ShoreLoadBody b=make_body(3,0,0);
    LLFrond p=shaft(&b,3);
    p.owner=0;p.y+=6;
    ShoreLoadContact best={0},reverse={0};
    for(int i=1;i<=3;i++)shore_load_contact(&b,i,&p,4,&best);
    for(int i=3;i>=1;i--)shore_load_contact(&b,i,&p,4,&reverse);
    assert(!memcmp(&best,&reverse,sizeof best));
    assert(best.pair==3&&best.reachable&&close_enough(best.offset,-6));
    assert(shore_load_binding(&b,0,&best)==3&&shore_load_binding(&b,2,&best)==2);
    assert(shore_load_binding(&b,0,NULL)==0);
    assert(shore_load_contact(&b,3,&p,2,&best)&&best.piece==2);
    p.owner=b.id+1;
    assert(!shore_load_contact(&b,3,&p,1,&best));
    assert(!shore_load_contact(&b,4,&p,1,&best));
    p.owner=0;
    b.pair[1]=b.pair[2]; // exact geometric tie, lower pair wins
    assert(shore_load_contact(&b,2,&p,2,&best)&&best.pair==2);
    best=(ShoreLoadContact){0};
    p.angle=0;p.y=b.y+b.pair[2].pickupRadius;
    assert(shore_load_contact(&b,3,&p,1,&best)&&!best.reachable);
    p.y-=.01f;
    assert(shore_load_contact(&b,3,&p,1,&best)&&best.reachable);
    puts("PASS rear contact, fixed binding, order independence, ownership, strict pickup limit and ties");
}

static void balance(void){
    ShoreLoadBody b=make_body(2,0,0);
    LLFrond p=shaft(&b,1);
    ShoreLoadPose freePose,firm,slope,water,release;
    assert(shore_load_pose(&b,0,NULL,1,0,0,&freePose));
    assert(shore_load_pose(&b,1,&p,1,0,0,&firm));
    assert(shore_load_pose(&b,1,&p,1,-.45f,0,&slope));
    assert(shore_load_pose(&b,1,&p,0,-.45f,0,&water));
    assert(shore_load_pose(&b,0,NULL,1,0,0,&release));
    assert(firm.supportPairs==1&&firm.tilt>0&&firm.slip<.00001f);
    assert(firm.foot[1].forward>freePose.foot[1].forward);
    assert(slope.slip>firm.slip&&slope.propulsion<firm.propulsion);
    assert(!water.supportPairs&&!water.tilt&&!water.slip&&water.stroke==.5f);
    assert(!memcmp(&freePose,&release,sizeof release)&&release.propulsion==1);
    printf("PASS one pair in balance, tilt %.6f rad, downhill slip %.6f, release restored\n",firm.tilt,slope.slip);
}

int main(void){
    ll_init_wild(&sea,709);
    s.tick=50*HZ;
    uint initial=s.rng;
    allocation();
    contacts();
    balance();
    assert(initial==s.rng);
    return 0;
}

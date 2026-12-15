#include <assert.h>
#include <stdio.h>
#include "../../LumenCore/LumenCore.c"
#include "../../LumenCore/Core/shore_load.h"
#ifdef NDEBUG
#error Enable assertions for the load fixtures
#endif

static LLContext sea;
static int close_enough(float x,float y){return fabsf(x-y)<.00001f;}

static ShoreLoadBody develop(Mote *a,float bias){
    ShoreBodyMap map;
    ShoreLoadBody b;
    assert(shore_body_map(a,1,&map));
    assert(shore_load_build(a,&map,bias,tide_juvenile(a),&b));
    return b;
}
static ShoreLoadBody make_body(int pairs,float bias,float juvenile){
    Mote *a=s.life;
    a->x=480;a->y=360;a->angle=0;
    a->reach=a->power=.5f;
    a->gene[0]=a->gene[2]=.5f;
    a->gene[5]=.5f+.4f*(pairs-3);
    a->birth=s.tick-(int)((1-juvenile)*maturity(a));
    ShoreLoadBody b=develop(a,bias);
    assert(b.pairs==pairs);
    return b;
}

static int pickup(const ShoreLoadBody *b,const LLFrond *p,float grip){
    ShoreLoadContact best={0};
    for(int i=1;i<=b->pairs;i++)shore_load_contact(b,i,p,1,&best);
    return grip>.15f&&best.reachable?shore_load_binding(b,0,&best):0;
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
    best=(ShoreLoadContact){0};
    p.y=b.y+92;
    assert(!shore_load_contact(&b,3,&p,1,&best)&&!best.piece);
    // A closer but unreachable shaft cannot hide a reachable one. The
    // actual pickup limit differs between the two pairs at the same age.
    b=make_body(2,1,0);
    p.x=b.pair[1].targetX;p.y=b.y+8;
    assert(shore_load_contact(&b,2,&p,1,&best)&&!best.reachable);
    p.x=b.pair[0].targetX;p.y=b.y+9;
    assert(shore_load_contact(&b,1,&p,2,&best)&&best.reachable&&best.pair==1);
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

static ShoreLoadPose measure(const char *name,const ShoreLoadBody *b,int key,const LLFrond *reed,
                             float dry,float rise,float crossSlope){
    ShoreLoadPose pose;
    assert(shore_load_pose(b,key,reed,dry,rise,crossSlope,&pose));
    assert(isfinite(pose.tilt)&&pose.slip>=0&&pose.slip<1&&pose.propulsion>0&&pose.propulsion<=1);
    int freePair=key<=1?1:0; // follow the same rear feet through release
    const ShoreLoadFoot *p=pose.foot+freePair;
    printf("%-12s pairs %d grip %d feet %d tilt % .5f foot%d (% .4f,+/-%.4f) slip %.5f speed %.5f\n",
        name,b->pairs,key,2*pose.supportPairs,pose.tilt,freePair+1,p->forward,p->side,pose.slip,pose.propulsion);
    return pose;
}

static void terrain(void){
    ShoreLoadBody adult=make_body(2,0,0);
    LLFrond p=shaft(&adult,1);
    ShoreLoadPose firm=measure("firm",&adult,1,&p,1,0,0);
    ShoreLoadPose up=measure("uphill",&adult,1,&p,1,.45f,0);
    ShoreLoadPose down=measure("downhill",&adult,1,&p,1,-.45f,0);
    ShoreLoadPose side=measure("cross-slope",&adult,1,&p,1,0,1.5f);
    ShoreLoadPose edge=measure("edge",&adult,1,&p,.5f,0,0);
    ShoreLoadPose swim=measure("open water",&adult,1,&p,0,0,0);
    assert(up.tilt<firm.tilt&&down.tilt>firm.tilt);
    assert(side.stance>firm.stance&&side.slip>firm.slip&&side.centerSide<0);
    assert(edge.support==.25f&&edge.stroke==.25f&&edge.tilt<firm.tilt);
    assert(swim.propulsion>firm.propulsion&&!swim.stance&&!swim.support);
    assert(close_enough(swim.propulsion,.5f/(1+.135f*swim.load))); // drag once
    LLFrond heavy=p;heavy.width=10;
    ShoreLoadPose wide=measure("wider reed",&adult,1,&heavy,1,0,0);
    assert(wide.load>firm.load&&wide.propulsion<firm.propulsion&&wide.slip>firm.slip);
    LLFrond tip=p;tip.grabOffset=tip.half;
    ShoreLoadPose end=measure("tip grip",&adult,1,&tip,1,0,0);
    assert(end.load==firm.load&&end.tilt==firm.tilt&&end.leverage>firm.leverage&&end.propulsion<firm.propulsion);
    ShoreLoadBody young=make_body(2,0,1);
    assert(young.pair[0].share==adult.pair[0].share&&young.pair[0].strength<adult.pair[0].strength);
    assert(young.pair[0].span<adult.pair[0].span&&young.pair[0].pickupRadius<adult.pair[0].pickupRadius);
    assert(pickup(&young,&p,.8f)==1);
    ShoreLoadPose juvenile=measure("newborn",&young,1,&p,1,0,0);
    assert(juvenile.propulsion<firm.propulsion&&juvenile.slip>firm.slip);
    p.x+=3;
    assert(!pickup(&young,&p,.8f)&&pickup(&adult,&p,.8f)==1);
    p=shaft(&adult,1);
    for(int n=3;n<=4;n++){
        ShoreLoadBody many=make_body(n,0,0);
        ShoreLoadPose low=measure("same reed",&many,1,&p,1,0,0);
        assert(low.supportPairs==n-1&&!low.tilt&&!low.slip);
    }
    // Reflect the longitudinal moment, the supporting pair and the grade.
    p.x=adult.x+.6f*adult.radius;
    ShoreLoadPose positive=measure("forward",&adult,1,&p,1,-.1f,0);
    p.x=adult.x-.6f*adult.radius;
    ShoreLoadPose negative=measure("aft",&adult,2,&p,1,.1f,0);
    assert(positive.tilt>0&&close_enough(positive.tilt,-negative.tilt));
    assert(close_enough(positive.propulsion,negative.propulsion));
    assert(close_enough(positive.foot[1].forward,-negative.foot[0].forward));
    measure("released",&adult,0,NULL,1,0,0);
}

static void allocation_costs(void){
    ShoreLoadBody plus=make_body(2,1,0),minus=make_body(2,-1,0);
    LLFrond p=shaft(&plus,1);
    p.owner=0;p.x=507;
    assert(pickup(&plus,&p,.8f)==1&&!pickup(&minus,&p,.8f));
    assert(!pickup(&plus,&p,.15f));
    p.angle=0;p.x=460;p.y=370;
    assert(!pickup(&plus,&p,.8f)&&pickup(&minus,&p,.8f)==2);
    // Where both can grip, the stronger hand leaves less capacity free.
    p=shaft(&plus,1);p.x=496;
    assert(pickup(&plus,&p,.8f)==1&&pickup(&minus,&p,.8f)==1);
    ShoreLoadPose a=measure("front +1",&plus,1,&p,1,0,0);
    ShoreLoadPose b=measure("front -1",&minus,1,&p,1,0,0);
    assert(a.load<b.load&&a.support<b.support&&a.propulsion<b.propulsion);
    assert(a.foot[1].side<b.foot[1].side&&a.tilt!=b.tilt);
    // On a middle grasp the outer capacity changes cancel in open water.
    plus=make_body(3,1,0);minus=make_body(3,-1,0);
    p=shaft(&plus,2);
    a=measure("middle +1",&plus,2,&p,0,0,0);
    b=measure("middle -1",&minus,2,&p,0,0,0);
    assert(a.propulsion==b.propulsion&&a.load==b.load&&!a.tilt&&!b.tilt);
    puts("PASS fore and rear opportunities reverse, weaker support costs speed, middle grasp converges");
}

static void malformed(void){
    ShoreLoadBody b=make_body(2,0,0),invalid,emptyBody={0};
    ShoreBodyMap map;
    assert(shore_body_map(s.life,1,&map));
    assert(!shore_load_build(s.life,&map,NAN,0,&invalid)&&!memcmp(&invalid,&emptyBody,sizeof invalid));
    assert(!shore_load_build(s.life,&map,1.01f,0,&invalid));
    assert(!shore_load_build(s.life,&map,0,-.1f,&invalid));
    ShoreLoadPose pose,empty={0};
    LLFrond p=shaft(&b,1);
    assert(!shore_load_pose(&b,0,&p,1,0,0,&pose));
    assert(!shore_load_pose(&b,1,NULL,1,0,0,&pose));
    assert(!shore_load_pose(&b,3,&p,1,0,0,&pose));
    assert(!shore_load_pose(&b,1,&p,1,NAN,0,&pose));
    assert(!shore_load_pose(&b,1,&p,1.1f,0,0,&pose));
    p.owner++;
    assert(!shore_load_pose(&b,1,&p,1,0,0,&pose)&&!memcmp(&pose,&empty,sizeof pose));
    puts("PASS rejected missing, invalid and mismatched inputs");
}

#include "Family.inc"
#include "Hooks.inc"

int main(void){
    ll_init_wild(&sea,709);
    s.tick=50*HZ;
    uint initial=s.rng;
    allocation();
    contacts();
    balance();
    terrain();
    allocation_costs();
    malformed();
    assert(initial==s.rng);
    matched_births();
    depleted_line();
    replay_carry();
    loaded_birth();
    production();
    printf("Derived storage per query, body %zu bytes, contact %zu bytes, pose %zu bytes\n",
           sizeof(ShoreLoadBody),sizeof(ShoreLoadContact),sizeof(ShoreLoadPose));
    return 0;
}

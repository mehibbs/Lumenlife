// Fixed geometry and motor fixtures. No population or feeding step.
static Mote source;
static TideBody physiology;
static LLFrond reed(float x,float y,float angle){
    LLFrond p={0};
    p.x=x;p.y=y;p.angle=angle;p.half=20;p.width=8;p.born=s.tick;p.wet=.6f;
    return p;
}
static Mote *arrange(int pairs,int halfStages,float d){
    s.n=1;s.tick=5001;s.firstLand=3100;
    Mote *a=s.life;
    *a=source;
    *tide_body(a)=physiology;
    a->x=900;a->y=600;a->angle=0;a->vx=a->vy=0;
    a->gene[0]=a->gene[2]=.5f;
    a->gene[5]=.5f+.4f*(pairs-3);
    assert(legs(a)==pairs);
    a->reach=a->power=.5f;
    a->energy=64;a->reward=0;a->birth=s.tick-halfStages*maturity(a)/2;
    a->think=s.tick+6;a->motor[0]=0;a->motor[1]=.5f;a->grip=.8f;
    change.id=a->id;change.active=1;change.d=d;change.reach=0;
    memset(&s.materials,0,sizeof s.materials);
    s.materials.count=1;
    s.materials.controls=MAT_NO_COVER;
    return a;
}

static int nearest(Mote *a){
    materials_begin();
    float dx,dy;
    return mat_nearest(a,hand(a).pickupRadius,&dx,&dy)+1;
}

static void boundaries(void){
    LLFrond *p=s.materials.pieces;
    for(int step=-4;step<=4;step++)for(int side=-1;side<=1;side+=2){
        Mote *a=arrange(3,2,step/32.f);
        // Use exact multiples of this radius at a horizontal shaft so
        // subtracting the two coordinates recovers the radius exactly.
        float radius=hand(a).pickupRadius;
        a->y=radius*(side==1?1:2);
        LLGrowthTip tip=hand(a);
        float edge=tip.targetY+side*radius;
        *p=reed(tip.targetX,edge,0);
        assert(project(tip,1).distance2==radius*radius&&!nearest(a));
        p->y=nextafterf(edge,tip.targetY);
        assert(nearest(a)==1);
        p->y=nextafterf(edge,edge+side);
        assert(!nearest(a));

        // Probe both end stops at the neutral width.
        change.d=0;
        tip=hand(a);
        edge=tip.targetX+side*(20.f+tip.pickupRadius);
        *p=reed(edge,tip.targetY,0);
        assert(project(tip,1).offset==-side*20.f&&!nearest(a));
        p->x=nextafterf(edge,tip.targetX);
        assert(nearest(a)==1);
        p->x=nextafterf(edge,edge+side);
        assert(!nearest(a));
    }
    int checks=0;
    for(int n=2;n<=4;n++)for(int stage=0;stage<=2;stage++)for(int step=-4;step<=4;step++){
        Mote *a=arrange(n,stage,step/32.f);
        LLGrowthTip tip=hand(a);
        const float angles[]={0,.47f,1.1f,PI*.5f};
        for(int j=0;j<4;j++)for(int end=-1;end<=1;end++)for(int side=-1;side<=1;side+=2)
        for(int outer=0;outer<=1;outer++){
            float u=cs(angles[j]),v=sn(angles[j]),along=20.f*end;
            float gap=tip.pickupRadius+(outer?.4f:-.4f);
            *p=reed(tip.targetX+along*u-gap*v,tip.targetY+side*(along*v+gap*u),side*angles[j]);
            assert(nearest(a)==!outer);
            float local[8];
            materials_sense(a,local);
            Hit h=project(tip,1);
            float reading=1.f-(sqrtf(h.distance2)+.0001f)/tip.pickupRadius;
            assert(local[0]>0&&local[6]==(reading>0?reading:0));
            ++checks;
        }
    }
    printf("PASS exact tangencies and adjacent floats, both end stops, %d mirrored sensing and pickup queries\n",checks);
}

static void competition(void){
    Mote *a=arrange(4,2,.125f);
    LLFrond *p=s.materials.pieces;
    LLGrowthTip tip=hand(a);
    s.materials.count=2;
    p[0]=reed(tip.targetX,tip.targetY,0);
    p[1]=reed(tip.targetX,tip.targetY,PI*.5f);
    assert(nearest(a)==2); // crossed shafts in one bin
    p[1].x+=1;
    assert(nearest(a)==1);
    p[0].x-=4;p[1]=p[0];p[1].x+=8;
    assert(nearest(a)==2);
    a->x+=960.f-tip.targetX;
    tip=hand(a);
    assert(tip.targetX==960.f);
    p[0].x=956;p[1].x=964;
    assert(nearest(a)==1); // exact tie across two bins
    s.n=2;
    Mote *b=a+1;
    *b=*a;b->id=2;
    assert(a->id!=b->id);
    a->grip=.15f;
    assert(materials_drag(a)==1&&!a->holding);
    a->grip=nextafterf(.15f,1.f);
    assert(materials_drag(a)<1&&a->holding==1);
    assert(materials_drag(b)<1&&b->holding==2);
    a->grip=-.14f;
    mat_haul(a);
    assert(a->holding==1);
    a->grip=nextafterf(-.14f,-1.f);
    mat_haul(a);
    assert(!a->holding&&!p[0].owner&&!p[0].torque&&!p[0].slipX&&!p[0].slipY);
    assert(hand(a).targetX==tip.targetX&&hand(a).pickupRadius==tip.pickupRadius);

    // One shaft, two free actors. An existing owner bars the second.
    for(int first=0;first<=1;first++){
        a=arrange(3,2,0);s.n=2;
        *b=*a;b->id=2;
        *p=reed(hand(a).targetX,a->y,0);
        assert(nearest(a)==1&&materials_drag(a+first)<1);
        assert(!nearest(a+1-first)&&materials_drag(a+1-first)==1);
        assert(p->owner==a[first].id&&s.materials.grips==1);
    }
    for(int over=0;over<=1;over++){
        a=arrange(2,2,0);
        *p=reed(hand(a).targetX,a->y,0);
        assert(nearest(a)==1&&materials_drag(a)<1);
        p->y+=22+25*a->power;
        if(over)p->y=nextafterf(p->y,INFINITY);
        mat_haul(a);
        assert(!!a->holding==!over);
    }
    puts("PASS crossed shafts, cell and slot ties, both actor orders, pressure and strain thresholds");
}

static void tradeoff(void){
    // Fix each shaft before comparing the short, neutral and long forms.
    // Every direction includes an opportunity neutral wins and one it loses.
    const struct {float x,y,angle;int expected[3];} targets[]={
        {926.f,600.f,PI*.5f,{0,1,1}}, {926.5f,600.f,PI*.5f,{0,0,1}},
        {916.f,610.25f,0,{1,1,0}},    {916.f,610.75f,0,{1,0,0}}
    };
    for(int k=0;k<4;k++)for(int i=0;i<3;i++){
        Mote *a=arrange(3,2,(i-1)*.125f);
        s.materials.pieces[0]=reed(targets[k].x,targets[k].y,targets[k].angle);
        int hit=targets[k].expected[i];
        assert(nearest(a)==hit&&(materials_drag(a)<1)==hit);
        assert(a->holding==hit);
        float effort=materials_cost(a,0);
        assert(effort==.011f*sq(a->grip)/16+(hit?.028f/(16*(.66f+.58f*a->power)):0.f));
    }
    // With the action held fixed, sensing and pickup straddle the turn.
    Mote *a=arrange(3,2,.125f);
    s.materials.count=2;
    s.materials.pieces[0]=reed(916,600,0);
    s.materials.pieces[1]=reed(916,601.25f,0);
    a->motor[0]=1;
    assert(nearest(a)==1);
    float local[8];
    materials_sense(a,local);
    assert(local[2]==0);
    move(a);
    assert(a->holding==2);
    puts("PASS reciprocal length and width losses and a different reed after turning");
}

#include "Costs.inc"

static void controls(void){
    assert(ll_init_rules(&copy,71001,LL_RULE_WORKING_SHORE_V1));
    source=s.life[0];physiology=*tide_body(s.life);
    uint rng=s.rng;
    boundaries();
    competition();
    tradeoff();
    moving();
    stationary();
    assert(s.rng==rng);
}

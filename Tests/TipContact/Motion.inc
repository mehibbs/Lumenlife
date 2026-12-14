// A mirror of the centred-force example with the shaft centre moved to
// the first pad. Applying the resultant there now gives zero torque. The
// second contact increases turning in both reflected orientations.
static void mirror(void){
    LLBlueprintBody b=body();
    LLTipStep active[2],equal;
    for(int j=0;j<2;j++){
        int side=j?-1:1;
        LLTipPose pose;
        assert(ll_tip_pose(&b,2,12,37,side*4,&pose));
        LLFrond p=shaft(pose.tip[0].x,pose.tip[0].y-4);
        LLTipAnchor a=bind_tip(&pose,&p);
        assert(a.key==12&&!a.offset);
        LLTipStep *r=active+j;
        assert(ll_tip_solve(&pose,&p,&a,.8f,0,LL_TIP_ACTIVE,r));
        assert(ll_tip_solve(&pose,&p,&a,.8f,0,LL_TIP_EQUAL,&equal));
        assert(r->secondary.key==37&&r->secondaryShare==.5f&&!equal.secondaryShare);
        assert(r->forceX==equal.forceX&&r->forceY==equal.forceY&&r->effort==equal.effort);
        assert(r->after.x==equal.after.x&&r->after.y==equal.after.y);
        assert(!equal.after.torque&&side*r->after.torque>0);
        close_value(r->after.torque,side*.265*.5*8*4/(20*20));
    }
    assert(active[0].forceX==-active[1].forceX&&active[0].forceY==active[1].forceY);
    assert(active[0].after.torque==-active[1].after.torque);
    assert(active[0].after.x+active[1].after.x==2*b.x&&active[0].after.y==active[1].after.y);
    printf("PASS opposite case and mirror, active turns %.9g / %.9g, matched primary %.9g\n",
           active[0].after.torque,active[1].after.torque,equal.after.torque);
}

static void stationary(void){
    int cases=0;
    for(int stage=0;stage<=2;stage++)for(int units=-4;units<=4;units++)
    for(int form=0;form<3;form++)for(int cycle=0;cycle<=1;cycle++){
        LLBlueprintBody b=body();
        b.stage=.5f*stage;
        b.radius=8.f+4.f*b.stage;
        b.d=units/32.f;
        LLTipPose pose;
        assert(ll_tip_pose(&b,form?2:1,12,form?37:0,form==2?4:0,&pose));
        LLFrond p=shaft(b.x,pose.tip[0].y);
        LLTipAnchor a=bind_tip(&pose,&p);
        float paid=0;
        for(int t=0;t<32;t++){
            if(!p.owner)a=bind_tip(&pose,&p);
            LLTipStep step;
            int release=cycle&&(t%2);
            assert(ll_tip_solve(&pose,&p,&a,release?-.2f:.8f,0,LL_TIP_ACTIVE,&step));
            assert(step.release==(release?LL_SHORE_RELEASE_GRIP:LL_SHORE_HELD));
            assert(!step.forceX&&!step.forceY&&!step.moment);
            assert(step.after.x==p.x&&step.after.y==p.y&&!step.after.angle);
            assert(!step.after.slipX&&!step.after.slipY&&!step.after.torque&&!step.after.moving);
            assert(step.carry>0&&step.effort>=step.carry);
            paid+=step.effort;
            p=step.after;
            pose.tick++;
        }
        assert(paid>0);
        cases++;
    }
    printf("PASS %d fixed-stage holds and recapture cycles x 32 charged ticks at rest\n",cases);
}

static void bounds(void){
    for(int side=-1;side<=1;side+=2){
        LLBlueprintBody b=body();
        b.fx=1;b.fy=0;
        b.y=side>0?1144.f:26.f;
        LLTipPose pose;
        assert(ll_tip_pose(&b,2,12,37,4*side,&pose));
        LLFrond p=shaft(pose.tip[0].x-21,pose.tip[0].y);
        p.angle=side*3.14159265f;
        p.wear=nextafterf(1.f,0.f);
        LLTipAnchor a=bind_tip(&pose,&p);
        assert(a.key==12&&a.offset==-p.half);
        p.torque=side*.175f;
        p.slipY=side*2.f;
        b.y+=side*16;
        assert(ll_tip_pose(&b,2,12,37,4*side,&pose));
        LLTipStep step;
        assert(ll_tip_solve(&pose,&p,&a,.8f,0,LL_TIP_ACTIVE,&step));
        assert(step.release==LL_SHORE_HELD&&step.after.torque==side*.175f);
        assert(step.after.wear==1&&step.after.wet==p.wet);
        assert(side*step.after.angle<0&&fabsf(step.after.angle)<3.14159265f);
        assert(step.after.y==(side>0?1150:20));
        b=body();
        b.x=side>0?1774.f:26.f;
        assert(ll_tip_pose(&b,2,12,37,-4*side,&pose));
        p=shaft(pose.tip[0].x,pose.tip[0].y);
        a=bind_tip(&pose,&p);
        p.slipX=side*2.f;
        b.x+=side*16;
        assert(ll_tip_pose(&b,2,12,37,-4*side,&pose));
        assert(ll_tip_solve(&pose,&p,&a,.8f,0,LL_TIP_ACTIVE,&step));
        assert(step.after.x==(side>0?1780:20));
    }
    puts("PASS end stops, angular speed, angle wrap, four walls and wear saturation");
}

// Check force and moment in double precision using the reported contact
// points and the native heading. Only the actuator budget is split.
static void check_sum(const LLTipPose *pose,const LLFrond *p,const LLTipAnchor *a,const LLTipStep *r){
    double u=ll_tip_sin(p->angle+1.5707963f),v=ll_tip_sin(p->angle);
    int degree=!!p->links[0]+!!p->links[1]+!!p->links[2];
    double k=(.16+.21*pose->power)/(1.+1.48*degree);
    double x=0,y=0,moment=0;
    for(int j=0;j<2;j++){
        const LLTipPad *pad=pose->tip+j;
        const LLTipAnchor *contact=pad->key==a->key?a:&r->secondary;
        if(!contact->key)continue;
        assert(contact->key==pad->key);
        double fx=k*.5*((double)pad->x-p->x-contact->offset*u);
        double fy=k*.5*((double)pad->y-p->y-contact->offset*v);
        x+=fx;y+=fy;
        moment+=contact->offset*(u*fy-v*fx)/(p->half*p->half);
    }
    close_value(r->forceX,x);
    close_value(r->forceY,y);
    close_value(r->moment,moment);
    close_value(r->after.slipX,.43*p->slipX+x);
    close_value(r->after.slipY,.43*p->slipY+y);
    close_value(r->after.torque,fmax(-.175,fmin(.175,.48*p->torque+moment)));
}

typedef struct {
    LLBlueprintBody body;
    LLFrond shaft;
    LLTipAnchor anchor;
    int spread;
} Trial;

static Trial start_trial(int linked){
    Trial trial;
    trial.body=body();
    trial.body.stage=.5f;
    trial.body.d=linked?-.125f:.125f;
    trial.spread=linked?-3:4;
    if(linked){trial.body.x=900;trial.body.y=600;}
    LLTipPose pose;
    assert(ll_tip_pose(&trial.body,2,12,37,trial.spread,&pose));
    trial.shaft=shaft(trial.body.x,pose.tip[0].y);
    if(linked)for(int i=0;i<3;i++)trial.shaft.links[i]=2+i;
    trial.anchor=bind_tip(&pose,&trial.shaft);
    return trial;
}

static LLTipStep turn(Trial *trial,int index){
    LLBlueprintBody *b=&trial->body;
    b->scope.tick++;
    b->stage+=1.f/32;
    b->radius+=1.f/16;
    b->y+=1;
    b->fx=(trial->spread>0?1.f:-1.f)*(index+1)/32.f;
    b->fy=sqrtf(1.f-b->fx*b->fx);
    LLTipPose pose;
    assert(ll_tip_pose(b,2,12,37,trial->spread,&pose));
    LLTipStep r,control;
    const LLTipAnchor *a=&trial->anchor;
    assert(ll_tip_solve(&pose,&trial->shaft,a,.8f,0,LL_TIP_ACTIVE,&r));
    assert(ll_tip_solve(&pose,&trial->shaft,a,.8f,0,LL_TIP_EQUAL,&control));
    assert(r.release==LL_SHORE_HELD&&r.primaryShare==.5f&&r.primaryShare+r.secondaryShare<=1);
    assert(r.after.grabOffset==a->offset&&r.after.grabTick==a->grabTick);
    assert(r.forceX==control.forceX&&r.forceY==control.forceY&&r.effort==control.effort);
    assert(r.after.x==control.after.x&&r.after.y==control.after.y);
    assert(r.after.wear==control.after.wear&&r.after.wet==trial->shaft.wet);
    check_sum(&pose,&trial->shaft,a,&r);
    trial->shaft=r.after;
    return r;
}

// Reuse the same holder, slot, grab tick and tip keys in two independent
// copies. Group ticks like uneven display frames without skipping a pull.
static void interleaved(void){
    LLTipStep expected[2][16];
    int contacts=0;
    for(int i=0;i<2;i++){
        Trial trial=start_trial(i);
        for(int t=0;t<16;t++){
            expected[i][t]=turn(&trial,t);
            contacts+=!!expected[i][t].secondary.key;
        }
    }
    assert(contacts==32);
    assert(expected[0][15].after.moving&&expected[0][15].after.moveTick>4000);
    assert(expected[0][0].drag>expected[1][0].drag&&expected[0][0].carry<expected[1][0].carry);
    Trial trials[]={start_trial(0),start_trial(1)};
    const int ends[]={1,6,8,16};
    int from=0;
    for(int frame=0;frame<4;frame++){
        for(int i=1;i>=0;i--)for(int t=from;t<ends[frame];t++){
            LLTipStep r=turn(trials+i,t);
            assert(!memcmp(&expected[i][t],&r,sizeof r));
        }
        from=ends[frame];
    }
    printf("PASS two interleaved 16-tick turns, %d secondary contacts, "
           "force and moment sums, identical grouped steps\n",contacts);
}

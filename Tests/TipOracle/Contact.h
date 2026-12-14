// Treat the supplied contact API as a reporter. Expected pads, selected
// points, forces and motion come only from Geometry.h and Pull.h.
static int exact_float(float x,float y){
    return !memcmp(&x,&y,sizeof x);
}

static LLTipPose reported_pose(const LLBlueprintBody *b,const Pads *expected,int spread){
    LLTipPose pose;
    CHECK(ll_tip_pose(b,expected->count,expected->key[0],expected->key[1],spread,&pose));
    CHECK(pose.tick==b->scope.tick&&pose.id==b->id&&pose.count==expected->count&&
          pose.spread==spread&&pose.power==b->power);
    float budget=0;
    for(int i=0;i<expected->count;i++){
        LLTipPad pad=pose.tip[i];
        CHECK(pad.key==expected->key[i]&&pad.area>0);
        budget+=pad.area;
        CHECK(pad.x==expected->point[i].x&&pad.y==expected->point[i].y&&pad.pickupRadius==expected->radius);
    }
    CHECK(budget==1);
    return pose;
}
static void verify_anchor(Hit h,const LLTipAnchor *a,const LLFrond *r,int holder,int grabbed){
    CHECK(a->slot==h.slot&&a->key==h.key);
    if(!h.slot)return;
    CHECK(a->born==r->born&&a->revision==r->revision&&a->holder==holder&&a->grabTick==grabbed);
    CHECK(exact_float(a->offset,h.along)&&fabsf(a->offset)<=r->half&&a->distance2==h.error2);
}

static void verify_response(const LLBlueprintBody *b,const LLFrond *r,float grip,int stop,
                            const Motion *m,const LLTipStep *seen){
    const LLFrond *q=&seen->after;
    CHECK(seen->release==(m->release?m->release:LL_SHORE_HELD));
    float cost=stop==LL_SHORE_RELEASE_DISABLED?0:pressure_cost(grip);
    float carry=stop==LL_SHORE_RELEASE_DISABLED?0:load_cost(b->power,r);
    float load=carry?(r->half*r->width/170.f+.74f*joint_count(r))/(.57f+.92f*b->power):0;
    CHECK(seen->grip==cost&&seen->carry==carry&&seen->effort==cost+carry);
    SAME(seen->load,load);
    SAME(seen->drag,1.f/(1+.135f*load));
    SAME(seen->strain2,m->strain2);
    CHECK(seen->primaryShare==m->primaryShare&&seen->secondaryShare==m->secondaryShare);
    SAME(seen->forceX,m->forceX);SAME(seen->forceY,m->forceY);SAME(seen->moment,m->moment);
    CHECK(q->owner==(m->release?0:b->id)&&q->grabTick==r->grabTick&&
          exact_float(q->grabOffset,r->grabOffset));
    CHECK(fabsf(q->torque)<=.175f&&q->wear>=0&&q->wear<=1);
    SAME(q->torque,m->spin);SAME(q->angle,m->angle);SAME(q->wear,m->wear);
    SAME(q->slipX,m->vx);SAME(q->slipY,m->vy);SAME(q->x,m->x);SAME(q->y,m->y);
    LLFrond expected=*r;
    expected.x=m->x;expected.y=m->y;expected.angle=m->angle;expected.wear=m->wear;
    expected.torque=m->spin;expected.slipX=m->vx;expected.slipY=m->vy;
    if(m->release)expected.owner=0;
    else if(!r->moving&&square(m->x-r->liftX)+square(m->y-r->liftY)>=100){
        expected.moving=1;expected.moveTick=b->scope.tick;
    }
    CHECK(!memcmp(&expected,q,sizeof expected));
}

static LLTipStep check_modes(const LLBlueprintBody *b,const Pads *model,const LLTipPose *pose,
                             const LLFrond *r,Hit primary,const LLTipAnchor *anchor,
                             float pressure,int stop,int all){
    Hit other=second_hit(model,r,primary);
    LLTipAnchor secondary;
    CHECK(ll_tip_secondary(pose,r,anchor,&secondary));
    verify_anchor(other,&secondary,r,b->id,r->grabTick);
    LLTipStep active={0};
    const LLFrond saved=*r;
    for(int mode=LL_TIP_ACTIVE;mode<=(all?LL_TIP_FULL:LL_TIP_ACTIVE);mode++){
        Motion m=pull(b,r,model,primary,other,pressure,stop,pose->spread!=0,mode);
        LLTipStep seen;
        CHECK(ll_tip_solve(pose,r,anchor,pressure,stop,mode,&seen));
        CHECK(!memcmp(&saved,r,sizeof saved));
        verify_anchor(other,&seen.secondary,r,b->id,r->grabTick);
        verify_response(b,r,pressure,stop,&m,&seen);
        if(mode==LL_TIP_ACTIVE)active=seen;
        if(mode==LL_TIP_EQUAL){
            CHECK(seen.forceX==active.forceX&&seen.forceY==active.forceY);
            CHECK(seen.after.x==active.after.x&&seen.after.y==active.after.y);
        }
        if(!pose->spread)CHECK(!memcmp(&active,&seen,sizeof seen));
    }
    return active;
}

// The original haul target can be well away from the nearest point now.
// Give both exact controls the original grab, without running pickup again.
static Motion held_controls(const LLBlueprintBody *b,const LLFrond *r,Hit h,float grip,int stop){
    Motion result={0};
    for(int duplicate=0;duplicate<=1;duplicate++){
        Pads one=pads(b,1,duplicate?2:0,0);
        LLTipPose pose=reported_pose(b,&one,0);
        LLTipAnchor anchor={h.slot,r->born,r->revision,b->id,r->grabTick,1,h.along,0};
        check_modes(b,&one,&pose,r,h,&anchor,grip,stop,0);
        if(!duplicate)result=pull(b,r,&one,h,(Hit){0},grip,stop,0,LL_TIP_ACTIVE);
    }
    return result;
}

// A hypothetical immediate pull at pickup, separate from held_controls.
static void verify_choice(const LLBlueprintBody *b,const Pads *p,int spread,const LLFrond *pieces,
                          int count,Hit expected,float pressure){
    LLTipPose pose=reported_pose(b,p,spread);
    LLTipAnchor reported;
    CHECK(ll_tip_primary(&pose,pieces,count,&reported));
    const LLFrond *r=expected.slot?pieces+expected.slot-1:NULL;
    verify_anchor(expected,&reported,r,b->id,b->scope.tick);
    if(!r)return;
    LLFrond held=*r;
    CHECK(ll_tip_grab(&pose,&held,&reported,pressure));
    CHECK(held.owner==b->id&&held.grabTick==b->scope.tick&&exact_float(held.grabOffset,expected.along));
    CHECK(!held.moving&&held.liftX==r->x&&held.liftY==r->y&&held.liftAngle==r->angle);
    check_modes(b,p,&pose,&held,expected,&reported,pressure,0,1);
}

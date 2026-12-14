// Compare completed observations with a direct model query. Movement used
// the earlier, pre-haul pose and can legitimately have a different speed.
static Mote *carrier(int id){
    for(int i=0;i<s.n;i++)if(s.life[i].id==id)return s.life+i;
    return NULL;
}

static LLShoreBody projected(int id){
    Mote *a=carrier(id);
    assert(a);
    LLShoreBody view;
    assert(ll_shore_body(&sea,id,&view)&&view.poseValid&&view.scope.complete);
    assert(view.scope.tick==s.tick&&view.scope.rules==LL_RULE_WORKING_SHORE_V2);
    int key=sea.shore.pair[slot(a)];
    float inherited=sea.shore.bias[slot(a)];
    ShoreLoadBody b=develop(a,inherited);
    assert(view.appliedBias==inherited&&view.birth.bias==inherited);
    assert(view.grip.pairs==b.pairs&&view.grip.boundPair==key);
    assert(view.grip.activePair==(a->holding?key:0));
    if(key){
        assert(b.pair[key-1].targetX==view.grip.handX&&b.pair[key-1].targetY==view.grip.handY);
    }else assert(!view.grip.handX&&!view.grip.handY);
    const LLFrond *p=a->holding?s.materials.pieces+a->holding-1:NULL;
    if(p){
        assert(p->owner==id&&view.grip.reed.slot==a->holding&&view.grip.reed.born==p->born);
        assert(view.grip.loadedX==p->x+p->grabOffset*cs(p->angle));
        assert(view.grip.loadedY==p->y+p->grabOffset*sn(p->angle));
    }
    float dx=7*cs(a->angle),dy=7*sn(a->angle);
    float rise=(elevation(a->x+dx,a->y+dy)-elevation(a->x-dx,a->y-dy))/14;
    float cross=(elevation(a->x-dy,a->y+dx)-elevation(a->x+dy,a->y-dx))/14;
    ShoreLoadPose pose;
    assert(shore_load_pose(&b,p?key:0,p,dryArea(a),rise,cross,&pose));
    assert(view.tilt==pose.tilt&&view.slip==pose.slip&&view.load==pose.load);
    assert(view.supportCount==pose.supportPairs&&view.support==pose.support);
    assert(view.propulsion==(p?pose.propulsion:1.f));
    for(int i=0;i<b.pairs;i++){
        const ShoreLoadPair *hand=b.pair+i;
        const ShoreLoadFoot *foot=pose.foot+i;
        const LLShorePair *q=view.pair+i;
        assert(hand->share==q->capacity&&hand->span==q->span&&hand->strength==q->power);
        assert(hand->targetX==q->targetX&&hand->targetY==q->targetY&&hand->pickupRadius==q->pickupRadius);
        for(int j=0;j<2;j++){
            assert(2*q->support[j]==foot->support&&2*q->stroke[j]==foot->stroke);
            if(i+1==view.grip.activePair){
                assert(q->contact[j]==LL_SHORE_GRASP&&q->x[j]==view.grip.loadedX&&q->y[j]==view.grip.loadedY);
            }else{
                float side=j?-foot->side:foot->side;
                assert(q->x[j]==b.x+b.radius*(foot->forward*b.fx-side*b.fy));
                assert(q->y[j]==b.y+b.radius*(foot->forward*b.fy+side*b.fx));
                assert(q->contact[j]==(foot->support>=foot->stroke?LL_SHORE_FOOT:LL_SHORE_PADDLE));
            }
        }
    }
    return view;
}

// Rebuild the grid on a copy. Compare exhaustive pair-by-shaft contacts
// in reverse order to the native grid, including candidates outside reach.
static void query_copy(int id){
    static LLContext copy;
    copy=sea;
    ll_step(&copy,0);
    materials_begin();
    Mote *a=carrier(id);
    assert(a);
    ShoreLoadBody b=develop(a,copy.shore.bias[slot(a)]);
    ShoreLoadContact best={0},visible=mat_contact(&b,1),pickupHit=mat_contact(&b,0);
    for(int i=s.materials.count;i>0;i--)for(int k=b.pairs;k>0;k--)
        shore_load_contact(&b,k,s.materials.pieces+i-1,i,&best);
    assert(!memcmp(&best,&visible,sizeof best));
    assert(best.reachable==pickupHit.reachable);
    if(best.reachable)assert(!memcmp(&best,&pickupHit,sizeof best));
    int held=a->holding?copy.shore.pair[slot(a)]:0;
    float sensors[8];
    materials_sense(a,sensors);
    assert(copy.shore.pair[slot(a)]==shore_load_binding(&b,held,&best));
    if(held){
        LLShoreBody view;
        assert(ll_shore_body(&copy,id,&view)&&sensors[5]);
        assert(materials_drag(a)==view.propulsion&&copy.shore.pair[slot(a)]==held);
    }else if(best.reachable){
        a->grip=.8f;
        assert(materials_drag(a)<1&&a->holding==best.piece&&copy.shore.pair[slot(a)]==best.pair);
    }
    ll_step(&sea,0);
}

typedef struct {int id,parent,freeTick,loadedTick,releaseTick,reed,pair,pairs;} Encounter;
static void production(void){
    const Encounter examples[]={{52,40,3987,3992,3997,104,1,2},{51,48,4111,4116,4154,18,2,3}};
    static LLContext saved;
    static LLShoreTick tick;
    assert(ll_init_rules(&sea,709,LL_RULE_WORKING_SHORE_V2));
    for(int j=0;j<2;j++){
        const Encounter *e=examples+j;
        ll_step(&sea,e->freeTick-s.tick);
        assert(carrier(e->id)&&carrier(e->id)->parent==e->parent);
        LLShoreBody before=projected(e->id);
        assert(!before.grip.activePair);
        query_copy(e->id);
        ll_step(&sea,e->loadedTick-s.tick);
        LLShoreBody held=projected(e->id);
        assert(held.grip.activePair==e->pair&&held.grip.pairs==e->pairs&&held.grip.reed.slot==e->reed);
        assert(held.supportCount==e->pairs-1);
        if(!j)assert(close_enough(held.tilt,1.1197695f)&&close_enough(held.slip,.70053113f));
        else assert(!held.tilt&&!held.slip);
        saved=sea;
        query_copy(e->id);
        assert(!memcmp(&saved,&sea,sizeof sea));
        while(s.tick<e->releaseTick){
            assert(ll_shore_step(&sea,&tick)&&tick.scope.complete);
            LLShoreBody view=projected(e->id);
            assert(view.grip.activePair==(s.tick<e->releaseTick?e->pair:0));
            assert(!memcmp(&view.birth,&before.birth,sizeof view.birth));
        }
        int released=0;
        for(int i=0;i<tick.hauls;i++)if(tick.haul[i].holder==e->id){
            assert(tick.haul[i].pair==e->pair&&tick.haul[i].reed.slot==e->reed);
            assert(tick.haul[i].release>LL_SHORE_HELD);
            released++;
        }
        assert(released==1&&ll_valid(&sea));
        ll_step(&saved,e->releaseTick-e->loadedTick);
        assert(!memcmp(&saved,&sea,sizeof sea));
        printf("PASS 709 #%d tick %d reed %d pair %d/%d supporting pairs %d tilt %.7f slip %.7f speed %.7f replay through %d\n",
               e->id,e->loadedTick,e->reed,e->pair,e->pairs,held.supportCount,held.tilt,held.slip,held.propulsion,e->releaseTick);
        ll_step(&sea,0);
    }
}

// Exercise the active hooks from a real birth. Only the fixture sets the
// arrangement, drive, timing of release and later breeding opportunity.
static void finish_loaded_birth(void){
    LLShoreBody held=projected(31);
    assert(held.grip.activePair>1);
    s.life[0].grip=-.5f;
    ll_step(&sea,1);
    LLShoreBody released=projected(31);
    assert(!released.grip.activePair&&!released.grip.boundPair&&!released.load);
    assert(!memcmp(&held.birth,&released.birth,sizeof held.birth));
    // Match maturity without a long simulation. The actual birth still
    // goes through the native lifecycle, inheritance and compaction code.
    Mote *a=s.life;
    s.tick=a->birth+maturity(a);
    a->think=s.tick+6;a->energy=110;a->breed=s.tick;
    ll_step(&sea,1);
    LLShoreBody child=projected(32);
    assert(ll_valid(&sea)&&carrier(32)->parent==31&&!child.growth&&!child.grip.activePair);
    assert(child.birth.hasBias&&child.birth.mutationKey!=held.birth.mutationKey);
}

static void loaded_birth(void){
    static LLContext saved,expected;
    assert(ll_init_rules(&sea,709,LL_RULE_WORKING_SHORE_V2));
    s.tick=8000;s.firstLand=3600;s.n=1;s.deaths=29;
    memset(topo,200,sizeof topo);
    memset(s.lights,0,sizeof s.lights);
    memset(sea.shore.bias+1,0,(MAX-1)*sizeof(float));
    Mote *a=offspring(s.life);
    s.life[0].x=180;s.life[0].y=90;s.life[0].energy=0;s.life[0].think=s.tick+6;
    a->x=480;a->y=360;a->angle=0;a->motor[1]=.5f;a->grip=.8f;a->think=s.tick+6;
    LLShoreBody born=projected(31);
    assert(!born.growth&&!born.grip.boundPair);
    ShoreLoadBody b=develop(a,born.birth.bias);
    s.materials.count=1;
    LLFrond *p=s.materials.pieces;
    *p=shaft(&b,b.pairs);
    p->born=s.tick;p->y+=4;p->owner=0;
    int key=pickup(&b,p,a->grip);
    assert(key==b.pairs);
    // No direct binding write. Production pickup chooses a pair and the
    // newborn immediately fills the slot vacated by its parent.
    ll_step(&sea,4);
    LLShoreBody held=projected(31);
    assert(s.n==1&&s.life[0].id==31&&held.grip.activePair==key&&held.grip.reed.slot==1);
    assert(held.x>born.x&&held.growth>0&&ll_valid(&sea));
    assert(!memcmp(&born.birth,&held.birth,sizeof born.birth));
    saved=sea;
    finish_loaded_birth();
    expected=sea;
    sea=saved;
    finish_loaded_birth();
    assert(!memcmp(&expected,&sea,sizeof sea));
    printf("PASS active birth 31, native pickup pair %d/%d, compaction, checkpoint, release and birth 32\n",key,b.pairs);
}

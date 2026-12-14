// Only these two calls are redirected on a disposable world. Ordinary
// sensing, drag, energy, release, placement, sweeps and decisions still run.
static struct {
    int id,tick,picked,solved,links;
    float pressure;
    Form form;
    LLTipAnchor anchor;
    LLTipStep step;
} intervention;

static int trials_pickup(Mote *a){
    if(a->id!=intervention.id)return 0;
    assert(activeContext==&copy&&!intervention.picked++);
    if(s.tick==intervention.tick){
        assert(!a->holding&&a->grip>.15f&&!memcmp(&copy,&frozen,sizeof copy));
        LLTipAnchor *hit=&intervention.anchor;
        if(hit->slot)mat_grab(a,hit->slot,hit->offset);
    }
    assert(a->holding==intervention.anchor.slot);
    intervention.links=a->holding?mat_degree(s.materials.pieces+a->holding-1):0;
    intervention.pressure=a->grip;
    return 1;
}
static int trials_haul(Mote *a){
    if(a->id!=intervention.id)return 0;
    assert(activeContext==&copy&&!intervention.solved++);
    LLBlueprintBody b;
    ShoreBodyMap map;
    assert(shore_body_map(a,1,&map)&&blueprint_pose(a,&map,NULL,&b));
    LLTipPose pose=develop(b,intervention.form);
    LLFrond *p=s.materials.pieces+a->holding-1;
    int dead=a->energy<=0||s.tick-a->birth>=a->ageLimit;
    LLTipStep step=pull(&pose,p,&intervention.anchor,a->grip,dead,intervention.form.mode);
    intervention.step=step;
    if(step.release!=LL_SHORE_HELD)mat_release(a,p);
    else{
        LLMaterials *m=&s.materials;
        if(!p->moving&&step.after.moving){
            m->moves++;
            if(!m->firstMove){m->firstMove=s.tick;m->movePiece=a->holding;}
        }
        *p=step.after;
    }
    return 1;
}

static Outcome free_motion(const Input *r,const LLFrond *pieces,int n,Form form){
    Outcome o={0};
    assert(!form.reach&&!form.pressure&&!r->side);
    o.anchor=select_shaft(r,pieces,n,form);
    int target=r->start.shaft.reed.slot;
    const LLFrond *start=pieces+target-1;
    int check=parent_form(r,form);
    intervention.id=r->start.id;
    intervention.tick=r->start.scope.tick;
    intervention.form=form;
    intervention.anchor=o.anchor;
    copy=prior;
    if(check)plain=prior;
    for(int j=0;j<TICKS;j++){
        intervention.picked=intervention.solved=0;
        assert(ll_shore_step(&copy,&ledger)&&ledger.scope.complete&&ll_valid(&copy));
        assert(ledger.scope.tick==intervention.tick+j&&ledger.scope.epoch==r->start.scope.epoch);
        assert(intervention.picked==1&&intervention.solved==!!o.anchor.slot);
        LLShoreEffort paid=payment(&ledger,intervention.id);
        LLShoreEffort bill=charge(intervention.id,o.anchor.slot,intervention.pressure,
                                  intervention.links,r->start.actual.body.power);
        assert(!memcmp(&paid,&bill,sizeof bill));
        const LLShoreHaul *h=haul(&ledger,intervention.id);
        assert(!!h==!!o.anchor.slot);
        if(h){
            assert(h->reed.slot==o.anchor.slot&&h->reed.born==o.anchor.born&&h->pair==1);
            assert(h->release==intervention.step.release&&h->grabOffset==o.anchor.offset);
            assert(intervention.step.grip==paid.grip&&intervention.step.carry==paid.carry);
        }
        if(o.anchor.slot!=target){
            o.grip=paid.grip;o.carry=paid.carry;
        }else accumulate(&o,&intervention.step);
        if(check){
            int id=intervention.id;
            intervention.id=0;
            ll_step(&plain,1);
            assert(!memcmp(&copy,&plain,sizeof copy));
            intervention.id=id;
        }
        if(o.release!=LL_SHORE_HELD)break;
    }
    intervention.id=0;
    const LLFrond *end=o.anchor.slot==target?&copy.state.materials.pieces[target-1]:start;
    score_motion(&o,start,end,r->start.actual.body.radius);
    if(check){
        int left=TICKS-(ll_tick(&copy)-ll_tick(&prior));
        ll_step(&copy,left);
        ll_step(&plain,left);
        assert(!memcmp(&copy,&plain,sizeof copy));
    }
    return o;
}

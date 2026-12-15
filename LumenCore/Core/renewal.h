#ifndef LL_RENEWAL_H
#define LL_RENEWAL_H
// At most 192 releases and 256 shade credits. All bindings precede the
// unlink pass, so at most 288 undirected joins and 288 breaks can occur.
_Static_assert(MAT_MAX==192&&MAT_LINKS==3&&MAX==256,"Renewal event bounds");

static float mat_tip2(const LLFrond *p){
    // A shaft has no distinguished end. Measure rotation without including
    // translation. Its nearest equivalent orientation is at most pi/2 away.
    float turn=fabsf(diff(p->angle-p->liftAngle));
    if(turn>PI*.5f)turn=PI-turn;
    return sq(2*p->half*sinf(.5f*turn));
}
static int mat_fresh_contact(const LLFrond *p,const LLFrond *q){
    // Without a history buffer the other shaft must be known stationary
    // since pickup. Exclude replacement, later handling, or a short grab
    // with no dated placement establishing its release before this lift.
    if(p->broken||q->broken||p->wear>=1||q->wear>=1||q->born>p->grabTick||
       q->grabTick>q->placed||(q->placed&&q->placed>=p->grabTick))return 0;
    LLFrond lift=*p;
    lift.x=p->liftX;lift.y=p->liftY;lift.angle=p->liftAngle;
    return !mat_touch(&lift,q,.5f*(p->width+q->width)+2.f);
}
static LLRelease *renewal_release(const Mote *a,const LLFrond *p,float strain,float limit2){
    LLRenewalTick *t=renewalRecord;
    if(t->releases>=MAT_MAX){t->scope.complete=0;return NULL;}
    unsigned flags=0;
    if(a->grip<-.14f)flags|=LL_RELEASE_MOTOR;
    if(strain>limit2)flags|=LL_RELEASE_STRAIN;
    if(a->energy<=0)flags|=LL_RELEASE_STARVED;
    if(s.tick-a->birth>=a->ageLimit)flags|=LL_RELEASE_AGE;
    if(s.materials.controls&MAT_NO_GRIP)flags|=LL_RELEASE_CONTROLS;
    LLRelease *r=t->release+t->releases++;
    int pair=activeContext->shore.rules?activeContext->shore.pair[a-s.life]:1;
    *r=(LLRelease){{a->holding,p->born},a->id,a->birth,p->grabTick,pair,p->maker,p->revision,p->revision,
        flags,a->palm.decisions?a->think-6:0,{p->liftX,p->liftY,p->liftAngle},{p->x,p->y,p->angle},
        p->half,p->width,p->wet,p->wear,a->grip,a->energy,
        d2(p->liftX,p->liftY,p->x,p->y),mat_tip2(p),strain,limit2,t->links};
    return r;
}
static LLRenewalLink *renewal_link(int i,int j,const Mote *mover){
    LLRenewalTick *t=renewalRecord;
    if(t->links>=MAT_MAX*MAT_LINKS){t->scope.complete=0;return NULL;}
    const LLFrond *p=s.materials.pieces+i,*q=s.materials.pieces+j;
    LLRenewalLink *link=t->link+t->links++;
    *link=(LLRenewalLink){mover?LL_RENEWAL_JOIN:LL_RENEWAL_BREAK,
        {i+1,p->born},{j+1,q->born},p->revision,q->revision,
        mover?mover->id:0,mover?mover->birth:0,0,p->wear,q->wear,p->wear,q->wear};
    if(mover)t->joins++;
    else{
        t->breaks++;
        for(int k=0;k<t->releases;k++){
            LLRelease *r=t->release+k;
            if(r->reed.slot==i+1||r->reed.slot==j+1)r->breaks++;
        }
    }
    return link;
}
static void renewal_shade(const Mote *a,int i,float raw,float increment,int qualified){
    LLRenewalTick *t=renewalRecord;
    if(t->shades>=MAX){t->scope.complete=0;return;}
    const LLFrond *p=s.materials.pieces+i;
    const LLExposure *v=s.materials.visits+(a-s.life);
    t->shade[t->shades++]=(LLRenewalShade){{i+1,p->born},p->revision,p->maker,a->id,a->birth,
        a->id!=p->maker,qualified,a->x,a->y,raw,increment,v->energy};
}
#endif

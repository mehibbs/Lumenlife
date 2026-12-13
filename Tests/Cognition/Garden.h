// Artificial common environment. Cross early/late physical traits and
// initial policies, holding both learning genes at the late child's values.
typedef struct {
    int epoch;
    Mote child,without;
    SocialBody extra,withoutExtra;
    TideBody body;
} Donor;
static Donor donors[2];
static LLContext pool;
static void retain_donor(const Mote *a,int slotIndex){
    int band=(s.tick-1)/(5*MINUTE);
    if(band!=0&&band!=5)return;
    Donor *d=donors+(band==5);
    if(d->epoch)return;
    d->epoch=s.epoch;d->child=*a;d->without=omitted;
    d->body=activeContext->tide.bodies[slotIndex];
    d->extra=activeContext->social.bodies[slotIndex];d->withoutExtra=noSocialMotor;
}
static double garden_trial(uint seed,int social,int body,int policy,int keep,int frozen,int side,int patch,double *practice){
    const Donor *p=donors+policy,*b=donors+body;
    activeContext=&pool;
    // A single animal in daylight, without companions, materials or offspring.
    memset(&s,0,sizeof s);
    memset(&pool.tide,0,sizeof pool.tide);
    memset(&pool.social,0,sizeof pool.social);
    pool.seed=seed;pool.social.enabled=social;pool.tide.wild=1;night=0;
    s.n=s.epoch=1;
    Mote *a=s.life;
    a->id=s.serial=donors[1].child.id;
    memcpy(a->gene,b->child.gene,sizeof a->gene);
    for(int j=3;j<=4;j++)a->gene[j]=donors[1].child.gene[j];
    memcpy(a->calls,b->child.calls,sizeof a->calls);
    a->power=b->child.power;a->reach=b->child.reach;
    *tide_body(a)=b->body;
    set_policy(a,social?social_body(a):NULL,keep?&p->child:&p->without,keep?&p->extra:&p->withoutExtra,FULL);
    lab.freeze=frozen;
    double start=lab.solo;
    // Re-centre between offers. Carry experience, reward and memory through
    // the switch. No hint of the next offer is supplied to the learner.
    for(int k=0;k<12;k++){
        if(k==6){*practice=lab.solo-start;start=lab.solo;}
        a->x=W/2;a->y=H/2;a->energy=60;a->vx=a->vy=a->angle=0;a->light=-1;
        a->calls[3]=a->flash=a->injury=0;
        tide_body(a)->fatigue=0;
        float angle=side*(.30f+.07f*(k%3));
        if(k>=6&&patch==1)angle=-angle;
        if(k>=6&&patch==2)angle+=side*PI*.5f;
        s.lights[0]=(Light){a->x+78*cs(angle),a->y+78*sn(angle),1,s.tick+1};
        s.rng=hash(seed^hash(0xb02045u+k));
        for(int t=0;t<60;t++){
            s.tick++;senseGrid();signals_step(a);move(a);contact(a);
            assert(a->energy>0);
        }
        assert(a->neural[0]==10*(k+1));
    }
    return lab.solo-start;
}
static void garden(FILE *fp,uint seed,int social){
    if(!donors[0].epoch||donors[0].epoch!=donors[1].epoch)return;
    for(int body=0;body<2;body++)for(int policy=0;policy<2;policy++)
    for(int keep=0;keep<2;keep++)for(int frozen=0;frozen<2;frozen++)
    for(int side=-1;side<=1;side+=2)for(int patch=0;patch<3;patch++){
        double practice=0,food=garden_trial(seed,social,body,policy,keep,frozen,side,patch,&practice);
        fprintf(fp,"%u,%d,%d,%d,%d,%d,%d,%d,%d,%d,%d,%d,%d,%.8f,%.8f\n",seed,social,donors[0].epoch,
            donors[0].child.birth,donors[0].child.id,donors[1].child.birth,donors[1].child.id,
            body,policy,keep,frozen,side,patch,practice,food);
    }
}

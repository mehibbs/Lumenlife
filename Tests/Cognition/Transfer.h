// Called after the body and the optional social readout have been initialised.
// Rewind only inherit()'s draws. The palm uses its own deterministic key.
enum { MOTOR=1, RECURRENT=2, HAND=4, FULL=7, MINUTE=60*HZ };
static int duration,observing,lastMinute,lastBlock,enrolled,deep;
static Mote omitted,twin;
static SocialBody noSocialMotor;
static uint expectedRng;
static int focal,children;
static unsigned char depth[MAX_IDS];

static void prepare_birth(Mote *a,Mote *p){
    assert(a->id>0&&a->id<MAX_IDS);
    if(focal){
        depth[a->id]=p&&depth[p->id]&&depth[p->id]<3?depth[p->id]+1:0;
        children+=depth[a->id]==2;
    }
    if(!p||!observing||s.tick>duration)return;
    int minute=(s.tick-1)/MINUTE,block=minute/5;
    if(minute==lastMinute)return;
    lastMinute=minute;
    int firstInBlock=block!=lastBlock;
    deep=firstInBlock&&block%6==0;
    lastBlock=block;
    if(!firstInBlock&&activeContext->social.enabled)return;
    assert(!enrolled);
    enrolled=a->id;
    uint saved=s.rng;
    twin=*a;
    inherit(&twin,p);palm_inherit(&twin,p);
    expectedRng=s.rng;s.rng=saved;
    Mote donor=*p;
    memcpy(donor.hidden,p->bornHidden,sizeof donor.hidden);
    memcpy(donor.brain,p->base,sizeof donor.brain);
    memcpy(donor.palm.policy,p->palm.origin,sizeof donor.palm.policy);
    omitted=*a;
    inherit(&omitted,&donor);palm_inherit(&omitted,&donor);
    assert(expectedRng==s.rng);
    s.rng=saved;
    if(activeContext->social.enabled){
        SocialBody *parent=social_body(p),*child=social_body(a);
        noSocialMotor=*child;
        for(int k=0;k<MOT;k++)for(int i=0;i<LL_SOCIAL_INPUTS;i++){
            float w=parent->base[k][i];
            assert(child->brain[k][i]==.97f*(w+.68f*(parent->brain[k][i]-w)));
            noSocialMotor.base[k][i]=noSocialMotor.brain[k][i]=.97f*w;
        }
        for(int j=0;j<LL_SOCIAL_SLOTS;j++)assert(!child->peers[j].id);
    }
}
static void verify_birth(Mote *a){
    if(!observing||enrolled!=a->id)return;
    assert(expectedRng==s.rng&&!memcmp(&twin,a,sizeof twin));
    assert(omitted.power==a->power&&omitted.reach==a->reach);
    if(lab.freeze)assert(!memcmp(&omitted,a,sizeof omitted));
}
// Earlier inherited changes and mutations survive in every arm. Also set
// the origins, since retention during learning pulls towards these arrays.
static void set_policy(Mote *a,SocialBody *extra,const Mote *from,const SocialBody *social,int groups){
    if(groups&MOTOR){
        memcpy(a->brain,from->brain,sizeof a->brain);
        memcpy(a->base,from->base,sizeof a->base);
        a->uptake=from->uptake;
        if(extra){
            memcpy(extra->brain,social->brain,sizeof extra->brain);
            memcpy(extra->base,social->base,sizeof extra->base);
        }
    }
    if(groups&RECURRENT){
        memcpy(a->hidden,from->hidden,sizeof a->hidden);
        memcpy(a->bornHidden,from->bornHidden,sizeof a->bornHidden);
        a->neural[5]=from->neural[5];
    }
    if(groups&HAND){
        memcpy(a->palm.policy,from->palm.policy,sizeof a->palm.policy);
        memcpy(a->palm.origin,from->palm.origin,sizeof a->palm.origin);
        a->palm.retained=from->palm.retained;
    }
}

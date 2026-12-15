// Mechanism, observer isolation and exact continuation for the 9.0 wild sea.
#include <assert.h>
#include <stdio.h>
#include <stddef.h>
#include <stdlib.h>
#include <string.h>
#include "../LumenCore/LumenCore.c"

static LLContext sea,saved,replay,plain;
static LLHistory notes,copy;
static void mechanisms(void){
    ll_init_wild(&plain,71001);
    ll_init_social(&sea,71001);
    assert(ll_is_social(&sea)&&!ll_is_social(&plain)&&!ll_social_hash(&plain));
    assert(!memcmp(&plain,&sea,offsetof(LLContext,social)));
    LLSocialView view;
    assert(ll_social(&sea,1,&view)&&!view.count&&!view.decision);
    assert(!ll_social(&plain,1,&view)&&!view.version);
    assert(!ll_social(&sea,0,&view)&&!ll_social(&sea,31,&view));
    Mote *a=s.life,*b=a+1;
    SocialBody *self=social_body(a);
    uint stream=s.rng;
    s.tick=5;
    social_sense(a,b);
    assert(self->neighbour==2&&!self->input[LL_FAMILIAR]);
    LLSocialMemory *m=social_recall(a,2);
    assert(m->first==5&&m->sightings==1&&!m->returns);
    social_exchange(a,b,4,1);
    social_exchange(b,a,3,1);
    social_exchange(b,a,8,0);
    social_meal(a,b,6);
    assert(m->received==3&&m->given==4&&m->lost==8&&m->taken==0);
    assert(m->giftsIn==1&&m->giftsOut==1&&m->drainsIn==1&&m->shared==1);
    const LLSocialMemory *other=social_recall(b,1);
    assert(other->received==4&&other->given==3&&other->taken==8&&!other->lost);
    s.tick+=6*HZ;
    social_sense(a,b);
    assert(!m->returns&&self->input[LL_RECEIVED]==.3f&&self->input[LL_LOST]==.8f&&self->input[LL_TOGETHER]==.6f);
    social_sense(a,NULL);
    assert(!self->neighbour&&!social_dot(self,self->input));
    social_fade(self);
    assert(m->trace[LL_RECEIVED]>.29f&&m->trace[LL_RECEIVED]<.3f);
    s.tick+=6*HZ+1;
    social_sense(a,b);
    assert(m->returns==1&&m->sightings==3);
    for(int i=2;i<10;i++)social_sense(a,a+i);
    assert(ll_social(&sea,1,&view)&&view.count==5&&social_recall(a,2)->received==3);
    assert(s.rng==stream);
    self->brain[0][1]=.8f;
    social_birth(b,a);
    assert(ll_social(&sea,2,&view)&&!view.count&&!view.decision);
    assert(social_body(b)->base[0][1]==.97f*(.68f*.8f)&&!social_body(b)->elig[0][1]);
    assert(!social_body(b)->value[0]&&!social_body(b)->input[0]);
    social_remove(1,0);
    assert(memcmp(&sea.social.bodies[1],&self[0],sizeof *self)!=0);
    assert(social_body(b)->brain[0][1]==.8f&&self->brain[0][1]==0);
    for(int i=0;i<400;i++){s.tick+=HZ;social_fade(social_body(b));}
    assert(ll_social(&sea,2,&view)&&!view.count);
    ll_init_wild(&sea,71001);
    assert(!memcmp(&sea,&plain,sizeof sea));
}

static void observe(unsigned seed,int report){
    ll_init_social(&sea,seed);
    ll_history_init(&sea,&notes);
    plain=sea;
    int used=0,returns=0,both=0,changes=0;
    float best=0;
    for(int t=1;t<=11520;t++){
        ll_history_step(&sea,&notes,1);
        if(seed==709&&t==277){
            assert(ll_hash(&sea)==1761443520u&&ll_tide_hash(&sea)==810532983u&&ll_social_hash(&sea)==2945894641u);
        }
        if(report&&(t==277||t==1744||t==9600)){
            printf("sample %u tick %d living %d world %u tide %u memory %u\n",
                seed,t,sea.state.n,ll_hash(&sea),ll_tide_hash(&sea),ll_social_hash(&sea));
        }
        if(t==4800){saved=sea;copy=notes;}
        assert(ll_tick(&sea)==t);
        if(!(t%160))assert(ll_valid(&sea));
        for(int i=0;i<sea.state.n;i++){
            const Mote *a=sea.state.life+i;
            const SocialBody *b=sea.social.bodies+i;
            if(b->decision!=t)continue;
            LLSocialView v;
            assert(ll_social(&sea,a->id,&v)&&v.id==a->id&&v.seed==seed&&v.tick==t&&v.decision==t);
            assert(v.epoch==sea.state.epoch&&v.count<=LL_SOCIAL_SLOTS);
            if(!v.neighbour){assert(!social_dot(b,b->input));continue;}
            int j=0;
            while(j<v.count&&v.peers[j].id!=v.neighbour)j++;
            // Contact follows sensing. An additional partner on this tick
            // can evict the weakest trace, even the one just sampled.
            if(j==v.count){
                int replaced=0;
                for(int k=0;k<v.count;k++)replaced+=v.peers[k].lastContact==t;
                assert(v.count==LL_SOCIAL_SLOTS&&replaced);
                continue;
            }
            assert(v.peers[j].lastSeen==t);
            const LLSocialMemory *m=v.peers+j;
            if(seed==709&&t==1744&&a->id==1){
                printf("records %d last %d returns %d first %d given %.2f received %.2f lost %.2f\n",
                    v.count,v.neighbour,m->returns,m->first,m->given,m->received,m->lost);
                LLMind mind;
                assert(ll_mind(&sea,a->id,&mind)&&mind.tick==v.decision);
            }
            float strength=0;
            for(int k=0;k<MOT;k++)strength+=fabsf(v.drive[k]);
            if(strength>0)used++;
            if(m->returns)returns++;
            if(m->received>0&&m->lost>0){
                both++;
                if(m->returns&&strength>best){
                    best=strength;
                    if(report)printf("sea %u tick %d id %d peer %d returns %d received %.2f lost %.2f drive %.6f\n",
                        seed,t,a->id,v.neighbour,m->returns,m->received,m->lost,strength);
                }
            }
            if(v.input[0]>0&&strength>.01f)changes++;
        }
    }
    ll_step(&plain,11520);
    assert(!memcmp(&plain,&sea,sizeof sea));
    replay=saved;
    ll_history_step(&replay,&copy,11520-4800);
    assert(!memcmp(&replay,&sea,sizeof sea)&&!memcmp(&copy,&notes,sizeof notes));
    assert(used&&changes&&returns&&ll_valid(&replay)&&ll_social_hash(&replay));
    printf("PASS %u decisions with drive %d repeated sightings %d mixed %d hashes %u %u %u (%u bytes)\n",
        seed,used,returns,both,ll_hash(&sea),ll_tide_hash(&sea),ll_social_hash(&sea),ll_size());
}
static void extinction(void){
    ll_init_social(&sea,71009);
    ll_step(&sea,6273);
    LLSocialView view;
    assert(ll_valid(&sea)&&s.n==0&&s.epoch==1&&!ll_social(&sea,1,&view));
    const int old=s.serial;
    ll_step(&sea,47);assert(s.n==0);
    ll_step(&sea,1);assert(s.epoch==2&&s.n==30);
    for(int id=1;id<=old;id++)assert(!ll_social(&sea,id,&view));
    for(int i=0;i<30;i++){
        assert(ll_social(&sea,old+i+1,&view)&&view.epoch==2);
        for(int j=0;j<view.count;j++)assert(view.peers[j].id>old);
        for(int k=0;k<4;k++)assert(!view.drive[k]);
    }
    assert(ll_valid(&sea));
    puts("PASS empty sea, new era and no prior recognition");
}
// Independent endpoints for the live benchmark. The renderer advances
// 810 frames at 60 Hz, including 90 warm-up frames, from tick 9,600.
static void benchmark(unsigned seed){
    const int ticks[]={9654,9816,10248,11760};
    for(int arm=0;arm<2;arm++){
        if(arm)ll_init_social(&sea,seed);
        else ll_init_wild(&sea,seed);
        for(int i=0;i<4;i++){
            ll_step(&sea,ticks[i]-ll_tick(&sea));
            assert(ll_valid(&sea)&&ll_tick(&sea)==ticks[i]);
            printf("%u,%d,%d,%u,%u,%u\n",seed,arm,ticks[i],
                ll_hash(&sea),ll_tide_hash(&sea),ll_social_hash(&sea));
        }
    }
}
int main(int argc,char **argv){
    if(argc>=3&&!strcmp(argv[1],"--bench")){
        puts("seed,social,tick,world,tide,memory");
        for(int i=2;i<argc;i++)benchmark((unsigned)strtoul(argv[i],NULL,10));
        return 0;
    }
    mechanisms();
    extinction();
    if(argc>1){observe((unsigned)atoi(argv[1]),1);return 0;}
    observe(709,0);observe(71003,0);
    return 0;
}

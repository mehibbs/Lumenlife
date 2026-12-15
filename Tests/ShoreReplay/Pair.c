// Only the synthetic v1 fixture supplies a different binding. Set it at
// genesis and on admission, before a child can act. No source rewriting,
// modification of the v2 contact search or input from disk.
#define ll_init_rules replay_init
#define ll_step replay_step
#define ll_lives_step replay_lives
#define ll_history_step replay_history
#define ll_shore_step replay_shore
#include "../../LumenCore/LumenCore.c"
#undef ll_init_rules
#undef ll_step
#undef ll_lives_step
#undef ll_history_step
#undef ll_shore_step

static int alternate;
void fixture_second_pair(int enabled){alternate=enabled;}
static int inject(const void *ctx){return alternate&&ll_rules(ctx)==LL_RULE_WORKING_SHORE_V1;}
static void admit(LLContext *ctx,int serial){
    if(ctx->state.serial==serial)return;
    for(int i=0;i<ctx->state.n;i++)if(ctx->state.life[i].id>serial)ctx->shore.pair[i]=2;
}
int ll_init_rules(void *ctx,unsigned seed,unsigned rules){
    if(!replay_init(ctx,seed,rules))return 0;
    if(inject(ctx))admit(ctx,0);
    return 1;
}
void ll_step(void *ctx,int ticks){
    if(!inject(ctx)){replay_step(ctx,ticks);return;}
    for(int i=0;i<ticks;i++){
        int serial=((LLContext*)ctx)->state.serial;
        replay_step(ctx,1);
        admit(ctx,serial);
    }
}
int ll_lives_step(void *ctx,LLHistory *h,int ticks,LLLifeWatch *watch,LLLifeSink sink,void *user){
    if(!inject(ctx))return replay_lives(ctx,h,ticks,watch,sink,user);
    int complete=1;
    for(int i=0;i<ticks;i++){
        int serial=((LLContext*)ctx)->state.serial;
        complete&=replay_lives(ctx,h,1,watch,sink,user);
        admit(ctx,serial);
    }
    return complete;
}
void ll_history_step(void *ctx,LLHistory *h,int ticks){
    if(!inject(ctx)){replay_history(ctx,h,ticks);return;}
    ll_lives_step(ctx,h,ticks,NULL,NULL,NULL);
}
int ll_shore_step(void *ctx,LLShoreTick *record){
    if(!inject(ctx))return replay_shore(ctx,record);
    int serial=((LLContext*)ctx)->state.serial;
    if(!replay_shore(ctx,record))return 0;
    admit(ctx,serial);
    return 1;
}

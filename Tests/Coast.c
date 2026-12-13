#include "../Source/ThirdParty/Lumen/LumenCore.h"
#include <stdio.h>
#include <stdlib.h>
#include <assert.h>
#include <string.h>
#include <math.h>
static LLActor *focus(LLPicture *p,int id){for(int i=0;i<p->count;i++)if(p->actors[i].id==id)return &p->actors[i];return NULL;}
int main(void){
 void *base=calloc(1,ll_size()),*game=calloc(1,ll_size()),*copy=calloc(1,ll_size());
 LLPicture *a=calloc(1,sizeof(*a)),*b=calloc(1,sizeof(*b));
 ll_init(base,306);ll_init_shore(game,306);ll_step(base,3500);ll_step(game,3500);
 assert(!memcmp(ll_bytes(base),ll_bytes(game),ll_state_size()));
 assert(ll_hash(game)==2260479629u); ll_view(game,a);
 assert(a->tick==3500&&a->pioneer==48);
 ll_step(base,1);ll_step(game,1);ll_view(game,b);
 float maxDistance=0,maxStance=0;int switches=0;
 for(int i=0;i<a->count;i++){
    LLActor *x=&a->actors[i],*y=focus(b,x->id);if(!y)continue;
    maxDistance=fmaxf(maxDistance,hypotf(x->x-y->x,x->y-y->y));
    maxStance=fmaxf(maxStance,fabsf(x->ground-y->ground));
    switches+=x->walking!=y->walking;
 }
 printf("3500->3501: n=%d walking toggles=%d max distance %.3f max stance change %.3f tide %d->%d. Hal: speed %.2f->%.2f radius %.2f->%.2f.\n",a->count,switches,maxDistance,maxStance,a->level,b->level,hypotf(focus(a,48)->vx,focus(a,48)->vy), hypotf(focus(b,48)->vx,focus(b,48)->vy),focus(a,48)->radius,focus(b,48)->radius);
 memcpy(copy,game,ll_size());
 int leave=0;while(ll_tick(game)<9600){
    ll_step(game,1);ll_view(game,b);LLActor *h=focus(b,a->pioneer);
    if((!h||!h->walking)&&!leave)leave=b->tick;
 }
 ll_step(copy,9600-3501);
 assert(ll_valid(game)&&ll_valid(base)&&ll_valid(copy));
 assert(!memcmp(ll_bytes(game),ll_bytes(copy),ll_state_size()));
 printf("3500 checksum %u, 9600 checksum %u Hal first water %d (+%.3fs) final pop %d\n",2260479629u,ll_hash(game),leave,(leave-3500)/16.f,b->count);
 assert(ll_hash(game)==539607571u && leave==6178);
 free(a); free(b); free(game); free(copy); free(base);
 return 0;
}

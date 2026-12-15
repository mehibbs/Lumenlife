// Replay a selected episode without experimental hooks. Only movements in
// the output event table are sampled here. See the separate shelter tracks.
#include <stdio.h>
#include <assert.h>
#include "LumenCore/LumenCore.c"
#ifdef NDEBUG
#error Assertions required
#endif
static LLContext world;
static Mote *person(int id){
    for(int i=0;i<s.n;i++)if(s.life[i].id==id)return &s.life[i];
    return NULL;
}
int main(void){
    ll_init_wild(&world,71003);
    FILE *fp=NULL;
    assert(!fopen_s(&fp,"Finn.csv","wb")&&fp);
    fprintf(fp,"seed,tick,epoch,kind,a,b,credit,finnX,finnY,echoX,echoY,finnEnergy,echoEnergy\n");
    int emitted=0;
    for(int t=1;t<=28800;t++){
        int head=world.tide.head;
        ll_step(&world,1);
        if(t<9449||t>12584)continue;
        for(int i=head;i!=world.tide.head;i=(i+1)%LL_BEATS){
            LLBeat e=world.tide.beats[i];
            if(!((e.a==105&&e.b==112)||(e.a==112&&e.b==105)))continue;
            if(e.kind!=LL_GIVE&&e.kind!=LL_TAKE&&e.kind!=LL_PURSUIT&&e.kind!=LL_SHARE)continue;
            Mote *a=person(105),*b=person(112);
            assert(a&&b&&e.tick==t&&s.epoch==1);
            fprintf(fp,"71003,%d,%d,%d,%d,%d,%.9g,%.9g,%.9g,%.9g,%.9g,%.9g,%.9g\n",
                t,s.epoch,e.kind,e.a,e.b,e.value,a->x,a->y,b->x,b->y,a->energy,b->energy);
            emitted++;
        }
    }
    assert(ll_valid(&world)&&ll_hash(&world)==1790690459u&&ll_tide_hash(&world)==2516122503u);
    assert(emitted&& !fclose(fp));
    printf("Verified Finn and Echo, %d interactions\n",emitted);
    return 0;
}

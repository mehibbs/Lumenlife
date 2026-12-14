#include <stdio.h>
#include "Banks.h"
#ifdef NDEBUG
#error Assertions required
#endif
static unsigned char height[BANK_N];
static BankMap map;

static void channel(int join){
    for(int i=0;i<BANK_N;i++){
        int x=i%BANK_COLS;
        height[i]=(unsigned char)((x<89||x>91||(join&&i<BANK_COLS))?150:130);
    }
    bank_build(&map,height,140);
}
static void terrain_tests(void){
    channel(0);
    int west=bank_at(&map,880,500),east=bank_at(&map,920,500);
    assert(west>0&&east>0&&west!=east&&west==bank_at(&map,0,0)&&east==bank_at(&map,1800,1170));
    assert(!bank_at(&map,885,500)&&!bank_at(&map,915,500));
    assert(bank_at(&map,884.99f,500)==west&&bank_at(&map,915.01f,500)==east);
    assert(!bank_firm(&map,880,500,.73999f)&&bank_firm(&map,880,500,.74f)==west);
    assert(!bank_firm(&map,900,500,.95f));
    assert(bank_at(&map,-1,400)<0&&bank_at(&map,NAN,400)<0&&bank_firm(&map,900,500,NAN)<0);
    memset(height,255,sizeof height);
    assert(!bank_at(&map,900,500)); // still the frozen terrain
    channel(1);
    assert(bank_at(&map,880,500)==bank_at(&map,920,500)&&!bank_at(&map,900,500));
    channel(0);
    bank_build(&map,height,129);
    assert(bank_at(&map,880,500)==bank_at(&map,920,500));
    bank_build(&map,height,256);
    assert(!bank_at(&map,880,500));
    // A four-neighbour raster misses a dry saddle. An eight-neighbour
    // raster falsely joins a submerged saddle. Test both diagonals.
    for(int flip=0;flip<2;flip++)for(int delta=-1;delta<=1;delta++){
        memset(height,0,sizeof height);
        int a=30*BANK_COLS+20;
        height[a+flip]=144;height[a+BANK_COLS+1-flip]=(unsigned char)(146+delta);
        height[a+1-flip]=137;height[a+BANK_COLS+flip]=132;
        bank_build(&map,height,140);
        int one=bank_at(&map,(float)(200+10*flip),300);
        int two=bank_at(&map,(float)(210-10*flip),310);
        assert(one>0&&two>0&&((one==two)==(delta>0)));
    }
    puts("PASS fixed bank geography, dry threshold, waterline ties, connected bay and both saddle orientations");
}
int main(void){
    terrain_tests();
    return 0;
}

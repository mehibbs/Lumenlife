// Compile this file as both C11 and C++17. No engine or viewer required.
#include <assert.h>
#include <stdio.h>
#include "../../Source/Lumenlife/CrossingBanks.h"
#ifdef NDEBUG
#error The geography checks require assertions
#endif

static CrossingBanks banks;
static unsigned char heights[CROSSING_MAP];
static CrossingPoint point(int tick,float x,float y){
    CrossingPoint p={tick,1,15,-3,x,y,10,.4f};
    return p;
}
static void channel(int bay){
    for(int j=0;j<CROSSING_ROWS;j++)for(int i=0;i<CROSSING_COLUMNS;i++)
        heights[i+j*CROSSING_COLUMNS]=(unsigned char)(i>=88&&i<=92&&(!bay||j>1)?118:126);
    assert(crossing_banks(&banks,heights,CROSSING_MAP,120,850,600));
}

static void paths(int bay){
    channel(bay);
    // Changing the source after freezing must not change either replay.
    memset(heights,255,sizeof heights);
    CrossingTrack across={0},back={0};
    for(int t=0;t<=128;t++){
        float progress=t<=64?0.f:1.25f*(t-64);
        CrossingPoint p=point(t,860+progress,600);
        CrossingPoint q=point(t,860+(progress<=40?progress:80-progress),600);
        assert(crossing_sample(&banks,&across,&p)&&crossing_sample(&banks,&back,&q));
        assert(across.last.x==p.x&&across.last.y==p.y&&across.last.angle==p.angle);
        if(t<=96)assert(across.outcome==CROSSING_PENDING&&!across.toBank&&!across.exit.tick);
        if(across.outcome&&across.exit.tick==t){
            assert(across.departure.tick<across.entry.tick&&across.entry.tick<t);
            assert(across.departure.x<880&&across.entry.x<=880&&across.exit.x>920);
        }
    }
    assert(across.samples==129&&across.fromBank==1&&across.toBank==(bay?1:94));
    assert(across.outcome==(bay?CROSSING_SAME_BANK:CROSSING_OTHER_BANK));
    assert(back.outcome==CROSSING_RETURN&&back.toBank==back.fromBank);
    CrossingPoint late=point(129,940,600);
    assert(!crossing_sample(&banks,&across,&late)&&across.outcome==CROSSING_INCOMPLETE);
}

static void saddle(void){
    int k=90+60*CROSSING_COLUMNS;
    for(int flip=0;flip<2;flip++)for(int rise=1;rise<=3;rise++){
        memset(heights,118,sizeof heights);
        heights[k+flip]=heights[k+CROSSING_COLUMNS+1-flip]=(unsigned char)(120+rise);
        assert(crossing_banks(&banks,heights,CROSSING_MAP,120,900,600));
        float h;
        int a=crossing_bank_at(&banks,900.5f+9*flip,600.5f,&h);
        int b=crossing_bank_at(&banks,909.5f-9*flip,609.5f,&h);
        assert(a>0&&b>0&&(a==b)==(rise>2));
        if(rise==2)assert(!crossing_bank_at(&banks,905,605,&h)&&h==0);
    }
}

static void incomplete(void){
    channel(0);
    for(int i=0;i<7;i++){
        CrossingTrack t={0};
        CrossingPoint a=point(40,860,600),b=point(41,862,600);
        assert(crossing_sample(&banks,&t,&a));
        if(i==0)b.id++;
        if(i==1)b.birth++;
        if(i==2)b.epoch++;
        if(i==3)b.tick++;
        if(i==4)b.x=NAN;
        if(i==5)b.radius=0;
        if(i==6)b.angle=NAN;
        assert(!crossing_sample(&banks,&t,&b)&&t.outcome==CROSSING_INCOMPLETE);
        assert(!t.fromBank&&!t.toBank&&!crossing_sample(&banks,&t,&a));
    }
    CrossingTrack t={0};
    for(int i=0;i<32;i++){
        CrossingPoint p=point(42+i,900+1.5f*i,600);
        assert(crossing_sample(&banks,&t,&p));
    }
    assert(t.outcome==CROSSING_PENDING&&!t.entry.tick&&!t.toBank);
    assert(!crossing_banks(&banks,heights,CROSSING_MAP-1,120,850,600)&&!banks.ready);
}

int main(void){
    paths(0);paths(1);saddle();incomplete();
    printf("PASS full-map banks, distant bay, saddle ties, return, prefix through 128, missing identity. Map %zu bytes, track %zu\n",
           sizeof(CrossingBanks),sizeof(CrossingTrack));
    return 0;
}

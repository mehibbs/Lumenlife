// Inserted only in the scratch reader. Supply and motor observations are
// outputs. Control arms still run the original movement code.
#pragma once
typedef struct {
    uint rng;
    int offers,n;
    struct { int slot,type,birth;uint generation;float x,y; } arrival[FOOD];
    float motor[MAX][4],signal[MAX];
} TickInputs;
static TickInputs taps;
static void supply_tap(int i){
    assert(taps.n<FOOD);
    int n=taps.n++;
    taps.arrival[n].slot=i+1;taps.arrival[n].type=s.lights[i].type;
    taps.arrival[n].birth=s.lights[i].birth;taps.arrival[n].generation=activeContext->shore.generation[i];
    taps.arrival[n].x=s.lights[i].x;taps.arrival[n].y=s.lights[i].y;
}
static void start_taps(void){taps.n=taps.offers=0;}

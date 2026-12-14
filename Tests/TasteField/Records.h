#pragma once
#include <stdint.h>

typedef struct {
    int id,era,entry,birth,parent,units,parentUnits,death;
} Admission;
typedef struct {
    int born,slot,generation,era,type,source,profile,partA;
    int exitTick,fate,pushes;
    float originX,originY,x,y;
} Allocation;
typedef struct {
    int tick,ordinal,era,slot,born,generation,created,profile,source,partA,id,birth,units;
    float x,y,before,ordinary,offered,absorbed,after;
} Receipt;
_Static_assert(sizeof(Admission)==32&&sizeof(Allocation)==60&&sizeof(Receipt)==80,
               "Update the independent history reader before changing the layout");

int digest_matches(void *data,unsigned bytes,const char *reference);

typedef struct {
    unsigned seed;
    int tick,lives,arrivals,meals;
    const char *lifeHash,*foodHash,*mealHash;
    unsigned world,tide,social,body,lights,blueprint,rng;
    int era,population,births,deaths,grips,moves,zero,decisions,bodyTicks;
    int fleckSupply,grainSupply,pearls,fleckContacts,grainContacts;
    double food,singles,pairs,movement,signal,grip,load,gifts,taken,drain,stored;
} Expected;
#include "Pins.h"

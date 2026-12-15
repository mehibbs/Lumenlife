#pragma once
#include "../../../LumenCore/Core/material_types.h"
#include "LumeTaste.h"
// Stable C ABI for the renderer. Storage belongs to the caller. The core has
// no window, audio, library initialization or platform runtime of its own.
#ifdef __cplusplus
extern "C" {
#endif
typedef struct {
    int id, parent, clan, gen, pairs, decisions, walking, birthTick, trailCount;
    int children, meals, gifts, lessons;
    float x,y,vx,vy,angle,radius,energy,signal,ground,stride,flash,hue;
    int holding,handDecisions;
    float reach,power,originReach,originPower,grip,assist,handLearn,handInherited,handNow,handBirth;
    float gene[6],motor[4],memory[10],prob[4],prior[4],trail[12][2];
    // The body and feeding ledger follow identity across slot compaction.
    float fang,plate,veil,burst,rot,juvenile;
    int raids,pursuits,scavenges;
    float gathered,stolen,recycled;
} LLActor;
// Extra data for one animal's most recent decision. LLActor already
// carries its resulting memory and four motor commands.
typedef struct {
    int tick;
    float inputs[32], previous[10];
    float hidden[10][42], motorWeights[4][10];
    float error, change;
} LLMind;
enum {
    LL_FEED=1, LL_SHARE=2, LL_GIVE=3, LL_TAKE=4, LL_BUD=5, LL_LOSS=6, LL_SCAVENGE=7, LL_PURSUIT=8,
    LL_BEATS=512, LL_REMAINS=128
};
// A acts on B. BUD uses child and parent, LOSS uses deceased and final
// drainer (zero if none). Value is credited energy, or 1 for death by age.
typedef struct { int tick,kind,a,b; float x,y,value; } LLBeat;
typedef struct { int id,clan; float x,y,radius,hue,fresh; } LLRemains;
typedef struct {float x,y; int kind;} LLMote;
typedef struct {
    int tick, count, numFood, level, firstLanding, pioneer, generation, births, deaths, lessons, epoch, lineage[5];
    unsigned int seed;
    float daylight;
    LLActor actors[256];
    LLMote food[320];
    LLMaterials materials;
    int wild,numBeats,numRemains;
    LLBeat beats[LL_BEATS]; // oldest first, through and including this tick
    LLRemains remains[LL_REMAINS];
} LLPicture;
unsigned int ll_size(void);
unsigned int ll_state_size(void);
void ll_init(void *ctx,unsigned int seed);
void ll_init_shore(void *ctx,unsigned int seed);
void ll_init_wild(void *ctx,unsigned int seed);
// ll_hash/ll_bytes retain the classic state format. Wild resume must
// also verify the tide hash after deterministic reconstruction.
unsigned int ll_tide_hash(const void *ctx);
void ll_step(void *ctx,int ticks);
const LLMaterials *ll_materials(const void *ctx);
int ll_tick(const void *ctx);
int ll_nudge(void *ctx,int kind,float x,float y);
int ll_valid(void *ctx);
void ll_view(void *ctx,LLPicture *out);
int ll_mind(const void *ctx,int id,LLMind *out);
void ll_map(const void *ctx,unsigned char *height);
unsigned int ll_hash(const void *ctx);
const unsigned char *ll_bytes(const void *ctx);
#ifdef __cplusplus
}
#endif

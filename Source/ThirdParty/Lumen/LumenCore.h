#pragma once
#include "../../../Bridge/Core/material_types.h"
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
} LLActor;
typedef struct {float x,y; int kind;} LLMote;
typedef struct {
    int tick, count, numFood, level, firstLanding, pioneer, generation, births, deaths, lessons, epoch, lineage[5];
    unsigned int seed;
    float daylight;
    LLActor actors[256];
    LLMote food[320];
    LLMaterials materials;
} LLPicture;
unsigned int ll_size(void);
unsigned int ll_state_size(void);
void ll_init(void *ctx,unsigned int seed);
void ll_init_shore(void *ctx,unsigned int seed);
void ll_step(void *ctx,int ticks);
const LLMaterials *ll_materials(const void *ctx);
int ll_tick(const void *ctx);
int ll_nudge(void *ctx,int kind,float x,float y);
int ll_valid(void *ctx);
void ll_view(void *ctx,LLPicture *out);
void ll_map(const void *ctx,unsigned char *height);
unsigned int ll_hash(const void *ctx);
const unsigned char *ll_bytes(const void *ctx);
#ifdef __cplusplus
}
#endif

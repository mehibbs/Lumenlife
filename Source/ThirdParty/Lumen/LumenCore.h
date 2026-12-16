#pragma once
#include "../../../LumenCore/Core/material_types.h"
#include "LumeTaste.h"
// Native C interface shared with C++ callers. Use the platform's default packing.
// Contexts and output records are caller-owned. Supply separate, suitably aligned
// storage for each input, output and scratch buffer unless explicitly shared.
// Calls are synchronous. Serialize calls even across different worlds because
// the active context and temporary grids are shared within one linked core.
// The core has no window, audio or platform startup of its own.
//
// Tick zero is the initial state. Time advances at 16 ticks per simulated second.
// Positions and lengths use world units, velocities use units per second, and
// angles use radians. The renderer converts XY at ten centimetres per unit.
#ifdef __cplusplus
extern "C" {
#endif
// A living actor at the picture tick. Use id within a run to follow a life
// across slot swaps. Founders can have a negative birthTick. Trail points
// are newest first, sampled every other tick. Only trailCount points are valid.
typedef struct {
    int id, parent, clan, gen, pairs, decisions, walking, birthTick, trailCount;
    int children, meals, gifts, lessons;
    float x,y,vx,vy,angle,radius,energy,signal,ground,stride,flash,hue;
    int holding,handDecisions;
    float reach,power,originReach,originPower,grip,assist,handLearn,handInherited,handNow,handBirth;
    // Motor order is turn, thrust, energy exchange, light. prob and prior
    // are current and birth-policy preferences before exploration. motor
    // includes exploration and any hand adjustment to the first two axes.
    float gene[6],motor[4],memory[10],prob[4],prior[4],trail[12][2];
    // The body and feeding ledger follow identity across slot compaction.
    float fang,plate,veil,burst,rot,juvenile;
    int raids,pursuits,scavenges;
    float gathered,stolen,recycled;
} LLActor;
// Most recent decision, which can precede the picture tick. inputs and
// previous are the incoming sensations and memory. hidden holds the updated
// weights in that column order. motorWeights contains only the ten memory
// columns per motor. LLActor carries the resulting memory and commands.
typedef struct {
    int tick;
    float inputs[32], previous[10];
    float hidden[10][42], motorWeights[4][10];
    float error, change;
} LLMind;
// Last completed Wild decision. Rows of hidden read inputs and previous,
// rows of motors and critic read inputs and updated memory. Palm rows
// (grip, turn, thrust) read handInputs only once handDecisions is nonzero.
// Error credits the past action. Baseline is the new critic prediction.
typedef struct {
    int id, tick, ordinal, handDecisions;
    float inputs[32], previous[10], memory[10], leak[10];
    float hidden[10][42], motors[4][42], critic[42], palm[3][22];
    float handInputs[22], prior[4], preference[4], command[4];
    float error, change, reward, baseline, grip, gripPreference, gripPrior;
} LLDecision;
enum {
    LL_FEED=1, LL_SHARE=2, LL_GIVE=3, LL_TAKE=4, LL_BUD=5, LL_LOSS=6, LL_SCAVENGE=7, LL_PURSUIT=8,
    LL_BEATS=512, LL_REMAINS=128
};
// A acts on B. BUD uses child and parent, LOSS uses deceased and final
// drainer (zero if none). Value is credited energy, or 1 for death by age.
typedef struct { int tick,kind,a,b; float x,y,value; } LLBeat;
typedef struct { int id,clan; float x,y,radius,hue,fresh; } LLRemains;
typedef struct {float x,y; int kind;} LLMote;
// A value snapshot. Read the prefixes selected by count, numFood, numBeats
// and numRemains. Unused elements can retain earlier contents. Food is
// compacted in native slot order (1 single, 2 pearl). level is the water
// threshold in height-map values and can reach 256.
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
// Allocate ll_size() bytes (malloc is sufficient) and initialise before use.
// On Windows x64 the full 12.9 context is 2,837,384 bytes. A byte copy at a
// completed tick can advance independently with the same build. Keep its
// LLHistory at that tick separately when replaying observed events.
unsigned int ll_size(void);
// ll_state_size() is the classic World prefix only (2,607,084 bytes on x64).
// The terrain, rule-specific state and other context data follow that prefix.
unsigned int ll_state_size(void);
void ll_init(void *ctx,unsigned int seed);
void ll_init_shore(void *ctx,unsigned int seed);
void ll_init_wild(void *ctx,unsigned int seed);
// Zero for a non-wild world. Save verification also needs the rule ID and
// applicable social, shore, blueprint and taste checksums.
unsigned int ll_tide_hash(const void *ctx);
// Pass a nonnegative tick count. Use ll_tick to confirm the destination.
// The raw step does not update a separate history or life ledger.
void ll_step(void *ctx,int ticks);
// Borrowed, like ll_bytes. The pointer belongs to this context, and the
// contents can change on any mutation. Copy before advancing or releasing it.
const LLMaterials *ll_materials(const void *ctx);
int ll_tick(const void *ctx);
// kind selects bloom (1), sanctuary (2) or blight (3) at world XY.
// A successful nudge changes the current tick's state without advancing time.
// Reproducing such a run also requires the ordered interventions at each tick.
int ll_nudge(void *ctx,int kind,float x,float y);
// Check an initialised context. This does not validate arbitrary file bytes.
int ll_valid(void *ctx);
// These observations do not advance the simulation or sample the policy.
void ll_view(void *ctx,LLPicture *out);
// Supply a living serial ID and a writable output. Missing actors and actors
// with no decision return zero and leave the output untouched.
int ll_mind(const void *ctx,int id,LLMind *out);
// Returns one for a living ID, with ordinal zero until the first decision.
// Missing IDs and other rule sets return zero and leave out untouched.
int ll_decision(const void *ctx, int id, LLDecision *out);
// Copy 181 x 118 unsigned bytes, indexed by x + 181*y. Adjacent grid
// samples are ten world units apart on each axis.
void ll_map(const void *ctx,unsigned char *height);
// ll_hash covers exactly ll_state_size() bytes at the borrowed ll_bytes
// address. To restore a save, reconstruct from seed and rules and compare
// the resulting bytes and checksums. The prefix alone cannot resume a run.
unsigned int ll_hash(const void *ctx);
const unsigned char *ll_bytes(const void *ctx);
#ifdef __cplusplus
}
#endif

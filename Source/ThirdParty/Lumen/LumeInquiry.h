#pragma once
#include "LumeHistory.h"
// 6.0 observer ABI. Never append diagnostics to World, LLActor or LLHistory.
// Clients own the copies. All entry points run serially on the simulation thread.
#ifdef __cplusplus
extern "C" {
#endif
enum { LL6_ABI=60001, LL6_KEEP=0, LL6_MOVEMENT=1, LL6_GRIP=2, LL6_BOTH=3,
       LL6_SOLO=1, LL6_PAIR=2, LL6_DRAIN=3, LL6_REMAINS=4, LL6_PRE=32, LL6_POST=960 };
typedef struct {
    unsigned int version, bytes, contextBytes, trialBytes;
    int inputs, cells, mask, motors, handInputs, handOutputs, ticksPerSecond, decisionTicks;
} LL6Layout;
typedef struct {
    unsigned int seed;
    int shore, epoch, tick, pupil, teacher, sequence; // absolute history ordinal, one based
} LL6Key;
typedef struct {
    int tick, kind, partner, replaced;
    float amount, shown[5];
} LL6Gain;
typedef struct {
    int tick, ordinal, parent, root, teacherRoot, previous, hand;
    LL6Gain example;
    float input[32], memory[10], local[8];
    float inherited[5], preference[5], exploration[5], sampled[5], actual[5], change[5];
} LL6Decision;
typedef struct {
    float x,y;
    int kind;
} LL6Point;
typedef struct {
    int tick, alive, teacherAlive, death, teacherDeath;
    int solo, paired, giftsOut, giftsIn, drainsOut, drainsIn, further, latestTeacher, demonstrated;
    float x, y, angle, energy, tx, ty, heading, food, travel, turn, pace, call;
    unsigned int rng;
    int level, count;
    LL6Point nearby[24]; // 1/2 food, 3 neighbour, 4 frond centre
} LL6Moment;
typedef struct {
    LL6Key key;
    int omit, matched, skipped, overflow;
    LL6Decision decision;
    LL6Gain lastGain;
    LL6Moment moment;
} LL6Trial;
// Returned by value. Check version and bytes against LL6_ABI and sizeof(LL6Layout),
// contextBytes against ll_size(), and trialBytes against sizeof(LL6Trial).
LL6Layout ll6_layout(void);
// Start reads a matched context and history before the lesson and initialises
// the trial. Start at or before tick-32 to retain gain provenance. key.shore
// stores the living-shore flag. sequence counts from the start
// of the journal, even when that event will occupy a reused ring slot.
int ll6_start(const void *ctx,const LLHistory *h,LL6Trial *out,LL6Key key,int omit);
// Advance disposable context and history copies one tick per call, reusing
// the same trial through key.tick + LL6_POST. Copy moment before the next
// step. A failed event match can be detected after stepping. Discard the
// rejected branch instead of retrying from its possibly advanced state.
int ll6_step(void *copy,LLHistory *h,LL6Trial *trial);
#ifdef __cplusplus
}
#endif

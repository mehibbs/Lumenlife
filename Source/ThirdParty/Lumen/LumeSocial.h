#pragma once

// A read-only snapshot from one completed tick. Entirely local to a run and
// epoch. Serial numbers are lookup keys, never inputs to a Lume's policy.
#ifdef __cplusplus
extern "C" {
#endif
enum {
    LL_SOCIAL_ABI=90001, LL_SOCIAL_SLOTS=5, LL_SOCIAL_INPUTS=4,
    LL_FAMILIAR=0, LL_RECEIVED=1, LL_LOST=2, LL_TOGETHER=3
};
typedef struct {
    int id,first,lastSeen,lastContact,sightings,returns;
    int giftsIn,giftsOut,drainsIn,drainsOut,shared;
    // Actual amounts over this retained record. Taken is the debit to the
    // other animal, lost is the debit to this one, before conversion.
    float received,given,lost,taken;
    float trace[LL_SOCIAL_INPUTS];
} LLSocialMemory;

typedef struct {
    unsigned int version,seed;
    int epoch,tick,id,count;
    LLSocialMemory peers[LL_SOCIAL_SLOTS];
    // Last decision. The nearest visible neighbour can be new. Inputs are
    // from BEFORE this sighting. Drive is the learned contribution to each
    // motor's raw score before saturation, exploration and hand adjustment.
    int decision,neighbour;
    float input[LL_SOCIAL_INPUTS],drive[4],preference[4];
} LLSocialView;

// Only new wild seas use social memory. Historical seas stay reproducible.
void ll_init_social(void *ctx,unsigned int seed);
// Select by live serial ID. The returned peers[0..count) are copied records
// and can include a peer that has since died. A failed read clears *out.
int ll_social(const void *ctx,int id,LLSocialView *out);
int ll_is_social(const void *ctx);
// Zero outside the social rule. Two Lights uses the same internal storage
// for a different record and has its own ll_taste_hash.
unsigned int ll_social_hash(const void *ctx);
#ifdef __cplusplus
}
#endif

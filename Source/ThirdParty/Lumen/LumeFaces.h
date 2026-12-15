#pragma once
#include "LumeSocial.h"

// A short observer report. Side 0 is the selected Lume, side 1 its peer.
// All times are inclusive ticks. A sighting is a real nearest-neighbour
// decision. An absence of sightings says nothing about distance.
#ifdef __cplusplus
extern "C" {
#endif
enum {
    LL_FACE_TICKS=1920, LL_FACE_ROWS=96, LL_FACE_DISTANCE=300,
    LL_FACE_NEAREST=1, LL_FACE_GIFT, LL_FACE_DRAIN, LL_FACE_MEAL, LL_FACE_APART
};
typedef struct {
    int tick,through,kind,actor;
    int sightings[2],first[2],again[2];
    // Gift transferred, drain absorbed by actor / removed from target,
    // or each animal's actual food credit.
    float energy[2];
} LLFaceRow;
typedef struct {
    int id,count,clipped,returns[2];
    LLSocialView reverse; // zero if the peer is no longer alive
    LLFaceRow rows[LL_FACE_ROWS];
} LLFacePair;
typedef struct {
    unsigned int seed;
    int epoch,id,first,tick,count;
    LLFacePair peers[LL_SOCIAL_SLOTS];
} LLFaceHistory;

// Supply ll_size() bytes of separate scratch. The checkpoint and ll_social
// snapshot must belong to the same run. Choose a checkpoint between ticks
// after-159 and after inclusive. Only ticks in (after, view.tick] in the
// selected epoch are eligible, spanning at most LL_FACE_TICKS ticks.
// Replay writes scratch and verifies the reconstructed social view. A
// failure clears the report but may already have overwritten scratch.
int ll_faces(const void *checkpoint,void *scratch,int after,const LLSocialView *view,LLFaceHistory *out);
#ifdef __cplusplus
}
#endif

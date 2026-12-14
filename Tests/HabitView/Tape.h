// Private scratch format for one MSVC build. Never read by the game.
#pragma once
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>

#ifdef NDEBUG
#error The habit checks require assertions.
#endif

enum {
    FirstSea = 71001, LastSea = 71004, Horizon = 9600, DecisionTicks = 6,
    Separation = 96, LifeLimit = 256, DecisionLimit = 50000, EncounterLimit = 5000,
    SoloGain = 2, SoloAhead = 3, SoloAcross = 4, PearlGain = 5,
    LastTurn = 24, LastPace = 25, HandNear = 0, HandLoaded = 5, Turn = 0
};

typedef enum {
    Immature, Walking, Laden, Remains, NoLight, Ambiguous, Contact, Competitor,
    Pearl, Hand, Reflection, OutsideRange, OutsideBearing, SameApproach, Accepted, Classes
} Reason;

typedef struct {
    Mote initial;
    int entry, era, root, death, decisions;
} Life;

typedef struct {
    int id, tick, ordinal, lessons;
    int teacher, demo, handDecisions, hasHand;
    float shown[MOT], handShown, feedback, input[IN], local[8];
    uint beforeDraws, afterDraws;
    float motor[MOT], noiseTurn, heading, turned, vision, distance, bearing;
    int slot, born, generation;
    Reason reason;
} Decision;

typedef struct {
    uint seed, world, tide;
    int lives, count, accepted;
    Life life[LifeLimit];
    Decision rows[DecisionLimit];
    // Additional native snapshots for a subset of candidate decisions.
    // "accepted" counts these. Only Review resolves final encounter counts.
    Mote checked[EncounterLimit];
} Tape;

static Tape tape;

static int direction(float value){
    return (value > 0) - (value < 0);
}

static int in_window(float bearing, float fraction){
    if (!(fraction >= .25f && fraction <= .75f)) return OutsideRange;
    if (!(fabsf(bearing) >= 25 && fabsf(bearing) <= 75)) return OutsideBearing;
    return Accepted;
}

static int same_approach(int tick, int lastSeen, int usedGeneration, int generation){
    // The first absent decision is six ticks after the last sighting.
    return generation == usedGeneration && tick - lastSeen - DecisionTicks < Separation;
}

static size_t tape_size(void){
    assert(tape.accepted >= 0 && tape.accepted <= EncounterLimit);
    return offsetof(Tape, checked) + tape.accepted * sizeof(Mote);
}

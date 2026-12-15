// Only the scratch bridge calls these hooks. No experimental switch in play.
#include "LumenCore/LumenCore.c"
#include "Tape.h"

typedef struct {
    int usedGeneration, lastSeen;
} Approach;

static LLContext source;
static Approach seen[LifeLimit][FOOD];
static int generation[FOOD];
static int tie, touching, contested, scent;
static Decision *pending;

static void admit_life(Mote *a){
    assert(a->id == tape.lives + 1 && a->id < LifeLimit);
    Life *life = &tape.life[++tape.lives];
    life->initial = *a;
    life->entry = s.tick;
    life->era = s.epoch;
    life->root = a->parent ? tape.life[a->parent].root : a->id;
    assert(life->root && !memcmp(a->base, a->brain, sizeof a->base));
    assert(!memcmp(a->hidden, a->bornHidden, sizeof a->hidden));
}

static void lost_life(int id){
    assert(id > 0 && id <= tape.lives && !tape.life[id].death);
    tape.life[id].death = s.tick;
}

static void allocate_light(int index){
    ++generation[index];
}

static void inspect_light(Mote *a, int index, float vision, float closest){
    Light *light = &s.lights[index];
    assert(light->type == 1 && generation[index] > 0);
    assert(d2(a->x, a->y, light->x, light->y) == closest);
    pending->slot = index + 1;
    pending->born = light->birth;
    pending->generation = generation[index];
    pending->vision = vision;
    pending->distance = root(closest);

    float radius = rBody(a);
    touching = closest < sq(radius + 7);
    for (int i = 0; i < FOOD; ++i){
        const Light *other = &s.lights[i];
        if (!other->type || i == index) continue;
        float distance = d2(a->x, a->y, other->x, other->y);
        if (other->type == 1){
            assert(distance >= closest);
            if (distance == closest) tie = 1;
        } else if (distance < sq(radius + 21)){
            touching = 1;
        }
    }
    for (int i = 0; i < activeContext->tide.falls; ++i){
        LLRemains *body = &activeContext->tide.fall[i].body;
        float distance = d2(a->x, a->y, body->x, body->y);
        if (distance < sq(radius + .72f * body->radius)) touching = 1;
    }
    for (int i = 0; i < s.n; ++i){
        Mote *other = &s.life[i];
        if (other == a || other->energy <= 0) continue;
        float distance = d2(other->x, other->y, light->x, light->y);
        if (distance < closest && distance < sq(rBody(other) + 7)) contested = 1;
    }
}

// At the native receptor, before any learning, hand blend or translation.
static void sensed(Mote *a, int index, int remains, float vision, float closest, Mote *teacher){
    assert(!pending && tape.count < DecisionLimit);
    pending = &tape.rows[tape.count++];
    pending->id = a->id;
    pending->tick = s.tick;
    pending->beforeDraws = s.rng;
    pending->feedback = a->reward;
    pending->heading = a->angle;
    if (teacher){
        pending->teacher = teacher->id;
        pending->demo = teacher->demo;
        pending->handDecisions = teacher->palm.decisions;
        memcpy(pending->shown, teacher->shown, sizeof teacher->shown);
        pending->handShown = teacher->palm.shown[0];
    }
    tie = 0;
    touching = 0;
    contested = 0;
    scent = remains;
    if (!scent && index >= 0) inspect_light(a, index, vision, closest);
}

static void exploration(float draw){
    pending->noiseTurn = draw;
}

static Reason classify(Mote *a, int walking, int reflected){
    Decision *row = pending;
    int repeated = 0;
    if (row->slot){
        const Light *light = &s.lights[row->slot - 1];
        float expected[3];
        receptor(expected, light->x - a->x, light->y - a->y, row->vision,
            cs(row->heading), sn(row->heading));
        assert(!memcmp(expected, row->input + SoloGain, sizeof expected));
        row->bearing = atan2f(row->input[SoloAcross], row->input[SoloAhead]) * (180.f / PI);
        // Even an out-of-window look at the same source interrupts absence.
        Approach *prior = &seen[a->id][row->slot - 1];
        repeated = same_approach(s.tick, prior->lastSeen, prior->usedGeneration, row->generation);
        prior->lastSeen = s.tick;
    }
    if (s.tick - a->birth < maturity(a)) return Immature;
    if (walking) return Walking;
    if (a->holding) return Laden;
    if (scent) return Remains;
    if (!row->slot) return NoLight;
    if (tie) return Ambiguous;
    if (touching) return Contact;
    if (contested) return Competitor;
    if (row->input[PearlGain] > 0) return Pearl;
    if (row->local[HandNear] > 0 || row->local[HandLoaded] > 0) return Hand;
    if (reflected) return Reflection;
    Reason window = in_window(row->bearing, row->distance / row->vision);
    if (window != Accepted) return window;
    // Throttle full Mote snapshots, never the sensory tape. These are
    // provisional flags. Review.c resolves first eligibility after gaps,
    // including returns where the first sighting fell outside the window.
    if (repeated) return SameApproach;
    seen[a->id][row->slot - 1].usedGeneration = row->generation;
    return Accepted;
}

static void heading_applied(Mote *a, int walking){
    if (!pending) return;
    Decision *row = pending;
    assert(row->id == a->id && row->tick == s.tick && a->think == s.tick + DecisionTicks);
    row->ordinal = ++tape.life[a->id].decisions;
    assert(row->ordinal == (int)a->neural[0]);
    row->lessons = a->lessons;
    row->afterDraws = s.rng;
    row->hasHand = s.materials.count > 0;
    memcpy(row->input, a->input[0], sizeof row->input);
    memcpy(row->motor, a->motor, sizeof row->motor);
    if (row->hasHand) memcpy(row->local, a->palm.local, sizeof row->local);
    float expected = diff(row->heading + .085f * a->motor[Turn]);
    int reflected = (a->x <= 23 && cs(expected) < 0) || (a->x >= W - 23 && cs(expected) > 0)
        || (a->y <= 23 && sn(expected) < 0) || (a->y >= H - 23 && sn(expected) > 0);
    assert(reflected || a->angle == expected);
    row->turned = diff(a->angle - row->heading);
    row->reason = classify(a, walking, reflected);
    if (row->reason == Accepted){
        assert(direction(row->turned) == direction(a->motor[Turn]));
        assert(tape.accepted < EncounterLimit);
        tape.checked[tape.accepted++] = *a;
    }
    pending = NULL;
}

int main(void){
    for (uint seed = FirstSea; seed <= LastSea; ++seed){
        memset(&tape, 0, sizeof tape);
        memset(seen, 0, sizeof seen);
        memset(generation, 0, sizeof generation);
        tape.seed = seed;
        ll_init_wild(&source, seed);
        assert(ll_rules(&source) == LL_RULE_WILD);
        for (int stop = 1920; stop <= Horizon; stop += Horizon - 1920){
            ll_step(&source, stop - s.tick);
            assert(!pending && s.tick == stop && ll_valid(&source));
            tape.world = ll_hash(&source);
            tape.tide = ll_tide_hash(&source);
            printf("%u,%u,%d,%u,%u,%u,%d\n", seed, ll_rules(&source), stop,
                tape.world, tape.tide, s.rng, tape.count);
            uint expectedSeed, rule, world, tide, rng;
            int tick, count;
            assert(scanf_s("%u,%u,%d,%u,%u,%u,%d", &expectedSeed, &rule, &tick,
                &world, &tide, &rng, &count) == 7);
            assert(expectedSeed == seed && rule == LL_RULE_WILD && tick == stop);
            assert(world == tape.world && tide == tape.tide && rng == s.rng && count == tape.count);
        }
        char name[32];
        sprintf_s(name, sizeof name, "%u.bin", seed);
        FILE *out;
        assert(!fopen_s(&out, name, "wb"));
        assert(fwrite(&tape, tape_size(), 1, out) == 1);
        assert(!fclose(out));
    }
    return 0;
}

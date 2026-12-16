// The test process links its own strict C11 core. Only these synthetic
// boundary fixtures touch private fields. Ordinary controls run unmodified.
#include "../../LumenCore/LumenCore.c"

_Static_assert(offsetof(World, logN) == 11 * sizeof(int), "Runner WorldTotals cursor");
_Static_assert(MAX == 256 && FOOD == 320, "Runner per-tick bounds");

// Inspect the independent control by physical slot. Include inactive columns
// whose weights cannot be checked by comparing output preferences alone.
int matches_decision(const void *world, int slot, const LLDecision *sample) {
    const Mote *actor = &((const LLContext *)world)->state.life[slot];
    const float *input = actor->input[0];
    if (actor->id != sample->id || actor->neural[0] != sample->ordinal ||
        actor->neural[1] != sample->reward || actor->baseline != sample->baseline ||
        memcmp(actor->hidden, sample->hidden, sizeof actor->hidden) ||
        memcmp(actor->brain, sample->motors, sizeof actor->brain) ||
        memcmp(actor->value, sample->critic, sizeof actor->value) ||
        memcmp(actor->palm.policy, sample->palm, sizeof actor->palm.policy))
        return 0;

    // Birth preferences use a separate memory update on the same prior state.
    float birth[F];
    memcpy(birth, input, IN * sizeof(float));
    for (int j = 0; j < HID; ++j) {
        float previous = input[IN + j];
        birth[IN + j] = previous + leak(j) * (sat(dot(actor->bornHidden[j], input)) - previous);
    }
    for (int axis = 0; axis < MOT; ++axis)
        if (sat(dot(actor->base[axis], birth)) != sample->prior[axis])
            return 0;

    if (actor->palm.decisions) {
        const float *hand = sample->handInputs;
        return !memcmp(hand, actor->palm.local, sizeof actor->palm.local) && hand[8] == 1 &&
               hand[9] == input[1] && hand[10] == 2 * actor->reach - 1 &&
               hand[11] == 2 * actor->power - 1 &&
               !memcmp(hand + 12, actor->memory, sizeof actor->memory) &&
               sat(palm_dot(actor->palm.origin[0], hand)) == sample->gripPrior &&
               sat(palm_dot(sample->palm[0], hand)) == sample->gripPreference;
    }
    return 1;
}

void prepare_boundary(void *world, int tick, int serial, int generation) {
    World *w = &((LLContext *)world)->state;
    w->tick = tick;
    w->serial = serial;
    w->births = serial - w->n;
    w->deaths = w->births;
    w->record = generation;
    // Keep the founding cohort alive across the artificial clock jump.
    // Two fertile founders exercise genuine birth callbacks next tick.
    for (int i = 0; i < w->n; ++i) {
        w->life[i].ageLimit = 2100000000.f;
        w->life[i].breed = tick;
        w->life[i].energy = i < 2 ? 120.f : 70.f;
    }
}

void exhaust_events(void *world) {
    ((LLContext *)world)->state.logN = 2147483646;
}

void disturb_memory(void *world) {
    ((LLContext *)world)->state.life[0].memory[0] += .001f;
}

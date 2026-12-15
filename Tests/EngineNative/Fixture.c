// The test process links its own strict C11 core. Only these synthetic
// boundary fixtures touch private fields. Ordinary controls run unmodified.
#include "../../LumenCore/LumenCore.c"

_Static_assert(offsetof(World, logN) == 11 * sizeof(int), "Runner WorldTotals cursor");
_Static_assert(MAX == 256 && FOOD == 320, "Runner per-tick bounds");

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

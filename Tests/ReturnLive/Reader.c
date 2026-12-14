// Independent replay from an uninstrumented engine. Observe each completed
// tick, even if the live frame advanced across several decisions or events.
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include "../../Bridge/LumenCore.c"

#ifdef NDEBUG
#error This reader needs assertions
#endif

static LLContext sea;
static LLHistory history;
static unsigned decisions, eventCount;
static unsigned decisionOrder = 2166136261u;
static unsigned eventOrder = 2166136261u;

static void scheduled(int tick, int id, unsigned ordinal)
{
    decisionOrder = (decisionOrder ^ (unsigned)tick) * 16777619u;
    decisionOrder = (decisionOrder ^ (unsigned)id) * 16777619u;
    decisionOrder = (decisionOrder ^ ordinal) * 16777619u;
    ++decisions;
}

static void replay_tick(int tick)
{
    const World *world = &sea.state;
    const int founders = !world->n && tick >= world->wipe;
    for (int i = 0; i < world->n; ++i) {
        const Mote *actor = &world->life[i];
        if (actor->think <= tick)
            scheduled(tick, actor->id, (unsigned)actor->neural[0] + 1);
    }
    const Tide *tide = &sea.tide;
    int index = tide->head;
    ll_history_step(&sea, &history, 1);
    assert(history.tick == tick && world->tick == tick);
    // Replacement founders enter before movement. Ordinary buds enter after it.
    if (founders) {
        for (int i = 0; i < world->n; ++i) {
            const Mote *actor = &world->life[i];
            if (!actor->parent && actor->neural[0]) {
                assert(actor->neural[0] == 1);
                scheduled(tick, actor->id, 1);
            }
        }
    }
    // Never infer an order from an overwritten ring. Each observation
    // includes the native date, type, both participants, position and value.
    assert(tide->count < LL_BEATS || tide->beats[tide->head].tick < tick);
    while (index != tide->head) {
        const LLBeat *beat = &tide->beats[index];
        assert(beat->tick == tick);
        eventOrder = shore_hash_add(eventOrder, beat, sizeof *beat);
        ++eventCount;
        index = (index + 1) % LL_BEATS;
    }
}

static void sample(int full)
{
    const World *world = &sea.state;
    int held = 0;
    for (int i = 0; i < world->n; ++i)
        held += world->life[i].holding > 0;
    printf("%d,%d,%d,%u,%d,%u,%u,%u,%u", world->tick, world->n, world->serial,
           world->rng, held, decisions, decisionOrder, eventCount, eventOrder);
    if (full) {
        LLShoreHashes shore;
        unsigned blueprint, taste;
        assert(ll_valid(&sea) && ll_shore_hashes(&sea, &shore));
        assert(ll_blueprint_hash(&sea, &blueprint) && ll_taste_hash(&sea, &taste));
        printf(",%u,%u,%u,%u,%u,%u,%u,%u,%u,%u\n", ll_size(), ll_hash(&sea), ll_tide_hash(&sea),
               ll_social_hash(&sea), shore.rules, shore.body, shore.lights, blueprint, taste,
               shore_hash(&history, sizeof history));
    } else {
        puts(",,,,,,,,,,");
    }
}

int main(int argc, char **argv)
{
    if (argc < 5 || argc > 7)
        return 2;
    const unsigned seed = (unsigned)strtoul(argv[1], NULL, 10);
    const unsigned rule = (unsigned)strtoul(argv[2], NULL, 10);
    const int start = atoi(argv[3]);
    const int end = atoi(argv[4]);
    const int save1 = argc >= 6 ? atoi(argv[5]) : -1;
    const int save2 = argc >= 7 ? atoi(argv[6]) : -1;
    assert(start >= 0 && start < end && end <= 116080);
    assert(ll_init_rules(&sea, seed, rule) && ll_rules(&sea) == rule);
    ll_history_init(&sea, &history);
    ll_history_step(&sea, &history, start);
    assert(history.tick == start && ll_tick(&sea) == start);
    puts("tick,pop,lives,rng,held,decisions,decisionOrder,events,eventOrder,contextBytes,world,tide,memory,rules,body,lights,blueprint,taste,history");
    sample(1);
    for (int tick = start + 1; tick <= end; ++tick) {
        replay_tick(tick);
        sample(tick == end || tick == save1 || tick == save2);
    }
    return ferror(stdout) != 0;
}

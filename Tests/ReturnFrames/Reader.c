// Untimed reference. Replay the same core directly and in an independent
// DLL, as in TasteDelivery. Never load or instrument a Shipping binary.
#include <assert.h>
#include <stdio.h>
#include <string.h>
#include "Bridge/LumenCore.c"
#include "../Performance100/NativeApi.h"

#ifdef NDEBUG
#error Replay comparisons require assertions
#endif

__declspec(dllimport) const NativeApi *frameCore(void);

typedef struct {
    LLContext context;
    LLHistory history;
} Snapshot;

enum { FirstTick = 9600, LastDraw = 810, WarmDraws = 90 };
static Snapshot direct, opening, framed;
static const NativeApi *api;

// Both releases pick the first highest-energy swimmer, preferring land.
// This predicts the subject of shot 0. The package does not log its lens.
static int opening_subject(const World *world)
{
    const Mote *best = NULL;
    for (int i = 0; i < world->n; ++i) {
        const Mote *body = &world->life[i];
        if (!best || (body->walking && !best->walking)
            || (!!body->walking == !!best->walking && body->energy > best->energy))
            best = body;
    }
    return best ? best->id : 0;
}

static int present(const World *world, int subject)
{
    for (int i = 0; i < world->n; ++i)
        if (world->life[i].id == subject)
            return 1;
    return 0;
}

static void check_replay(int tick, unsigned rule)
{
    assert(ll_tick(&direct.context) == tick && direct.history.tick == tick);
    assert(ll_rules(&direct.context) == rule);
    assert(ll_valid(&direct.context) && api->valid(&framed.context));
    assert(memcmp(&direct, &framed, sizeof direct) == 0);
}

static void endpoints(unsigned seed, int rule, const char *mode)
{
    const int quarters[] = {1, 4, 12, 40};
    const char *speeds[] = {"0.25", "1", "3", "10"};
    int population[2161];
    memset(&direct, 0, sizeof direct);
    memset(&opening, 0, sizeof opening);
    assert(ll_init_rules(&direct.context, seed, rule));
    ll_history_init(&direct.context, &direct.history);
    for (int left = FirstTick; left > 0; left -= 137)
        ll_history_step(&direct.context, &direct.history, left < 137 ? left : 137);
    api->start(&opening.context, &opening.history, seed, rule);
    api->history(&opening.context, &opening.history, FirstTick);
    framed = opening;
    check_replay(FirstTick, rule);

    const World *world = &direct.context.state;
    const int subject = opening_subject(world);
    const unsigned initial = ll_hash(&direct.context);
    int lost = 0;
    population[0] = world->n;
    for (int i = 0; i < 4; ++i) {
        const int target = FirstTick + 54 * quarters[i];
        for (int tick = world->tick + 1; tick <= target; ++tick) {
            ll_history_step(&direct.context, &direct.history, 1);
            assert(world->tick == tick);
            population[tick - FirstTick] = world->n;
            if (subject && !lost && !present(world, subject))
                lost = tick;
        }

        double cursor = FirstTick;
        int low = MAX;
        int high = 0;
        framed = opening;
        for (int draw = 1; draw <= LastDraw; ++draw) {
            cursor += (1.f / 60.f) * 16. * (quarters[i] / 4.);
            int due = (int)cursor - framed.history.tick;
            if (due)
                api->history(&framed.context, &framed.history, due);
            const int offset = draw * quarters[i] / 15;
            assert(framed.history.tick == FirstTick + offset);
            const int count = population[offset];
            assert(framed.context.state.n == count);
            if (draw <= WarmDraws)
                continue;
            if (count < low)
                low = count;
            if (count > high)
                high = count;
        }
        check_replay(target, rule);
        LLShoreHashes shore;
        unsigned blueprint, taste;
        const LLContext *ctx = &direct.context;
        assert(ll_shore_hashes(ctx, &shore));
        assert(ll_blueprint_hash(ctx, &blueprint));
        assert(ll_taste_hash(ctx, &taste));
        printf("%u,%s,%s,%d,%d,%d,%u,%u,%u,%u,", seed, mode, speeds[i], target,
               low, high, world->rng, ll_hash(ctx), ll_tide_hash(ctx), ll_social_hash(ctx));
        printf("%u,%u,%u,%u,%u,%u,%d,%u,%d,%d\n", shore.rules, shore.body, shore.lights,
               blueprint, taste, shore_hash(&direct.history, sizeof direct.history),
               rule, initial, subject, lost);
    }
}

int main(void)
{
    api = frameCore();
    assert(api->contextBytes == sizeof(LLContext));
    assert(api->historyBytes == sizeof(LLHistory));
    assert(api->worldBytes == sizeof(World));
    puts("seed,mode,speed,tick,min,max,rng,world,tide,memory,rules,body,lights,"
         "blueprint,taste,history,rule,initial,subject,lost");
    const unsigned seeds[] = {91638, 91932};
    for (int i = 0; i < 2; ++i) {
        endpoints(seeds[i], LL_RULE_TASTE, "Taste");
        endpoints(seeds[i], LL_RULE_WILD, "Ordinary");
        endpoints(seeds[i], LL_RULE_SOCIAL, "Social");
        endpoints(seeds[i], LL_RULE_WORKING_SHORE_V1, "Working");
        endpoints(seeds[i], LL_RULE_WORKING_SHORE_V2, "Load");
        endpoints(seeds[i], LL_RULE_BLUEPRINT, "Blueprint");
        endpoints(seeds[i], LL_RULE_SHORE, "Shore");
        endpoints(seeds[i], LL_RULE_REFERENCE, "Reference");
    }
    return ferror(stdout) != 0;
}

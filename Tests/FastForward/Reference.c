// Independent, untimed native history for the offscreen proof. No stage,
// scheduler, saves or reconstruction from a proof checkpoint.
#include "LumenCore.h"
#include "LumeHistory.h"
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>

#ifdef NDEBUG
#error Assertions required
#endif

static LLHistory history;

static void sample(void *world, const char *point, int tick)
{
    assert(tick >= history.tick);
    ll_history_step(world, &history, tick - history.tick);
    assert(ll_valid(world) && ll_tick(world) == tick && history.tick == tick);
    const unsigned char *bytes = (const unsigned char *)&history;
    unsigned hash = 2166136261u;
    for (size_t i = 0; i < sizeof history; ++i)
        hash = (hash ^ bytes[i]) * 16777619u;
    printf("%s,%d,%u,%u,%u,%d,%d,%d,%d,%d,%d\n", point, tick, ll_hash(world), ll_tide_hash(world),
        hash, history.serial, history.count, history.births, history.deaths, history.epoch,
        ll_materials(world)->firstSite);
}

int main(int argc, char **argv)
{
    if (argc != 2 && argc != 4)
        return 2;
    const int seed = atoi(argv[1]);
    if (seed != 91932 && seed != 91638)
        return 2;
    void *world = calloc(1, ll_size());
    assert(world);
    ll_init_wild(world, seed);
    ll_history_init(world, &history);
    puts("point,tick,world,tide,history,lives,alive,births,deaths,era,site");
    sample(world, "start", 0);
    // Existing 10.7 ordinary endpoints, not the alternative rule on 91638.
    ll_history_step(world, &history, 11760);
    assert(ll_hash(world) == (seed == 91932 ? 3146599778u : 1180515245u));
    assert(ll_tide_hash(world) == (seed == 91932 ? 4064223951u : 187252703u));
    sample(world, "hour", 57600);
    if (argc == 4)
    {
        const int stop = atoi(argv[2]);
        const int loss = atoi(argv[3]);
        assert(stop >= 57600 + 480 && loss >= stop + 160 && loss <= 115200);
        sample(world, "stop", stop);
        sample(world, "interrupt", loss);
    }
    free(world);
    return ferror(stdout) != 0;
}

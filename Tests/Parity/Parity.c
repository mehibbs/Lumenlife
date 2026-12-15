// Compile this reader against the frozen 12.9 source. Only the DLL sees the
// working implementation, so internal renames cannot change the decoder.
#include <stdio.h>
#include <stdlib.h>
#include <LumenCore.c>
#include "Candidate.h"

typedef struct {
    LLContext context;
    LLHistory history;
} Snapshot;

_Static_assert(sizeof(Snapshot) == 2891044 && sizeof(Snapshot) == sizeof(LLContext) + sizeof(LLHistory),
               "Unexpected 12.9 checkpoint layout");

enum { RESTORE = 9600, STAMP = 11520, REPLAY = STAMP + 159, END_TICK = 11760 };
static const int checkpoints[] = {0, 7, 416, 2880, RESTORE, STAMP, REPLAY, END_TICK};
static const Candidate *core;
static Snapshot reference, live, restored, replay;
static unsigned seed, rule;
static int tick;

static void require(int ok, const char *reason)
{
    if (!ok) {
        fprintf(stderr, "seed=%u rule=%u tick=%d %s\n", seed, rule, tick, reason);
        exit(1);
    }
}

// Absolute byte offsets include inactive slots and the terrain alignment gap.
static void compare(const char *phase, const Snapshot *actual, size_t size)
{
    const byte *left = (const byte *)&reference;
    const byte *right = (const byte *)actual;
    if (!memcmp(left, right, size))
        return;
    size_t offset = 0;
    while (left[offset] == right[offset])
        ++offset;
    fprintf(stderr, "seed=%u rule=%u tick=%d %s byte=%zu expected=%02x actual=%02x",
            seed, rule, tick, phase, offset, left[offset], right[offset]);
    if (offset >= sizeof(LLContext)) {
        fprintf(stderr, " LLHistory+%zu", offset - sizeof(LLContext));
    } else if (offset >= offsetof(LLContext, blueprint)) {
        fprintf(stderr, " blueprint+%zu", offset - offsetof(LLContext, blueprint));
    } else if (offset >= offsetof(LLContext, shore)) {
        fprintf(stderr, " shore+%zu", offset - offsetof(LLContext, shore));
    } else if (offset >= offsetof(LLContext, social)) {
        fprintf(stderr, " social/taste+%zu", offset - offsetof(LLContext, social));
    } else if (offset >= offsetof(LLContext, tide)) {
        fprintf(stderr, " tide+%zu", offset - offsetof(LLContext, tide));
    } else if (offset >= offsetof(World, rng) && offset < offsetof(World, rain)) {
        fprintf(stderr, " rng+%zu", offset - offsetof(World, rng));
    } else if (offset >= offsetof(World, life) && offset < offsetof(World, lights)) {
        size_t relative = offset - offsetof(World, life);
        size_t slotIndex = relative / sizeof(Mote);
        size_t local = relative % sizeof(Mote);
        fprintf(stderr, " slot=%zu id=%d Mote+%zu", slotIndex, reference.context.state.life[slotIndex].id, local);
#define FIELD(name) if (local >= offsetof(Mote, name) && local < offsetof(Mote, name) + sizeof(((Mote *)0)->name)) \
        fprintf(stderr, " " #name "+%zu", local - offsetof(Mote, name))
        FIELD(baseline);
        FIELD(prior);
        FIELD(probs);
        FIELD(hidden);
        FIELD(base);
        FIELD(brain);
        FIELD(elig);
        FIELD(value);
        FIELD(trace);
        FIELD(memory);
        FIELD(motor);
        FIELD(bornHidden);
        FIELD(hiddenTrace);
        FIELD(input);
        FIELD(slope);
        FIELD(neural);
        FIELD(grip);
        FIELD(palm);
#undef FIELD
    }
    fputc('\n', stderr);
    exit(2);
}

// Reconstruct the transient pre-update prediction from the incoming weights
// and the recorded decision input. Match survivors by ID across slot swaps.
// A founder introduced mid-tick has no incoming checkpoint.
static unsigned forecasts(unsigned digest, const LLContext *before, const LLContext *after)
{
    for (int i = 0; i < after->state.n; ++i) {
        const Mote *now = &after->state.life[i];
        if (now->think != tick + 6 || now->id > before->state.serial)
            continue;
        int old = i;
        if (before->state.life[old].id != now->id) {
            old = 0;
            while (old < before->state.n && before->state.life[old].id != now->id)
                ++old;
            require(old < before->state.n, "missing prior actor");
        }
        const Mote *prior = &before->state.life[old];
        const float *input = now->input[0];
        float features[F];
        memcpy(features, input, IN * sizeof(float));
        for (int j = 0; j < HID; ++j) {
            float h = input[IN + j];
            features[IN + j] = h + leak(j) * (sat(dot(prior->hidden[j], input)) - h);
        }
        float estimate = dot(prior->value, features);
        if (after->social.enabled)
            estimate += social_dot(&after->social.bodies[i], before->social.bodies[old].value);
        float error = limit(now->neural[1] / 11 + .96f * estimate - prior->baseline, -1.5f, 1.5f);
        require(!memcmp(&error, &now->probs[4], sizeof error), "prediction error");
        digest = shore_hash_add(digest, &estimate, sizeof estimate);
        digest = shore_hash_add(digest, &now->baseline, sizeof now->baseline);
    }
    return digest;
}

// Consume all three ordered streams before wrap, including the initial START.
typedef struct {
    int log, head, total;
    unsigned events, predictions;
} Streams;

static void observe(Streams *streams)
{
    const World *world = &live.context.state;
    const Tide *tide = &live.context.tide;
    const LLHistory *notes = &live.history;
    require(world->logN - streams->log <= LOG && notes->total - streams->total <= LL_HISTORY_CAP,
            "event ring overflow");
    require(tide->count < LL_BEATS || tide->beats[tide->head].tick < tick, "beat ring overflow");
    while (streams->log < world->logN) {
        const Event *event = &world->events[streams->log++ % LOG];
        streams->events = shore_hash_add(streams->events, event, sizeof *event);
    }
    while (streams->head != tide->head) {
        const LLBeat *beat = &tide->beats[streams->head];
        streams->events = shore_hash_add(streams->events, beat, sizeof *beat);
        streams->head = (streams->head + 1) % LL_BEATS;
    }
    while (streams->total < notes->total) {
        const LLMemory *entry = &notes->events[streams->total++ % LL_HISTORY_CAP];
        streams->events = shore_hash_add(streams->events, entry, sizeof *entry);
    }
}

#define FNV_START 2166136261u
static void checkpoint(const Streams *streams)
{
    const LLContext *ctx = &live.context;
    unsigned weights = FNV_START, traces = FNV_START, actions = FNV_START;
    for (int i = 0; i < ctx->state.n; ++i) {
        const Mote *actor = &ctx->state.life[i];
#define ADD(group, member) group = shore_hash_add(group, &(member), sizeof(member))
        ADD(weights, actor->hidden);
        ADD(weights, actor->brain);
        ADD(weights, actor->value);
        ADD(weights, actor->palm.policy);
        ADD(traces, actor->hiddenTrace);
        ADD(traces, actor->elig);
        ADD(traces, actor->trace);
        ADD(traces, actor->palm.elig);
        ADD(actions, actor->probs);
        ADD(actions, actor->motor);
        ADD(actions, actor->grip);
        if (ctx->social.enabled) {
            const SocialBody *body = &ctx->social.bodies[i];
            ADD(weights, body->brain);
            ADD(weights, body->value);
            ADD(traces, body->elig);
            ADD(traces, body->trace);
            ADD(actions, body->drive);
        }
#undef ADD
    }
    LLShoreHashes shore;
    unsigned blueprint, taste;
    char digest[65];
    require(core->valid(&live.context) && core->rules(ctx) == rule, "invalid checkpoint");
    require(core->shoreHashes(ctx, &shore) && core->blueprintHash(ctx, &blueprint) &&
            core->tasteHash(ctx, &taste), "missing save checksums");
    require(sha256(&live, sizeof live, digest), "SHA-256 failed");
    printf("%u,%u,%d,%u,%u,%u,%u,%u,%u,%u,%u,%u,%u,%u,%u,%u,%u,%u,%u,%s\n",
           seed, rule, tick, ctx->state.rng, core->worldHash(ctx), core->tideHash(ctx), core->socialHash(ctx),
           shore.rules, shore.body, shore.lights, blueprint, taste, shore_hash(&live.history, sizeof live.history),
           shore_hash(&live, sizeof live), streams->events, streams->predictions, weights, traces, actions, digest);
    require(!fflush(stdout), "cannot write checkpoint");
}

static void start(Snapshot *image)
{
    require(core->init(&image->context, seed, rule) && core->rules(&image->context) == rule, "initialization");
    core->startHistory(&image->context, &image->history);
}

static void run(unsigned worldSeed, unsigned rules, int negative)
{
    seed = worldSeed;
    rule = rules;
    tick = 0;
    require(ll_init_rules(&reference.context, seed, rule), "12.9 initialization");
    ll_history_init(&reference.context, &reference.history);
    start(&live);
    Streams streams = {0, 0, 0, FNV_START, FNV_START};
    size_t next = 0;
    for (; tick <= END_TICK; ++tick) {
        if (tick) {
            ll_history_step(&reference.context, &reference.history, 1);
            streams.predictions = forecasts(streams.predictions, &live.context, &reference.context);
            core->advance(&live.context, &live.history, 1);
        }
        if (negative && tick == 7)
            ((byte *)&live.context.state.life[0].hiddenTrace)[0] ^= 1;
        require(reference.context.state.tick == tick && reference.history.tick == tick, "12.9 tick mismatch");
        compare("live", &live, sizeof live);
        observe(&streams);
        if (tick != checkpoints[next])
            continue;
        ++next;
        // Native restore reconstructs from seed. Do not seed it with live bytes.
        if (tick == RESTORE)
            start(&restored);
        if (tick >= RESTORE) {
            core->advance(&restored.context, &restored.history, tick - restored.history.tick);
            compare("restore", &restored, sizeof restored);
        }
        if (tick == STAMP)
            memcpy(&replay, &live, sizeof replay);
        if (tick == REPLAY) {
            core->advance(&replay.context, &replay.history, REPLAY - STAMP);
            compare("replay", &replay, sizeof replay);
        }
        if (tick == END_TICK) {
            core->raw(&replay.context, END_TICK - REPLAY);
            compare("raw continuation", &replay, sizeof(LLContext));
        }
        checkpoint(&streams);
    }
}

int main(int argc, char **argv)
{
    core = candidate_api();
    require(core->contextBytes == sizeof(LLContext) && core->worldBytes == sizeof(World) &&
            core->historyBytes == sizeof(LLHistory), "12.9 ABI size mismatch");
    if (argc == 2 && !strcmp(argv[1], "negative")) {
        run(91638, LL_RULE_WILD, 1);
        return 1;
    }
    require(argc == 1, "unexpected arguments");
    puts("seed,rule,tick,rng,world,tide,memory,rules,body,lights,blueprint,taste,history,final,"
         "events,predictions,weights,traces,actions,sha256");
    const unsigned seeds[] = {91638, 91932};
    const unsigned playable[] = {1, 2, 3, 4, 100, 101, 110, 112};
    const unsigned research[] = {10101, 10102, 103, 10301, 10302, 104, 10401, 105, 11001, 11002};
    for (size_t i = 0; i < _countof(seeds); ++i)
        for (size_t j = 0; j < _countof(playable); ++j)
            run(seeds[i], playable[j], 0);
    for (size_t j = 0; j < _countof(research); ++j)
        run(71003, research[j], 0);
    run(306, LL_RULE_SHORE, 0);
    return ferror(stdout) != 0;
}

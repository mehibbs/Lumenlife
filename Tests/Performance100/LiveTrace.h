#pragma once
// Probe-only interface. Never add diagnostic bytes to a world or stamp.
typedef struct {
    unsigned int ticks,decisions,sequence;
} Live100Counts;

static inline void live100_choice(Live100Counts *c,unsigned int tick,unsigned int id,unsigned int ordinal){
    c->sequence=(c->sequence^tick)*16777619u;
    c->sequence=(c->sequence^id)*16777619u;
    c->sequence=(c->sequence^ordinal)*16777619u;
    c->decisions++;
}

#ifdef __cplusplus
extern "C" {
#endif
void live100_begin(const void *world);
Live100Counts live100_counts(void);
unsigned int live100_rng(const void *world);
unsigned int live100_history(const void *record);
#ifdef __cplusplus
}
#endif

// Reconstruct forced decisions on copies. This program never calls ll_step.
#define LL_LAB 1
#include <stdio.h>
#include <stdlib.h>
#include "LumenCore/LumenCore.c"
#include "Tape.h"

enum { Training = 4, Later = 2, Choices = Horizon / DecisionTicks + 2 };

typedef struct {
    Decision *row[Choices];
    Mote *post[Choices];
    int first[Training], later[Later], count, heldOut;
    int left, right, bothSides;
} History;

static History histories[LifeLimit];
static LLContext copy;
static FILE *opportunities, *coverage, *filters, *panel;
static FILE *recording;

typedef struct {
    int generation, lastSeen, scored;
} Encounter;

static Encounter encounters[LifeLimit][FOOD];

// Rebuild encounter boundaries from all sensory decisions. A light can
// return outside the window and become eligible several decisions later.
static Reason observe(Encounter *prior, const Decision *row){
    if (row->generation != prior->generation ||
        row->tick - prior->lastSeen - DecisionTicks >= Separation){
        prior->generation = row->generation;
        prior->scored = 0;
    }
    prior->lastSeen = row->tick;
    if (row->reason < SameApproach) return row->reason;
    if (prior->scored) return SameApproach;
    prior->scored = 1;
    return Accepted;
}

static void check_window(void){
    assert(in_window(25, .25f) == Accepted && in_window(-75, .75f) == Accepted);
    assert(in_window(24, .5f) == OutsideBearing && in_window(-76, .5f) == OutsideBearing);
    assert(in_window(45, .24f) == OutsideRange && in_window(45, .76f) == OutsideRange);
    Encounter seen = {0};
    Decision look = {.tick = 6, .generation = 1, .reason = Accepted};
    assert(observe(&seen, &look) == Accepted);
    look.tick += Separation;
    assert(observe(&seen, &look) == SameApproach);
    look.tick += Separation + DecisionTicks;
    look.reason = OutsideBearing;
    assert(observe(&seen, &look) == OutsideBearing);
    look.tick += DecisionTicks;
    look.reason = SameApproach;
    assert(observe(&seen, &look) == Accepted);
    look.tick += DecisionTicks;
    assert(observe(&seen, &look) == SameApproach);
    ++look.generation;
    look.tick += DecisionTicks;
    assert(observe(&seen, &look) == Accepted);
}

static FILE *open_table(const char *name, const char *columns){
    FILE *out;
    assert(!fopen_s(&out, name, "w"));
    fprintf(out, "%s\n", columns);
    return out;
}

static void load_tape(const char *folder, uint seed){
    char path[1024];
    sprintf_s(path, sizeof path, "%s/%u.bin", folder, seed);
    FILE *in;
    assert(!fopen_s(&in, path, "rb"));
    size_t bytes = fread(&tape, 1, sizeof tape, in);
    assert(bytes >= offsetof(Tape, checked) && bytes == tape_size() && fgetc(in) == EOF);
    assert(!fclose(in) && tape.seed == seed && tape.lives > 0 && tape.lives < LifeLimit);
    assert(tape.count > 0 && tape.count <= DecisionLimit);
    memset(histories, 0, sizeof histories);
    memset(encounters, 0, sizeof encounters);
    int snapshots = 0;
    int excluded[Classes] = {0};
    for (int i = 0; i < tape.count; ++i){
        Decision *row = &tape.rows[i];
        assert(row->id > 0 && row->id <= tape.lives && (uint)row->reason < Classes);
        assert(row->ordinal > 0 && row->ordinal < Choices);
        History *history = &histories[row->id];
        assert(!history->row[row->ordinal]);
        history->row[row->ordinal] = row;
        if (row->reason == Accepted){
            assert(snapshots < tape.accepted);
            history->post[row->ordinal] = &tape.checked[snapshots++];
        }
        assert(row->slot >= 0 && row->slot <= FOOD);
        if (row->slot) row->reason = observe(&encounters[row->id][row->slot - 1], row);
        assert(!history->post[row->ordinal] || row->reason == Accepted);
        ++excluded[row->reason];
        if (row->reason != Accepted) continue;
        if (row->bearing < 0) ++history->left;
        else ++history->right;
        if (history->count < Training){
            history->first[history->count] = row->ordinal;
        } else if (history->heldOut < Later){
            int fourth = history->first[Training - 1];
            if (row->tick - history->row[fourth]->tick >= Separation){
                history->later[history->heldOut++] = row->ordinal;
            }
        }
        ++history->count;
    }
    assert(tape.accepted == snapshots);
    printf("%u: %d native policy snapshots, %d eligible turns\n", seed, snapshots, excluded[Accepted]);
    fprintf(filters, "%u,%d", seed, tape.count);
    for (int i = 0; i < Classes; ++i) fprintf(filters, ",%d", excluded[i]);
    fputc('\n', filters);
}

// Choose before looking at any commands. Both sides must occur in the six
// designated encounters. Intervening encounters remain in the public count.
static int select_life(void){
    int selected = 0, enough = 0, earlyDeaths = 0, lost = 0;
    int alive[LifeLimit] = {0};
    for (int id = 1; id <= tape.lives; ++id){
        Life *life = &tape.life[id];
        assert(life->initial.id == id && life->root > 0 && life->root <= id);
        if (!life->death) ++alive[life->root];
        else if (life->death - life->initial.birth < maturity(&life->initial)) ++earlyDeaths;
    }
    for (int id = 1; id <= tape.lives; ++id){
        Life *life = &tape.life[id];
        History *history = &histories[id];
        if (life->root == id && !alive[id]) ++lost;
        if (history->heldOut == Later){
            int left = 0;
            for (int i = 0; i < Training; ++i) left += history->row[history->first[i]]->bearing < 0;
            for (int i = 0; i < Later; ++i) left += history->row[history->later[i]]->bearing < 0;
            history->bothSides = left > 0 && left < Training + Later;
            if (history->bothSides){
                ++enough;
                if (!selected) selected = id;
            }
        }
        fprintf(coverage, "%u,%d,%d,%d,%d,%d,%d,%d,%d,%d,%d,%d,%d,%d\n", tape.seed, life->era,
            id, life->initial.birth, life->entry, life->initial.parent, life->root, life->death,
            life->decisions, history->left, history->right, history->heldOut, history->bothSides, selected == id);
    }
    printf("%u: %d of %d lives eligible, %d short, %d deaths before maturity, %d lost lines, selected #%d\n",
        tape.seed, enough, tape.lives, tape.lives - enough, earlyDeaths, lost, selected);
    return selected;
}

// The native learner sees the same incoming sensors, teacher offer and draws.
// It recomputes recurrent state, traces, forecasts and the hand, in order.
static void advance_copy(Mote *actor, Decision *row, float feedback){
    s.tick = row->tick;
    s.rng = row->beforeDraws;
    actor->reward = feedback;
    int previous = actor->lessons;
    Mote *teacher = row->teacher ? &s.life[0] : NULL;
    s.n = teacher ? 1 : 0;
    if (teacher){
        teacher->id = row->teacher;
        teacher->demo = row->demo;
        teacher->palm.decisions = row->handDecisions;
        teacher->palm.shown[0] = row->handShown;
        memcpy(teacher->shown, row->shown, sizeof row->shown);
    }
    respond(actor, row->input, teacher);
    if (row->hasHand){
        memcpy(recordedLocal, row->local, sizeof row->local);
        palm_decide(actor, previous == actor->lessons ? 0 : actor->mentor);
    }
    assert(s.rng == row->afterDraws && actor->lessons == row->lessons);
}

// Same later state, replacing only the working weights. The test decision
// freezes updates AFTER the factual decision has credited previous traces.
typedef struct {
    float command, preference;
} Response;

static Response test_choice(Mote *incoming, Mote *policy, Decision *row, int mirror, int clear){
    Mote test = *incoming;
    memcpy(test.hidden, policy->hidden, sizeof test.hidden);
    memcpy(test.brain, policy->brain, sizeof test.brain);
    memcpy(test.palm.policy, policy->palm.policy, sizeof test.palm.policy);
    Decision scene = *row;
    if (!mirror) memset(scene.input + SoloGain, 0, 3 * sizeof(float));
    else scene.input[SoloAcross] *= mirror;
    if (clear){
        memset(test.memory, 0, sizeof test.memory);
        scene.input[LastTurn] = 0;
        scene.input[LastPace] = 0;
    }
    lab.freeze = 1;
    advance_copy(&test, &scene, scene.feedback);
    lab.freeze = 0;
    return (Response){test.motor[Turn], test.probs[Turn]};
}

static int score_turn(float command, float bearing){
    return direction(command) * direction(bearing);
}

// Emit every approach by the first eligible life, in order, with enough
// significant digits to round-trip each native float for the viewer.
static void write_turn(Decision *row, float birth, float early, float omitted, float mirror){
    fprintf(recording, "    {%d, %d, %d, %d, %d, %d,\n"
        "        %.8ef, %.8ef, %.8ef, %.8ef, %.8ef,\n"
        "        %.8ef, %.8ef, %.8ef, %.8ef, %.8ef},\n",
        row->tick, row->ordinal, row->lessons, row->slot, row->born, row->generation,
        row->bearing, row->distance, row->vision, row->turned, row->noiseTurn,
        row->motor[Turn], birth, early, omitted, mirror);
}

// A return can qualify between full snapshots. Repeat the intervening
// decisions from the last native state, independently of the birth replay.
static Mote* checked_policy(History *history, Decision *row, Mote *scratch){
    if (history->post[row->ordinal]) return history->post[row->ordinal];
    int anchor = row->ordinal - 1;
    while (anchor > 0 && !history->post[anchor]) --anchor;
    assert(anchor > 0);
    *scratch = *history->post[anchor];
    for (int n = anchor + 1; n <= row->ordinal; ++n){
        Decision *step = history->row[n];
        advance_copy(scratch, step, step->feedback);
        assert(!memcmp(scratch->motor, step->motor, sizeof step->motor));
    }
    return scratch;
}

static void compare_choice(Mote *incoming, Mote *early, Mote *now, Decision *row, int selected){
    Life *life = &tape.life[row->id];
    History *history = &histories[row->id];
    Mote scratch;
    Mote *post = checked_policy(history, row, &scratch);
    assert(post->id == row->id && post->birth == life->initial.birth && post->think == row->tick + DecisionTicks);
    assert(!memcmp(now->hidden, post->hidden, sizeof now->hidden));
    assert(!memcmp(now->brain, post->brain, sizeof now->brain));
    assert(!memcmp(now->value, post->value, sizeof now->value));
    assert(!memcmp(now->memory, post->memory, sizeof now->memory));
    assert(!memcmp(now->hiddenTrace, post->hiddenTrace, sizeof now->hiddenTrace));
    assert(!memcmp(now->elig, post->elig, sizeof now->elig));
    assert(!memcmp(now->palm.policy, post->palm.policy, sizeof now->palm.policy));
    assert(!memcmp(incoming->memory, post->input[0] + IN, sizeof incoming->memory));
    assert(!post->holding);
    assert(!(row->local[HandNear] || row->local[HandLoaded]));
    assert(in_window(row->bearing, row->distance / row->vision) == Accepted);
    assert(direction(row->input[SoloAcross]) == direction(row->bearing));
    assert(fabsf(row->turned - .085f * row->motor[Turn]) < 1.e-6f);

    Response current = test_choice(incoming, now, row, 1, 0);
    Response birth = test_choice(incoming, &life->initial, row, 1, 0);
    Response before = test_choice(incoming, early, row, 1, 0);
    Response omitted = test_choice(incoming, now, row, 0, 0);
    Response mirror = test_choice(incoming, now, row, -1, 0);
    Response clearCurrent = test_choice(incoming, now, row, 1, 1);
    Response clearEarly = test_choice(incoming, early, row, 1, 1);
    Response restored = test_choice(incoming, post, row, 1, 0);
    assert(current.command == row->motor[Turn] && current.preference == post->probs[Turn]);
    assert(restored.command == current.command && restored.preference == current.preference);
    assert(direction(row->turned) == direction(current.command));
    if (selected && tape.seed == FirstSea){
        write_turn(row, birth.command, before.command, omitted.command, mirror.command);
    }
    int heldOut = row->ordinal == history->later[0] || row->ordinal == history->later[1];
    fprintf(opportunities, "%u,%d,%d,%d,%d,%d,%d,%d,%d,%d,%d,%d,%.9g,%.9g,%.9g,%.9g,%.9g,"
        "%.9g,%.9g,%.9g,%.9g,%.9g,%.9g,%.9g,%.9g,%.9g,%.9g,%.9g,%d,%d\n",
        tape.seed, life->era, row->id, row->tick, row->ordinal, row->lessons, row->teacher,
        row->slot, row->born, row->generation, selected, heldOut,
        row->bearing, row->distance, row->vision, row->heading, row->turned,
        row->noiseTurn, birth.preference, before.preference, current.preference,
        birth.command, before.command, current.command, omitted.command, mirror.command,
        clearEarly.command, clearCurrent.command, score_turn(current.command, row->bearing), post != &scratch);
}

static void reconstruct(int id, int selected){
    Life *life = &tape.life[id];
    History *history = &histories[id];
    Mote actor = life->initial;
    Mote before = actor;
    int decisions = life->decisions;
    assert(decisions >= 0 && decisions < Choices);
    // Buds arrive after movement. Only replacement founders can decide
    // on the tick they first enter an empty sea.
    int start = life->entry + (actor.parent != 0 || life->entry == 0);
    int due = actor.think > start ? actor.think : start;
    for (int n = 1; n <= decisions; ++n){
        Decision *row = history->row[n];
        assert(row && row->id == id && row->tick == due);
        assert(actor.motor[Turn] == row->input[LastTurn] && actor.motor[1] == row->input[LastPace]);
        if (n == history->first[0]) before = actor;
        Mote incoming = actor;
        advance_copy(&actor, row, row->feedback);
        assert(!memcmp(actor.motor, row->motor, sizeof actor.motor));
        if (row->reason == Accepted) compare_choice(&incoming, &before, &actor, row, selected);
        due = actor.think;
    }
    assert(due > (life->death ? life->death : Horizon));
}

#include "Panel.h"

int main(int argc, char **argv){
    assert(argc == 2);
    filters = open_table("Filters.csv", "seed,decisions,immature,walking,laden,remains,missing,tie,"
        "contact,competitor,pearl,hand,reflection,range,bearing,repeat,accepted");
    coverage = open_table("Coverage.csv", "seed,era,id,birth,entry,parent,root,death,decisions,"
        "left,right,heldOut,eligible,selected");
    opportunities = open_table("Opportunities.csv", "seed,era,id,tick,ordinal,lessons,teacher,slot,born,"
        "generation,selected,heldOut,bearing,distance,vision,heading,turned,draw,birthPreference,"
        "earlyPreference,preference,birth,early,command,omitted,mirror,clearEarly,clearCurrent,score,snapshot");

    panel = open_table("Panel.csv", "seed,id,arm,delay,bank,rotated,degrees,range,turn,preference,"
        "omitted,omittedPreference");
    uint saved = ll_fp_begin();
    check_window();
    activeContext = &copy;
    configure("active");
    for (uint seed = FirstSea; seed <= LastSea; ++seed){
        load_tape(argv[1], seed);
        copy.seed = seed;
        int selected = select_life();
        if (seed == FirstSea){
            assert(selected);
            Life *life = &tape.life[selected];
            recording = open_table("HabitRecord.inl", "// Checked against native Wild decisions by Tests/HabitView.");
            fprintf(recording, "inline constexpr FSource Source{%u, %u, %d, %d, %d, %d, %d, %d, %d, %d, %uu, %uu};\n",
                seed, LL_RULE_WILD, life->era, selected, life->initial.birth, life->entry,
                life->initial.parent, life->root, life->death, Horizon, tape.world, tape.tide);
            fputs("inline constexpr FApproach Turns[] = {\n", recording);
        }
        for (int id = 1; id <= tape.lives; ++id) reconstruct(id, selected == id);
        if (seed == FirstSea) fputs("};\n", recording);
        if (selected) run_panel(selected);
        if (seed == FirstSea) assert(!fclose(recording));
        printf("PASS %d decisions and matched approaches\n", tape.count);
    }
    ll_fp_end(saved);
    assert(!fclose(filters) && !fclose(coverage) && !fclose(opportunities) && !fclose(panel));
    return 0;
}

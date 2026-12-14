// A forced input comparison of the first qualifying life in each sea.
// No free continuation, extra admissions or food outcomes.
enum { Before, Ordinary, Frozen, Shifted, NoTeaching, Restored, Arms, Delay = 16 };
static const char *const names[] = {"before","ordinary","frozen","shifted","noTeaching","restored"};

static void expose(int id, Mote arms[Arms]){
    History *history = &histories[id];
    int first = history->first[0];
    int end = history->first[Training - 1] + 1;
    int block = history->first[1] - first;
    for (int arm = 0; arm < Arms; ++arm){
        Mote *actor = &arms[arm];
        *actor = tape.life[id].initial;
        // Adults cannot imitate. Omit teaching from admission, preserving
        // earlier imitation draws and accepted demonstrations as events.
        lab.noCopy = arm == NoTeaching;
        int stop = arm == Before ? first - 1 : end;
        for (int n = 1; n <= stop; ++n){
            Decision *row = history->row[n];
            lab.freeze = arm == Frozen && n >= first;
            int reward = n;
            // The first update concerns a pre-exposure action. Rotate only
            // subsequent feedback, one complete encounter block left.
            if (arm == Shifted && n > first){
                reward = first + 1 + (n - first - 1 + block) % (end - first);
            }
            advance_copy(actor, row, history->row[reward]->feedback);
            if (arm == Ordinary || arm == Restored){
                assert(!memcmp(actor->motor, row->motor, sizeof row->motor));
            }
        }
        lab.freeze = 0;
        lab.noCopy = 0;
    }
    assert(!memcmp(&arms[Ordinary], &arms[Restored], sizeof(Mote)));
    assert(!memcmp(arms[Frozen].brain, arms[Before].brain, sizeof arms[Before].brain));
    assert(!memcmp(arms[Frozen].hidden, arms[Before].hidden, sizeof arms[Before].hidden));
    if (!arms[Ordinary].lessons) assert(!memcmp(&arms[Ordinary], &arms[NoTeaching], sizeof(Mote)));
}

// Hold the body still. Use the native visual and bank receptors in empty
// water, once in the interior and once with the bank to the swimmer's rear.
static void panel_input(Mote *body, float heading, int bank, float bearing, float fraction, float input[IN]){
    Mote *actor = &s.life[0];
    *actor = *body;
    actor->x = bank ? 72.f : 600.f;
    actor->y = bank ? 750.f : 400.f;
    actor->angle = heading;
    actor->energy = 61;
    actor->alarm = 0;
    actor->flash = 0;
    actor->motor[Turn] = 0;
    actor->motor[1] = 0;
    s.n = 1;
    float angle = heading + bearing * (PI / 180.f);
    float range = (132 + 165 * actor->gene[1]) * fraction;
    s.lights[0] = (Light){actor->x + cosf(angle) * range, actor->y + sinf(angle) * range, 1, s.tick};
    senseGrid();
    assert(!sense(actor, input));
    assert(fabsf(input[SoloGain] - (1 - fraction)) < .0001f);
    assert(direction(input[SoloAcross]) == direction(bearing));
}

static Response panel_turn(Mote *policy, float *input, uint draws, int delay, int omit){
    Mote actor = *policy;
    // Remove prior motor persistence across arms. Keep each tape's incoming
    // memory, then let it evolve across the same unrelated no-target inputs.
    float blank[IN] = {1};
    s.rng = draws;
    actor.reward = 0;
    lab.freeze = 1;
    for (int i = 0; i < delay; ++i) respond(&actor, blank, NULL);
    float cue[IN];
    memcpy(cue, input, sizeof cue);
    if (omit) memset(cue + SoloGain, 0, 3 * sizeof(float));
    s.rng = draws;
    respond(&actor, cue, NULL);
    lab.freeze = 0;
    assert(!memcmp(actor.brain, policy->brain, sizeof actor.brain));
    return (Response){actor.motor[Turn], actor.probs[Turn]};
}

static void run_panel(int id){
    Mote arms[Arms];
    expose(id, arms);
    History *history = &histories[id];
    Decision *test = history->row[history->later[0]];
    s.tick = test->tick;
    copy.tide.wild = 1;
    int hits[Arms] = {0};
    int omitted[Arms] = {0};
    int trials = 0, biasHits = 0, right = 0, noCueRight = 0, preferenceHits = 0;
    for (int bank = 0; bank <= 1; ++bank)
    for (int rotate = 0; rotate <= 1; ++rotate)
    for (int angle = 30; angle <= 60; angle += 30)
    for (int far = 0; far <= 1; ++far)
    for (int delay = 0; delay <= Delay; delay += Delay){
        Response negative[Arms];
        for (int side = -1; side <= 1; side += 2){
            float input[IN] = {0};
            float fraction = far ? .65f : .35f;
            panel_input(&arms[Ordinary], rotate * PI / 8, bank, (float)(side * angle), fraction, input);
            for (int arm = 0; arm < Arms; ++arm){
                Response turn = panel_turn(&arms[arm], input, test->beforeDraws, delay, 0);
                Response missing = panel_turn(&arms[arm], input, test->beforeDraws, delay, 1);
                if (side < 0) negative[arm] = missing;
                else assert(!memcmp(&negative[arm], &missing, sizeof missing));
                fprintf(panel, "%u,%d,%s,%d,%d,%d,%d,%.2f,%.9g,%.9g,%.9g,%.9g\n",
                    tape.seed, id, names[arm], delay, bank, rotate, side * angle, fraction,
                    turn.command, turn.preference, missing.command, missing.preference);
                if (delay){
                    hits[arm] += direction(turn.command) == side;
                    omitted[arm] += direction(missing.command) == side;
                    if (arm == Ordinary){
                        right += turn.command > 0;
                        noCueRight += missing.command > 0;
                        preferenceHits += direction(turn.preference) == side;
                    }
                }
            }
            if (delay){
                ++trials;
                biasHits += score_turn(.25f, (float)side) > 0;
            }
        }
    }
    assert(trials == 32 && biasHits == trials / 2);
    for (int arm = 0; arm < Arms; ++arm) assert(omitted[arm] <= trials / 2);
    assert(hits[Ordinary] == hits[Restored]);
    if (tape.seed == FirstSea){
        assert(!right && !noCueRight && hits[Ordinary] == trials / 2);
        fprintf(recording, "inline constexpr FPanel Delayed{%d, %d, %d, %d, %d, %d, %d, %d, %d, %d, %d};\n",
            Delay, trials, hits[Before], hits[Ordinary], hits[Frozen], hits[Shifted], hits[NoTeaching],
            omitted[Ordinary], right, noCueRight, preferenceHits);
    }
    printf("Delayed toward / %d: before %d ordinary %d frozen %d shifted %d no teaching %d omitted %d\n",
        trials, hits[Before], hits[Ordinary], hits[Frozen], hits[Shifted], hits[NoTeaching], omitted[Ordinary]);
}

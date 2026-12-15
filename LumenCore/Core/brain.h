// A leaky recurrent actor-critic learning online, including its hidden layer.
// No navigation routines or action menu. Outputs are noisy continuous controls.
// Inputs 0..31 are local sensations, 32..41 are the creature's private memory.
#ifndef LUMEN_BRAIN
#define LUMEN_BRAIN
// Only isolated test builds supply LL_TEST_* macros. Pass the operands at
// each site so the study doesn't depend on local names or statement text.
// Expression hooks keep the original operand and discard all other arguments.
#ifndef LL_TEST_RETENTION
#define LL_TEST_RETENTION(rate) rate
#endif
#ifndef LL_TEST_PULSE
#define LL_TEST_PULSE(actor, peer, pulse) pulse
#endif
#ifndef LL_TEST_TIE
#define LL_TEST_TIE(actor, peer, tie) tie
#endif
#ifndef LL_TEST_DRIVE
#define LL_TEST_DRIVE(actor, social, axis, drive) drive
#endif
#ifndef LL_TEST_ACTION_DECAY
#define LL_TEST_ACTION_DECAY(decay) decay
#endif

// Fixed positions in the decision tape. Each sighting occupies three consecutive
// inputs. signals_receive and traces_receive supply the two bands and four trails.
enum {
    LL_SENSOR_BIAS = 0,
    LL_SENSOR_ENERGY = 1,
    LL_SENSOR_FOOD_NEAR = 2,
    LL_SENSOR_FOOD_FORWARD = 3,
    LL_SENSOR_FOOD_SIDE = 4,
    LL_SENSOR_PEARL_NEAR = 5,
    LL_SENSOR_PEARL_FORWARD = 6,
    LL_SENSOR_PEARL_SIDE = 7,
    LL_SENSOR_PEER_NEAR = 8,
    LL_SENSOR_PEER_FORWARD = 9,
    LL_SENSOR_PEER_SIDE = 10,
    LL_SENSOR_CROWD = 11,
    LL_SENSOR_POSITIVE_BAND = 12,
    LL_SENSOR_NEGATIVE_BAND = 13,
    LL_SENSOR_SAME_CLAN = 14,
    LL_SENSOR_AFFINITY = 15,
    LL_SENSOR_ENERGY_GAP = 16,
    LL_SENSOR_PEER_FORWARD_SPEED = 17,
    LL_SENSOR_PEER_SIDE_SPEED = 18,
    LL_SENSOR_ALARM = 19,
    LL_SENSOR_FLASH = 20,
    LL_SENSOR_DRY_GROUND = 21,
    LL_SENSOR_EDGE_FORWARD = 22,
    LL_SENSOR_EDGE_SIDE = 23,
    LL_SENSOR_LAST_TURN = 24,
    LL_SENSOR_LAST_THRUST = 25,
    LL_SENSOR_NEAR_CONTACT = 26,
    LL_SENSOR_PEER_PULSE_SIDE = 27,
    LL_SENSOR_POSITIVE_TRAIL_LEFT = 28,
    LL_SENSOR_POSITIVE_TRAIL_RIGHT = 29,
    LL_SENSOR_NEGATIVE_TRAIL_LEFT = 30,
    LL_SENSOR_NEGATIVE_TRAIL_RIGHT = 31
};

// The first four entries of probs follow the motor order. Its last two entries
// store the critic's prediction error and the baseline for the next decision.
enum { LL_MOTOR_TURN = 0, LL_MOTOR_THRUST = 1, LL_MOTOR_EXCHANGE = 2, LL_MOTOR_LIGHT = 3 };
enum { LL_BRAIN_ERROR = 4, LL_BRAIN_BASELINE = 5 };

// Mote.neural records learning diagnostics, including L1 distances from birth.
enum {
    LL_NEURAL_DECISIONS = 0,
    LL_NEURAL_LAST_REWARD = 1,
    LL_NEURAL_HIDDEN_CHANGE = 2,
    LL_NEURAL_HIDDEN_DISTANCE = 3,
    LL_NEURAL_MOTOR_DISTANCE = 4,
    LL_NEURAL_HIDDEN_INHERITED = 5,
    LL_NEURAL_COUNT = 6
};
enum {
    LL_BRAIN_VISION_GENE = 1,
    LL_BRAIN_LEARNING_GENE = 3,
    LL_BRAIN_IMITATION_GENE = 4,
    LL_BRAIN_PULSE = 3,
    LL_BRAIN_NEWEST = 0,
    LL_BRAIN_DECISION_TICKS = 6
};
_Static_assert(LL_SENSOR_NEGATIVE_TRAIL_RIGHT + 1 == IN && LL_MOTOR_LIGHT + 1 == MOT &&
                   LL_BRAIN_ERROR == MOT && LL_BRAIN_BASELINE + 1 == ACT,
               "Controller slot order");

static float sat(float z) {
    return z / root(1 + z * z);
}

static float dot(const float *v, const float *w) {
    float z = 0;
    for (int i = 0; i < F; i++)
        z += v[i] * w[i];
    return z;
}

static void inherit(Mote *child, Mote *parent) {
    // One draw of noise per recurrent weight, including for founders.
    for (int cell = 0; cell < HID; cell++)
        for (int feature = 0; feature < F; feature++) {
            float mutation = noise();
            float weight = mutation * (feature >= IN ? .29f : .32f);
            if (parent) {
                // Partial inheritance of *changes*, independently of mutation. Never
                // transfer a parent's hidden activations, critic or experience tape.
                float retained = LL_TEST_RETENTION(.52f) * (parent->hidden[cell][feature] -
                                                            parent->bornHidden[cell][feature]);
                weight =
                    limit(.986f * (parent->bornHidden[cell][feature] + retained) + .055f * mutation,
                          -1.25f, 1.25f);
                child->neural[LL_NEURAL_HIDDEN_INHERITED] += __builtin_fabsf(.986f * retained);
            }
            child->bornHidden[cell][feature] = child->hidden[cell][feature] = weight;
        }

    // Offspring consume the founder draw before drawing their own mutation.
    for (int axis = 0; axis < MOT; axis++)
        for (int feature = 0; feature < F; feature++) {
            float weight = .155f * noise();
            if (parent) {
                float retained = LL_TEST_RETENTION(.68f) *
                                 (parent->brain[axis][feature] - parent->base[axis][feature]);
                weight = .97f * (parent->base[axis][feature] + retained) + .064f * noise();
                child->uptake += __builtin_fabsf(.97f * retained);
            }
            child->brain[axis][feature] = child->base[axis][feature] = limit(weight, -2, 2);
        }
}

// Nearest light, paired light and neighbor in body coordinates. These are
// measurements only. There is no turn-to-target operation.
static void receptor(float *reading, float offsetX, float offsetY, float range, float headingX,
                     float headingY) {
    enum { proximity, forward, lateral };
    float distance = root(offsetX * offsetX + offsetY * offsetY) + .001f;
    float gain = mx(0, 1 - distance / range);
    reading[proximity] = gain;
    reading[forward] = gain * (offsetX * headingX + offsetY * headingY) / distance;
    reading[lateral] = gain * (headingX * offsetY - headingY * offsetX) / distance;
}

static Mote *sense(Mote *actor, float *sensors) {
    enum { soloLight, pearl, lightKinds };
    const int receptorWidth = LL_SENSOR_PEARL_NEAR - LL_SENSOR_FOOD_NEAR;
    float vision = 132 + 165 * actor->gene[LL_BRAIN_VISION_GENE];
    float x = actor->x, y = actor->y;
    float headingX = cs(actor->angle), headingY = sn(actor->angle);
    float lightDistance2[lightKinds] = {sq(vision), sq(vision)};
    float peerDistance2 = sq(vision);
    float bestDisplay = 0;
    int lightSlot[lightKinds] = {-1, -1};
    int crowd = 0;
    int homeCell = grid(x, y);
    int cellRadius = (int)(vision / 120) + 1;
    Mote *nearestPeer = 0, *teacher = 0;
#ifdef LL_TEST_SCAN
    LL_TEST_SCAN(actor, vision);
#endif
    for (int cy = mx(0, homeCell / 15 - cellRadius); cy <= mn(9, homeCell / 15 + cellRadius); cy++)
        for (int cx = mx(0, homeCell % 15 - cellRadius); cx <= mn(14, homeCell % 15 + cellRadius);
             cx++) {
            int cell = cy * 15 + cx;
            for (int i = lightHead[cell]; i >= 0; i = lightNext[i]) {
                Light *light = &s.lights[i];
                int kind = light->type - 1;
                if ((uint)kind >= lightKinds)
                    continue;
                float distance2 = d2(x, y, light->x, light->y);
#ifdef LL_TEST_LIGHT
                LL_TEST_LIGHT(i, kind, distance2, vision);
#endif
                if (distance2 < lightDistance2[kind]) {
                    lightSlot[kind] = i;
                    lightDistance2[kind] = distance2;
                }
            }
            for (int i = bodyHead[cell]; i >= 0; i = bodyNext[i]) {
                Mote *peer = &s.life[i];
                if (peer == actor || peer->energy <= 0)
                    continue;
                float distance2 = d2(x, y, peer->x, peer->y);
#ifdef LL_DESKTOP
                if (wild_sea() && !tide_visible(peer, distance2, vision))
                    continue;
#endif
                if (distance2 < peerDistance2) {
                    peerDistance2 = distance2;
                    nearestPeer = peer;
                }
                if (distance2 < 10000)
                    crowd++;
                if (distance2 < 12544 && s.tick - peer->birth >= maturity(peer) &&
                    peer->show > bestDisplay && peer->demo > s.tick &&
                    (peer->id != actor->mentor || actor->arrival != peer->demo)) {
                    bestDisplay = peer->show;
                    teacher = peer;
                }
            }
        }
    sensors[LL_SENSOR_BIAS] = 1;
    sensors[LL_SENSOR_ENERGY] = (actor->energy - 61) / 61;
    for (int kind = 0; kind < lightKinds; kind++)
        if (lightSlot[kind] >= 0) {
            Light *light = &s.lights[lightSlot[kind]];
            receptor(sensors + LL_SENSOR_FOOD_NEAR + receptorWidth * kind, light->x - x,
                     light->y - y, vision, headingX, headingY);
        }
#ifdef LL_DESKTOP
    if (wild_sea()) {
        LLRemains *remains = tide_scent(actor, lightDistance2[soloLight]);
#ifdef LL_TEST_FOOD_CUE
        LL_TEST_FOOD_CUE(actor, lightSlot[soloLight], remains, sensors[LL_SENSOR_FOOD_NEAR], vision,
                         lightDistance2[soloLight], teacher);
#endif
        if (remains)
            receptor(sensors + LL_SENSOR_FOOD_NEAR, remains->x - x, remains->y - y, vision,
                     headingX, headingY);
#ifdef LL_TEST_SCENT
        LL_TEST_SCENT(actor, lightSlot[soloLight], remains, sensors[LL_SENSOR_FOOD_NEAR]);
#endif
    }
    tide_course(actor, nearestPeer);
#endif
    actor->light = lightSlot[pearl];
    if (actor->light >= 0)
        actor->lightBirth = s.lights[actor->light].birth;
    if (nearestPeer) {
        receptor(sensors + LL_SENSOR_PEER_NEAR, nearestPeer->x - x, nearestPeer->y - y, vision,
                 headingX, headingY);
        sensors[LL_SENSOR_SAME_CLAN] = nearestPeer->clan == actor->clan;
        sensors[LL_SENSOR_AFFINITY] =
            LL_TEST_TIE(actor, nearestPeer, affinity(actor, nearestPeer->id));
        sensors[LL_SENSOR_ENERGY_GAP] = (nearestPeer->energy - actor->energy) / 100;
        sensors[LL_SENSOR_PEER_FORWARD_SPEED] =
            (nearestPeer->vx * headingX + nearestPeer->vy * headingY) / 54;
        sensors[LL_SENSOR_PEER_SIDE_SPEED] =
            (nearestPeer->vy * headingX - nearestPeer->vx * headingY) / 54;
        sensors[LL_SENSOR_NEAR_CONTACT] = peerDistance2 < sq(rBody(actor) + rBody(nearestPeer) + 8);
        sensors[LL_SENSOR_PEER_PULSE_SIDE] =
            LL_TEST_PULSE(actor, nearestPeer, nearestPeer->calls[LL_BRAIN_PULSE]) *
            sensors[LL_SENSOR_PEER_SIDE];
    }
    traces_receive(actor, sensors);
    sensors[LL_SENSOR_CROWD] = mn(1, crowd * .18f);
    signals_receive(actor, sensors);
    sensors[LL_SENSOR_ALARM] = actor->alarm;
    sensors[LL_SENSOR_FLASH] = actor->flash;
    sensors[LL_SENSOR_DRY_GROUND] = frontier() ? dryArea(actor) : land(x, y);
    float edgeX = mx(0, 1 - x / 95) - mx(0, 1 - (W - x) / 95),
          edgeY = mx(0, 1 - y / 95) - mx(0, 1 - (H - y) / 95);
    sensors[LL_SENSOR_EDGE_FORWARD] = edgeX * headingX + edgeY * headingY;
    sensors[LL_SENSOR_EDGE_SIDE] = edgeY * headingX - edgeX * headingY;
    sensors[LL_SENSOR_LAST_TURN] = actor->motor[LL_MOTOR_TURN];
    sensors[LL_SENSOR_LAST_THRUST] = actor->motor[LL_MOTOR_THRUST];
#ifdef LL_DESKTOP
    if (activeContext->social.enabled)
        social_sense(actor, nearestPeer);
#endif
#ifdef LL_TEST_SCENE
    LL_TEST_SCENE(actor, nearestPeer, teacher, sensors);
#endif
    return teacher;
}

#ifdef LL_LAB
#define LL_BRAIN_TRACE_DECAY lab.retention
static float leak(int j) {
    return lab.slow && j < 4 ? .045f + .0225f * j : .18f + .055f * j;
}
#else
#define LL_BRAIN_TRACE_DECAY .84f
static float leak(int j) {
    return .18f + .055f * j;
}
#endif

// noise() sums three independent uniforms on [-1,1]. Its location score
// -d log p(e)/de is piecewise, not Gaussian. Cap tails near |e|=3. The
// reciprocal exploration scale is absorbed into the learning rate. Saturation of the
// sampled motor is monotone, so its Jacobian is independent of policy weights.
static float score(float e) {
    float u = __builtin_fabsf(e);
    if (u <= 1)
        return e / (1.5f - .5f * e * e);
    return (e < 0 ? -2.f : 2.f) / mx(.8f, 3 - u);
}

// Differentiate one decision through its last four recurrent transitions.
// Historical states and activation slopes are cached, with the current
// recurrent matrix used in the reverse pass. This is a truncated online
// approximation. Previously emitted motors in the sensory stream are fixed
// observations, not differentiable links through the world.
static void assign_hidden(Mote *actor, float *gradient) {
    for (int lag = 0; lag < DEPTH; lag++) {
        if (actor->neural[LL_NEURAL_DECISIONS] <= lag)
            break;
        float activationGradient[HID], previousGradient[HID];
        for (int j = 0; j < HID; j++) {
            activationGradient[j] = gradient[j] * actor->slope[lag][j];
            previousGradient[j] = gradient[j] * (1 - leak(j));
        }
        for (int j = 0; j < HID; j++) {
            float *trace = actor->hiddenTrace[j];
            const float *input = actor->input[lag];
            if (lag == LL_BRAIN_NEWEST)
                for (int i = 0; i < F; i++)
                    trace[i] = LL_BRAIN_TRACE_DECAY * trace[i] + activationGradient[j] * input[i];
            else
                for (int i = 0; i < F; i++)
                    trace[i] += activationGradient[j] * input[i];
            for (int i = 0; i < HID; i++)
                previousGradient[i] += activationGradient[j] * actor->hidden[j][IN + i];
        }
        for (int j = 0; j < HID; j++)
            gradient[j] = previousGradient[j];
    }
}

static void learn_hidden(Mote *actor, float step) {
    // A single large surprise must not erase a lifetime of learning. Bound
    // the norm of the whole trace update as well as each weight.
    float traceNorm2 = 0, change = 0, distance = 0;
    for (int j = 0; j < HID; j++)
        traceNorm2 += dot(actor->hiddenTrace[j], actor->hiddenTrace[j]);
    if (step * step * traceNorm2 > .09f * .09f)
        step = (step < 0 ? -.09f : .09f) / root(traceNorm2);
    for (int j = 0; j < HID; j++)
        for (int i = 0; i < F; i++) {
            float previous = actor->hidden[j][i], inherited = actor->bornHidden[j][i];
            float updated =
                limit(previous + step * actor->hiddenTrace[j][i] + .00025f * (inherited - previous),
                      -1.25f, 1.25f);
            change += __builtin_fabsf(updated - previous);
            distance += __builtin_fabsf(updated - inherited);
            actor->hidden[j][i] = updated;
        }
    actor->neural[LL_NEURAL_HIDDEN_CHANGE] = change;
    actor->neural[LL_NEURAL_HIDDEN_DISTANCE] = distance;
}

// Scratch space for a single response, never part of a world or checkpoint.
// The current and inherited policies share the same incoming memory.
typedef struct {
    float features[F];
    float birthFeatures[F];
    float predictionError;
    float learningRate;
    float normalization;
#ifdef LL_DESKTOP
    SocialBody *social;
    LL6Decision *observation;
#endif
#ifdef LL_LAB
    float motorStep;
#endif
} LLBrainTurn;

// Save the old memory before either evaluation. The reverse pass still needs
// the inputs and slopes from the preceding decisions, newest first.
static const float *brain_record_input(Mote *actor, const float *sensors, LLBrainTurn *turn) {
    for (int lag = DEPTH - 1; lag > 0; lag--) {
        memcpy(actor->input[lag], actor->input[lag - 1], sizeof actor->input[lag]);
        memcpy(actor->slope[lag], actor->slope[lag - 1], sizeof actor->slope[lag]);
    }
    float *incoming = actor->input[LL_BRAIN_NEWEST];
    for (int i = 0; i < IN; i++)
        turn->birthFeatures[i] = turn->features[i] = incoming[i] = sensors[i];
    for (int j = 0; j < HID; j++)
        incoming[IN + j] = actor->memory[j];
    return incoming;
}

// Predict before applying any updates. This first evaluation leaves the
// actor's memory and activation slopes untouched.
static float brain_forecast(Mote *actor, const float *incoming, int activeCells,
                            LLBrainTurn *turn) {
    for (int j = 0; j < activeCells; j++) {
        float priorMemory = incoming[IN + j];
        turn->features[IN + j] =
            priorMemory + leak(j) * (sat(dot(actor->hidden[j], incoming)) - priorMemory);
    }
#ifdef LL_TEST_CAPACITY
    for (int j = activeCells; j < HID; j++)
        turn->features[IN + j] = 0;
#endif
    float forecast = dot(actor->value, turn->features);
#ifdef LL_DESKTOP
    turn->social = activeContext->social.enabled ? social_body(actor) : NULL;
    if (turn->social)
        forecast += social_dot(turn->social, turn->social->value);
#endif
    return forecast;
}

// After learning, evaluate again from the recorded input. Keep z * inv here
// and sat() in the forecast and birth paths to preserve float rounding.
static void brain_update_memory(Mote *actor, const float *incoming, int activeCells,
                                LLBrainTurn *turn) {
    for (int j = 0; j < activeCells; j++) {
        float priorMemory = incoming[IN + j];
        float z = dot(actor->hidden[j], incoming);
        float inv = 1 / root(1 + z * z);
        turn->features[IN + j] = actor->memory[j] = priorMemory + leak(j) * (z * inv - priorMemory);
        actor->slope[LL_BRAIN_NEWEST][j] = leak(j) * inv * inv * inv;
        turn->birthFeatures[IN + j] =
            priorMemory + leak(j) * (sat(dot(actor->bornHidden[j], incoming)) - priorMemory);
    }
#ifdef LL_TEST_CAPACITY
    for (int j = activeCells; j < HID; j++) {
        actor->memory[j] = 0;
        actor->slope[LL_BRAIN_NEWEST][j] = 0;
        turn->birthFeatures[IN + j] = 0;
        turn->features[IN + j] = 0;
    }
#endif
}

// Credit the previous traces before recording the current features. A frozen
// laboratory controller still advances the traces, including its social ones.
static void brain_update_critic(Mote *actor, LLBrainTurn *turn) {
    float featureNorm2 = dot(turn->features, turn->features);
#ifdef LL_DESKTOP
    SocialBody *social = turn->social;
    if (social)
        featureNorm2 += social_dot(social, social->input);
#endif
    turn->normalization = 1 / (1 + .29f * featureNorm2);
#ifdef LL_DESKTOP
    if (social)
        for (int i = 0; i < LL_SOCIAL_INPUTS; i++) {
#ifdef LL_LAB
            if (!lab.freeze)
#endif
                social->value[i] = limit(
                    social->value[i] + .022f * turn->predictionError * social->trace[i], -2, 2);
            social->trace[i] = .67f * social->trace[i] + turn->normalization * social->input[i];
        }
#endif
    for (int i = 0; i < F; i++) {
#ifdef LL_LAB
        if (!lab.freeze)
#endif
            actor->value[i] =
                limit(actor->value[i] + .022f * turn->predictionError * actor->trace[i], -2, 2);
        actor->trace[i] = .67f * actor->trace[i] + turn->normalization * turn->features[i];
    }
}

// Accepting a lesson and applying its motor update are distinct. A replay
// may suppress copying while retaining the lesson event and its draw.
static const Mote *brain_prepare_imitation(Mote *actor, Mote *teacher, const float *incoming,
                                           LLBrainTurn *turn) {
    int imitate = teacher && s.tick - actor->birth < maturity(actor) &&
                  rnd() < .12f + .64f * actor->gene[LL_BRAIN_IMITATION_GENE];
    int copyAction = imitate;
#ifdef LL_DESKTOP
    turn->observation = NULL;
    if (imitate && watch6 && s.tick == watch6->key.tick && s.epoch == watch6->key.epoch &&
        actor->id == watch6->key.pupil && teacher->id == watch6->key.teacher) {
        watch6->matched++;
        LL6Decision *decision = &watch6->decision;
        turn->observation = decision;
        decision->tick = s.tick;
        decision->ordinal = actor->lessons + 1;
        decision->previous = actor->mentor;
        decision->parent = actor->parent;
        decision->example = watch6->lastGain;
        memcpy(decision->input, incoming, IN * sizeof(float));
        memcpy(decision->memory, incoming + IN, HID * sizeof(float));
        if (watch6->omit & LL6_MOVEMENT) {
            copyAction = 0;
            watch6->skipped |= LL6_MOVEMENT;
        }
    }
#endif
#ifdef LL_LAB
    if (lab.freeze || lab.noCopy)
        copyAction = 0;
    if (teacher) {
        lab.offers++;
        lab.accepted += imitate;
    }
#endif
    if (imitate) {
        actor->lessons++;
        s.lessons++;
        actor->arrival = teacher->demo;
        actor->mentor = teacher->id;
        record(TAUGHT, actor, teacher, 0);
#ifdef LL_TEST_TAUGHT
        LL_TEST_TAUGHT(actor, teacher);
#endif
    }
    return copyAction ? teacher : 0;
}

#ifdef LL_LAB
// These controls affect the ordinary motor columns only. The extra social
// columns continue to use the original learning rate and prediction error.
static float brain_lab_motor_step(const Mote *actor, float learningRate, float predictionError) {
    lab.decisions++;
    lab.clipped += __builtin_fabsf(predictionError) >= 1.5f;
    float motorStep = learningRate * predictionError;
#ifdef LL_TEST_SCALE
    LL_TEST_SCALE(motorStep);
#endif
    if (lab.normalise || lab.cap) {
        float traceNorm = 0;
        for (int axis = 0; axis < MOT; axis++)
            traceNorm += dot(actor->elig[axis], actor->elig[axis]);
        traceNorm = root(traceNorm);
        if (lab.normalise)
            motorStep /= mx(1.f, traceNorm * .5f);
        if (lab.cap && __builtin_fabsf(motorStep) * traceNorm > lab.cap) {
            motorStep = (motorStep < 0 ? -lab.cap : lab.cap) / traceNorm;
            lab.caps++;
        }
    }
    return motorStep;
}
#endif

// Reinforce both sets of motor weights from their previous traces. Imitation
// sees the resulting preference before any exploration noise is added.
static void brain_learn_motor(Mote *actor, const LLBrainTurn *turn, int axis) {
    float *weights = actor->brain[axis];
    const float *eligibility = actor->elig[axis];
#ifdef LL_LAB
    if (lab.freeze)
        return;
#endif
    for (int i = 0; i < F; i++) {
#ifdef LL_LAB
        float previous = weights[i];
        weights[i] = limit(weights[i] + turn->motorStep * eligibility[i] +
                               .0003f * (actor->base[axis][i] - weights[i]),
                           -2, 2);
        lab.magnitude += __builtin_fabsf(weights[i] - previous);
        lab.saturated += __builtin_fabsf(weights[i]) == 2;
#else
        weights[i] =
            limit(weights[i] + turn->learningRate * turn->predictionError * eligibility[i] +
                      .0003f * (actor->base[axis][i] - weights[i]),
                  -2, 2);
#endif
    }
#ifdef LL_DESKTOP
    SocialBody *social = turn->social;
    if (social) {
        for (int i = 0; i < LL_SOCIAL_INPUTS; i++) {
            float old = social->brain[axis][i];
            social->brain[axis][i] =
                limit(old + turn->learningRate * turn->predictionError * social->elig[axis][i] +
                          .0003f * (social->base[axis][i] - old),
                      -2, 2);
        }
    }
#endif
}

// Measure the teacher's influence against the preference after reinforcement.
static void brain_copy_motor(Mote *actor, const LLBrainTurn *turn, const Mote *teacher, int axis) {
    float *weights = actor->brain[axis];
    float beforeCopy = dot(weights, turn->features);
#ifdef LL_DESKTOP
    SocialBody *social = turn->social;
    if (social)
        beforeCopy += social_dot(social, social->brain[axis]);
#endif
    float imitationError = teacher->shown[axis] - sat(beforeCopy);
#ifdef LL_DESKTOP
    if (social)
        for (int i = 0; i < LL_SOCIAL_INPUTS; i++) {
            float before = social->brain[axis][i];
            social->brain[axis][i] =
                limit(before + .044f * imitationError * actor->gene[LL_BRAIN_IMITATION_GENE] *
                                   turn->normalization * social->input[i],
                      -2, 2);
            if (turn->observation)
                turn->observation->change[axis] += __builtin_fabsf(social->brain[axis][i] - before);
        }
#endif
    for (int i = 0; i < F; i++) {
        float before = weights[i];
        weights[i] =
            limit(weights[i] + .044f * imitationError * actor->gene[LL_BRAIN_IMITATION_GENE] *
                                   turn->normalization * turn->features[i],
                  -2, 2);
#ifdef LL_DESKTOP
        if (turn->observation)
            turn->observation->change[axis] += __builtin_fabsf(weights[i] - before);
#endif
    }
}

#define LL_BRAIN_EXPLORATION_SCALE .285f
// Draw one noise sample per axis. The eligibility traces use the score of that same
// sample, even when a laboratory treatment changes the resulting command.
static void brain_sample_motor(Mote *actor, const LLBrainTurn *turn, int axis,
                               float *hiddenGradient, float *motorDistance) {
    const float *weights = actor->brain[axis];
    float *eligibility = actor->elig[axis];
    float drive = dot(weights, turn->features);
    float noiseSample = noise();
    float policyScore = score(noiseSample) * turn->normalization;
#ifdef LL_TEST_EXPLORATION
    LL_TEST_EXPLORATION(axis, LL_BRAIN_EXPLORATION_SCALE * noiseSample);
#endif
    float birthDrive = dot(actor->base[axis], turn->birthFeatures);
#ifdef LL_DESKTOP
    SocialBody *social = turn->social;
    if (social) {
        social->drive[axis] = social_dot(social, social->brain[axis]);
        drive += LL_TEST_DRIVE(actor, social, axis, social->drive[axis]);
        birthDrive += social_dot(social, social->base[axis]);
        for (int i = 0; i < LL_SOCIAL_INPUTS; i++) {
            social->elig[axis][i] =
                LL_BRAIN_TRACE_DECAY * social->elig[axis][i] + policyScore * social->input[i];
            *motorDistance += __builtin_fabsf(social->brain[axis][i] - social->base[axis][i]);
        }
    }
#endif
#ifdef LL_TEST_TURN
    LL_TEST_TURN(actor, axis, drive, turn->learningRate * turn->predictionError, policyScore,
                 noiseSample);
#endif
    actor->prior[axis] = sat(birthDrive);
    actor->probs[axis] = sat(drive);
#ifdef LL_LAB
    if (axis == LL_MOTOR_TURN && lab.bias != 0)
        actor->motor[axis] = sat(drive + lab.bias + LL_BRAIN_EXPLORATION_SCALE * noiseSample);
    else
#endif
        actor->motor[axis] = sat(drive + LL_BRAIN_EXPLORATION_SCALE * noiseSample);
#ifdef LL_DESKTOP
    if (turn->observation) {
        turn->observation->inherited[axis] = actor->prior[axis];
        turn->observation->preference[axis] = actor->probs[axis];
        turn->observation->exploration[axis] = LL_BRAIN_EXPLORATION_SCALE * noiseSample;
        turn->observation->sampled[axis] = actor->motor[axis];
    }
#endif
    for (int i = 0; i < F; i++) {
        eligibility[i] = LL_TEST_ACTION_DECAY(LL_BRAIN_TRACE_DECAY) * eligibility[i] +
                         policyScore * turn->features[i];
        *motorDistance += __builtin_fabsf(weights[i] - actor->base[axis][i]);
    }
    for (int j = 0; j < HID; j++)
        hiddenGradient[j] += policyScore * weights[IN + j];
}
#undef LL_BRAIN_EXPLORATION_SCALE
#undef LL_BRAIN_TRACE_DECAY

static void brain_choose_motors(Mote *actor, LLBrainTurn *turn, const Mote *demonstrator) {
    // Start with the critic's contribution. Accumulate the policy score
    // for each sampled output before the single reverse pass through memory.
    float hiddenGradient[HID];
    for (int j = 0; j < HID; j++)
        hiddenGradient[j] = .35f * turn->normalization * actor->value[IN + j];
    float motorDistance = 0;
#ifdef LL_LAB
    turn->motorStep = brain_lab_motor_step(actor, turn->learningRate, turn->predictionError);
#endif
    for (int axis = 0; axis < MOT; axis++) {
        brain_learn_motor(actor, turn, axis);
        if (demonstrator)
            brain_copy_motor(actor, turn, demonstrator, axis);
        brain_sample_motor(actor, turn, axis, hiddenGradient, &motorDistance);
    }
    assign_hidden(actor, hiddenGradient);
    actor->neural[LL_NEURAL_MOTOR_DISTANCE] = motorDistance;
}

// Play supplies the local scene from sense(). Tests can feed this same
// learning step a recorded input without advancing the surrounding sea.
static void respond(Mote *actor, float *sensors, Mote *teacher) {
    LLBrainTurn turn;
#ifdef LL_TEST_CAPACITY
    const int activeCells = LL_TEST_CAPACITY(actor);
#else
    const int activeCells = HID;
#endif

    const float *incoming = brain_record_input(actor, sensors, &turn);
    float forecast = brain_forecast(actor, incoming, activeCells, &turn);
    turn.predictionError =
        limit(actor->reward / 11 + .96f * forecast - actor->baseline, -1.5f, 1.5f);
    turn.learningRate = .014f + .054f * actor->gene[LL_BRAIN_LEARNING_GENE];
    actor->neural[LL_NEURAL_DECISIONS] += 1;
    actor->neural[LL_NEURAL_LAST_REWARD] = actor->reward;

    // Apply the error to the previous traces. Reevaluate from the saved
    // memory exactly once before advancing the critic and motor traces.
#ifdef LL_LAB
    if (!lab.freeze && !lab.readout)
#endif
        learn_hidden(actor, .75f * turn.learningRate * turn.predictionError);
    brain_update_memory(actor, incoming, activeCells, &turn);
    brain_update_critic(actor, &turn);
    const Mote *demonstrator = brain_prepare_imitation(actor, teacher, incoming, &turn);

    // The next decision compares its forecast with this post-learning value.
    actor->baseline = dot(actor->value, turn.features);
    actor->credit += __builtin_fabsf(turn.predictionError) * turn.learningRate;
    actor->reward = 0;
#ifdef LL_DESKTOP
    if (turn.social)
        actor->baseline += social_dot(turn.social, turn.social->value);
#endif

    brain_choose_motors(actor, &turn, demonstrator);
    actor->probs[LL_BRAIN_ERROR] = turn.predictionError;
    actor->probs[LL_BRAIN_BASELINE] = actor->baseline;
    actor->think = s.tick + LL_BRAIN_DECISION_TICKS;
}

static void decide(Mote *actor) {
    float sensors[IN] = {0};
#ifdef LL_LAB
    // Permute current pulses between nearby senders for this receiver
    // only. The sender's emission, cost and deposited trails are untouched.
    int senders[MAX], count = 0;
    float pulses[MAX];
    if (lab.shuffle) {
        for (int i = 0; i < s.n; i++)
            if (s.life + i != actor && d2(actor->x, actor->y, s.life[i].x, s.life[i].y) < sq(240)) {
                senders[count] = i;
                pulses[count++] = s.life[i].calls[LL_BRAIN_PULSE];
            }
        for (int i = 0; i < count; i++)
            s.life[senders[i]].calls[LL_BRAIN_PULSE] = pulses[(i + 1) % count];
    }
#endif
#ifdef LL_TEST_BEFORE_SENSE
    LL_TEST_BEFORE_SENSE();
#endif
    Mote *teacher = sense(actor, sensors);
#ifdef LL_TEST_AFTER_SENSE
    LL_TEST_AFTER_SENSE(actor, sensors);
#endif
#ifdef LL_LAB
    for (int i = 0; i < count; i++)
        s.life[senders[i]].calls[LL_BRAIN_PULSE] = pulses[i];
    if (lab.mask & 1)
        sensors[LL_SENSOR_POSITIVE_BAND] = sensors[LL_SENSOR_NEGATIVE_BAND] = 0;
    if (lab.mask & 2)
        sensors[LL_SENSOR_PEER_PULSE_SIDE] = 0;
    if (lab.mask & 4)
        memset(sensors + LL_SENSOR_POSITIVE_TRAIL_LEFT, 0,
               (IN - LL_SENSOR_POSITIVE_TRAIL_LEFT) * sizeof(float));
#endif
#ifdef LL_TEST_BEFORE_RESPONSE
    LL_TEST_BEFORE_RESPONSE(actor, sensors, teacher);
#endif
    respond(actor, sensors, teacher);
#ifdef LL_TEST_AFTER_RESPONSE
    LL_TEST_AFTER_RESPONSE(actor);
#endif
}

static int bounded(const float *p, int count, float bound) {
    for (int i = 0; i < count; i++)
        if (!(__builtin_fabsf(p[i]) <= bound))
            return 0;
    return 1;
}

static int brain_valid(const Mote *actor) {
    if (!(actor->neural[LL_NEURAL_DECISIONS] >= 0 &&
          actor->neural[LL_NEURAL_DECISIONS] <= 1000000.f) ||
        !bounded(actor->neural, LL_NEURAL_COUNT, 1000000.f) ||
        !bounded(actor->memory, HID, 1.01f) || !bounded(actor->trace, F, 16) ||
        !bounded(actor->value, F, 2) || !bounded(actor->motor, MOT, 1.01f) ||
        !bounded(actor->shown, MOT, 1.01f) ||
        !(__builtin_fabsf(actor->baseline) < 1e5f && __builtin_fabsf(actor->reward) < 1e5f))
        return 0;
    for (int j = 0; j < HID; j++)
        if (!bounded(actor->hidden[j], F, 1.25f) || !bounded(actor->bornHidden[j], F, 1.25f) ||
            !bounded(actor->hiddenTrace[j], F, 1000))
            return 0;
    for (int k = 0; k < MOT; k++)
        if (!bounded(actor->base[k], F, 2) || !bounded(actor->brain[k], F, 2) ||
            !bounded(actor->elig[k], F, 32))
            return 0;
    for (int d = 0; d < DEPTH; d++)
        if (!bounded(actor->input[d], F, 16) || !bounded(actor->slope[d], HID, 1))
            return 0;
    return 1;
}
#endif

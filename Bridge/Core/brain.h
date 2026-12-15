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
#define SIGMA .285f
static float sat(float z) {
    return z / root(1 + z * z);
}
static float dot(const float *v, const float *w) {
    float z = 0;
    for (int i = 0; i < F; i++)
        z += v[i] * w[i];
    return z;
}
static void inherit(Mote *a, Mote *p) {
    for (int j = 0; j < HID; j++)
        for (int i = 0; i < F; i++) {
            float r = noise();
            float w = r * (i >= IN ? .29f : .32f);
            if (p) {
                // Partial inheritance of *changes*, independently of mutation. Never
                // transfer a parent's hidden activations, critic or experience tape.
                float retained = LL_TEST_RETENTION(.52f) * (p->hidden[j][i] - p->bornHidden[j][i]);
                w = limit(.986f * (p->bornHidden[j][i] + retained) + .055f * r, -1.25f, 1.25f);
                a->neural[5] += __builtin_fabsf(.986f * retained);
            }
            a->bornHidden[j][i] = a->hidden[j][i] = w;
        }
    for (int j = 0; j < MOT; j++)
        for (int i = 0; i < F; i++) {
            float w = .155f * noise();
            if (p) {
                float retained = LL_TEST_RETENTION(.68f) * (p->brain[j][i] - p->base[j][i]);
                w = .97f * (p->base[j][i] + retained) + .064f * noise();
                a->uptake += __builtin_fabsf(.97f * retained);
            }
            a->brain[j][i] = a->base[j][i] = limit(w, -2, 2);
        }
}
// Nearest light, paired light and neighbor in body coordinates. These are
// measurements only. There is no turn-to-target operation.
static void receptor(float *dst, float rx, float ry, float range, float nx, float ny) {
    float d = root(rx * rx + ry * ry) + .001f;
    float gain = mx(0, 1 - d / range);
    dst[0] = gain;
    dst[1] = gain * (rx * nx + ry * ny) / d;
    dst[2] = gain * (nx * ry - ny * rx) / d;
}
static Mote *sense(Mote *a, float *f) {
    float vision = 132 + 165 * a->gene[1], x = a->x, y = a->y, dx = cs(a->angle), dy = sn(a->angle);
    float closest[2] = {sq(vision), sq(vision)}, near = sq(vision), success = 0;
    int idx[2] = {-1, -1}, crowd = 0, z = grid(x, y), r = (int)(vision / 120) + 1;
    Mote *other = 0, *teacher = 0;
#ifdef LL_TEST_SCAN
    LL_TEST_SCAN(a, vision);
#endif
    for (int cy = mx(0, z / 15 - r); cy <= mn(9, z / 15 + r); cy++)
        for (int cx = mx(0, z % 15 - r); cx <= mn(14, z % 15 + r); cx++) {
            int cell = cy * 15 + cx;
            for (int i = lightHead[cell]; i >= 0; i = lightNext[i]) {
                Light *p = &s.lights[i];
                int k = p->type - 1;
                if ((uint)k >= 2)
                    continue;
                float d = d2(x, y, p->x, p->y);
#ifdef LL_TEST_LIGHT
                LL_TEST_LIGHT(i, k, d, vision);
#endif
                if (d < closest[k]) {
                    idx[k] = i;
                    closest[k] = d;
                }
            }
            for (int i = bodyHead[cell]; i >= 0; i = bodyNext[i]) {
                Mote *b = &s.life[i];
                if (b == a || b->energy <= 0)
                    continue;
                float d = d2(x, y, b->x, b->y);
#ifdef LL_DESKTOP
                if (wild_sea() && !tide_visible(b, d, vision))
                    continue;
#endif
                if (d < near) {
                    near = d;
                    other = b;
                }
                if (d < 10000)
                    crowd++;
                if (d < 12544 && s.tick - b->birth >= maturity(b) && b->show > success &&
                    b->demo > s.tick && (b->id != a->mentor || a->arrival != b->demo)) {
                    success = b->show;
                    teacher = b;
                }
            }
        }
    f[0] = 1;
    f[1] = (a->energy - 61) / 61;
    for (int k = 0; k < 2; k++)
        if (idx[k] >= 0) {
            Light *p = &s.lights[idx[k]];
            receptor(f + 2 + 3 * k, p->x - x, p->y - y, vision, dx, dy);
        }
#ifdef LL_DESKTOP
    if (wild_sea()) {
        LLRemains *remains = tide_scent(a, closest[0]);
#ifdef LL_TEST_FOOD_CUE
        LL_TEST_FOOD_CUE(a, idx[0], remains, f[2], vision, closest[0], teacher);
#endif
        if (remains)
            receptor(f + 2, remains->x - x, remains->y - y, vision, dx, dy);
#ifdef LL_TEST_SCENT
        LL_TEST_SCENT(a, idx[0], remains, f[2]);
#endif
    }
    tide_course(a, other);
#endif
    a->light = idx[1];
    if (a->light >= 0)
        a->lightBirth = s.lights[a->light].birth;
    if (other) {
        receptor(f + 8, other->x - x, other->y - y, vision, dx, dy);
        f[14] = other->clan == a->clan;
        f[15] = LL_TEST_TIE(a, other, affinity(a, other->id));
        f[16] = (other->energy - a->energy) / 100;
        f[17] = (other->vx * dx + other->vy * dy) / 54;
        f[18] = (other->vy * dx - other->vx * dy) / 54;
        f[26] = near < sq(rBody(a) + rBody(other) + 8);
        f[27] = LL_TEST_PULSE(a, other, other->calls[3]) * f[10];
    }
    traces_receive(a, f);
    f[11] = mn(1, crowd * .18f);
    signals_receive(a, f);
    f[19] = a->alarm;
    f[20] = a->flash;
    f[21] = frontier() ? dryArea(a) : land(x, y);
    float wx = mx(0, 1 - x / 95) - mx(0, 1 - (W - x) / 95),
          wy = mx(0, 1 - y / 95) - mx(0, 1 - (H - y) / 95);
    f[22] = wx * dx + wy * dy;
    f[23] = wy * dx - wx * dy;
    f[24] = a->motor[0];
    f[25] = a->motor[1];
#ifdef LL_DESKTOP
    if (activeContext->social.enabled)
        social_sense(a, other);
#endif
#ifdef LL_TEST_SCENE
    LL_TEST_SCENE(a, other, teacher, f);
#endif
    return teacher;
}
#ifdef LL_LAB
#define TRACE_DECAY lab.retention
static float leak(int j) {
    return lab.slow && j < 4 ? .045f + .0225f * j : .18f + .055f * j;
}
#else
#define TRACE_DECAY .84f
static float leak(int j) {
    return .18f + .055f * j;
}
#endif
// noise() sums three independent uniforms on [-1,1]. Its location score
// -d log p(e)/de is piecewise, not Gaussian. Cap tails near |e|=3. The
// constant 1/SIGMA is absorbed into the learning rate. Saturation of the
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
static void assign_hidden(Mote *a, float *g) {
    for (int d = 0; d < DEPTH; d++) {
        if (a->neural[0] <= d)
            break;
        float dz[HID], next[HID];
        for (int j = 0; j < HID; j++) {
            dz[j] = g[j] * a->slope[d][j];
            next[j] = g[j] * (1 - leak(j));
        }
        for (int j = 0; j < HID; j++) {
            float *e = a->hiddenTrace[j];
            const float *x = a->input[d];
            if (d == 0)
                for (int i = 0; i < F; i++)
                    e[i] = TRACE_DECAY * e[i] + dz[j] * x[i];
            else
                for (int i = 0; i < F; i++)
                    e[i] += dz[j] * x[i];
            for (int i = 0; i < HID; i++)
                next[i] += dz[j] * a->hidden[j][IN + i];
        }
        for (int j = 0; j < HID; j++)
            g[j] = next[j];
    }
}
static void learn_hidden(Mote *a, float step) {
    // A single large surprise must not erase a lifetime of learning. Bound
    // the norm of the whole trace update as well as each weight.
    float size = 0, change = 0, distance = 0;
    for (int j = 0; j < HID; j++)
        size += dot(a->hiddenTrace[j], a->hiddenTrace[j]);
    if (step * step * size > .09f * .09f)
        step = (step < 0 ? -.09f : .09f) / root(size);
    for (int j = 0; j < HID; j++)
        for (int i = 0; i < F; i++) {
            float old = a->hidden[j][i], birth = a->bornHidden[j][i];
            float w =
                limit(old + step * a->hiddenTrace[j][i] + .00025f * (birth - old), -1.25f, 1.25f);
            change += __builtin_fabsf(w - old);
            distance += __builtin_fabsf(w - birth);
            a->hidden[j][i] = w;
        }
    a->neural[2] = change;
    a->neural[3] = distance;
}
// Sensors are supplied exclusively by sense() during play. Keeping the
// learning step separate also lets a test inject an arbitrary sensory task.
static void respond(Mote *a, float *sensors, Mote *teacher) {
    float f[F], origin[F];
#ifdef LL_TEST_CAPACITY
    const int activeCells = LL_TEST_CAPACITY(a);
#endif
    for (int d = DEPTH - 1; d > 0; d--) {
        memcpy(a->input[d], a->input[d - 1], sizeof a->input[d]);
        memcpy(a->slope[d], a->slope[d - 1], sizeof a->slope[d]);
    }
    float *x = a->input[0];
    for (int i = 0; i < IN; i++)
        origin[i] = f[i] = x[i] = sensors[i];
    for (int j = 0; j < HID; j++)
        x[IN + j] = a->memory[j];
    // Estimate the value of arriving here BEFORE applying any updates. The
    // previous decision's traces receive credit, not the upcoming action.
    for (int j = 0; j < HID; j++) {
        float h = x[IN + j];
#ifdef LL_TEST_CAPACITY
        if (j >= activeCells) {
            f[IN + j] = 0;
            continue;
        }
#endif
        f[IN + j] = h + leak(j) * (sat(dot(a->hidden[j], x)) - h);
    }
    float forecast = dot(a->value, f);
#ifdef LL_DESKTOP
    // Extra columns on the existing actor and critic. Their TD error, trace
    // decay, imitation and exploration are shared with the original readout.
    SocialBody *social = activeContext->social.enabled ? social_body(a) : NULL;
    if (social)
        forecast += social_dot(social, social->value);
#endif
    float delta = limit(a->reward / 11 + .96f * forecast - a->baseline, -1.5f, 1.5f);
    float rate = .014f + .054f * a->gene[3];
    a->neural[0] += 1;
    a->neural[1] = a->reward;
#ifdef LL_LAB
    if (!lab.freeze && !lab.readout)
#endif
        learn_hidden(a, .75f * rate * delta);
    // Reevaluate from the SAME prior state after learning. The birth policy
    // sees the same 32 sensations and the same ten incoming memory values.
    for (int j = 0; j < HID; j++) {
#ifdef LL_TEST_CAPACITY
        if (j >= activeCells) {
            f[IN + j] = origin[IN + j] = a->slope[0][j] = a->memory[j] = 0;
            continue;
        }
#endif
        float h = x[IN + j], z = dot(a->hidden[j], x), inv = 1 / root(1 + z * z);
        f[IN + j] = a->memory[j] = h + leak(j) * (z * inv - h);
        a->slope[0][j] = leak(j) * inv * inv * inv;
        origin[IN + j] = h + leak(j) * (sat(dot(a->bornHidden[j], x)) - h);
    }
    float length2 = dot(f, f);
#ifdef LL_DESKTOP
    if (social)
        length2 += social_dot(social, social->input);
#endif
    float norm = 1 / (1 + .29f * length2);
#ifdef LL_DESKTOP
    if (social)
        for (int i = 0; i < LL_SOCIAL_INPUTS; i++) {
#ifdef LL_LAB
            if (!lab.freeze)
#endif
                social->value[i] =
                    limit(social->value[i] + .022f * delta * social->trace[i], -2, 2);
            social->trace[i] = .67f * social->trace[i] + norm * social->input[i];
        }
#endif
    for (int i = 0; i < F; i++) {
#ifdef LL_LAB
        if (!lab.freeze)
#endif
            a->value[i] = limit(a->value[i] + .022f * delta * a->trace[i], -2, 2);
        a->trace[i] = .67f * a->trace[i] + norm * f[i];
    }
    int imitate = teacher && s.tick - a->birth < maturity(a) && rnd() < .12f + .64f * a->gene[4];
    int copyAction = imitate;
#ifdef LL_DESKTOP
    LL6Decision *decision = 0;
    if (imitate && watch6 && s.tick == watch6->key.tick && s.epoch == watch6->key.epoch &&
        a->id == watch6->key.pupil && teacher->id == watch6->key.teacher) {
        watch6->matched++;
        decision = &watch6->decision;
        decision->tick = s.tick;
        decision->ordinal = a->lessons + 1;
        decision->previous = a->mentor;
        decision->parent = a->parent;
        decision->example = watch6->lastGain;
        memcpy(decision->input, x, IN * sizeof(float));
        memcpy(decision->memory, x + IN, HID * sizeof(float));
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
        a->lessons++;
        s.lessons++;
        a->arrival = teacher->demo;
        a->mentor = teacher->id;
        record(TAUGHT, a, teacher, 0);
#ifdef LL_TEST_TAUGHT
        LL_TEST_TAUGHT(a, teacher);
#endif
    }
    a->baseline = dot(a->value, f);
    a->credit += __builtin_fabsf(delta) * rate;
    a->reward = 0;
#ifdef LL_DESKTOP
    if (social)
        a->baseline += social_dot(social, social->value);
#endif
    // Shared hidden layer receives the policy score plus a smaller critic
    // semi-gradient, both evaluated at the actual post-update decision.
    float g[HID];
    for (int j = 0; j < HID; j++)
        g[j] = .35f * norm * a->value[IN + j];
    float distance = 0;
#ifdef LL_LAB
    lab.decisions++;
    lab.clipped += __builtin_fabsf(delta) >= 1.5f;
    float scale = rate * delta;
#ifdef LL_TEST_SCALE
    LL_TEST_SCALE(scale);
#endif
    if (lab.normalise || lab.cap) {
        float length = 0;
        for (int k = 0; k < MOT; k++)
            length += dot(a->elig[k], a->elig[k]);
        length = root(length);
        if (lab.normalise)
            scale /= mx(1.f, length * .5f);
        if (lab.cap && __builtin_fabsf(scale) * length > lab.cap) {
            scale = (scale < 0 ? -lab.cap : lab.cap) / length;
            lab.caps++;
        }
    }
#endif
    for (int k = 0; k < MOT; k++) {
        float *w = a->brain[k], *el = a->elig[k];
#ifdef LL_LAB
        if (!lab.freeze)
#endif
            for (int i = 0; i < F; i++) {
#ifdef LL_LAB
                float prev = w[i];
                w[i] = limit(w[i] + scale * el[i] + .0003f * (a->base[k][i] - w[i]), -2, 2);
                lab.magnitude += __builtin_fabsf(w[i] - prev);
                lab.saturated += __builtin_fabsf(w[i]) == 2;
#else
            w[i] = limit(w[i] + rate * delta * el[i] + .0003f * (a->base[k][i] - w[i]), -2, 2);
#endif
            }
#ifdef LL_DESKTOP
        if (social) {
#ifdef LL_LAB
            if (!lab.freeze)
#endif
                for (int i = 0; i < LL_SOCIAL_INPUTS; i++) {
                    float old = social->brain[k][i];
                    social->brain[k][i] = limit(old + rate * delta * social->elig[k][i] +
                                                    .0003f * (social->base[k][i] - old),
                                                -2, 2);
                }
        }
#endif
        if (copyAction) {
            float raw = dot(w, f);
#ifdef LL_DESKTOP
            if (social)
                raw += social_dot(social, social->brain[k]);
#endif
            float err = teacher->shown[k] - sat(raw);
#ifdef LL_DESKTOP
            if (social)
                for (int i = 0; i < LL_SOCIAL_INPUTS; i++) {
                    float before = social->brain[k][i];
                    social->brain[k][i] =
                        limit(before + .044f * err * a->gene[4] * norm * social->input[i], -2, 2);
                    if (decision)
                        decision->change[k] += __builtin_fabsf(social->brain[k][i] - before);
                }
#endif
            for (int i = 0; i < F; i++) {
                float before = w[i];
                w[i] = limit(w[i] + .044f * err * a->gene[4] * norm * f[i], -2, 2);
#ifdef LL_DESKTOP
                if (decision)
                    decision->change[k] += __builtin_fabsf(w[i] - before);
#endif
            }
        }
        float mu = dot(w, f), eps = noise(), direction = score(eps) * norm;
#ifdef LL_TEST_EXPLORATION
        LL_TEST_EXPLORATION(k, SIGMA * eps);
#endif
        float prior = dot(a->base[k], origin);
#ifdef LL_DESKTOP
        if (social) {
            social->drive[k] = social_dot(social, social->brain[k]);
            mu += LL_TEST_DRIVE(a, social, k, social->drive[k]);
            prior += social_dot(social, social->base[k]);
            for (int i = 0; i < LL_SOCIAL_INPUTS; i++) {
                social->elig[k][i] =
                    TRACE_DECAY * social->elig[k][i] + direction * social->input[i];
                distance += __builtin_fabsf(social->brain[k][i] - social->base[k][i]);
            }
        }
#endif
#ifdef LL_TEST_TURN
        LL_TEST_TURN(a, k, mu, rate * delta, direction, eps);
#endif
        a->prior[k] = sat(prior);
        a->probs[k] = sat(mu);
#ifdef LL_LAB
        if (!k && lab.bias != 0)
            a->motor[k] = sat(mu + lab.bias + SIGMA * eps);
        else
#endif
            a->motor[k] = sat(mu + SIGMA * eps);
#ifdef LL_DESKTOP
        if (decision) {
            decision->inherited[k] = a->prior[k];
            decision->preference[k] = a->probs[k];
            decision->exploration[k] = SIGMA * eps;
            decision->sampled[k] = a->motor[k];
        }
#endif
        for (int i = 0; i < F; i++) {
            el[i] = LL_TEST_ACTION_DECAY(TRACE_DECAY) * el[i] + direction * f[i];
            distance += __builtin_fabsf(w[i] - a->base[k][i]);
        }
        for (int j = 0; j < HID; j++)
            g[j] += direction * w[IN + j];
    }
    assign_hidden(a, g);
    a->neural[4] = distance;
    a->probs[4] = delta;
    a->probs[5] = a->baseline;
    a->think = s.tick + 6;
}
static void decide(Mote *a) {
    float sensors[IN] = {0};
#ifdef LL_LAB
    // Permute current pulses between nearby senders for this receiver
    // only. The sender's emission, cost and deposited trails are untouched.
    int senders[MAX], count = 0;
    float pulses[MAX];
    if (lab.shuffle) {
        for (int i = 0; i < s.n; i++)
            if (s.life + i != a && d2(a->x, a->y, s.life[i].x, s.life[i].y) < sq(240)) {
                senders[count] = i;
                pulses[count++] = s.life[i].calls[3];
            }
        for (int i = 0; i < count; i++)
            s.life[senders[i]].calls[3] = pulses[(i + 1) % count];
    }
#endif
#ifdef LL_TEST_BEFORE_SENSE
    LL_TEST_BEFORE_SENSE();
#endif
    Mote *teacher = sense(a, sensors);
#ifdef LL_TEST_AFTER_SENSE
    LL_TEST_AFTER_SENSE(a, sensors);
#endif
#ifdef LL_LAB
    for (int i = 0; i < count; i++)
        s.life[senders[i]].calls[3] = pulses[i];
    if (lab.mask & 1)
        sensors[12] = sensors[13] = 0;
    if (lab.mask & 2)
        sensors[27] = 0;
    if (lab.mask & 4)
        memset(sensors + 28, 0, 4 * sizeof(float));
#endif
#ifdef LL_TEST_BEFORE_RESPONSE
    LL_TEST_BEFORE_RESPONSE(a, sensors, teacher);
#endif
    respond(a, sensors, teacher);
#ifdef LL_TEST_AFTER_RESPONSE
    LL_TEST_AFTER_RESPONSE(a);
#endif
}
static int bounded(const float *p, int count, float bound) {
    for (int i = 0; i < count; i++)
        if (!(__builtin_fabsf(p[i]) <= bound))
            return 0;
    return 1;
}
static int brain_valid(const Mote *a) {
    if (!(a->neural[0] >= 0 && a->neural[0] <= 1000000.f) || !bounded(a->neural, 6, 1000000.f) ||
        !bounded(a->memory, HID, 1.01f) || !bounded(a->trace, F, 16) || !bounded(a->value, F, 2) ||
        !bounded(a->motor, MOT, 1.01f) || !bounded(a->shown, MOT, 1.01f) ||
        !(__builtin_fabsf(a->baseline) < 1e5f && __builtin_fabsf(a->reward) < 1e5f))
        return 0;
    for (int j = 0; j < HID; j++)
        if (!bounded(a->hidden[j], F, 1.25f) || !bounded(a->bornHidden[j], F, 1.25f) ||
            !bounded(a->hiddenTrace[j], F, 1000))
            return 0;
    for (int k = 0; k < MOT; k++)
        if (!bounded(a->base[k], F, 2) || !bounded(a->brain[k], F, 2) ||
            !bounded(a->elig[k], F, 32))
            return 0;
    for (int d = 0; d < DEPTH; d++)
        if (!bounded(a->input[d], F, 16) || !bounded(a->slope[d], HID, 1))
            return 0;
    return 1;
}
#endif

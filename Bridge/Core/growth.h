#ifndef LL_GROWTH_H
#define LL_GROWTH_H

#include <math.h>

// One shared target for the two front hips. Extension is the forward
// distance from their midpoint. All output lengths are in world units.
typedef struct {
    float scale, extension, pickupRadius, targetX, targetY;
} LLGrowthTip;

// Supply the native heading vector (cs, sn), current body radius, front
// hip station in radii, and age/maturity clamped to [0,1]. The caller
// supplies the expressed instruction, zero for an inert marker. Do not
// renormalise the heading or recompute the body's growth here.
static inline int ll_growth_tip(float x, float y, float fx, float fy, float radius,
                                float hipForward, float reach, float stage, float d,
                                LLGrowthTip *out) {
    if (!out)
        return 0;
    const LLGrowthTip empty = {0, 0, 0, 0, 0};
    *out = empty;
    float norm2 = fx * fx + fy * fy;
    if (!(isfinite(x) && isfinite(y) && norm2 > .99f && norm2 < 1.01f && isfinite(radius) &&
          radius > 0.f && hipForward >= .49f && hipForward <= .49f + .105f && reach >= .03f &&
          reach <= .97f && stage >= 0.f && stage <= 1.f && d >= -.125f && d <= .125f))
        return 0;

    float scale = 1.f + stage * d;
    float forward = 1.06f + .52f * reach;
    float extension = radius * (forward - hipForward) * scale;
    float pickup = 6.f + 9.f * reach;
    // Keep the original evaluation order at birth and for neutral growth.
    // Elsewhere extension * pickup^2 is conserved at this body radius.
    float arm = radius * forward;
    if (scale != 1.f) {
        arm = radius * hipForward + extension;
        pickup /= sqrtf(scale);
    }
    float tx = x + arm * fx, ty = y + arm * fy;
    if (!(extension > 0.f && isfinite(arm) && isfinite(tx) && isfinite(ty)))
        return 0;
    out->scale = scale;
    out->extension = extension;
    out->pickupRadius = pickup;
    out->targetX = tx;
    out->targetY = ty;
    return 1;
}

#endif

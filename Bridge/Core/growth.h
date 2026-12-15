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
static inline int ll_growth_tip(float x, float y, float headingX, float headingY, float radius,
                                float hipForward, float reach, float maturityFraction,
                                float growthInstruction, LLGrowthTip *out) {
    if (!out)
        return 0;
    const LLGrowthTip empty = {0, 0, 0, 0, 0};
    *out = empty;
    const float maxGrowthMagnitude = .125f;
    const float headingLengthSquared = headingX * headingX + headingY * headingY;
    if (!(isfinite(x) && isfinite(y) && headingLengthSquared > .99f &&
          headingLengthSquared < 1.01f && isfinite(radius) && radius > 0.f && hipForward >= .49f &&
          hipForward <= .49f + .105f && reach >= .03f && reach <= .97f && maturityFraction >= 0.f &&
          maturityFraction <= 1.f && growthInstruction >= -maxGrowthMagnitude &&
          growthInstruction <= maxGrowthMagnitude))
        return 0;

    float scale = 1.f + maturityFraction * growthInstruction;
    float forward = 1.06f + .52f * reach;
    float extension = radius * (forward - hipForward) * scale;
    float pickup = 6.f + 9.f * reach;
    // Keep the original evaluation order at birth and for neutral growth.
    // Elsewhere extension * pickup^2 is conserved at this body radius.
    float tipDistance = radius * forward;
    if (scale != 1.f) {
        tipDistance = radius * hipForward + extension;
        pickup /= sqrtf(scale);
    }
    float targetX = x + tipDistance * headingX;
    float targetY = y + tipDistance * headingY;
    if (!(extension > 0.f && isfinite(tipDistance) && isfinite(targetX) && isfinite(targetY)))
        return 0;
    out->scale = scale;
    out->extension = extension;
    out->pickupRadius = pickup;
    out->targetX = targetX;
    out->targetY = targetY;
    return 1;
}

#endif

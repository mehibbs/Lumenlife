#pragma once

#include "CoreMinimal.h"

class AActor;
struct FLumeFrame;

// One shoal per visual world. The owning actor keeps the registered
// components alive. The renderer never stores a pointer into a world frame.
class FLumeShoal
{
public:
    void Init(AActor* Owner);
    // Only the next draw may use this budget. Studies share the renderer.
    void SetLiveCrowdDetail(bool Enabled);
    void Draw(const FLumeFrame& Frame, const FVector& Camera, const FVector& Look,int32 Tier);

    // Current support points of the observed animal, in world cm.
    // W is the body radius scaled by the fraction of weight on that pad.
    TConstArrayView<FVector4> WetPads() const;

private:
    struct FBuffers;
    TSharedPtr<FBuffers> Buffers;
};

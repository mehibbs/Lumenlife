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
    void Draw(const FLumeFrame& Frame, const FVector& Camera);

private:
    struct FBuffers;
    TSharedPtr<FBuffers> Buffers;
};

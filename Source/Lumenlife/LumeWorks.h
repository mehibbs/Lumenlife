#pragma once
#include "CoreMinimal.h"

class AActor;
struct FLumeFrame;
struct FLumeBeat;
struct FLumeFrond;

// Geometry is a view onto a single simulation snapshot. No ornamental
// buildings, persistent actor state or particle systems are involved.
class FLumeWorks
{
public:
    void Init(AActor* Owner);
    static FVector SpinePoint(const FLumeFrame& Frame,const FLumeFrond& Reed,float Along);
    void Draw(const FLumeFrame& F,const FVector& Eye,int32 Tier,int32 Featured,const FLumeBeat* Clip=nullptr);
private:
    struct FBuffers;
    TSharedPtr<FBuffers> Buffers;
};

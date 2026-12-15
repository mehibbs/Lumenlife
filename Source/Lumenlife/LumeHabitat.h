#pragma once
#include "CoreMinimal.h"

class AActor;
struct FLumeFrame;
struct FLumeCoastStage;

// One stage for one observer. The owner holds every scene component.
// Nothing in this presentation module feeds data back to the simulation.
class FLumeHabitat
{
public:
    void Init(AActor* Owner);
    void Draw(const FLumeFrame& Frame,const FVector& Camera,const FVector& Look,double Film,bool bCalm,
              TConstArrayView<FVector4> Pads={}, bool bFastView=false);
private:
    TSharedPtr<FLumeCoastStage> Stage;
};

#pragma once

#include "CoreMinimal.h"

namespace LumeRings
{
    constexpr float Tau = 6.28318530718f;

    // Every sweep of a given resolution uses exactly the same U values.
    // Keep the seam sample at U=1, including its original sine rounding.
    struct FRingSample
    {
        float U,S,C;
        FRingSample(int32 I,int32 Sides):U(float(I)/Sides)
        {
            FMath::SinCos(&S,&C,Tau*U);
        }
    };

    inline const FRingSample* UnitRing(int32 Sides)
    {
        constexpr int32 Limit=104; // highest current mantle resolution
        struct FTable
        {
            TArray<FRingSample> Rings[Limit+1];
            FTable()
            {
                for(int32 N=1;N<=Limit;++N){
                    Rings[N].Reserve(N+1);
                    for(int32 I=0;I<=N;++I)Rings[N].Emplace(I,N);
                }
            }
        };
        static const FTable Table;
        return Sides<=Limit?Table.Rings[Sides].GetData():nullptr;
    }
}

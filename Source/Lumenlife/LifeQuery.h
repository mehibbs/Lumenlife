#pragma once

#include "CoreMinimal.h"

struct FLifeExplorer;

// Runs only against the time-limited explorer snapshot. Every count array
// uses serial IDs as indices. Slot zero stands for a missing parent.
struct FLifeQuery
{
    enum EOrder { Newest, FirstSeen, ByName, Generation, ChildrenFirst, Trait0, OrderCount=Trait0+5 };
    TArray<int32> Results,Direct,LivingBelow,MatchingBelow;
    TArray<uint8> Matches;

    void Rebuild(const FLifeExplorer& Explorer);
    TArray<int32> Children(const FLifeExplorer& Explorer,int32 ParentId) const;
};

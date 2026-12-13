#pragma once
#include "CoreMinimal.h"
#include "InputCoreTypes.h"
#include "LumeHistory.h"
#include "LumeNames.h"

namespace LumeBook
{
    inline FString Name(int32 Id,uint32 Seed){return LumeName(Id,Seed);}
    inline FString Reach(const LLHistory& H,uint32 Seed){
        const int Id=H.marks[LL_LANDFALL].a;
        return Id?Name(Id,Seed)+TEXT("'s Reach"):FString(TEXT("An unnamed shore"));
    }
    inline int32 Count(const LLHistory& H){
        int32 Seen=0;
        for(const auto& M:H.marks)if(M.tick)++Seen;
        return Seen;
    }
    inline FKey Key(int32 I){
        static const FKey Keys[]={EKeys::NumPadOne,EKeys::NumPadTwo,EKeys::NumPadThree,
            EKeys::NumPadFour,EKeys::NumPadFive,EKeys::NumPadSix,EKeys::NumPadSeven,EKeys::NumPadEight,EKeys::NumPadNine};
        return Keys[FMath::Clamp(I,0,LL_PAGES-1)];
    }
    inline FString Title(int32 I,const LLHistory& H,uint32 Seed){
        static const TCHAR* Head[]={TEXT("A first child"),TEXT("A lesson across families"),TEXT("Three generations"),
            TEXT("First steps on land"),TEXT("Born on land"),TEXT("Three births at the Reach"),TEXT("40 alive together"),TEXT("Ten generations"),TEXT("A score of 90")};
        if(I==LL_LANDFALL&&H.marks[I].tick)return Reach(H,Seed);
        return Head[I];
    }
    inline FString Detail(int32 I,const LLHistory& H,uint32 Seed){
        const LLMemory& M=H.marks[I];
        const FString A=Name(M.a,Seed),B=Name(M.b,Seed);
        switch(I){
           case LL_FIRST_CHILD:return A+TEXT(" was born to ")+B+TEXT(".");
           case LL_OUTSIDE_LESSON:return A+TEXT(" learned from ")+B+TEXT(", from another family.");
           case LL_THIRD_GEN:return A+TEXT(" is the first grandchild born in this sea.");
           case LL_LANDFALL:return A+TEXT(" made the crossing. Y returns to this shore.");
           case LL_FIRST_LAND_CHILD:return A+TEXT(" was born on dry ground to ")+B+TEXT(".");
           case LL_HARBOUR:return A+TEXT(" is the third born on land near the first crossing.");
           case LL_FORTY:return TEXT("Forty lives share this world for the first time.");
           case LL_TENTH_GEN:return A+TEXT(" is the first of generation ten.");
           default:return TEXT("The world score reached 90 for the first time.");
        }
    }
    inline FString Next(const LLHistory& H){
        if(!H.marks[LL_FIRST_CHILD].tick)return TEXT("Will a child be born?");
        if(!H.marks[LL_OUTSIDE_LESSON].tick)return TEXT("Will a lesson cross family lines?");
        if(!H.marks[LL_THIRD_GEN].tick)return TEXT("Who will be the first grandchild?");
        if(!H.marks[LL_LANDFALL].tick)return TEXT("Who will take the first step on land?");
        if(!H.marks[LL_FIRST_LAND_CHILD].tick)return TEXT("Will a Lume be born on land?");
        if(!H.marks[LL_HARBOUR].tick)return FString::Printf(TEXT("Born on land near the crossing     %d / 3"),H.localBorn);
        if(!H.marks[LL_FORTY].tick)return FString::Printf(TEXT("Largest population     %d / 40"),H.peakPopulation);
        if(!H.marks[LL_TENTH_GEN].tick)return FString::Printf(TEXT("Furthest generation     %d / 10"),H.generation);
        if(!H.marks[LL_NINETY].tick)return FString::Printf(TEXT("Best score     %d / 90"),H.bestScore);
        return FString::Printf(TEXT("Next chapter     /     Generation %d of %d"),H.generation,(H.generation/5+1)*5);
    }
}

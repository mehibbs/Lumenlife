#pragma once

#include "CoreMinimal.h"
#include "Engine/Engine.h"
#include "Materials/Material.h"
#include "Materials/MaterialInterface.h"
#include "Misc/PackageName.h"
#include "Misc/CommandLine.h"
#include "Misc/Parse.h"
#include "UObject/UObjectGlobals.h"

// Bind explicit graph revisions. The volume test and original sky assets
// stay independently reproducible when the Explore materials are rebuilt.
// Access on the game thread when binding a new mesh or creating its MID.
// Mesh material slots hold the live UObject references. The lookup cache is weak.
namespace ULumeMaterials
{
    inline UMaterialInterface* Get(FName Key)
    {
        check(IsInGameThread());
        static TMap<FName, TWeakObjectPtr<UMaterialInterface>> Cache;
        if (const TWeakObjectPtr<UMaterialInterface>* Entry = Cache.Find(Key))
        {
            if (UMaterialInterface* Bound = Entry->Get())
            {
                return Bound;
            }
        }

        FString Leaf = FString(TEXT("M_")) + Key.ToString();
        if (Key == TEXT("Water") && FParse::Param(FCommandLine::Get(), TEXT("LumeLagoon")))
            Leaf = TEXT("M_Lagoon8");
        else if (Key == TEXT("Water") || Key == TEXT("Stone") || Key == TEXT("Glass") ||
                 Key == TEXT("Eye") || Key == TEXT("Bloom") || Key == TEXT("Kelp"))
            Leaf += TEXT("14");
        else if (Key != TEXT("Orbit") && Key != TEXT("Planet") && Key != TEXT("Deep"))
            Leaf += TEXT("8");
        const FString Package = FString(TEXT("/Game/Lumen/")) + Leaf;
        UMaterialInterface* Result = nullptr;
        if (FPackageName::DoesPackageExist(Package, nullptr, false))
        {
            const FString Path = Package + TEXT(".") + Leaf;
            Result = LoadObject<UMaterialInterface>(nullptr, *Path);
        }
        if (!Result)
        {
            UE_LOG(LogTemp, Error, TEXT("Lumenlife missing %s. Run the Assets phase before play or cooking."), *Package);
#if WITH_EDITOR
            // Retain per-animal, shore and plant colours in a first-run editor
            // preview if the material generation commandlet has not run yet.
            if (GEngine)
            {
                Result = GEngine->VertexColorViewModeMaterial_ColorOnly;
            }
#endif
            if (!Result)
            {
                Result = UMaterial::GetDefaultMaterial(MD_Surface);
            }
        }
        Cache.Add(Key, TWeakObjectPtr<UMaterialInterface>(Result));
        return Result;
    }
}

#pragma once

#include "CoreMinimal.h"
#include "GenericPlatform/GenericWindow.h"

// Only alive while the Esc sheet owns input. No references to a sea or its saves.
struct FLumeSettingsMenu
{
    bool WasPaused=false;
    FString Notice;

    struct FResolution
    {
        static constexpr double PreviewSeconds=15.;
        TArray<FIntPoint> Choices;
        int32 Index=0;
        FIntPoint Desktop=FIntPoint::ZeroValue;
        FIntPoint Original=FIntPoint::ZeroValue;
        EWindowMode::Type OriginalMode=EWindowMode::Windowed;
        double Deadline=0.;
        bool Ready=false;
        bool Previewing() const{return Deadline>0.;}
        FIntPoint Selected() const{return Choices[Index];}
        EWindowMode::Type Mode() const{
            return Selected()==Desktop?EWindowMode::WindowedFullscreen:EWindowMode::Windowed;
        }
        void Reset(FIntPoint Size,EWindowMode::Type WindowMode,FIntPoint Screen);
        void Preview();
        void Keep();
        void Revert();
    } Resolution;
};

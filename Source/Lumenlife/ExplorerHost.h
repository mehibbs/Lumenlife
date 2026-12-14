#pragma once
#include "LifeExplorer.h"
#include "Wildlife.h"

struct FLifeSession
{
    TSharedRef<FLifeExplorer> Model=MakeShared<FLifeExplorer>();
    TSharedPtr<SWidget> Window;
    TWeakPtr<SWidget> ReturnFocus;
    TWeakPtr<SWidget> BodyFocus;
    FWildlife Atlas;
    FVector Orbit, Aim;
    FTransform Lens;
    float Fov=0.f, Exposure=0.f, FocalDistance=0.f, Aperture=0.f;
    double Cursor=0.;
    int32 Focus=0, Snapshot=-1, Argument=0;
    bool bPaused=false,bHidden=false,bHelp=false,bCut=false;
    TOptional<ELifeAction> Pending;
};

TSharedRef<SWidget> MakeLifeWindow(TSharedRef<FLifeExplorer> Model,bool Help,int32 Zoom);
void UpdateLifeWindow(const TSharedRef<SWidget>& Window,bool Help,int32 Zoom,bool Redraw,const FLifePosition* ReturnTo);
TSharedPtr<SWidget> FindLifeControl(const TSharedRef<SWidget>& Root,FName Tag);

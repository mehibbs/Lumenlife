#include "Landfall.h"
#include "FlowPanel.h"
#include "Camera/CameraComponent.h"
#include "Camera/PlayerCameraManager.h"

// Each study owns its disposable clocks. Only the stage owns the camera
// and the live scene. Hold the original lens through every site switch.
void ALumeStage::EnterStudy()
{
    PriorStudyLens=Lens->GetComponentTransform();
    PriorStudyFov=Lens->FieldOfView;
    PriorStudyAperture=Lens->PostProcessSettings.DepthOfFieldFstop;
    PriorStudyBias=Lens->PostProcessSettings.AutoExposureBias;
    PriorStudyGain=DisplayGain;
    bPriorStudyPause=bFreeze;
    bFreeze=true;DisplayGain=1;Sound();
}

void ALumeStage::LeaveStudy()
{
    Lens->SetWorldTransform(PriorStudyLens);
    Lens->SetFieldOfView(PriorStudyFov);
    Lens->PostProcessSettings.DepthOfFieldFstop=PriorStudyAperture;
    Lens->PostProcessSettings.AutoExposureBias=PriorStudyBias;
    bFreeze=bPriorStudyPause;DisplayGain=PriorStudyGain;Hits.Reset();
    Sound();
    if(Observer->PlayerCameraManager)Observer->PlayerCameraManager->SetGameCameraCutThisFrame();
    const FVector Eye=Lens->GetComponentLocation();
    Shoal.Draw(Simulation.Frame,Eye,Lens->GetForwardVector(),QualityTier);
    Habitat.Draw(Simulation.Frame,Eye,Lens->GetForwardVector(),Film,bCalm,Shoal.WetPads());
    Works.Draw(Simulation.Frame,Eye,QualityTier,Featured);
}

void ALumeStage::DrawStudy(const FLumeFrame& Frame,const LumeFlow::FShot& ShotData,int32 Piece,bool Cut)
{
    const FVector Aim=FVector(ShotData.X,ShotData.Y,ShotData.Z)*10.;
    const double P=ShotData.Altitude,Y=ShotData.Heading;
    FVector Eye=Aim-FVector(FMath::Cos(Y)*FMath::Cos(P),FMath::Sin(Y)*FMath::Cos(P),-FMath::Sin(P))
        *(10.*ShotData.Distance);
    for(int32 I=2;I<=36;I++){
        const double U=I/36.;
        const FVector Point=FMath::Lerp(Aim,Eye,U);
        const double Floor=Frame.Surface(Point.X,Point.Y)+22.;
        if(Point.Z<Floor)Eye.Z+=(Floor-Point.Z)/U;
    }
    Lens->SetWorldLocationAndRotation(Eye,(Aim-Eye).Rotation());
    Lens->SetFieldOfView(float(FMath::RadiansToDegrees(ShotData.Fov)));
    Lens->PostProcessSettings.DepthOfFieldFstop=8.f;
    Lens->PostProcessSettings.AutoExposureBias=-.72f+.61f*(1.f-Frame.Daylight);
    if(Cut&&Observer->PlayerCameraManager)Observer->PlayerCameraManager->SetGameCameraCutThisFrame();
    Shoal.Draw(Frame,Eye,Lens->GetForwardVector(),QualityTier);
    Habitat.Draw(Frame,Eye,Lens->GetForwardVector(),-1.,bCalm,Shoal.WetPads());
    Works.Draw(Frame,Eye,QualityTier,Piece);
}

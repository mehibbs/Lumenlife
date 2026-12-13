#pragma once
#include "WithinReach.h"
#include <algorithm>
#include <cstddef>

namespace LumeReach
{
// The renderer supplies actual heights and visual extents, converted back
// to simulation lengths. No contact or support is calculated from terrain here.
struct FHeights {float Grip=0,A=0,B=0,Light=0;};
struct FSupport {int Pair=0;FPoint At;float Z=0;};
struct FScene
{
    FSample Current;
    FHeights Z;
    FPoint Centre;
    float CentreZ=0,Radius=0,HalfWidth=0,LightRadius=0;
    int Pairs=0;
    float Facing=0; // body heading in radians
    const FSupport* Feet=nullptr; // borrowed for this call, empty for a swimmer
    std::size_t Count=0;
    bool LeadIn=false; // verified loose reed and light before the first grip

    bool Valid(const FWindow& W) const
    {
        const auto& Key=Current.Subject;
        if(LeadIn){
            if(Current.HeldAndVerified||Key.Pair||Key.HeldSince||!W.Covers(Key.Sea,Current.Tick)||
               !Key.PresentAt(Current.Tick)||!Current.Pose.Valid())return false;
        }else if(!Current.Visible(W))return false;
        if(Pairs<1||Key.Pair>Pairs||!Centre.Finite()||!std::isfinite(CentreZ)||
           !std::isfinite(Facing)||!std::isfinite(Radius)||!(Radius>0&&HalfWidth>0&&LightRadius>0)||
           !std::isfinite(Z.Grip)||(!Feet&&Count))return false;
        for(std::size_t I=0;I<Count;I++){
            const auto& F=Feet[I];
            if(F.Pair<=0||F.Pair>Pairs||F.Pair==Current.Subject.Pair||!F.At.Finite()||!std::isfinite(F.Z))return false;
        }
        return true;
    }
};

// Use the loaded point, including slip. Both wrists stay on the shaft even
// when the smaller meshes omit the individual pads. The signed separation
// is the existing palm spacing projected onto the reed, clipped at either tip.
struct FClasp
{
    int Pair=0;
    FPoint Centre,Span;
    float Z=0;
    bool DrawPads=false;
};
inline FClasp Clasp(const FWindow& W,const FScene& S,bool Reduced)
{
    if(S.LeadIn||!S.Valid(W))return {};
    const auto& P=S.Current.Pose;
    const double DX=P.B.X-double(P.A.X),DY=P.B.Y-double(P.A.Y);
    const double Length=std::hypot(DX,DY);
    const double X=DX/Length,Y=DY/Length;
    const double Offset=X*(P.Grip.X-double(P.A.X))+Y*(P.Grip.Y-double(P.A.Y));
    const double Room=std::max(0.,std::min(Offset,Length-Offset));
    const double Span=std::min(.17*S.Radius,Room)*(Y*std::cos(S.Facing)-X*std::sin(S.Facing));
    return {S.Current.Subject.Pair,P.Grip,{float(X*Span),float(Y*Span)},S.Z.Grip,!Reduced};
}

struct FShot
{
    FSubject Subject;
    int Tick=0;
    double X=0,Y=0,Z=0,Distance=0;
    double Heading=0,Altitude=0,Fov=0; // radians, horizontal field of view
    bool Valid() const {return Distance>0&&std::isfinite(Distance);}
};

// Reserve a centred band of the viewport for the scene. The camera looks
// across the reed from the side opposite the body. Hold that side through a
// turn, including a change to the high view, until a cut or loss of contact.
inline FShot Frame(const FWindow& W,const FScene& S,double Aspect,double SafeHeight,bool Overhead,
                   const FShot* Previous=nullptr,const FReading* Outline=nullptr,const FHeights* OldZ=nullptr)
{
    const auto& Sample=S.Current;
    if(!S.Valid(W)||!std::isfinite(Aspect)||Aspect<=0||!(SafeHeight>0&&SafeHeight<=1))return {};
    const FPose& P=Sample.Pose;
    const double MidX=(P.A.X+double(P.B.X))*.5,MidY=(P.A.Y+double(P.B.Y))*.5;
    const double FocusX=S.LeadIn?MidX:P.Grip.X,FocusY=S.LeadIn?MidY:P.Grip.Y;
    const double FocusZ=S.LeadIn?(S.Z.A+double(S.Z.B))*.5:S.Z.Grip;
    FShot Shot;
    Shot.Subject=Sample.Subject;Shot.Tick=Sample.Tick;
    Shot.X=(FocusX+P.Light.X+S.Centre.X+MidX)*.25;
    Shot.Y=(FocusY+P.Light.Y+S.Centre.Y+MidY)*.25;
    Shot.Z=(S.CentreZ+FocusZ+S.Z.Light)/3.;
    Shot.Fov=.91;
    Shot.Altitude=Overhead?1.40:.44;
    if(Previous&&Previous->Valid()&&Previous->Subject.SameTarget(Sample.Subject)&&
       W.Covers(Previous->Subject.Sea,Previous->Tick)&&Previous->Tick<=Sample.Tick&&Sample.Tick-Previous->Tick<=1){
        Shot.Heading=Previous->Heading;
    }else{
        double X=P.A.Y-double(P.B.Y),Y=P.B.X-double(P.A.X);
        if(X*(S.Centre.X-FocusX)+Y*(S.Centre.Y-FocusY)<0){X=-X;Y=-Y;}
        Shot.Heading=std::atan2(Y,X);
    }

    const double C=std::cos(Shot.Heading),D=std::sin(Shot.Heading);
    const double Up=std::sin(Shot.Altitude),Along=std::cos(Shot.Altitude);
    const double Wide=.88*std::tan(Shot.Fov*.5),Tall=Wide*SafeHeight/Aspect;
    // For each sphere fit the nearest depth and both extreme projections.
    // This also covers the straight segment between the tips by convexity.
    const auto Fit=[&](FPoint At,double Z,double Radius){
        if(!At.Finite()||!std::isfinite(Z)||!std::isfinite(Radius))return false;
        const double X=At.X-Shot.X,Y=At.Y-Shot.Y,H=Z-Shot.Z;
        const double Forward=X*C+Y*D,Depth=Forward*Along-H*Up;
        const double Right=Y*C-X*D,Height=Forward*Up+H*Along;
        const double Need=std::max((std::abs(Right)+Radius)/Wide,(std::abs(Height)+Radius)/Tall);
        Shot.Distance=std::max(Shot.Distance,Need+Radius-Depth);
        return true;
    };
    const auto Include=[&](const FPose& Pose,const FHeights& Z){
        return (S.LeadIn||Fit(Pose.Grip,Z.Grip,S.HalfWidth))&&Fit(Pose.A,Z.A,S.HalfWidth)&&
            Fit(Pose.B,Z.B,S.HalfWidth)&&Fit(Pose.Light,Z.Light,S.LightRadius);
    };
    if(!Fit(S.Centre,S.CentreZ,S.Radius)||!Include(P,S.Z))return {};
    for(std::size_t I=0;I<S.Count;I++){
        const auto& Foot=S.Feet[I];
        if(!Fit(Foot.At,Foot.Z,0))return {};
    }
    if(Outline){
        if(!OldZ||!Outline->HasOutline()||Outline->Tick!=Sample.Tick||
           !Outline->Subject.Same(Sample.Subject)||!Outline->After.Same(P)||!Include(Outline->Before,*OldZ))return {};
    }
    if(Overhead)Shot.Distance*=1.2;
    return Shot.Valid()?Shot:FShot{};
}
}

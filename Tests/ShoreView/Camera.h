#pragma once
#include "../../Source/Lumenlife/WithinReachCamera.h"
#include <cassert>
#include <cstdio>
#include <limits>

static void Framing(const LumeReach::FWindow& Window,const LumeReach::FPass& Move)
{
    using namespace LumeReach;
    const FSupport Feet[]={{1,{7,15},-2},{2,{10,19},1}};
    const FScene Scene{Move.After,{3,2,1,2},{12,16},4,3,.8f,1,3,1.57f,Feet,2};
    const auto Full=Clasp(Window,Scene,false),Reduced=Clasp(Window,Scene,true);
    assert(Full.Pair==3&&Reduced.Pair==3&&Full.DrawPads&&!Reduced.DrawPads);
    assert(Full.Centre.Same(Scene.Current.Pose.Grip)&&Reduced.Centre.Same(Full.Centre));
    assert(Reduced.Span.Same(Full.Span)&&Full.Span.X<-.5f&&Full.Span.Y==0&&Reduced.Z==Full.Z);
    auto Edge=Scene;
    Edge.Current.Pose.Grip=Edge.Current.Pose.B;
    assert(Clasp(Window,Edge,true).Span.X==0);
    Edge.Current.Pose.Grip.X-=.25f;
    assert(std::abs(Clasp(Window,Edge,false).Span.X)<=.25f);
    Edge.Pairs=2;
    assert(!Clasp(Window,Edge,true).Pair);
    const auto Outline=Read(Window,100,&Move);
    const FHeights Old{3,2,-3,1};
    for(const double Aspect:{16./9.,21./9.,3440./1440.}){
        for(const double Safe:{.5,.78})for(const bool High:{false,true}){
            const FShot V=Frame(Window,Scene,Aspect,Safe,High,nullptr,&Outline,&Old);
            assert(V.Valid()&&V.Subject.Pair==3);
            assert(High?V.Altitude>1.3:V.Altitude<.5);
            // Independently project each anchor from the eye, including the
            // earlier tip over lower terrain and the rearmost planted pad.
            const double C=std::cos(V.Heading),D=std::sin(V.Heading);
            const double Rise=std::sin(V.Altitude),Run=std::cos(V.Altitude);
            const double EyeX=V.X-C*Run*V.Distance,EyeY=V.Y-D*Run*V.Distance,EyeZ=V.Z+Rise*V.Distance;
            assert(EyeY<Scene.Current.Pose.Grip.Y);
            const auto InFrame=[&](FPoint At,double Z,double Radius){
                const double X=At.X-EyeX,Y=At.Y-EyeY,H=Z-EyeZ;
                const double Depth=X*C*Run+Y*D*Run-H*Rise;
                assert(Depth>Radius);
                const double Span=(Depth-Radius)*std::tan(V.Fov*.5);
                assert(std::abs(Y*C-X*D)+Radius<Span);
                assert(std::abs(X*C*Rise+Y*D*Rise+H*Run)+Radius<Span*Safe/Aspect);
            };
            InFrame(Scene.Centre,Scene.CentreZ,Scene.Radius);
            for(auto F:Feet)InFrame(F.At,F.Z,0);
            const auto Check=[&](const FPose& P,FHeights Z){
                InFrame(P.Grip,Z.Grip,Scene.HalfWidth);
                InFrame(P.A,Z.A,Scene.HalfWidth);InFrame(P.B,Z.B,Scene.HalfWidth);
                InFrame(P.Light,Z.Light,Scene.LightRadius);
            };
            Check(Outline.Before,Old);Check(Outline.After,Scene.Z);
        }
    }
    const auto Low=Frame(Window,Scene,1.8,.72,false);
    auto Turn=Scene;
    ++Turn.Current.Tick;
    Turn.Current.Pose={{13,11},{13,8},{13,28},{15,28}};
    assert(Frame(Window,Turn,1.8,.72,true,&Low).Heading==Low.Heading);
    assert(!Frame(Window,Turn,1.8,.72,true,&Low,&Outline,&Old).Valid());
    Turn.Current.Subject.LightGeneration++;
    assert(Frame(Window,Turn,1.8,.72,false,&Low).Heading!=Low.Heading);
    Turn.Current.HeldAndVerified=false;
    assert(!Clasp(Window,Turn,false).Pair);
    assert(!Frame(Window,Turn,1.8,.72,false).Valid());
    Turn=Scene;Turn.Current.Subject.Pair=1; // a working pair cannot also be planted
    assert(!Clasp(Window,Turn,true).Pair);
    assert(!Frame(Window,Turn,1.8,.72,false).Valid());
    Turn.Feet=nullptr;
    assert(!Frame(Window,Turn,1.8,.72,false).Valid());
    Turn.Count=0;
    assert(Clasp(Window,Turn,true).Pair==1);
    assert(Frame(Window,Turn,1.8,.72,false).Valid()); // no terrain supports supplied
    Turn.Z.Grip=std::numeric_limits<float>::quiet_NaN();
    assert(!Frame(Window,Turn,1.8,.72,false).Valid());
    assert(!Frame(Window,Scene,0,.72,false).Valid());
    assert(!Frame(Window,Scene,1.8,0,false).Valid());
    std::printf("PASS low and overhead projection, supports, reduced pads and discontinuities. Scene %zu B, shot %zu B, clasp %zu B\n",
        sizeof(FScene),sizeof(FShot),sizeof(FClasp));
}

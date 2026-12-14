#pragma once
#include "WithinReachCamera.h"
#include "WithinReachPreview.h"

namespace LumeReach
{
// One panel per selected pass. The host owns the separate replay clock,
// supplies the verified scene at View.Tick() and clears it on loss of contact.
// Heights and lengths are native units, including the drawn light's radius.
struct FPanel
{
    FPreview View;
    FAttempt Attempt;
    FScene Scene;
    FHeights BeforeZ;
    bool CanSwitch=false,Archived=true;
    int OffMealTick=0,OffEater=0,OffUneatenThrough=0,Parent=0,Generation=0;
    FPoint Contact;
    bool HasContact=false;
    float TextScale=1;

    bool OpenAttempt(const FWindow& W,const FAttempt& A,const FPass* Pass=nullptr,const FFollow* Follow=nullptr)
    {
        if(!View.OpenAttempt(Archived?EEntry::Home:EEntry::FieldNotes,W,A,Pass,Follow))return false;
        Attempt=A;
        return true;
    }
    FProgress Progress() const {return Attempt.Progress(View.Tick(),View.Facts());}

    bool HasScene() const
    {
        if(View.IsAttempt()){
            const auto R=View.Facts();
            if(R.Death||R.End!=EEnd::Unknown)return false;
            const auto& Z=Scene.Z;
            if(!(Z.Light>=0&&std::isfinite(Z.Light)))return false;
            if(!Attempt.Subject.Piece){
                const auto& S=Scene.Current;
                return Scene.LeadIn&&!S.HeldAndVerified&&!S.Subject.Pair&&!S.Subject.HeldSince&&
                    S.Tick==View.Tick()&&S.Subject.SameTarget(Attempt.Subject)&&S.Pose.Light.Finite()&&
                    Scene.Centre.Finite()&&std::isfinite(Scene.CentreZ)&&
                    Scene.Radius>0&&std::isfinite(Scene.Radius)&&Scene.LightRadius>0&&std::isfinite(Scene.LightRadius);
            }
            if(!(Z.A>=0&&Z.B>=0&&std::isfinite(Z.A+Z.B)&&(Scene.LeadIn||Z.Grip>=0)))return false;
            const auto State=Progress().Possession;
            if(Scene.LeadIn?State!=EPossession::Loose:State!=EPossession::Held)return false;
        }
        if(!Scene.Valid(View.VisibleWindow()))return false;
        if(Scene.LeadIn)return View.BeforePass(Scene.Current);
        const auto R=View.Facts();
        return View.Matches(Scene.Current)&&!R.Death&&R.End==EEnd::Unknown;
    }
    bool CanTrace() const
    {
        if(!View.IsAttempt())return true;
        return BeforeZ.A>=0&&BeforeZ.B>=0&&BeforeZ.Light>=0&&BeforeZ.Grip>=0&&
            std::isfinite(BeforeZ.A+BeforeZ.B+BeforeZ.Light+BeforeZ.Grip);
    }
    bool ShowOffMeal() const
    {
        const auto R=View.Facts();
        return !View.IsAttempt()&&R.Pass==EPass::Displaced&&!OffUneatenThrough&&OffEater>0&&OffMealTick>R.Tick&&
            OffMealTick<=View.Tick()&&OffMealTick-R.Tick<=FollowTicks;
    }
    bool ShowOffUneaten() const
    {
        const auto R=View.Facts();
        return !View.IsAttempt()&&R.Pass==EPass::Displaced&&!OffMealTick&&!OffEater&&OffUneatenThrough>R.Tick&&
            OffUneatenThrough<=View.Tick()&&OffUneatenThrough-R.Tick==FollowTicks;
    }
    float Scale() const {return std::isfinite(TextScale)?std::clamp(TextScale,1.f,2.f):1.f;}
    bool Enabled(EKey Key) const
    {
        if(Key==EKey::Tab)return CanSwitch&&View.Current()==EPage::Reed;
        if(Key==EKey::PageUp||Key==EKey::PageDown){
            if(!View.IsAttempt()||View.Current()!=EPage::Reed)return false;
            return Key==EKey::PageUp?Attempt.Index>0:Attempt.Index+1<Attempt.Count;
        }
        return View.Enabled(Key);
    }

    FShot Camera(double Aspect)
    {
        if(!View.Active()||View.Current()==EPage::Returning)return {};
        const auto R=View.Facts();
        if(HasScene()){
            // Frame both outlines before toggling the trace. Anchors must
            // stay still while comparing the two positions of the light.
            const FReading* Outline=R.HasOutline()&&R.Tick==View.Tick()&&CanTrace()?&R:nullptr;
            const double Safe=.63-.25*(Scale()-1.);
            const auto W=View.VisibleWindow();
            if(View.IsAttempt()&&!Attempt.Subject.Piece){
                Close=LightShot(Aspect,Safe,false);
                Above=LightShot(Aspect,Safe,true);
            }else{
                Close=Frame(W,Scene,Aspect,Safe,false,&Close,Outline,&BeforeZ);
                Above=Frame(W,Scene,Aspect,Safe,true,&Above,Outline,&BeforeZ);
            }
        }else if(Close.Tick>View.Tick()||(View.IsAttempt()?!Close.Subject.SameTarget(Attempt.Subject):
                 (!R.HasOutline()||!Close.Subject.Same(R.Subject)||(R.End==EEnd::Unknown&&!R.Death)))){
            return {};
        }
        // Once the light is gone keep only the lens. Never draw a ghost
        // light or infer an animal's new position from the previous shot.
        return View.Overhead()?Above:Close;
    }
private:
    FShot Close,Above;
    // A loose light and the selected Lume define this shot. There is no
    // proxy shaft, contact point or invented material ID in a free approach.
    FShot LightShot(double Aspect,double Safe,bool High) const
    {
        if(!(Aspect>0&&std::isfinite(Aspect)))return {};
        const auto& P=Scene.Current.Pose.Light;
        const double DX=P.X-double(Scene.Centre.X),DY=P.Y-double(Scene.Centre.Y);
        const double DZ=Scene.Z.Light-double(Scene.CentreZ);
        FShot S;
        S.Subject=Attempt.Subject;S.Tick=View.Tick();
        S.X=Scene.Centre.X+DX*.5;S.Y=Scene.Centre.Y+DY*.5;S.Z=Scene.CentreZ+DZ*.5;
        S.Altitude=High?1.4:.44;S.Fov=.91;
        S.Heading=std::atan2(DX,-DY);
        const double R=std::max(Scene.Radius,Scene.LightRadius);
        const double Wide=.88*std::tan(.5*S.Fov);
        const double Width=.5*std::hypot(DX,DY)+R;
        const double Height=.5*std::abs(DZ)*std::cos(S.Altitude)+R;
        const double Depth=.5*std::abs(DZ)*std::sin(S.Altitude)+R;
        S.Distance=(Depth+std::max(Width,Height*Aspect/Safe)/Wide)*(High?1.2:1.);
        return S.Valid()?S:FShot{};
    }
};
}

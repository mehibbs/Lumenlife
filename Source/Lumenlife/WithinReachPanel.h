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
    FScene Scene;
    FHeights BeforeZ;
    bool CanSwitch=false,Archived=true;
    int OffMealTick=0,OffEater=0,OffUneatenThrough=0,Parent=0,Generation=0;
    FPoint Contact;
    bool HasContact=false;
    float TextScale=1;

    bool HasScene() const
    {
        if(!Scene.Valid(View.VisibleWindow()))return false;
        if(Scene.LeadIn)return View.BeforePass(Scene.Current);
        const auto R=View.Facts();
        return View.Matches(Scene.Current)&&!R.Death&&R.End==EEnd::Unknown;
    }
    bool ShowOffMeal() const
    {
        const auto R=View.Facts();
        return R.Pass==EPass::Displaced&&!OffUneatenThrough&&OffEater>0&&OffMealTick>R.Tick&&
            OffMealTick<=View.Tick()&&OffMealTick-R.Tick<=FollowTicks;
    }
    bool ShowOffUneaten() const
    {
        const auto R=View.Facts();
        return R.Pass==EPass::Displaced&&!OffMealTick&&!OffEater&&OffUneatenThrough>R.Tick&&
            OffUneatenThrough<=View.Tick()&&OffUneatenThrough-R.Tick==FollowTicks;
    }
    float Scale() const {return std::isfinite(TextScale)?std::clamp(TextScale,1.f,2.f):1.f;}
    bool Enabled(EKey Key) const
    {
        if(Key==EKey::Tab)return CanSwitch&&View.Current()==EPage::Reed;
        return View.Enabled(Key);
    }

    FShot Camera(double Aspect)
    {
        if(!View.Active()||View.Current()==EPage::Returning)return {};
        const auto R=View.Facts();
        if(HasScene()){
            // Frame both outlines before toggling the trace. Anchors must
            // stay still while comparing the two positions of the light.
            const FReading* Outline=R.HasOutline()&&R.Tick==View.Tick()?&R:nullptr;
            const double Safe=.63-.17*(Scale()-1.);
            const auto W=View.VisibleWindow();
            Close=Frame(W,Scene,Aspect,Safe,false,&Close,Outline,&BeforeZ);
            Above=Frame(W,Scene,Aspect,Safe,true,&Above,Outline,&BeforeZ);
        }else if(!R.HasOutline()||!Close.Subject.Same(R.Subject)||Close.Tick>View.Tick()||
                 (R.End==EEnd::Unknown&&!R.Death)){
            return {};
        }
        // Once the light is gone keep only the lens. Never draw a ghost
        // light or infer an animal's new position from the previous shot.
        return View.Overhead()?Above:Close;
    }
private:
    FShot Close,Above;
};
}

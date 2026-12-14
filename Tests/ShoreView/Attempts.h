#pragma once
#include "../../Source/Lumenlife/WithinReachPanel.h"
#include "Canvas.h"
#include <cassert>
#include <cstdio>
#include <limits>

// Synthetic records isolate visibility and navigation from the field study.
static void Attempts(const LumeReach::FWindow& W,const LumeReach::FPass& Move,LumeReach::FFollow Meal)
{
    using namespace LumeReach;
    FAttempt A;
    A.Subject=Move.After.Subject;A.First=100;A.Index=1;A.Count=3;
    A.Medium=EMedium::Shallows;A.HasGap=true;A.Gap=.625f;
    A.StartLight=Move.Before.Pose.Light;A.HasStartLight=true;
    A.Start=EPossession::Held;
    for(auto& Step:A.Steps){
        Step.Possession=EPossession::Held;
        Step.HasEffort=Step.HasMotion=true;
        Step.Grip=.125f;Step.Carry=.25f;
    }
    A.Steps[0].Moved=1;A.Steps[2].Moved=.5f;
    auto Again=A;Again.First=102;
    assert(A.SameEpisode(Again));
    ++Again.Subject.LightGeneration;assert(!A.SameEpisode(Again));
    assert(A.Valid(W,&Move));
    FPanel Panel;
    Meal.Death=0;
    assert(Panel.OpenAttempt(W,A,&Move,&Meal));
    auto& V=Panel.View;
    assert(V.IsAttempt()&&V.Tick()==99&&!V.Running()&&!V.Facts().HasOutline());
    assert(Panel.Enabled(EKey::PageUp)&&Panel.Enabled(EKey::PageDown));
    assert(!Panel.Progress().HasEffort&&!Panel.Progress().Pushes);
    ShoreCanvas::FCanvas Surface;
    Panel.CanSwitch=true;
    for(const auto Size:{std::pair{1280,720},std::pair{1920,1080},std::pair{3440,1440}}){
        Surface.W=float(Size.first);Surface.H=float(Size.second);
        for(float Scale:{1.f,1.5f,2.f}){
            Panel.TextScale=Scale;
            Surface.Draw(Panel);
            assert(Surface.Offers(ShoreCanvas::EKeys::PageUp)&&Surface.Offers(ShoreCanvas::EKeys::PageDown));
            assert(Surface.Offers(ShoreCanvas::EKeys::Tab)&&Surface.Says(L"Attempt 2 / 3"));
            assert(Surface.Says(L"Shallows")&&Surface.Says(L"outside reach")&&!Surface.Says(L"absorbed"));
            assert(!Surface.Says(L"pushes")&&!Surface.Says(L"Grip 0.")&&!Surface.Says(L"Fixed reach"));
        }
    }
    V.Input(EKey::Right);
    assert(Panel.Progress().Pushes==1&&Panel.Progress().Carry==.25);
    Surface.Draw(Panel);
    assert(Surface.Says(L"1 push")&&Surface.Says(L"Carry 0.2500"));
    V.Input(EKey::F5);assert(!Panel.Enabled(EKey::PageDown));
    Surface.Draw(Panel);assert(!Surface.Offers(ShoreCanvas::EKeys::PageUp)&&Surface.Says(L"FAMILY"));
    V.Input(EKey::Escape);
    V.Input(EKey::Right);V.Input(EKey::Right);
    assert(Panel.Progress().Pushes==2&&Panel.Progress().Moved==1.5&&Panel.Progress().Grip==.375);
    assert(V.Facts().Reach==EReach::Unknown&&!V.Facts().Eater.Id);
    V.Input(EKey::Right);V.Input(EKey::Right);
    assert(V.Tick()==104&&!V.Facts().Eater.Id);
    Surface.Draw(Panel);assert(!Surface.Says(L"absorbed")&&Surface.Says(L"2 pushes"));
    V.Input(EKey::Right);
    assert(V.Facts().Eater.Id==25&&Panel.Progress().Pushes==2);
    Surface.Draw(Panel);assert(Surface.Says(L"#25 ate")&&!Surface.Says(L"Without this push"));
    V.Input(EKey::Space);V.Advance(100.);
    assert(V.Tick()==196&&!V.Running()&&V.Current()==EPage::Reed&&Panel.Progress().Carry==1.5);
    V.Input(EKey::B);assert(V.Tick()==100&&V.Outline()&&!V.Facts().Eater.Id&&Panel.Progress().Pushes==1);
    V.Input(EKey::Escape);assert(V.Current()==EPage::Returning);
    auto Stale=A;
    Stale.HasGap=true;Stale.Gap=std::numeric_limits<float>::quiet_NaN();
    assert(!Stale.Valid(W,&Move));
    Stale=A;Stale.Subject.LightBorn=100;assert(!Stale.Valid(W,&Move));
    Stale=A;Stale.Subject.Sea.Run[1]++;assert(!Stale.Valid(W,&Move));
    Stale=A;Stale.Steps[1].HasEffort=false;
    assert(!Stale.Progress(102,{}).HasEffort&&!Stale.Progress(102,{}).Grip);
    Stale=A;Stale.Steps[1].Moved=-1;
    assert(!Stale.Progress(102,{}).HasMotion&&!Stale.Progress(102,{}).Pushes);

    FPanel Miss;
    A.Index=0;A.Start=EPossession::Loose;A.Subject.HeldSince=A.Subject.Pair=0;
    for(auto& Step:A.Steps){
        Step.Possession=EPossession::Loose;Step.Moved=Step.Carry=0;
    }
    Meal.Subject=A.Subject;Meal.Interrupted=103;
    assert(Miss.OpenAttempt(W,A,nullptr,&Meal));
    assert(!Miss.Enabled(EKey::PageUp)&&Miss.Enabled(EKey::PageDown));
    for(int I=0;I<6;I++)Miss.View.Input(EKey::Right);
    assert(Miss.View.Facts().End==EEnd::Ambiguous&&!Miss.View.Facts().Eater.Id);
    assert(!Miss.Enabled(EKey::B)&&Miss.Progress().HasEffort&&!Miss.Progress().Carry);
    Surface.Draw(Miss);
    assert(Surface.Says(L"interrupted")&&!Surface.Says(L"#25")&&!Surface.Offers(ShoreCanvas::EKeys::PageUp));
    FPanel Empty;
    A.Index=2;Meal.Interrupted=0;Meal.End=EEnd::Uneaten;Meal.EndTick=196;
    assert(Empty.OpenAttempt(W,A,nullptr,&Meal));
    assert(Empty.Enabled(EKey::PageUp)&&!Empty.Enabled(EKey::PageDown));
    Empty.View.Input(EKey::Space);Empty.View.Advance(1);Empty.View.Advance(100);
    assert(Empty.View.Facts().End==EEnd::Uneaten);
    Surface.Draw(Empty);assert(Surface.Says(L"No one ate")&&!Surface.Offers(ShoreCanvas::EKeys::PageDown));
    Empty.View.Input(EKey::Left);assert(Empty.View.Facts().End==EEnd::Unknown);
    Surface.Draw(Empty);assert(!Surface.Says(L"No one ate"));
    FPanel Cut;
    FWindow Limited=W;Limited.Through=102;
    assert(Cut.OpenAttempt(Limited,A,nullptr,&Meal));
    Cut.View.Input(EKey::Space);Cut.View.Advance(1);Cut.View.Advance(100);
    assert(Cut.View.Tick()==102&&Cut.View.AtEnd()&&Cut.View.Facts().End==EEnd::Unknown);
    Surface.Draw(Cut);assert(Surface.Says(L"outcome is unknown"));
    FPanel Bare;
    A.Subject.Piece=A.Subject.Born=A.Subject.Revision=0;
    A.Start=EPossession::Unavailable;
    for(auto& S:A.Steps)S.Possession=EPossession::Unavailable;
    Meal.Subject=A.Subject;Meal.End=EEnd::Eaten;Meal.EndTick=A.First;Meal.Eater=A.Subject.Holder;
    assert(!A.Valid(W,&Move)&&Bare.OpenAttempt(W,A,nullptr,&Meal));
    auto& Scene=Bare.Scene;
    Scene.Current.Subject=A.Subject;Scene.Current.Tick=Bare.View.Tick();Scene.LeadIn=true;
    Scene.Current.Pose.Light=A.StartLight;
    Scene.Centre={10,10};Scene.CentreZ=4;Scene.Radius=6;Scene.LightRadius=2;Scene.Z.Light=1;
    assert(Bare.HasScene()&&!Bare.Enabled(EKey::B));
    const auto Low=Bare.Camera(16./9.);
    assert(Low.Valid()&&!Low.Subject.Piece&&Low.X==20&&Low.Y==11);
    Surface.Draw(Bare);assert(Surface.Lines==48&&Surface.Says(L"No reed in reach")&&!Surface.Says(L"#0"));
    Bare.View.Input(EKey::V);
    assert(Bare.Camera(3440./1440.).Altitude>1.3);
    Scene.Z.Light=-1;assert(!Bare.HasScene());Scene.Z.Light=1;
    ++Scene.Current.Subject.LightGeneration;assert(!Bare.HasScene());--Scene.Current.Subject.LightGeneration;
    Bare.View.Input(EKey::Right);++Scene.Current.Tick;
    assert(!Bare.HasScene()&&Bare.View.Facts().HolderAte()&&Bare.Camera(16./9.).Valid());
    Surface.Draw(Bare);assert(!Surface.Lines&&Surface.Says(L"#7 ate")&&!Surface.Offers(ShoreCanvas::EKeys::B));
    Bare.View.Input(EKey::F7);Surface.Draw(Bare);
    assert(Surface.Says(L"Starting position")&&!Surface.Says(L"Reed #0"));
    Bare.View.Input(EKey::Escape);
    Bare.View.Input(EKey::Left);
    assert(!Bare.View.Facts().Eater.Id&&!Bare.HasScene());
    std::printf("PASS attempt bounds, repeated push, delayed meal, no pickup, gap, interruption. Attempt %zu B\n",sizeof(A));
}

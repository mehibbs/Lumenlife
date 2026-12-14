#pragma once
#include "../../Source/Lumenlife/WithinReachPanel.h"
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
    V.Input(EKey::Right);
    assert(Panel.Progress().Pushes==1&&Panel.Progress().Carry==.25);
    V.Input(EKey::F5);assert(!Panel.Enabled(EKey::PageDown));
    V.Input(EKey::Escape);
    V.Input(EKey::Right);V.Input(EKey::Right);
    assert(Panel.Progress().Pushes==2&&Panel.Progress().Moved==1.5&&Panel.Progress().Grip==.375);
    assert(V.Facts().Reach==EReach::Unknown&&!V.Facts().Eater.Id);
    V.Input(EKey::Right);V.Input(EKey::Right);
    assert(V.Tick()==104&&!V.Facts().Eater.Id);
    V.Input(EKey::Right);
    assert(V.Facts().Eater.Id==25&&Panel.Progress().Pushes==2);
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
    FPanel Empty;
    A.Index=2;Meal.Interrupted=0;Meal.End=EEnd::Uneaten;Meal.EndTick=196;
    assert(Empty.OpenAttempt(W,A,nullptr,&Meal));
    assert(Empty.Enabled(EKey::PageUp)&&!Empty.Enabled(EKey::PageDown));
    Empty.View.Input(EKey::Space);Empty.View.Advance(1);Empty.View.Advance(100);
    assert(Empty.View.Facts().End==EEnd::Uneaten);
    Empty.View.Input(EKey::Left);assert(Empty.View.Facts().End==EEnd::Unknown);
    FPanel Cut;
    FWindow Limited=W;Limited.Through=102;
    assert(Cut.OpenAttempt(Limited,A,nullptr,&Meal));
    Cut.View.Input(EKey::Space);Cut.View.Advance(1);Cut.View.Advance(100);
    assert(Cut.View.Tick()==102&&Cut.View.AtEnd()&&Cut.View.Facts().End==EEnd::Unknown);
    std::printf("PASS attempt bounds, repeated push, delayed meal, no pickup, gap, interruption. Attempt %zu B\n",sizeof(A));
}

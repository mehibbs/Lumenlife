#pragma once
#include "../../Source/Lumenlife/WithinReachPanel.h"
#include <cassert>
#include <cstdio>
#include <cwchar>
#include <limits>
#include <utility>

static void Navigation(const LumeReach::FWindow& Window,const LumeReach::FPass& Move,const LumeReach::FFollow& Meal)
{
    using namespace LumeReach;
    FPreview View;
    assert(!View.Open(EEntry::Home,Window,nullptr));
    auto Cut=Window;
    Cut.First=100;
    assert(!View.Open(EEntry::Home,Cut,&Move)); // dated facts only, no lead-in
    Cut=Window;Cut.Through=99;
    assert(!View.Open(EEntry::Home,Cut,&Move));
    Cut=Window;Cut.Verified=false;
    assert(!View.Open(EEntry::Home,Cut,&Move));
    assert(!View.Active());
    assert(View.Open(EEntry::FieldNotes,Window,&Move,&Meal));
    assert(!View.Open(EEntry::Home,Window,&Move));
    assert(View.Sea().Same(Window.Sea)&&View.Tick()==99&&!View.Running()&&!View.Selected().Id);
    assert(!View.Matches(Move.After));
    auto Prior=Move.Before;Prior.Tick=99;
    assert(View.Matches(Prior));
    Prior.Subject.LightGeneration++;
    assert(!View.Matches(Prior));
    assert(!View.Enabled(EKey::Tab)&&!View.Enabled(EKey::B)&&!View.Enabled(EKey::F5));
    View.Input(EKey::Space);View.Advance(.125);
    assert(View.Tick()==99&&View.Running()&&View.QuarterSpeed());
    View.Advance(.125);View.Input(EKey::B);
    assert(View.Tick()==100&&View.Outline()&&!View.Running());
    assert(View.Matches(Move.After)&&!View.Matches(Move.Before));
    FPreview Play;
    assert(Play.Open(EEntry::Home,Window,&Move,&Meal));
    Play.Input(EKey::Space);Play.Advance(.25);Play.Advance(1.7);
    assert(Play.Tick()==100&&Play.Running()&&!Play.Facts().EndTick);
    Play.Advance(.32);assert(Play.Tick()==101);
    assert(View.Selected().Same(Move.After.Subject.Holder));
    View.Input(EKey::V);View.Input(EKey::Two);
    assert(View.Overhead()&&!View.QuarterSpeed());
    View.Input(EKey::Space);View.Advance(.25);
    assert(View.Tick()==104&&!View.Outline()&&View.Facts().Death==104&&!View.Enabled(EKey::Tab));
    View.Input(EKey::Right);View.Input(EKey::Tab);
    assert(View.Tick()==105&&View.Selected().Same(Meal.Eater));
    View.Input(EKey::F5);View.Input(EKey::F7);
    assert(View.Current()==EPage::Places);
    View.Input(EKey::Right);View.Input(EKey::Space);View.Advance(100.);
    assert(View.Tick()==105&&!View.Running());
    View.Input(EKey::Escape);
    assert(View.Current()==EPage::Family&&View.Selected().Same(Meal.Eater));
    View.Input(EKey::Escape);
    assert(View.Current()==EPage::Reed&&View.Tick()==105&&View.Overhead());
    View.Input(EKey::F7);View.Input(EKey::Escape);
    assert(View.Current()==EPage::Reed);
    View.Input(EKey::Left);
    assert(!View.Enabled(EKey::Tab)&&View.Selected().Same(Move.After.Subject.Holder));
    View.Input(EKey::Left);
    assert(!View.Facts().Death);
    View.Input(EKey::Escape);
    assert(View.Active()&&View.Current()==EPage::Returning&&View.From()==EEntry::FieldNotes);
    View.FinishReturn();
    assert(!View.Active()&&!View.Selected().Id);
    FPanel Panel;
    Panel.OffUneatenThrough=196;
    assert(Panel.View.Open(EEntry::Home,Window,&Move,&Meal));
    Panel.View.Input(EKey::Space);
    Panel.View.Advance(1.);
    assert(!Panel.ShowOffUneaten());
    Panel.View.Advance(30.);
    assert(Panel.ShowOffUneaten());
    Panel.View.Input(EKey::Left);assert(!Panel.ShowOffUneaten());
    Panel.View.Input(EKey::Right);Panel.OffUneatenThrough=195;
    assert(!Panel.ShowOffUneaten());
    Panel.OffUneatenThrough=196;Panel.OffEater=7;Panel.OffMealTick=106;
    assert(!Panel.ShowOffMeal()&&!Panel.ShowOffUneaten());
}

static void Controls(const LumeReach::FWindow& Window,const LumeReach::FPass& Move)
{
    using namespace LumeReach;
    FPreview View;
    assert(View.Open(EEntry::Home,Window,&Move));
    FControls Bar;
    // Deliberately wide substitute metrics, in pixels. Real font measurement
    // belongs to the host. Every rectangle must contain both of its captions.
    const auto Width=[](const wchar_t* S,double Size){return double(std::wcslen(S))*.75*Size;};
    for(const auto Size:{std::pair{1280,720},std::pair{1920,1080},std::pair{3440,1440},std::pair{3840,2160}}){
        const double W=Size.first,H=Size.second;
        for(const double Scale:{1.,1.5,2.}){
            const double Px=18.*H/810.*Scale;
            assert(Bar.Layout(W,H,Px,Width)&&Bar.SafeHeight>.35);
            assert(Bar.Hit(View,W*.5,H*.5)==EKey::None);
            for(const auto& B:Bar.Buttons){
                assert(B.X>=0&&B.X+B.Width<=W&&B.Y>=H*(1.+Bar.SafeHeight)*.5&&B.Y+Bar.Height<=H);
                assert(Width(B.Label,Px)<B.Width);
                if(B.Alternate)assert(Width(B.Alternate,Px)<B.Width);
                for(const auto& T:Bar.Buttons)if(&T!=&B)
                    assert(T.X+T.Width<=B.X||B.X+B.Width<=T.X||T.Y+Bar.Height<=B.Y||B.Y+Bar.Height<=T.Y);
                const EKey Hit=Bar.Hit(View,B.X+B.Width*.5,B.Y+Bar.Height*.5);
                assert(Hit==(View.Enabled(B.Key)?B.Key:EKey::None));
            }
        }
    }
    FPreview Keyboard=View;
    for(EKey Key:{EKey::Right,EKey::B,EKey::V,EKey::Two,EKey::One,EKey::F5,EKey::F7,
                  EKey::Escape,EKey::Escape,EKey::Left,EKey::Space,EKey::End}){
        assert(Keyboard.Enabled(Key));
        Keyboard.Input(Key);
        for(const auto& B:Bar.Buttons)if(B.Key==Key){
            const EKey Hit=Bar.Hit(View,B.X+1,B.Y+1);
            assert(Hit==Key);
            View.Input(Hit);
        }
        assert(View.Current()==Keyboard.Current()&&View.Tick()==Keyboard.Tick());
        assert(View.Overhead()==Keyboard.Overhead()&&View.Outline()==Keyboard.Outline());
        assert(View.Running()==Keyboard.Running()&&View.QuarterSpeed()==Keyboard.QuarterSpeed());
    }
    assert(View.Current()==EPage::Returning);
    assert(!Bar.Layout(150,100,36,Width)&&!Bar.SafeHeight);
}

static void ReturnPath(const LumeReach::FWindow& Window,const LumeReach::FPass& Move)
{
    using namespace LumeReach;
    // Exercise the host hold signal through dismissal. No engine or audio
    // calls in this fixture. The live clock may have a fractional cursor.
    for(const auto From:{EEntry::FieldNotes,EEntry::Home})for(const bool Skip:{false,true}){
        FPreview View;
        double Live=200.625;
        int ContactDispatches=0;
        const auto Frame=[&](double Dt){
            if(View.Active()){View.Advance(Dt);return;}
            Live+=160.*Dt;
            ++ContactDispatches;
        };
        assert(View.Open(From,Window,&Move));
        Frame(1.);
        assert(View.Active()&&!View.Running()&&View.Tick()==99);
        View.Input(EKey::Space);
        Frame(std::numeric_limits<double>::quiet_NaN());Frame(-1.);
        assert(View.Tick()==99);
        if(Skip)View.Input(EKey::End);
        else{
            Frame(100.);assert(View.Tick()==100);
            Frame(100.);assert(View.Tick()==196&&!View.Enabled(EKey::Right));
            Frame(2.7);assert(View.Current()==EPage::Reed&&View.Tick()==196);
        }
        Frame(.125);
        assert(View.Current()==EPage::Returning&&View.From()==From&&!View.Running());
        assert(Live==200.625&&!ContactDispatches);
        View.FinishReturn();
        Frame(.125);
        assert(!View.Active()&&Live==220.625&&ContactDispatches==1);
    }
    std::printf("PASS preview dismissal, held dispatch, nested panels, keyboard, pointer and text bounds. Preview %zu B, controls %zu B\n",
        sizeof(FPreview),sizeof(FControls));
}

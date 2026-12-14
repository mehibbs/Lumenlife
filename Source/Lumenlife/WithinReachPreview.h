#pragma once
#include "WithinReachAttempts.h"
#include <algorithm>

namespace LumeReach
{
enum class EEntry { Home, FieldNotes };
enum class EPage { Closed, Reed, Family, Places, Returning };
enum class EKey { None, Left, Right, Space, One, Two, B, V, Tab, F5, F7, Escape, End, PageUp, PageDown, Evidence };

// A preview owns its clock and one selected record. The host retains the
// original sea, cursor, focus, lens, rate and UI unchanged. Hold live time,
// saving and contact sound until the return frame has finished.
class FPreview
{
    FWindow Window;
    FPass Pass;
    FFollow Follow;
    FSubject Opportunity;
    double Position=0,Hold=0;
    int First=0,Last=0;
    EEntry Origin=EEntry::Home;
    EPage Page=EPage::Closed,BeforePlaces=EPage::Reed;
    bool Playing=false,Slow=true,Above=false,Compare=false,Other=false;
    bool Clean=false;

    void Return(){Playing=false;Page=EPage::Returning;}
    void MoveTo(double Next)
    {
        Position=Next;
        if(Tick()!=Pass.After.Tick)Compare=false;
        if(Other&&Facts().End!=EEnd::Eaten)Other=false;
    }
public:
    bool Open(EEntry From,const FWindow& W,const FPass* Event,const FFollow* Outcome=nullptr,bool CleanFirst=false)
    {
        if(Active())return false;
        const auto Seen=Read(W,W.Through,Event);
        if(!Seen.HasOutline()||Seen.Tick<=W.First)return false;
        Origin=From;Window=W;Pass=*Event;
        Clean=CleanFirst;
        if(Outcome)Follow=*Outcome;
        First=Seen.Tick-1;
        Last=Seen.Tick+std::min(FollowTicks,W.Through-Seen.Tick);
        Page=EPage::Reed;Position=First;
        return true;
    }
    bool OpenAttempt(EEntry From,const FWindow& W,const FAttempt& A,const FPass* Event,const FFollow* Outcome)
    {
        if(Active()||!A.Valid(W,Event))return false;
        Origin=From;Window=W;Opportunity=A.Subject;
        if(Event)Pass=*Event;
        if(Outcome)Follow=*Outcome;
        First=A.First-1;
        Last=A.First+std::min(FollowTicks,W.Through-A.First);
        Page=EPage::Reed;Position=First;
        return true;
    }
    bool IsAttempt() const {return Opportunity.Holder.Id>0;}
    bool AtEnd() const {return Active()&&Tick()==Last;}
    bool Active() const {return Page!=EPage::Closed;}
    EPage Current() const {return Page;}
    EEntry From() const {return Origin;}
    const FSea& Sea() const {return Window.Sea;}
    int Tick() const {return int(Position);}
    FWindow VisibleWindow() const {return {Window.Sea,First,Tick(),Window.Verified};}
    bool Running() const {return Playing;}
    bool CleanView() const {return Clean&&Page==EPage::Reed;}
    bool QuarterSpeed() const {return Slow;}
    bool Overhead() const {return Above;}
    bool Outline() const {return Compare;}
    bool Matches(const FSample& Sample) const
    {
        return Active()&&Page!=EPage::Returning&&Tick()==Sample.Tick&&Sample.Visible(Window)&&
            Sample.Subject.Same(IsAttempt()?Opportunity:Pass.After.Subject)&&
            (Tick()!=Pass.After.Tick||Sample.Pose.Same(Pass.After.Pose));
    }
    bool BeforePass(const FSample& Sample) const
    {
        if(Page!=EPage::Reed||Tick()!=Sample.Tick)return false;
        if(IsAttempt())return Sample.Subject.SameTarget(Opportunity);
        return Tick()==First&&Sample.Subject.SameTarget(Pass.After.Subject);
    }
    FReading Facts() const
    {
        if(IsAttempt())return AttemptFacts(Opportunity,First+1,Tick(),Follow,Read(Window,Tick(),&Pass));
        return Read(Window,Tick(),&Pass,&Follow);
    }
    FLife Selected() const
    {
        const FReading R=Facts();
        return Other?R.Eater:R.Subject.Holder;
    }
    void FinishReturn()
    {
        if(Page==EPage::Returning)*this=FPreview{};
    }
    bool Enabled(EKey Key) const
    {
        if(Page==EPage::Closed||Page==EPage::Returning||Key==EKey::None)return false;
        if(Key==EKey::End||Key==EKey::Escape)return true;
        if(Key==EKey::F7)return Page!=EPage::Places&&Tick()>First;
        if(Page!=EPage::Reed)return false;
        switch(Key){
        case EKey::Left:return Tick()>First;
        case EKey::Right:return Tick()<Last;
        case EKey::B:return Pass.Kind!=EPass::Unknown&&Tick()>=Pass.After.Tick;
        case EKey::F5:return Selected().KnownAt(Tick());
        case EKey::Tab:{
            const auto R=Facts();
            return R.End==EEnd::Eaten&&!R.HolderAte();
        }
        case EKey::Evidence:
        case EKey::V:case EKey::Space:case EKey::One:case EKey::Two:return true;
        default:return false;
        }
    }
    void Input(EKey Key)
    {
        if(!Enabled(Key))return;
        if(Key==EKey::Evidence){
            // Inspect the frame already on screen, including during the
            // contact hold. Neither direction seeks or changes the lens.
            if(Clean)Playing=false;
            Clean=!Clean;
            Compare=false;
            return;
        }
        if(Key==EKey::Left||Key==EKey::Right||Key==EKey::B)Clean=false;
        if(Key!=EKey::V&&Key!=EKey::One&&Key!=EKey::Two)Hold=0;
        switch(Key){
        case EKey::End:Return();break;
        case EKey::Escape:
            if(Page==EPage::Places)Page=BeforePlaces;
            else if(Page==EPage::Family)Page=EPage::Reed;
            else Return();
            break;
        case EKey::F5:Playing=false;Page=EPage::Family;break;
        case EKey::F7:Playing=false;BeforePlaces=Page;Page=EPage::Places;break;
        case EKey::Tab:Playing=false;Other=!Other;break;
        case EKey::Left:case EKey::Right:
            Playing=false;MoveTo(Tick()+(Key==EKey::Left?-1:1));break;
        case EKey::Space:
            if(IsAttempt()&&AtEnd())MoveTo(First);
            Playing=!Playing;break;
        case EKey::One:case EKey::Two:Slow=Key==EKey::One;break;
        case EKey::B:Playing=false;MoveTo(Pass.After.Tick);Compare=!Compare;break;
        case EKey::V:Above=!Above;break;
        default:break;
        }
    }
    void Advance(double Seconds)
    {
        if(!Playing||Seconds<=0||!std::isfinite(Seconds))return;
        if(Hold>0){
            const double Used=std::min(Hold,Seconds);
            Hold-=Used;Seconds-=Used;
            if(Seconds<=0)return;
        }
        if(Tick()==Last){
            if(IsAttempt())Playing=false;
            else Return();
            return;
        }
        // Present both the pass and the last verified frame even on a hitch.
        const bool Approaching=Tick()==First;
        const int Limit=Approaching?First+1:Last;
        MoveTo(std::min(double(Limit),Position+Seconds*double(LL_SHORE_HZ)*(Slow?.25:1.)));
        // A comparison through all 96 ticks first becomes visible at Last.
        if(Tick()==Last&&IsAttempt())Playing=false;
        else if(Tick()==Last)Hold=2.75;
        else if(Approaching&&Tick()==Limit)Hold=1.75;
    }
};

// The local shortcuts and pointer targets share one layout. Use the host
// font metrics at the requested size. Wrap whole buttons before shrinking
// the available scene, keeping the same cells when the labels change.
struct FButton
{
    EKey Key;
    const wchar_t* Label;
    const wchar_t* Alternate=nullptr;
    double X=0,Y=0,Width=0;
};
struct FControls
{
    FButton Buttons[12]={
        {EKey::Left,L"← Step"},{EKey::Right,L"→ Step"},{EKey::Space,L"Space Play",L"Space Pause"},
        {EKey::One,L"1  ¼×"},{EKey::Two,L"2  1×"},{EKey::V,L"V Above",L"V Close"},
        {EKey::B,L"B Trace",L"B Hide"},{EKey::Tab,L"Tab Lume"},{EKey::F5,L"F5 Family"},
        {EKey::F7,L"F7 Places"},{EKey::Escape,L"Esc Back"},{EKey::End,L"End Return"}
    };
    double Height=0,SafeHeight=0;

    void PanelKeys(bool CanSwitch,bool Clean=false)
    {
        for(auto& B:Buttons){
            if(B.Key==EKey::Tab)B.Label=CanSwitch?L"Tab Switch":nullptr;
            if(B.Key==EKey::F7)B.Label=L"F7 Site";
            if(B.Key==EKey::End)B={EKey::Evidence,L"H  Show evidence",L"H  Hide evidence"};
            if(Clean&&B.Key!=EKey::Space&&B.Key!=EKey::Evidence&&B.Key!=EKey::Escape)B.Label=nullptr;
        }
    }

    template<class Measure>
    bool Layout(double W,double H,double FontPx,Measure WidthOf)
    {
        SafeHeight=0;
        if(!(W>0&&H>0&&FontPx>0)||!std::isfinite(W+H+FontPx))return false;
        const double Gap=std::ceil(FontPx*.3);
        Height=std::max(40.,std::ceil(FontPx*1.6));
        double X=Gap,Y=Gap;
        for(auto& B:Buttons){
            if(!B.Label){B.Width=0;continue;}
            const double A=WidthOf(B.Label,FontPx);
            const double Alt=B.Alternate?WidthOf(B.Alternate,FontPx):A;
            if(!(A>0&&Alt>0))return false;
            B.Width=std::ceil(std::max(A,Alt)+FontPx);
            if(B.Width+2*Gap>W)return false;
            if(X+B.Width+Gap>W){X=Gap;Y+=Height+Gap;}
            B.X=X;B.Y=Y;X+=B.Width+Gap;
        }
        const double Band=Y+Height+Gap;
        if(2*Band>=H)return false;
        for(auto& B:Buttons){
            double End=B.X+B.Width;
            for(const auto& T:Buttons)if(T.Label&&T.Y==B.Y)End=std::max(End,T.X+T.Width);
            B.X+=(W-Gap-End)*.5;
            B.Y+=H-Band;
        }
        SafeHeight=1.-2.*Band/H;
        return true;
    }
    EKey Hit(const FPreview& View,double X,double Y) const
    {
        if(SafeHeight>0)for(const auto& B:Buttons){
            if(X>=B.X&&X<B.X+B.Width&&Y>=B.Y&&Y<B.Y+Height&&View.Enabled(B.Key))return B.Key;
        }
        return EKey::None;
    }
};
}

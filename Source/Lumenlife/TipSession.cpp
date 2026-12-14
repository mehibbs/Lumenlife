#include "Landfall.h"
#include "TipArchive.h"
#include "TipTrials.inl"

struct FTipSession
{
    FTipArchive Reader;
    LumeTips::FClip Clip;
    bool Failed=false;

    bool Advance(LumeTips::FPanel& Panel)
    {
        if(!Reader.Advance(Clip))return false;
        if(!Clip.BirthCount)return true;
        // Give the physical trials their own identity. The projected edits
        // never feed back into the sea from which we read the birth dates.
        const auto Run=FGuid::NewGuid();
        if(!LumeTipTrials::Read(Clip,{Run.A,Run.B,Run.C,Run.D})||Clip.TurnCount<2)return false;
        Clip.Verified=true;
        return Panel.Open(Clip);
    }
};

void ALumeStage::OpenTips()
{
    Tips=MakeShared<LumeTips::FPanel>();
    Tips->Reduced=bReducedMotion;
    Tips->TextScale=1.f+.5f*ExplorerZoom;
    if(bTipProof&&FParse::Param(FCommandLine::Get(),TEXT("LumeTipsLarge")))Tips->TextScale=2;
    TipStudy=MakeShared<FTipSession>();
    TipStudy->Failed=!TipStudy->Reader.Begin();
    Hits.Reset();
}

void ALumeStage::TipInput(FKey Button)
{
    using LumeTips::EKey;
    const struct {FKey Code;EKey Command;} Bindings[]={
        {EKeys::Escape,EKey::Escape},{EKeys::End,EKey::End},{EKeys::SpaceBar,EKey::Space},
        {EKeys::Left,EKey::Left},{EKeys::Right,EKey::Right},{EKeys::Tab,EKey::Tab},
        {EKeys::B,EKey::B},{EKeys::C,EKey::C},{EKeys::One,EKey::One},{EKeys::Two,EKey::Two},
        {EKeys::Three,EKey::Three},{EKeys::Four,EKey::Four}
    };
    for(const auto& Binding:Bindings){
        if(Button.IsValid()?Binding.Code==Button:Observer->WasInputKeyJustPressed(Binding.Code)){
            Tips->Handle(Binding.Command);
            break;
        }
    }
}

void ALumeStage::UpdateTips(float Dt)
{
    // Home already paused the host. Nothing in this diagram touches the
    // live camera, selection, ledger, clock or render meshes.
    const bool Cancel=Tips->Returning();
    if(!Cancel&&!TipStudy->Failed&&(Tips->Active()||TipStudy->Advance(*Tips))){
        Tips->Advance(Dt);
        return;
    }
    TipStudy.Reset();Tips.Reset();Hits.Reset();
    if(!Cancel)SaveError=TEXT("Could not verify the family or the recorded turn.");
}

#include "BlueprintSession.h"
#include "BlueprintLine.h"
#include "Landfall.h"

void ALumeStage::OpenBlueprint(int32 SubjectId,int32 Through)
{
    EnterStudy();
    Blueprint=MakeShared<LumeBlueprint::FPanel>();
    Blueprint->Reduced=bReducedMotion;
    Blueprint->TextScale=1.f+.5f*ExplorerZoom;
    if((bBlueprintProof&&FParse::Param(FCommandLine::Get(),TEXT("LumeBlueprintLarge")))||
       (bFormsProof&&FParse::Param(FCommandLine::Get(),TEXT("LumeFormsLarge"))))Blueprint->TextScale=2;
    BlueprintStudy=MakeShared<FBlueprintSession>();
    BlueprintStudy->Failed=!BlueprintStudy->Begin(Explorer?&Simulation:nullptr,SubjectId,Through);
    Hits.Reset();
}

void ALumeStage::BlueprintInput(FKey Button)
{
    using LumeBlueprint::EKey;
    const auto Press=[&](FKey Code){
        return Button.IsValid()?Button==Code:Observer->WasInputKeyJustPressed(Code);
    };
    if(BlueprintLine){
        if(Press(EKeys::End))Blueprint->Close();
        else if(Press(EKeys::Escape)||Press(EKeys::I))BlueprintLine.Reset();
        else if(BlueprintLine->Ready()){
            if(Press(EKeys::One)||Press(EKeys::Left))BlueprintEvent=0;
            if(Press(EKeys::Two)||Press(EKeys::Right))BlueprintEvent=1;
        }
        return;
    }
    if(Press(EKeys::I)&&Blueprint->Archived()&&Blueprint->Bodies()){
        BlueprintLine=MakeShared<LumeBlueprint::FLineReplay>();
        BlueprintEvent=0;
        BlueprintStudy->Failed=!BlueprintLine->Begin();
        Hits.Reset();
        return;
    }
    const struct {FKey Code;EKey Command;} Bindings[]={
        {EKeys::Escape,EKey::Escape},{EKeys::End,EKey::End},
        {EKeys::Left,EKey::Left},{EKeys::Right,EKey::Right},{EKeys::SpaceBar,EKey::Space},
        {EKeys::J,EKey::J},{EKeys::A,EKey::A},{EKeys::R,EKey::R},{EKeys::B,EKey::B},
        {EKeys::M,EKey::M},{EKeys::C,EKey::C},{EKeys::G,EKey::G},{EKeys::V,EKey::V},
        {EKeys::One,EKey::One},{EKeys::Two,EKey::Two},{EKeys::Three,EKey::Three},{EKeys::Tab,EKey::Tab}
    };
    for(const auto& Binding:Bindings){
        if(Press(Binding.Code)){
            Blueprint->Handle(Binding.Command);
            break;
        }
    }
}

void ALumeStage::CloseBlueprint()
{
    BlueprintStudy->Record.Cancel();
    BlueprintLine.Reset();
    BlueprintStudy.Reset();Blueprint.Reset();
    LeaveStudy();
    ReturnToBodies();
}

void ALumeStage::UpdateBlueprint(float Dt)
{
    if(Blueprint->Returning()){CloseBlueprint();return;}
    const auto Fail=[&](){
        CloseBlueprint();
        if(bLibrary)SaveError=TEXT("Could not verify the recorded grips.");
        else Note(TEXT("Could not verify the selected family."));
    };
    auto& Session=*BlueprintStudy;
    const FLumeClock* Live=Explorer?&Simulation:nullptr;
    if(Session.Failed)return Fail();
    if(BlueprintLine){
        if(!BlueprintLine->Ready()&&!BlueprintLine->Advance())return Fail();
        return;
    }
    if(!Blueprint->Active()){
        if(!Session.Advance(*Blueprint,Live))return Fail();
        if(!Blueprint->Active())return;
    }
    Blueprint->Advance(Dt);
    if(!Blueprint->NeedsFrame())return;
    const bool Cut=Session.PreviousId!=Blueprint->Id()||FMath::Abs(Session.Rendered-Blueprint->Tick())>1;
    if(!Session.Project(*Blueprint,Live))return Fail();
    int32 W,H;
    Observer->GetViewportSize(W,H);
    const auto ShotData=Blueprint->Camera(H>0?double(W)/H:16./9.);
    if(!ShotData.Valid())return Fail();
    DrawStudy(Session.Projector.Frame,ShotData,Blueprint->Piece()?Blueprint->Piece():Blueprint->Attempt().Piece,Cut);
}

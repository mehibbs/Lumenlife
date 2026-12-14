#include "Landfall.h"
#include "RenewalArchive.h"

namespace ShelterArchive
{
static FPoint Point(FVector P)
{
    return {float(P.X*.1),float(P.Y*.1),float(P.Z*.1)};
}
}

struct FRenewalSession : ShelterArchive::FArchive
{
    FLumeClock Projector;
    bool Prepare(int Index)
    {
        const FGuid Run=FGuid::NewGuid();
        return Begin(Index,{Run.A,Run.B,Run.C,Run.D})&&Projector.ResetStudy(Source().Seed,Source().Rules);
    }

    bool Project(LumeRenewal::FPanel& Panel)
    {
        const int I=Panel.Index(),T=Panel.Tick();
        if(Showing==I&&T==Rendered&&Panel.HasFrame())return true;
        const auto& E=Clip.Events[I];
        if(T<E.First||T>E.Last)return false;
        if(Showing!=I||T<Rendered){
            Projector.Active.SetNumUninitialized(ll_size());
            FMemory::Memcpy(Projector.Active.GetData(),Starts[I].data(),ll_size());
        }
        auto* Data=Projector.Active.GetData();
        ll_step(Data,T-ll_tick(Data));
        Projector.At=T;Projector.LastTick=INDEX_NONE;
        Projector.Render();
        const auto& Frame=Projector.Frame;
        if(Frame.Tick!=T||Frame.Epoch!=1||Frame.Seed!=Source().Seed||Frame.Rules!=Source().Rules)return false;
        Projector.Frame.Focus=E.Actor.Id;
        LumeRenewal::FFrame View;
        View.Tick=T;View.Sea=Clip.Sea;View.Verified=true;
        if(const auto* A=Frame.Get(E.Actor.Id)){
            if(A->Birth!=E.Actor.Born)return false;
            const auto Pos=ShelterArchive::Point(A->Position);
            // A maker can die elsewhere. Keep the lens at the structure
            // rather than moving the pin or drawing a visitor at that site.
            if(FMath::Square(Pos.X-Clip.Centre.X)+FMath::Square(Pos.Y-Clip.Centre.Y)<=96.f*96.f){
                View.HasActor=true;View.ActorId=A->Id;
                View.Position=Pos;View.Position.Z+=A->Radius*.04f;
            }
        }
        for(int K=0;K<2;K++){
            const int Slot=K?E.Peer:E.Piece;
            if(!Frame.Fronds.IsValidIndex(Slot-1))continue;
            const auto& R=Frame.Fronds[Slot-1];
            if(R.Born!=Source().Born)continue;
            auto& P=View.Pieces[K];
            P.Slot=Slot;P.Born=R.Born;P.Revision=R.Revision;P.GrabTick=R.HeldSince;
            P.A=ShelterArchive::Point(FLumeWorks::SpinePoint(Frame,R,0));
            P.B=ShelterArchive::Point(FLumeWorks::SpinePoint(Frame,R,1));
            P.Wear=R.Wear;P.Verified=true;P.Stationary=R.Owner==0;
            View.Holders[K]=R.Owner;
        }
        Showing=I;Rendered=T;
        return Panel.Present(View);
    }
};

void ALumeStage::OpenRenewal(int32 Example)
{
    if(!RenewalStudy){
        RenewalStudy=MakeShared<FRenewalSession>();
        EnterStudy();
    }
    Renewal=MakeShared<LumeRenewal::FPanel>();
    Renewal->Reduced=bReducedMotion;
    if(bRenewalProof&&FParse::Param(FCommandLine::Get(),TEXT("LumeRenewalLarge")))Renewal->TextScale=2;
    RenewalStudy->Failed=!RenewalStudy->Prepare(Example);
    Hits.Reset();
}
void ALumeStage::RenewalInput(FKey Button)
{
    using LumeRenewal::EKey;
    const auto Key=[&](FKey K){return Button.IsValid()?Button==K:Observer->WasInputKeyJustPressed(K);};
    if(Key(EKeys::Tab)&&Renewal->Enabled(EKey::Tab)){
        OpenRenewal((RenewalStudy->Site+1)%UE_ARRAY_COUNT(ShelterArchive::Sites));return;
    }
    const struct { FKey KeyCode; EKey Command; } Bindings[]={
        {EKeys::Escape,EKey::Escape},{EKeys::End,EKey::End},{EKeys::PageUp,EKey::PageUp},
        {EKeys::PageDown,EKey::PageDown},{EKeys::Left,EKey::Left},{EKeys::Right,EKey::Right},
        {EKeys::SpaceBar,EKey::Space},{EKeys::V,EKey::V}
    };
    for(const auto& Binding:Bindings)if(Key(Binding.KeyCode)){
        Renewal->Input(Binding.Command);break;
    }
}
void ALumeStage::CloseRenewal()
{
    RenewalStudy.Reset();Renewal.Reset();LeaveStudy();
}
void ALumeStage::UpdateRenewal(float Dt)
{
    if(Renewal->Returning()){CloseRenewal();return;}
    const auto Fail=[&](){
        UE_LOG(LogTemp,Error,TEXT("Unverified shelter observation %d at site %d"),RenewalStudy->Next,RenewalStudy->Site);
        CloseRenewal();Note(TEXT("Could not verify the shelter history."));
    };
    if(RenewalStudy->Failed)return Fail();
    if(!Renewal->Active()){
        if(!RenewalStudy->Verify(*Renewal))return Fail();
        if(!Renewal->Active())return;
    }
    Renewal->Advance(Dt);
    const bool Cut=RenewalStudy->Showing!=Renewal->Index();
    if(!RenewalStudy->Project(*Renewal))return Fail();
    int32 W,H;
    Observer->GetViewportSize(W,H);
    const auto ShotData=Renewal->Camera(H>0?double(W)/H:16./9.);
    if(!ShotData.Valid())return Fail();
    DrawStudy(RenewalStudy->Projector.Frame,ShotData,Renewal->Event().Piece,Cut);
}

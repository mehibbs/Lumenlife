#include "Landfall.h"
#include "PlaceView.h"
#include "JourneyArchive.h"
#include "DistrictPanel.h"

// One disposable projection. The live book belongs to the paused Places
// reader. Only the recorded study needs a second book or its own stamps.
struct FDistrictSession
{
    FLumeClock Camera;
    TUniquePtr<JourneyArchive::FRecording> Recording;
    bool Failed=false;
    int Showing=-1,Rendered=-1;
    bool Above=false;

    bool Begin()
    {
        Recording=MakeUnique<JourneyArchive::FRecording>();
        return Recording->Begin()&&Camera.ResetStudy(JourneyArchive::Seed,LL_RULE_WILD);
    }
    bool Read(LumeDistrict::FPanel& Panel,const FPlaceView& View,const FLumeClock& Host)
    {
        LumeDistrict::FClip Clip;
        FGuid Run=View.Run;
        if(Recording){
            if(!Recording->Advance())return false;
            if(!Recording->Book.Ready)return true;
            Clip.Book=&Recording->Book;Clip.Archived=true;
            if(!Clip.Map.Build(*Clip.Book,&Recording->Evidence)||Clip.Map.TripCount!=8||
               Clip.Map.TotalTrips!=8||Clip.Map.SiteCount!=2||!Clip.Map.Complete)return false;
            const auto& A=Clip.Map.Trips[6];
            const auto& B=Clip.Map.Trips[7];
            if(A.Id!=312||A.Birth!=21331||A.FromUse!=22017||A.Depart!=22152||A.Arrive!=22198||
               A.ToUse!=22270||B.Id!=324||B.Birth!=22165||B.FromUse!=22334||B.Depart!=22365||
               B.Arrive!=23122||B.ToUse!=23187||A.To!=B.From||A.From!=B.To)return false;
            Clip.Initial=6;
            Run=FGuid::NewGuid();
        }else{
            const auto& Reader=*View.Reader;
            if(Reader.Failed||Host.Ledger.RunId()!=Run)return false;
            if(!Reader.Book.Ready)return true;
            Clip.Book=&Reader.Book;
            if(!Clip.Map.Build(*Clip.Book))return false;
            Clip.Initial=FMath::Max(Clip.Map.TripCount-1,0);
        }
        Clip.Sea={{Run.A,Run.B,Run.C,Run.D},Clip.Map.Seed,
            Recording?uint32(LL_RULE_WILD):Host.Frame.Rules,Clip.Map.Epoch};
        Clip.Verified=true;
        return Panel.Open(Clip);
    }

    bool Project(LumeDistrict::FPanel& Panel,const FPlaceView& View,const FLumeClock& Host)
    {
        const int T=Panel.Tick();
        if(Showing==Panel.Index()&&Rendered==T&&Panel.HasFrame())return true;
        const FLumeFrame* Scene=&Host.Frame;
        if(Panel.HasTrip()){
            if(Recording){
                auto* Dest=Camera.Active.GetData();
                if(Rendered>=0&&T>=Rendered&&T-Rendered<32&&ll_tick(Dest)==Rendered)
                    ll_step(Dest,T-Rendered);
                else if(!Recording->Restore(Dest,T))return false;
                Camera.At=T;Camera.LastTick=INDEX_NONE;
                Camera.Render();
                Camera.Frame.Focus=Panel.Id();
            }else if(!Host.ProjectDistrict(View,Panel.Id(),T,Camera))return false;
            Scene=&Camera.Frame;
        }
        LumeDistrict::FFrame Sample;
        Sample.Sea=Panel.Location().Sea;
        if(Scene->Tick!=T||Scene->Epoch!=Sample.Sea.Era||Scene->Seed!=Sample.Sea.Seed||
           Scene->Rules!=Sample.Sea.Rules)return false;
        Sample.Tick=T;Sample.Verified=true;
        if(Panel.HasTrip()){
            const auto* Body=Scene->Get(Panel.Id());
            if(!Body||Body->Birth!=Panel.Trip().Birth||Body->Generation!=Panel.Trip().Generation)return false;
            Sample.HasActor=true;Sample.ActorId=Body->Id;
            Sample.Position={float(Body->Position.X*.1),float(Body->Position.Y*.1),
                float(Body->Position.Z*.1+Body->Radius*.04)};
            Sample.Heading=Body->Angle;Sample.Radius=.1f*Body->Radius;
            const auto& Leg=Panel.Trip();
            if(T>Leg.Arrive&&Leg.Carry>0&&Scene->Fronds.IsValidIndex(Leg.Carry-1)){
                const auto& P=Scene->Fronds[Leg.Carry-1];
                const auto& Tracks=Panel.Location().Book->Tracks;
                const auto It=Tracks.find(Leg.Id);
                if(It==Tracks.end())return false;
                if(P.Born==Leg.CarryBorn&&P.Maker==Leg.Id&&P.Placed>Leg.Arrive&&P.Placed<=T){
                    for(const auto& Hold:It->second.Holds)
                        if(Hold.Piece==Leg.Carry&&Hold.Born==P.Born&&Hold.First<Leg.Depart&&
                           Hold.Last+1==P.Placed)Sample.Placement=P.Placed;
                }
            }
        }
        if(!Panel.Present(Sample)||!Panel.SampleShore([Scene](float X,float Y){
            return Scene->Elevation(10.*X,10.*Y)-Scene->Level;
        }))return false;
        Showing=Panel.Index();Rendered=T;
        return true;
    }
};

void ALumeStage::OpenDistrict(bool Recorded)
{
    if(!DistrictStudy)EnterStudy();
    District=MakeShared<LumeDistrict::FPanel>();
    DistrictStudy=MakeShared<FDistrictSession>();
    District->Reduced=bReducedMotion;
    if(bDistrictProof&&FParse::Param(FCommandLine::Get(),TEXT("LumeDistrictLarge")))District->TextScale=2;
    if(Recorded)DistrictStudy->Failed=!DistrictStudy->Begin();
    Hits.Reset();
}

void ALumeStage::DistrictInput(FKey Button)
{
    using LumeDistrict::EKey;
    const auto Key=[&](FKey K){return Button.IsValid()?K==Button:Observer->WasInputKeyJustPressed(K);};
    if(Key(EKeys::Tab)&&District->Enabled(EKey::Tab)){
        OpenDistrict(!District->Location().Archived);return;
    }
    const struct {FKey KeyCode; EKey Command;} Bindings[]={
        {EKeys::Escape,EKey::Escape},{EKeys::End,EKey::End},{EKeys::PageUp,EKey::PageUp},
        {EKeys::PageDown,EKey::PageDown},{EKeys::Up,EKey::Up},{EKeys::Down,EKey::Down},
        {EKeys::Left,EKey::Left},{EKeys::Right,EKey::Right},{EKeys::SpaceBar,EKey::Space},{EKeys::V,EKey::V}
    };
    for(const auto& Binding:Bindings)if(Key(Binding.KeyCode)){
        District->Input(Binding.Command);break;
    }
}

void ALumeStage::CloseDistrict()
{
    District.Reset();DistrictStudy.Reset();LeaveStudy();
}

void ALumeStage::UpdateDistrict(float Dt)
{
    if(District->Returning()){CloseDistrict();return;}
    const auto Fail=[&](){
        UE_LOG(LogTemp,Error,TEXT("Journey verification failed at %d, index %d"),District->Tick(),District->Index());
        CloseDistrict();Note(TEXT("Could not verify this journey."));
    };
    auto& Study=*DistrictStudy;
    if(Study.Failed)return Fail();
    if(!Places->Reader->Book.Ready&&!Places->Reader->Failed)DevelopPlaces();
    District->CanSwitch=!Study.Recording||!Places->Reader->Failed;
    if(!District->Active()){
        if(!Study.Read(*District,*Places,Simulation))return Fail();
        if(!District->Active())return;
    }
    District->Advance(Dt);
    const bool Cut=Study.Showing!=District->Index()||Study.Above!=District->Overhead()||
        Study.Rendered<0||FMath::Abs(Study.Rendered-District->Tick())>4;
    if(!Study.Project(*District,*Places,Simulation))return Fail();
    int32 W,H;
    Observer->GetViewportSize(W,H);
    const auto View=District->Camera(H>0?double(W)/H:16./9.);
    if(!View.Valid())return Fail();
    Study.Above=District->Overhead();
    const auto& Scene=District->HasTrip()?Study.Camera.Frame:Simulation.Frame;
    const auto* Actor=District->HasTrip()?Scene.Get(District->Id()):nullptr;
    const int32 Reed=District->Frame().Placement?District->Trip().Carry:(Actor?Actor->Holding:0);
    DrawStudy(Scene,View,Reed,Cut);
}

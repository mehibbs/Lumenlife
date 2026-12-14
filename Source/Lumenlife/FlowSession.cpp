#include "Landfall.h"
#include "FlowPanel.h"
#include "LumeFlow.h"
#include "Camera/CameraComponent.h"
#include "Camera/PlayerCameraManager.h"

// The animal and its surroundings run on each copy. Only one light's
// interaction with the selected reed is omitted on the comparison copy.
namespace DriftArchive
{
using namespace LumeFlow;
struct FCase
{
    uint32 Seed;
    int Tick,Piece,Born,Revision,Grab,Release;
    LLShoreLight Light;
    uint32 World,Tide;
    int Neighbour=0,NeighbourBorn=0;
};

static constexpr FCase Examples[]={
#include "FlowSites.inl"
};

static bool Same(LLShoreLight A,LLShoreLight B)
{
    return A.slot==B.slot&&A.born==B.born&&A.generation==B.generation;
}

static FPoint Point(FVector P)
{
    return {float(P.X*.1),float(P.Y*.1),float(P.Z*.1)};
}

static FPoint Food(const FLumeFrame& Frame,int T,float X,float Y,int Level)
{
    const float Ground=FMath::Max(0.f,8.7f*(Frame.Elevation(X*10.,Y*10.)-Level));
    const float Pulse=FMath::Sin((float(T)/16)*1.7f+float(X*.0213+Y*.0173));
    return {X,Y,(Ground+19.f+4.7f*Pulse)*.1f};
}

static FPiece Piece(const FLumeFrame& Frame,const FLumeFrond& P)
{
    FPiece Row;
    Row.Slot=P.Id;Row.Born=P.Born;Row.Revision=P.Revision;Row.GrabTick=P.HeldSince;
    Row.Wear=P.Wear;
    Row.A=Point(FLumeWorks::SpinePoint(Frame,P,0));
    Row.B=Point(FLumeWorks::SpinePoint(Frame,P,1));
    Row.Verified=true;Row.Stationary=!P.Owner;
    return Row;
}

// Use the immersed widths at the ends of the shortest horizontal
// connector. Slot and birth keep a selected gap fixed through playback.
static void Neighbour(const FLumeFrame& Frame,const FLumeFrond& Reed,const FCase& Site,LumeFlow::FFrame& View)
{
    const auto XY=[](FPoint P){return FVector(P.X,P.Y,0);};
    const auto WetRadius=[&](const FLumeFrond& R,const FVector& Q){
        const float Depth=Frame.Level-Frame.Elevation(10.*Q.X,10.*Q.Y);
        return FMath::Max(0.f,FMath::Min(Depth,R.Width*.05f))*R.Wet*(1.f-R.Wear);
    };
    const auto& A=View.Pieces[0];
    double Best=36.;
    for(const auto& P:Frame.Fronds){
        if(Site.Neighbour&&(P.Id!=Site.Neighbour||P.Born!=Site.NeighbourBorn))continue;
        if(P.Owner||P.Id==Reed.Id||FVector::Dist2D(P.Position,Reed.Position)>Reed.Half+P.Half+470.)continue;
        const auto B=Piece(Frame,P);
        FVector U,V;
        FMath::SegmentDistToSegmentSafe(XY(A.A),XY(A.B),XY(B.A),XY(B.B),U,V);
        const double D=FVector::Dist(U,V);
        const double First=WetRadius(Reed,U),Second=WetRadius(P,V);
        if(First<=0||Second<=0)continue;
        const double Opening=D-First-Second;
        if(Opening>=Best)continue;
        Best=Opening;
        View.Pieces[1]=B;
        View.HasGap=Opening>0;
        if(!View.HasGap)continue;
        const FVector N=(V-U)/D;
        const auto Edge=[&Frame](const FVector& Q){
            return FPoint{float(Q.X),float(Q.Y),Frame.Surface(10.*Q.X,10.*Q.Y)*.1f+.6f};
        };
        View.Opening=float(Opening);
        View.EdgeA=Edge(U+N*First);
        View.EdgeB=Edge(V-N*Second);
    }
}

struct FArm
{
    TArray<uint8> Data;
    FPath Path;
    LLFlowPath Route{};
    bool Omit=false;
    int Level=0;

    void PresentStep(LumeFlow::FFrame& View,const FLumeFrame& Frame,const FCase& Case) const
    {
        if(Same(Route.light,Case.Light)){
            View.HasFlow=true;
            View.DX=Route.freeX-Route.x0;View.DY=Route.freeY-Route.y0;
            View.FlowAt=Food(Frame,Frame.Tick,Route.x0,Route.y0,Level);
        }
        if(!Frame.Fronds.IsValidIndex(Case.Piece-1))return;
        const auto& R=Frame.Fronds[Case.Piece-1];
        if(R.Owner||R.Born!=Case.Born||R.HeldSince!=Case.Grab||R.Revision!=Case.Revision)return;
        View.Pieces[0]=Piece(Frame,R);
        Neighbour(Frame,R,Case,View);
        if(!View.HasFlow||Route.reed.slot!=Case.Piece||Route.reed.born!=Case.Born||
            Route.grabTick!=Case.Grab||Route.revision!=Case.Revision||Route.radius<=0)return;
        // Contacts precede movement. Never put an old marker on a new pose.
        const FVector At(10.*Route.contactX,10.*Route.contactY,0);
        if(FVector::Dist2D(R.Position,FVector(10.*Route.pose.x,10.*Route.pose.y,0))>.02||
           FMath::Abs(R.Angle-Route.pose.angle)>.0001f)return;
        const FVector Axis(FMath::Cos(R.Angle),FMath::Sin(R.Angle),0);
        const float Along=.5f+float(.5*FVector::DotProduct(Axis,At-R.Position)/R.Half);
        View.Contact=Point(FLumeWorks::SpinePoint(Frame,R,Along));
        if(View.Contact.Z>=0)View.ContactPiece=R.Id;
    }
};
}

struct FShoreStudySession
{
    FLumeClock Projector;
    TUniquePtr<LLFlowTick> Water=MakeUnique<LLFlowTick>();
    TUniquePtr<LLShoreTick> Shore=MakeUnique<LLShoreTick>();
    TUniquePtr<LLPicture> Picture=MakeUnique<LLPicture>();
    DriftArchive::FArm Arms[2];
    TArray<uint8> Start;
    LLFlowOmit Mask{};
    LLShorePose ReleasedPose{};
    LumeFlow::FClip Clip;
    FTransform Lens;
    float Fov=0,Aperture=0,Bias=0,Gain=1;
    bool Paused=false,Failed=false;
    int32 Example=0,Rendered=-1,Showing=-1;
    const DriftArchive::FCase& Selected() const {return DriftArchive::Examples[Example];}

    bool Prepare(int32 Index)
    {
        Example=Index;
        Rendered=Showing=-1;Clip={};Mask={};
        const auto& Case=Selected();
        const FGuid Run=FGuid::NewGuid();
        Clip.Sea={{Run.A,Run.B,Run.C,Run.D},Case.Seed,LL_RULE_FLOW,1};
        Clip.Light={Case.Light.slot,Case.Light.born,Case.Light.generation};
        Clip.Event=Case.Tick;Clip.Last=Case.Tick+LL_SHORE_OUTCOME_TICKS-1;
        Clip.First=FMath::Max3(Case.Light.born,Case.Release,Case.Tick-16);
        Start.SetNumUninitialized(ll_size());
        return Clip.First<Case.Tick&&ll_init_rules(Start.GetData(),Case.Seed,LL_RULE_FLOW)&&
               Projector.ResetStudy(Case.Seed,LL_RULE_FLOW);
    }

    bool Step(DriftArchive::FArm& Arm)
    {
        using namespace LumeFlow;
        const auto& Case=Selected();
        auto* Data=Arm.Data.GetData();
        const int T=ll_tick(Data)+1;
        const bool Omit=Arm.Omit&&T>=Clip.Event;
        if(Omit?!ll_flow_masked_step(Data,&Mask,Water.Get(),Shore.Get()):
                !ll_flow_step(Data,Water.Get(),Shore.Get()))return false;
        const auto& Scope=Water->scope;
        if(!Scope.complete||!Shore->scope.complete||Scope.seed!=Case.Seed||Scope.rules!=LL_RULE_FLOW||
           Scope.tick!=T||Scope.epoch!=Clip.Sea.Era||Water->count<0||Water->count>320)return false;
        if(Omit&&!Water->masked)Arm.Omit=false;
        Arm.Route={};
        auto& P=Arm.Path;
        if(P.State!=EState::Moving)return true;
        FFlowSample Read;
        if(!FLumeClock::ReadFlowSample(*Water,*Shore,Case.Light,Read))return false;
        if(Read.bHasDrift)Arm.Route=Read.Path;
        // An interrupted causal comparison need not lose the light itself.
        // Keep its actual position, but withhold any subsequent guest credit.
        if(Read.bAmbiguous||(Read.bObstructed&&Read.Piece!=Case.Piece))P.Interrupted=true;
        ll_view(Data,Picture.Get());
        Arm.Level=Picture->level;
        if(Read.bMeal){
            P.State=EState::Eaten;P.EndTick=T;
            P.Eater=Read.Eater;P.Absorbed=Read.Absorbed;
            P.Guest=!P.Interrupted&&Clip.Mover&&Clip.Mover!=Read.Eater&&P.Absorbed>0;
        }else if(Read.bExpired||T==(Case.Light.born/LL_SHORE_HZ+87)*LL_SHORE_HZ){
            P.State=EState::Expired;P.EndTick=T;
        }else{
            LLShoreLight Key{};
            float X,Y;
            if(!ll_shore_light(Data,Case.Light.slot,&Key,&X,&Y)||!DriftArchive::Same(Key,Case.Light)){
                P.State=EState::Interrupted;P.EndTick=T;
            }else{
                if(P.TrailCount==12){
                    for(int I=1;I<12;I++)P.Trail[I-1]=P.Trail[I];
                    --P.TrailCount;
                }
                P.Trail[P.TrailCount++]=P.Position;
                P.Position=DriftArchive::Food(Projector.Frame,T,X,Y,Arm.Level);
                if(T==Clip.Last){P.State=EState::Uneaten;P.EndTick=T;}
            }
        }
        return true;
    }

    bool ResetArms()
    {
        LLShoreLight Light{};
        float X,Y;
        const auto& Case=Selected();
        if(!ll_shore_light(Start.GetData(),Case.Light.slot,&Light,&X,&Y)||
           !DriftArchive::Same(Light,Case.Light))return false;
        ll_view(Start.GetData(),Picture.Get());
        if(Picture->epoch!=Clip.Sea.Era||Picture->tick!=Clip.First)return false;
        for(auto& Arm:Arms){
            Arm.Data=Start;
            Arm.Level=Picture->level;
            Arm.Path={};Arm.Route={};
            Arm.Path.Light=Clip.Light;
            Arm.Path.State=LumeFlow::EState::Moving;
            Arm.Path.Position=DriftArchive::Food(Projector.Frame,Clip.First,X,Y,Arm.Level);
        }
        Arms[0].Omit=false;Arms[1].Omit=true;
        return true;
    }

    bool Verify(LumeFlow::FPanel& Panel)
    {
        const auto& Case=Selected();
        auto* Data=Start.GetData();
        // Stop at the witnessed release even if the clock can advance
        // farther this frame. A maker stamp alone cannot name a last holder.
        const int Target=Case.Release&&!Clip.Released?Case.Release-1:Clip.First;
        const int Remaining=Target-ll_tick(Data);
        if(Remaining<0)return false;
        ll_step(Data,FMath::Min(Remaining,160));
        if(Remaining>160)return true;
        if(Case.Release&&!Clip.Released){
            if(!ll_flow_step(Data,Water.Get(),Shore.Get())||!Water->scope.complete||
               !Shore->scope.complete||Shore->scope.tick!=Case.Release||Shore->scope.epoch!=Clip.Sea.Era)return false;
            for(int I=0;I<Shore->hauls;I++){
                const auto& H=Shore->haul[I];
                if(H.reed.slot==Case.Piece&&H.reed.born==Case.Born&&H.revision==Case.Revision&&
                   H.release>LL_SHORE_HELD){
                    const LLFrond& R=ll_materials(Data)->pieces[Case.Piece-1];
                    if(R.owner||R.grabTick!=Case.Grab||R.born!=Case.Born||
                       (R.liftX==R.x&&R.liftY==R.y&&R.liftAngle==R.angle))return false;
                    Clip.Mover=H.holder;Clip.Released=Case.Release;
                    ReleasedPose=H.after;
                }
            }
            return Clip.Mover>0;
        }
        if(!ResetArms())return false;
        // Establish a single common starting state. Reconstruct the
        // intervention in both copies before offering camera controls.
        auto& Original=Arms[0];
        auto& Other=Arms[1];
        while(ll_tick(Original.Data.GetData())<Case.Tick-1)if(!Step(Original))return false;
        Other.Data=Original.Data;
        Other.Path=Original.Path;
        if(!Step(Original))return false;
        const auto& Hit=Original.Route;
        if(!DriftArchive::Same(Hit.light,Case.Light)||Hit.reed.slot!=Case.Piece||Hit.reed.born!=Case.Born||
           Hit.grabTick!=Case.Grab||Hit.revision!=Case.Revision||Hit.radius<=0||
           ll_hash(Original.Data.GetData())!=Case.World||ll_tide_hash(Original.Data.GetData())!=Case.Tide)return false;
        if(Case.Release&&(Hit.pose.x!=ReleasedPose.x||Hit.pose.y!=ReleasedPose.y||
           Hit.pose.angle!=ReleasedPose.angle))return false;
        Mask={Water->scope,Hit.light,Hit.reed,Hit.revision,Hit.grabTick};
        if(!Step(Other)||!Water->masked||!DriftArchive::Same(Other.Route.light,Hit.light)||
           Other.Route.x0!=Hit.x0||Other.Route.y0!=Hit.y0||Other.Route.freeX!=Hit.freeX||
           Other.Route.freeY!=Hit.freeY||(Other.Route.x1==Hit.x1&&Other.Route.y1==Hit.y1))return false;
        Clip.Centre={Hit.contactX,Hit.contactY,2.f};
        Clip.Heading=FMath::Atan2(Hit.freeY-Hit.y0,Hit.freeX-Hit.x0)+UE_HALF_PI;
        Clip.Radius=FMath::Max(34.f,Hit.half+14.f);
        Clip.Verified=true;Clip.Matched=true;
        Panel.CanSwitch=UE_ARRAY_COUNT(DriftArchive::Examples)>1;
        return ResetArms()&&Panel.Open(Clip);
    }

    bool Project(LumeFlow::FPanel& Panel)
    {
        const int T=Panel.Tick(),Choice=Panel.FreeView()?1:0;
        if(T==Rendered&&Choice==Showing&&Panel.HasFrame())return true;
        if(T<Clip.First||T>Clip.Last)return false;
        if(T<ll_tick(Arms[0].Data.GetData())&&!ResetArms())return false;
        for(auto& Arm:Arms){
            while(ll_tick(Arm.Data.GetData())<T)if(!Step(Arm))return false;
        }
        Projector.Active=Arms[Choice].Data;
        Projector.At=T;
        Projector.LastTick=INDEX_NONE;
        Projector.Render();
        if(Projector.Frame.Tick!=T||Projector.Frame.Epoch!=Clip.Sea.Era)return false;
        LumeFlow::FFrame View;
        View.Sea=Clip.Sea;View.Tick=T;View.Verified=true;View.FreeView=Panel.FreeView();
        View.Actual=Arms[0].Path;View.Free=Arms[1].Path;
        Arms[Choice].PresentStep(View,Projector.Frame,Selected());
        Rendered=T;Showing=Choice;
        return Panel.Present(View);
    }
};

void ALumeStage::OpenFlow(int32 Example)
{
    if(!ShoreStudy){
        ShoreStudy=MakeShared<FShoreStudySession>();
        ShoreStudy->Lens=Lens->GetComponentTransform();
        ShoreStudy->Fov=Lens->FieldOfView;
        ShoreStudy->Aperture=Lens->PostProcessSettings.DepthOfFieldFstop;
        ShoreStudy->Bias=Lens->PostProcessSettings.AutoExposureBias;
        ShoreStudy->Gain=DisplayGain;
        ShoreStudy->Paused=bFreeze;
        bFreeze=true;DisplayGain=1;Sound();
    }
    Flow=MakeShared<LumeFlow::FPanel>();
    Flow->Reduced=bReducedMotion;
    if(bFlowProof&&FParse::Param(FCommandLine::Get(),TEXT("LumeFlowLarge")))Flow->TextScale=2;
    ShoreStudy->Failed=!ShoreStudy->Prepare(Example);
    Hits.Reset();
}

void ALumeStage::FlowInput(FKey Button)
{
    using LumeFlow::EKey;
    auto Key=[&](FKey K){return Button.IsValid()?Button==K:Observer->WasInputKeyJustPressed(K);};
    if(Key(EKeys::Tab)&&Flow->Enabled(EKey::Tab)){
        OpenFlow((ShoreStudy->Example+1)%UE_ARRAY_COUNT(DriftArchive::Examples));return;
    }
    const struct { FKey KeyCode; EKey Command; } Bindings[]={
        {EKeys::Escape,EKey::Escape},{EKeys::End,EKey::End},
        {EKeys::Left,EKey::Left},{EKeys::Right,EKey::Right},{EKeys::SpaceBar,EKey::Space},
        {EKeys::One,EKey::One},{EKeys::Two,EKey::Two},{EKeys::V,EKey::V},{EKeys::C,EKey::C}
    };
    for(const auto& Binding:Bindings)if(Key(Binding.KeyCode)){
        Flow->Input(Binding.Command);break;
    }
}

void ALumeStage::CloseFlow()
{
    Lens->SetWorldTransform(ShoreStudy->Lens);
    Lens->SetFieldOfView(ShoreStudy->Fov);
    Lens->PostProcessSettings.DepthOfFieldFstop=ShoreStudy->Aperture;
    Lens->PostProcessSettings.AutoExposureBias=ShoreStudy->Bias;
    bFreeze=ShoreStudy->Paused;DisplayGain=ShoreStudy->Gain;
    ShoreStudy.Reset();Flow.Reset();Hits.Reset();
    Sound();
    if(Observer->PlayerCameraManager)Observer->PlayerCameraManager->SetGameCameraCutThisFrame();
    const FVector Eye=Lens->GetComponentLocation();
    Shoal.Draw(Simulation.Frame,Eye,Lens->GetForwardVector(),QualityTier);
    Habitat.Draw(Simulation.Frame,Eye,Lens->GetForwardVector(),Film,bCalm,Shoal.WetPads());
    Works.Draw(Simulation.Frame,Eye,QualityTier,Featured);
}

void ALumeStage::UpdateFlow(float Dt)
{
    if(Flow->Returning()){CloseFlow();return;}
    const auto Fail=[&](){CloseFlow();SaveError=TEXT("Could not verify this drift comparison.");};
    if(ShoreStudy->Failed)return Fail();
    if(!Flow->Active()){
        if(!ShoreStudy->Verify(*Flow))return Fail();
        if(!Flow->Active())return;
    }
    Flow->Advance(Dt);
    const bool Cut=ShoreStudy->Showing!=int(Flow->FreeView());
    if(!ShoreStudy->Project(*Flow))return Fail();
    const auto& Frame=ShoreStudy->Projector.Frame;
    int32 W,H;
    Observer->GetViewportSize(W,H);
    const auto ShotData=Flow->Camera(H>0?double(W)/H:16./9.);
    if(!ShotData.Valid())return Fail();
    const FVector Aim=FVector(ShotData.X,ShotData.Y,ShotData.Z)*10.;
    const double P=ShotData.Altitude,Y=ShotData.Heading;
    FVector Eye=Aim-FVector(FMath::Cos(Y)*FMath::Cos(P),FMath::Sin(Y)*FMath::Cos(P),-FMath::Sin(P))
        *(10.*ShotData.Distance);
    for(int32 I=2;I<=36;I++){
        const double U=I/36.;
        const FVector Point=FMath::Lerp(Aim,Eye,U);
        const double Floor=Frame.Surface(Point.X,Point.Y)+22.;
        if(Point.Z<Floor)Eye.Z+=(Floor-Point.Z)/U;
    }
    Lens->SetWorldLocationAndRotation(Eye,(Aim-Eye).Rotation());
    Lens->SetFieldOfView(float(FMath::RadiansToDegrees(ShotData.Fov)));
    Lens->PostProcessSettings.DepthOfFieldFstop=8.f;
    Lens->PostProcessSettings.AutoExposureBias=-.72f+.61f*(1.f-Frame.Daylight);
    if(Cut&&Observer->PlayerCameraManager)Observer->PlayerCameraManager->SetGameCameraCutThisFrame();
    Shoal.Draw(Frame,Eye,Lens->GetForwardVector(),QualityTier);
    Habitat.Draw(Frame,Eye,Lens->GetForwardVector(),-1.,bCalm,Shoal.WetPads());
    Works.Draw(Frame,Eye,QualityTier,ShoreStudy->Selected().Piece);
}

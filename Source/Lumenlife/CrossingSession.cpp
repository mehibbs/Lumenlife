#include "Landfall.h"
#include "CrossingPanel.h"
#include "CrossingBanks.h"
#include "LumeFooting.h"

namespace FootingArchive
{
using namespace LumeCrossing;

// Identify the subject and the first changed step. Reconstruct both
// trajectories every time, including bank, wear and feeding observations.
struct FCase
{
    uint32 Seed,Rules;
    int Id,Birth,First,Event,Last,Piece,Peer;
    uint32 World,Tide;
};
static constexpr FCase Examples[]={
#include "CrossingSites.inl"
};

static FPoint Native(const FVector& P)
{
    return {float(P.X*.1),float(P.Y*.1),float(P.Z*.1)};
}

static void Materials(const FLumeFrame& Frame,const FCase& Site,const LLFootingTick& Record,
                      const LLFootingActor& Body,LumeCrossing::FFrame& View)
{
    // Feet were sampled before movement. Project only onto the very same
    // stationary geometry at this completed tick, including grip changes.
    int Count=0;
    const auto Add=[&](int Slot)->const FLumeFrond* {
        if(Slot<=0||Slot>Record.pieces||!Frame.Fronds.IsValidIndex(Slot-1))return nullptr;
        const auto& R=Frame.Fronds[Slot-1];
        const auto& B=Record.bearing[Slot-1];
        if(B.reed.slot!=Slot||B.owner||R.Owner||B.reed.born!=R.Born||B.revision!=R.Revision||
           B.grabTick!=R.HeldSince||FMath::Abs(B.pose.angle-R.Angle)>.0001f||
           FVector::Dist2D(R.Position,FVector(B.pose.x*10.,B.pose.y*10.,0))>.02)return nullptr;
        for(int I=0;I<Count;I++)if(View.Pieces[I].Slot==Slot)return &R;
        if(Count>=8)return nullptr;
        auto& P=View.Pieces[Count++];
        P.Slot=Slot;P.Born=R.Born;P.Revision=R.Revision;P.GrabTick=R.HeldSince;P.Wear=R.Wear;
        P.A=Native(FLumeWorks::SpinePoint(Frame,R,0));
        P.B=Native(FLumeWorks::SpinePoint(Frame,R,1));
        P.Verified=P.Stationary=true;
        return &R;
    };
    const auto* A=Add(Site.Piece);
    const auto* B=Add(Site.Peer);
    for(int I=0;I<LL_FOOTING_FEET;I++){
        const auto& F=Body.foot[I];
        if(!F.piece||F.load<=0)continue;
        const auto* R=Add(F.piece);
        if(!R||!Add(F.peer))continue;
        const FVector Axis(FMath::Cos(R->Angle),FMath::Sin(R->Angle),0);
        const FVector At(10.*F.x,10.*F.y,0);
        const float Along=.5f+float(.5*FVector::DotProduct(Axis,At-R->Position)/R->Half);
        auto& C=View.Contacts[I];
        C.Point={F.x,F.y,float(.1*FLumeWorks::SpinePoint(Frame,*R,Along).Z)};
        C.Slot=F.piece;C.Born=R->Born;C.Revision=R->Revision;
        C.Pair=I/2+1;C.Side=I%2;
        C.Verified=C.Point.Z>=0;
    }
    if(!A||!B||A==B)return;
    const auto Linked=[](const FLumeFrond& R,int Id){
        for(int Link:R.Links)if(Link==Id)return true;
        return false;
    };
    View.Disconnected=!Linked(*A,B->Id)||!Linked(*B,A->Id);
    const auto XY=[](FPoint P){return FVector(P.X,P.Y,0);};
    FVector U,V;
    const auto& P=View.Pieces[0];
    const auto& Q=View.Pieces[1];
    FMath::SegmentDistToSegmentSafe(XY(P.A),XY(P.B),XY(Q.A),XY(Q.B),U,V);
    const double D=FVector::Dist(U,V);
    if(D<=(A->Width+B->Width)*.05)return;
    const FVector N=(V-U)/D;
    U+=N*(A->Width*.05);V-=N*(B->Width*.05);
    View.EdgeA={float(U.X),float(U.Y),Frame.Surface(10.*U.X,10.*U.Y)*.1f+.6f};
    View.EdgeB={float(V.X),float(V.Y),Frame.Surface(10.*V.X,10.*V.Y)*.1f+.6f};
    View.Opening=float(FVector::Dist(U,V));View.HasGap=true;
}

struct FArm
{
    TArray<uint8> Data;
    TUniquePtr<LLFootingTick> Step=MakeUnique<LLFootingTick>();
    FPath Path;
    CrossingTrack Track{};
    LLFootingActor Actor{};
    double Cost=0,Shade=0;
    bool CompleteShade=true,Masked=false,HaveStep=false;
};
}

struct FCrossingSession
{
    FLumeClock Projector;
    TUniquePtr<LLPicture> Picture=MakeUnique<LLPicture>();
    TUniquePtr<LLShoreTick> Shore=MakeUnique<LLShoreTick>();
    TArray<uint8> Start;
    FootingArchive::FArm Arms[2];
    CrossingBanks Banks{};
    LLFootingOmit Mask{};
    LumeCrossing::FClip Clip;
    int Example=0,Level=0,Rendered=-1,Showing=-1;
    bool Failed=false;
    const FootingArchive::FCase& Selected() const {return FootingArchive::Examples[Example];}

    bool Prepare(int Index)
    {
        Example=Index;
        const auto& Site=Selected();
        Rendered=Showing=-1;Clip={};
        const FGuid Run=FGuid::NewGuid();
        Clip.Sea={{Run.A,Run.B,Run.C,Run.D},Site.Seed,Site.Rules,1};
        Clip.Traveller={Site.Id,Site.Birth,FMath::Max(0,Site.Birth)};
        Clip.First=Site.First;Clip.Event=Site.Event;Clip.Last=Site.Last;
        Mask={{LL_FOOTING_ABI,Site.Rules,Site.Seed,1,Site.Event,1},Site.Id,Site.Birth};
        Start.SetNumUninitialized(ll_size());
        return Site.First<Site.Event&&Site.Event<=Site.Last&&Site.Last-Site.First<=128&&
            ll_init_rules(Start.GetData(),Site.Seed,Site.Rules)&&Projector.ResetStudy(Site.Seed,Site.Rules);
    }

    const LLActor* Read(void* Data)
    {
        ll_view(Data,Picture.Get());
        if(Picture->epoch!=Clip.Sea.Era||Picture->seed!=Clip.Sea.Seed)return nullptr;
        for(int I=0;I<Picture->count;I++){
            const auto& A=Picture->actors[I];
            if(A.id==Clip.Traveller.Id&&A.birthTick==Clip.Traveller.Birth)return &A;
        }
        return nullptr;
    }

    bool Reset()
    {
        const auto* A=Read(Start.GetData());
        if(!A||Picture->tick!=Clip.First)return false;
        Level=Picture->level;
        if(!crossing_banks(&Banks,Projector.Frame.Height.GetData(),Projector.Frame.Height.Num(),Level,A->x,A->y))
            return false;
        for(auto& Arm:Arms){
            Arm.Data=Start;
            Arm.Actor={};Arm.Track={};Arm.Path={};
            Arm.Path.Traveller=Clip.Traveller;
            Arm.Cost=Arm.Shade=0;Arm.CompleteShade=true;Arm.HaveStep=false;
            if(!Observe(Arm,*A))return false;
        }
        Arms[0].Masked=false;Arms[1].Masked=true;
        return true;
    }

    bool Observe(FootingArchive::FArm& Arm,const LLActor& A)
    {
        using namespace LumeCrossing;
        auto& P=Arm.Path;
        const int T=Picture->tick;
        const float Z=FMath::Max(0.f,(Projector.Frame.Elevation(10.*A.x,10.*A.y)-Picture->level)*.87f);
        P.Position={A.x,A.y,Z+.45f*A.radius};
        P.Radius=A.radius;P.Holding=A.holding;P.Verified=true;
        if(Arm.HaveStep){
            const auto& R=Arm.Actor;
            P.Relief=R.relief;P.Slip=R.contact>0?R.slip:-1.f;
            if(P.TrailCount>=128)return false;
            auto& Mark=P.Trail[P.TrailCount++];
            Mark.Tick=T;Mark.Position={A.x,A.y,Z+.85f};
            Mark.Shaded=R.shadeKnown&&R.shade>0;
            Mark.Supported=R.relief>0&&R.speed>R.baseSpeed;
            Mark.Uncovered=R.shadeKnown&&!Mark.Shaded&&!Mark.Supported;
        }else P.Energy=P.Shade=0;
        if(P.Outcome!=EOutcome::Unknown)return true;
        if(Picture->level!=Level){
            P.Outcome=EOutcome::Interrupted;P.OutcomeTick=T;
            return true;
        }
        const CrossingPoint Point={T,Picture->epoch,A.id,A.birthTick,A.x,A.y,A.radius,A.angle};
        if(!crossing_sample(&Banks,&Arm.Track,&Point)){
            P.Outcome=EOutcome::Interrupted;P.OutcomeTick=T;
            return true;
        }
        const auto& Route=Arm.Track;
        if(Route.outcome==CROSSING_PENDING)return true;
        P.EntryBank=Route.fromBank;P.ExitBank=Route.toBank;
        P.OutcomeTick=Route.exit.tick;
        // Classify landfall separately. A trail of supported steps alone
        // cannot establish an unbroken structure or the identity of a guest.
        P.Outcome=Route.outcome==CROSSING_OTHER_BANK?EOutcome::Crossed:
            Route.outcome==CROSSING_RETURN?EOutcome::TurnedBack:EOutcome::AlongBank;
        return true;
    }

    bool Step(FootingArchive::FArm& Arm)
    {
        using namespace LumeCrossing;
        auto* Data=Arm.Data.GetData();
        const int T=ll_tick(Data)+1;
        const bool Omit=Arm.Masked&&T>=Clip.Event;
        const bool Ok=Omit?ll_footing_masked_step(Data,&Mask,Arm.Step.Get(),Shore.Get())!=0:
                           ll_footing_step(Data,Arm.Step.Get(),Shore.Get())!=0;
        const auto& S=Arm.Step->scope;
        if(!Ok||!S.complete||S.tick!=T||S.rules!=Clip.Sea.Rules||S.epoch!=Clip.Sea.Era||
           S.seed!=Clip.Sea.Seed||!Shore->scope.complete)return false;
        auto& Path=Arm.Path;
        if(Path.Outcome==EOutcome::Dead)return true;
        FFootingSample Sample;
        if(!FLumeClock::ReadFootingSample(*Arm.Step,*Shore,Clip.Traveller.Id,Clip.Traveller.Birth,Sample,
                                        Omit?&Mask:nullptr)||
           Sample.bMasked!=Omit)return false;
        Arm.HaveStep=true;Arm.Actor=Sample.Actor;
        const auto& R=Arm.Actor;
        Arm.Cost+=R.cost;Arm.Shade+=R.shade;
        Arm.CompleteShade&=R.shadeKnown!=0;
        Path.Energy=float(Arm.Cost);
        Path.Shade=Arm.CompleteShade?float(Arm.Shade):-1.f;
        if(R.died){
            Path.Outcome=EOutcome::Dead;Path.OutcomeTick=T;
            return true;
        }
        const auto* A=Read(Data);
        return A&&Picture->tick==T&&Observe(Arm,*A);
    }

    bool Verify(LumeCrossing::FPanel& Panel)
    {
        auto* Data=Start.GetData();
        const int Left=Clip.First-ll_tick(Data);
        if(Left<0)return false;
        ll_step(Data,FMath::Min(Left,160));
        if(Left>160)return true;
        if(!Reset())return false;
        const auto& Site=Selected();
        auto& A=Arms[0];
        auto& B=Arms[1];
        while(ll_tick(A.Data.GetData())<Clip.Event-1)if(!Step(A))return false;
        // The counterfactual begins from the exact pre-movement copy.
        B.Data=A.Data;
        if(!Step(A)||!Step(B))return false;
        if(ll_hash(A.Data.GetData())!=Site.World||ll_tide_hash(A.Data.GetData())!=Site.Tide||
           A.Actor.x0!=B.Actor.x0||A.Actor.y0!=B.Actor.y0||A.Actor.baseSpeed!=B.Actor.baseSpeed||
           A.Actor.energy0!=B.Actor.energy0||B.Actor.relief!=0||!B.Step->masked)return false;
        Clip.Centre=A.Path.Position;
        Clip.Heading=A.Actor.angle+UE_HALF_PI;
        Clip.Radius=FMath::Max(45.f,3.f*A.Actor.radius);
        Clip.Verified=Clip.Matched=true;
        Panel.CanSwitch=UE_ARRAY_COUNT(FootingArchive::Examples)>1;
        return Reset()&&Panel.Open(Clip);
    }

    bool Project(LumeCrossing::FPanel& Panel)
    {
        const int T=Panel.Tick(),Choice=Panel.FreeView()?1:0;
        if(T==Rendered&&Choice==Showing&&Panel.HasFrame())return true;
        if(T<Clip.First||T>Clip.Last)return false;
        if(T<ll_tick(Arms[0].Data.GetData())&&!Reset())return false;
        for(auto& Arm:Arms){
            while(ll_tick(Arm.Data.GetData())<T)if(!Step(Arm))return false;
        }
        const auto& Arm=Arms[Choice];
        Projector.Active=Arm.Data;Projector.At=T;Projector.LastTick=INDEX_NONE;
        Projector.Render();
        const auto& Frame=Projector.Frame;
        if(Frame.Tick!=T||Frame.Epoch!=Clip.Sea.Era||Frame.Rules!=Clip.Sea.Rules)return false;
        Projector.Frame.Focus=Clip.Traveller.Id;
        LumeCrossing::FFrame View;
        View.Sea=Clip.Sea;View.Tick=T;View.Verified=true;View.FreeView=Panel.FreeView();
        View.Actual=Arms[0].Path;View.Free=Arms[1].Path;
        if(Arm.HaveStep&&Arm.Path.Alive())
            FootingArchive::Materials(Frame,Selected(),*Arm.Step,Arm.Actor,View);
        Showing=Choice;Rendered=T;
        return Panel.Present(View);
    }
};

void ALumeStage::OpenCrossing(int32 Example)
{
    if(!CrossingStudy){
        CrossingStudy=MakeShared<FCrossingSession>();
        EnterStudy();
    }
    Passage=MakeShared<LumeCrossing::FPanel>();
    Passage->Reduced=bReducedMotion;
    if(bCrossingProof&&FParse::Param(FCommandLine::Get(),TEXT("LumeFootingLarge")))Passage->TextScale=2;
    CrossingStudy->Failed=!CrossingStudy->Prepare(Example);
    Hits.Reset();
}

void ALumeStage::CrossingInput(FKey Button)
{
    using LumeCrossing::EKey;
    auto Key=[&](FKey K){return Button.IsValid()?Button==K:Observer->WasInputKeyJustPressed(K);};
    if(Key(EKeys::Tab)&&Passage->Enabled(EKey::Tab)){
        OpenCrossing((CrossingStudy->Example+1)%UE_ARRAY_COUNT(FootingArchive::Examples));return;
    }
    const struct { FKey KeyCode; EKey Command; } Bindings[]={
        {EKeys::Escape,EKey::Escape},{EKeys::End,EKey::End},
        {EKeys::Left,EKey::Left},{EKeys::Right,EKey::Right},{EKeys::SpaceBar,EKey::Space},
        {EKeys::One,EKey::One},{EKeys::Two,EKey::Two},{EKeys::V,EKey::V},{EKeys::C,EKey::C}
    };
    for(const auto& Binding:Bindings)if(Key(Binding.KeyCode)){
        Passage->Input(Binding.Command);break;
    }
}

void ALumeStage::CloseCrossing()
{
    CrossingStudy.Reset();Passage.Reset();LeaveStudy();
}

void ALumeStage::UpdateCrossing(float Dt)
{
    if(Passage->Returning()){CloseCrossing();return;}
    const auto Fail=[&](){CloseCrossing();SaveError=TEXT("Could not verify this traveller’s route.");};
    if(CrossingStudy->Failed)return Fail();
    if(!Passage->Active()){
        if(!CrossingStudy->Verify(*Passage))return Fail();
        if(!Passage->Active())return;
    }
    Passage->Advance(Dt);
    const bool Cut=CrossingStudy->Showing!=int(Passage->FreeView());
    if(!CrossingStudy->Project(*Passage))return Fail();
    int32 W,H;
    Observer->GetViewportSize(W,H);
    const auto ShotData=Passage->Camera(H>0?double(W)/H:16./9.);
    if(!ShotData.Valid())return Fail();
    DrawStudy(CrossingStudy->Projector.Frame,ShotData,CrossingStudy->Selected().Piece,Cut);
}

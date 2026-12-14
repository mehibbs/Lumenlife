#include "Landfall.h"
#include "WithinReachPanel.h"
#include "Camera/CameraComponent.h"
#include "Camera/PlayerCameraManager.h"
#include "LumeShore.h"

namespace ReedArchive
{
using namespace LumeReach;

struct FCase
{
    uint32 Seed;
    int32 Tick,Holder,Piece;
    LLShoreLight Light;
    uint32 World,Tide;
    bool Miss;
};

// Identities and reference hashes only. Recreate all poses, meals and
// comparison outcomes from the seed before offering the recording.
static constexpr FCase Examples[]={
    {71028,23838,302,51,{172,23526,18},3203702752u,522732108u,false},
    {71002,13315,122,63,{281,12353,8},2976901230u,1975200785u,true},
    {709,10869,107,27,{270,10568,4},631505320u,1346826539u,false},
};

// One animal, three opportunities. The first entry has no reed in reach.
// For a continuous hold the anchor is the first movement of that light.
static constexpr FCase Study[]={
    {709,9405,104,0,{169,8986,6},909101686u,3255064248u,false},
    {709,9621,104,139,{304,9350,4},89274771u,1696693231u,false},
    {709,10064,104,136,{199,8834,5},3729036376u,3234209776u,false}
};
static constexpr int StudyIndex=UE_ARRAY_COUNT(Examples);
static constexpr FCase ChangedRecipient={71002,6243,61,93,{159,4877,4},2617020404u,3758752604u,false};

static bool Same(LLShoreLight A,LLShoreLight B)
{
    return A.slot==B.slot&&A.born==B.born&&A.generation==B.generation;
}

static const LLActor* Actor(const LLPicture& P,int Id)
{
    for(int I=0;I<P.count;I++)if(P.actors[I].id==Id)return P.actors+I;
    return nullptr;
}

static FLife Life(const LLActor& A)
{
    // This reader accepts the first founding era only. Its founders enter
    // at zero, including any whose recorded birth precedes the first frame.
    return {A.id,A.birthTick,FMath::Max(0,A.birthTick)};
}

static FPose Pose(const LLShorePose& P,const LLShoreHaul& H,FPoint Light)
{
    float S,C;
    FMath::SinCos(&S,&C,P.angle);
    return {{P.x+C*H.grabOffset,P.y+S*H.grabOffset},
            {P.x-C*H.half,P.y-S*H.half},{P.x+C*H.half,P.y+S*H.half},Light};
}

static float LightHeight(const FLumeFrame& Frame,FPoint Light)
{
    const float X=10*Light.X,Y=10*Light.Y;
    const float Pulse=FMath::Sin(Frame.Time*1.7f+float(X*.00213+Y*.00173));
    return (Frame.Surface(X,Y)+19.f+4.7f*Pulse)*.1f;
}

static FHeights Heights(const FLumeFrame& Frame,const FLumeFrond& Reed,FPoint Light)
{
    const float Along=.5f+.5f*Reed.GrabOffset/Reed.Half;
    return {float(FLumeWorks::SpinePoint(Frame,Reed,Along).Z*.1),
            float(FLumeWorks::SpinePoint(Frame,Reed,0).Z*.1),
            float(FLumeWorks::SpinePoint(Frame,Reed,1).Z*.1),
            LightHeight(Frame,Light)};
}

static bool InReach(const LLShoreMouth& M,FPoint P)
{
    const float X=M.x-P.X,Y=M.y-P.Y;
    return X*X+Y*Y<M.radius*M.radius;
}
}

// Never seek or swap the player's clock. The projector is a disposable
// renderer for snapshots, with no controls, saves, discovery or sound.
struct FReedSession
{
    ReedArchive::FCase Case{};
    FLumeClock Projector;
    TArray<uint8> Scan,Start;
    TUniquePtr<LLShoreTick> Tick=MakeUnique<LLShoreTick>();
    TUniquePtr<LLPicture> Picture=MakeUnique<LLPicture>();
    LumeReach::FPass Pass;
    FLightIndex History;
    int32 Selected=INDEX_NONE,Count=0;
    FTransform Lens;
    float Fov=0,Aperture=0,Bias=0,Gain=1;
    bool Paused=false,Cancel=false;
    int32 Example=0,Until=0,Focus=0,LastFrame=-1;
    uint32 Rules=LL_RULE_WORKING_SHORE_V1;

    bool Prepare(const FLumeClock& Game,bool Archive,int Index,int Row)
    {
        Example=Index;
        Selected=Row;Count=0;
        if(Archive){
            if(Index==ReedArchive::StudyIndex){
                Count=UE_ARRAY_COUNT(ReedArchive::Study);
                if(Selected==INDEX_NONE)Selected=0;
                if(Selected<0||Selected>=Count)return false;
                Case=ReedArchive::Study[Selected];
            }else if(Index==ReedArchive::StudyIndex+1)Case=ReedArchive::ChangedRecipient;
            else Case=ReedArchive::Examples[Index];
            Until=Case.Tick-1;
            Scan.SetNumUninitialized(ll_size());
            return ll_init_rules(Scan.GetData(),Case.Seed,LL_RULE_WORKING_SHORE_V1)!=0;
        }
        Rules=Game.Frame.Rules;
        Focus=Game.Frame.Focus;
        Until=Game.Frame.Tick;
        Case.Seed=Game.Frame.Seed;
        return Until>Game.Oldest();
    }

    bool Find(const FLumeClock& Game,LumeReach::FPanel& Panel)
    {
        if(Panel.Archived){
            const int End=FMath::Min(Until,ll_tick(Scan.GetData())+160);
            ll_step(Scan.GetData(),End-ll_tick(Scan.GetData()));
            if(End<Until)return true;
        }else{
            if(!Game.ReadLightEncounters(Focus,History))return false;
            if(!History.bReady)return true;
            Count=History.Rows.Num();
            if(Selected==INDEX_NONE)Selected=Count-1;
            if(!History.Rows.IsValidIndex(Selected))return false;
            const auto& Row=History.Rows[Selected];
            Case={Game.Frame.Seed,Row.First,Focus,Row.Piece,Row.Light,0,0,false};
            if(Row.Holder!=Focus||!Game.CopyShoreAt(Case.Tick-1,Scan))return false;
            if(Count==1&&Row.Pushes==1&&!Row.bAmbiguous)Count=0;
        }
        Start=Scan;
        return Verify(Panel);
    }

    LumeReach::EPossession Possession(const LLActor& A)
    {
        using LumeReach::EPossession;
        if(A.holding)return A.holding==Case.Piece?EPossession::Held:EPossession::Other;
        if(Case.Piece)return Picture->materials.pieces[Case.Piece-1].owner?
            EPossession::Other:EPossession::Loose;
        // Only used by the rule 100 empty-hand example. Check the distance
        // to the closest point of each free shaft, not its centre.
        LLShoreGrip Hand{};
        if(Rules!=LL_RULE_WORKING_SHORE_V1||!ll_shore_grip(Scan.GetData(),A.id,&Hand))
            return EPossession::Unknown;
        for(int I=0;I<Picture->materials.count;I++){
            const auto& R=Picture->materials.pieces[I];
            if(R.owner)continue;
            float S,C;
            FMath::SinCos(&S,&C,R.angle);
            const float X=Hand.handX-R.x,Y=Hand.handY-R.y;
            const float U=FMath::Clamp(X*C+Y*S,-R.half,R.half);
            if(FMath::Square(X-U*C)+FMath::Square(Y-U*S)<FMath::Square(6.f+9.f*A.reach))
                return EPossession::Loose;
        }
        return EPossession::Unavailable;
    }

    bool Verify(LumeReach::FPanel& Panel)
    {
        using namespace LumeReach;
        LLShoreLight Original{};
        FPoint Old,New;
        if(!ll_shore_light(Scan.GetData(),Case.Light.slot,&Original,&Old.X,&Old.Y)||
           !ReedArchive::Same(Case.Light,Original))return false;
        if(!Projector.ResetRules(Case.Seed,Rules))return false;
        FAttempt Attempt;
        if(Count){
            ll_view(Scan.GetData(),Picture.Get());
            const auto* A=ReedArchive::Actor(*Picture,Case.Holder);
            if(!A||Case.Piece>Picture->materials.count)return false;
            Attempt.Index=Selected;Attempt.Count=Count;Attempt.First=Case.Tick;
            Attempt.Start=Possession(*A);
            if(!Case.Piece&&Attempt.Start!=EPossession::Unavailable)return false;
            Attempt.StartLight=Old;Attempt.HasStartLight=true;
            Attempt.Gap=FMath::Sqrt(FMath::Square(A->x-Old.X)+FMath::Square(A->y-Old.Y))-(A->radius+7.f);
            Attempt.HasGap=true;
            const float Z=Projector.Frame.Elevation(Old.X*10.,Old.Y*10.)-Picture->level;
            Attempt.Medium=Z< -24.f?EMedium::Deep:Z<=8.f?EMedium::Shallows:Z<=32.f?EMedium::Coast:EMedium::Upland;
        }
        if(!ll_shore_step(Scan.GetData(),Tick.Get())||!Tick->scope.complete||
           Tick->scope.rules!=Rules||Tick->scope.epoch!=1||Tick->scope.tick!=Case.Tick||Tick->scope.seed!=Case.Seed)return false;
        if(Panel.Archived&&(ll_hash(Scan.GetData())!=Case.World||ll_tide_hash(Scan.GetData())!=Case.Tide))return false;
        const LLShoreHaul* Haul=nullptr;
        for(int I=0;I<Tick->hauls;I++)if(Tick->haul[I].reed.slot==Case.Piece)Haul=&Tick->haul[I];
        if(Case.Piece&&(!Haul||Haul->release!=LL_SHORE_HELD||Haul->holder!=Case.Holder))return false;
        LLShoreEffect Effect{};
        for(int I=0;I<Tick->effects;I++)if(ReedArchive::Same(Tick->effect[I].light,Case.Light))Effect=Tick->effect[I];
        if(Case.Miss||!Case.Piece){
            if(Effect.holder||Tick->unresolved)return false;
        }else{
            if(Effect.reed.slot!=Case.Piece||Effect.holder!=Case.Holder||Effect.contenders!=1||
               Effect.fromX!=Old.X||Effect.fromY!=Old.Y)return false;
            Panel.Contact={Effect.contactX,Effect.contactY};Panel.HasContact=true;
        }
        LLShoreLight Current{};
        if(!ll_shore_light(Scan.GetData(),Case.Light.slot,&Current,&New.X,&New.Y)||
           !ReedArchive::Same(Case.Light,Current))return false;
        ll_view(Scan.GetData(),Picture.Get());
        const auto* Body=ReedArchive::Actor(*Picture,Case.Holder);
        if(!Body||Body->holding!=Case.Piece)return false;
        const LLFrond Empty{};
        const LLFrond& Reed=Case.Piece?Picture->materials.pieces[Case.Piece-1]:Empty;
        Panel.Parent=Body->parent;Panel.Generation=Body->gen;
        const FGuid Run=FGuid::NewGuid();
        const FSea Sea={{Run.A,Run.B,Run.C,Run.D},Case.Seed,Rules,1};
        const FSubject Subject={Sea,ReedArchive::Life(*Body),Case.Piece,Reed.born,Reed.revision,
            Reed.grabTick,Haul?Haul->pair:0,Current.slot,Current.born,Current.generation};
        if(Haul){
            LLShoreGrip Grip{};
            if(!ll_shore_grip(Scan.GetData(),Case.Holder,&Grip)||Grip.activePair!=Haul->pair||
               Grip.reed.slot!=Case.Piece||Grip.reed.born!=Reed.born)return false;
            Pass.Before={Subject,Case.Tick,ReedArchive::Pose(Haul->before,*Haul,Old),true};
            Pass.After={Subject,Case.Tick,ReedArchive::Pose(Haul->after,*Haul,New),true};
            Pass.After.Pose.Grip={Grip.loadedX,Grip.loadedY};
            Pass.Kind=Case.Miss?EPass::NearMiss:EPass::Displaced;
        }
        const int Last=Panel.Archived?Case.Tick+FollowTicks:FMath::Min(Case.Tick+FollowTicks,Until);
        FFollow Follow;
        Follow.Subject=Subject;Follow.PassTick=Case.Tick;Follow.Through=Last;
        if(Count){
            Attempt.Subject=Subject;
            if(!Panel.Archived){
                const auto& Row=History.Rows[Selected];
                if(Row.Born!=Subject.Born||Row.HeldSince!=Subject.HeldSince||Row.Pair!=Subject.Pair||
                   Row.Revision!=Subject.Revision)return false;
                Follow.Interrupted=Row.Interrupted;
            }
            Record(Attempt,Follow,Case.Tick);
        }else if(!Case.Miss&&!Compare(Effect,Panel,Follow))return false;
        if(!Observe(Follow,Attempt))return false;
        Scan.Reset();
        Panel.CanSwitch=Panel.Archived&&UE_ARRAY_COUNT(ReedArchive::Examples)>1;
        if(Count)return Panel.OpenAttempt({Sea,Case.Tick-1,Last,true},Attempt,Haul?&Pass:nullptr,&Follow);
        return Panel.View.Open(Panel.Archived?EEntry::Home:EEntry::FieldNotes,
                               {Sea,Case.Tick-1,Last,true},&Pass,&Follow,true);
    }

    bool Compare(const LLShoreEffect& Effect,LumeReach::FPanel& Panel,LumeReach::FFollow& Follow)
    {
        TArray<uint8> Other=Scan;
        if(!ll_shore_undo(Other.GetData(),&Effect,Case.Tick))return false;
        for(int T=Case.Tick+1;T<=Follow.Through;T++){
            if(!ll_shore_step(Other.GetData(),Tick.Get())||!Tick->scope.complete||Tick->scope.epoch!=1)return false;
            if(T==Case.Tick+1&&T<(Case.Light.born/16+87)*16){
                for(int I=0;I<Tick->mouths;I++){
                    const auto& Mouth=Tick->mouth[I];
                    if(Mouth.id!=Case.Holder)continue;
                    Follow.FixedMatch=true;
                    Follow.WithMove=ReedArchive::InReach(Mouth,Pass.After.Pose.Light);
                    Follow.WithoutMove=ReedArchive::InReach(Mouth,Pass.Before.Pose.Light);
                }
            }
            for(int I=0;I<Tick->meals;I++)if(ReedArchive::Same(Tick->meal[I].light,Case.Light)){
                Panel.OffEater=Tick->meal[I].eater;Panel.OffMealTick=T;return true;
            }
            for(int I=0;I<Tick->effects;I++)if(ReedArchive::Same(Tick->effect[I].light,Case.Light))return true;
        }
        LLShoreLight Survived{};
        float X=0,Y=0;
        if(Follow.Through==Case.Tick+LumeReach::FollowTicks&&
           ll_shore_light(Other.GetData(),Case.Light.slot,&Survived,&X,&Y)&&ReedArchive::Same(Survived,Case.Light))
            Panel.OffUneatenThrough=Follow.Through;
        return true;
    }

    void Record(LumeReach::FAttempt& A,LumeReach::FFollow& Follow,int T)
    {
        auto& Step=A.Steps[T-Case.Tick];
        if(const auto* Body=ReedArchive::Actor(*Picture,Case.Holder))Step.Possession=Possession(*Body);
        for(int I=0;I<Tick->efforts;I++){
            const auto& Cost=Tick->effort[I];
            if(Cost.id!=Case.Holder)continue;
            Step.Grip=Cost.grip;Step.Carry=Cost.carry;Step.HasEffort=true;
            break;
        }
        Step.HasMotion=!Tick->unresolved;
        for(int I=0;I<Tick->effects;I++){
            const auto& E=Tick->effect[I];
            if(!ReedArchive::Same(E.light,Case.Light))continue;
            if(!Case.Piece||E.holder!=Case.Holder||E.reed.slot!=Case.Piece||E.reed.born!=A.Subject.Born||
               E.pair!=A.Subject.Pair||E.revision!=A.Subject.Revision||E.contenders!=1||
               Picture->materials.pieces[Case.Piece-1].grabTick!=A.Subject.HeldSince){
                if(!Follow.Interrupted||T<Follow.Interrupted)Follow.Interrupted=T;
                Step.HasMotion=false;
            }else Step.Moved=FMath::Sqrt(FMath::Square(E.toX-E.fromX)+FMath::Square(E.toY-E.fromY));
        }
    }

    bool Observe(LumeReach::FFollow& Follow,LumeReach::FAttempt& Attempt)
    {
        using namespace LumeReach;
        for(int T=Case.Tick+1;T<=Follow.Through;T++){
            if(!ll_shore_step(Scan.GetData(),Tick.Get())||!Tick->scope.complete||Tick->scope.epoch!=1)return false;
            for(int I=0;I<Tick->meals;I++){
                const auto& Meal=Tick->meal[I];
                if(!ReedArchive::Same(Meal.light,Case.Light))continue;
                const auto* Eater=ReedArchive::Actor(*Picture,Meal.eater);
                if(!Eater)return false;
                Follow.EndTick=T;Follow.End=EEnd::Eaten;
                Follow.Eater=ReedArchive::Life(*Eater);Follow.Absorbed=Meal.absorbed;
            }
            ll_view(Scan.GetData(),Picture.Get());
            if(!Follow.Death&&!ReedArchive::Actor(*Picture,Case.Holder))Follow.Death=T;
            if(Count)Record(Attempt,Follow,T);
            if(Follow.EndTick||(Follow.Interrupted&&Follow.Interrupted<=T))continue;
            if(!Count)for(int I=0;I<Tick->effects;I++)if(ReedArchive::Same(Tick->effect[I].light,Case.Light))
                Follow.Interrupted=T;
            if(T==(Case.Light.born/16+87)*16){Follow.End=EEnd::Expired;Follow.EndTick=T;}
            if(!Follow.EndTick&&T==Case.Tick+FollowTicks){Follow.End=EEnd::Uneaten;Follow.EndTick=T;}
        }
        return true;
    }

    void Project(LumeReach::FPanel& Panel)
    {
        const int T=Panel.View.Tick();
        if(LastFrame==T)return;
        if(LastFrame<0||T<LastFrame)Projector.Active=Start;
        auto* Data=Projector.Active.GetData();
        ll_step(Data,T-ll_tick(Data));
        Projector.At=T;
        Projector.Render();
        LastFrame=T;
        FLumeFrame& Frame=Projector.Frame;
        Frame.Focus=Case.Holder;
        auto& Scene=Panel.Scene;
        Scene={};
        const FLumeBody* Body=Frame.Get(Case.Holder);
        if(!Body)return;
        LLShoreLight Key{};
        LumeReach::FPoint Light;
        if(!ll_shore_light(Data,Case.Light.slot,&Key,&Light.X,&Light.Y)||!ReedArchive::Same(Key,Case.Light))return;
        Scene.Centre={float(Body->Position.X*.1),float(Body->Position.Y*.1)};
        Scene.CentreZ=float(Body->Position.Z*.1)+Body->Radius*.045f;
        Scene.Radius=Body->Radius*.13f;
        Scene.Pairs=Body->Pairs;Scene.Facing=Body->Angle;Scene.LightRadius=2.f;
        if(!Case.Piece){
            if(Body->Birth!=Panel.Attempt.Subject.Holder.Birth)return;
            Scene.LeadIn=true;
            Scene.Current.Subject=Panel.Attempt.Subject;
            Scene.Current.Tick=T;Scene.Current.Pose.Light=Light;
            Scene.Z.Light=ReedArchive::LightHeight(Frame,Light);
            return;
        }
        if(!Frame.Fronds.IsValidIndex(Case.Piece-1))return;
        const FLumeFrond& Reed=Frame.Fronds[Case.Piece-1];
        const auto& Subject=Pass.After.Subject;
        if(!Body->bHasShoreGrip||Body->Birth!=Subject.Holder.Birth||Reed.Born!=Subject.Born||
           Reed.Revision!=Subject.Revision)return;
        Scene.LeadIn=(T<Case.Tick||Count)&&!Body->ShoreGrip.activePair&&!Reed.Owner;
        if(!Scene.LeadIn&&(Body->ShoreGrip.activePair!=Subject.Pair||Reed.Owner!=Case.Holder||
           Reed.HeldSince!=Subject.HeldSince))return;
        Scene.Current=Pass.After;Scene.Current.Tick=T;
        if(Scene.LeadIn){
            Scene.Current.HeldAndVerified=false;
            Scene.Current.Subject.Pair=Scene.Current.Subject.HeldSince=0;
        }
        if(T!=Case.Tick){
            const auto& P=Reed.Position;
            const LLShorePose Now={float(P.X*.1),float(P.Y*.1),Reed.Angle};
            LLShoreHaul Shape{};
            Shape.half=Reed.Half*.1f;Shape.grabOffset=Reed.GrabOffset*.1f;
            Scene.Current.Pose=ReedArchive::Pose(Now,Shape,Light);
        }
        if(!Scene.LeadIn&&T!=Case.Tick)
            Scene.Current.Pose.Grip={Body->ShoreGrip.loadedX,Body->ShoreGrip.loadedY};
        Scene.HalfWidth=Reed.Width*.05f;
        Scene.Z=ReedArchive::Heights(Frame,Reed,Light);
        if(T==Case.Tick){
            FLumeFrond Old=Reed;
            const auto& P=Pass.Before.Pose;
            Old.Position.X=5.*(P.A.X+P.B.X);Old.Position.Y=5.*(P.A.Y+P.B.Y);
            Old.Position.Z=Frame.Surface(Old.Position.X,Old.Position.Y);
            Old.Angle=FMath::Atan2(P.B.Y-P.A.Y,P.B.X-P.A.X);
            Panel.BeforeZ=ReedArchive::Heights(Frame,Old,P.Light);
        }
    }
};

void ALumeStage::OpenReed(bool Archived,int32 Example,int32 Attempt)
{
    if(!ReedSession){
        ReedSession=MakeShared<FReedSession>();
        ReedSession->Lens=Lens->GetComponentTransform();
        ReedSession->Fov=Lens->FieldOfView;
        ReedSession->Aperture=Lens->PostProcessSettings.DepthOfFieldFstop;
        ReedSession->Bias=Lens->PostProcessSettings.AutoExposureBias;
        ReedSession->Gain=DisplayGain;
        ReedSession->Paused=bFreeze;
        bFreeze=true;DisplayGain=1;Sound();
    }
    Reach=MakeShared<LumeReach::FPanel>();
    Reach->Archived=Archived;
    if(bReedProof&&FParse::Param(FCommandLine::Get(),TEXT("LumeReachLarge")))Reach->TextScale=2;
    ReedSession->LastFrame=-1;
    ReedSession->Pass={};
    if(!ReedSession->Prepare(Simulation,Archived,Example,Attempt))ReedSession->Cancel=true;
    Hits.Reset();
}

void ALumeStage::ReedInput(FKey Button)
{
    using LumeReach::EKey;
    auto Key=[&](FKey K){return Button.IsValid()?K==Button:Observer->WasInputKeyJustPressed(K);};
    if(!Reach->View.Active()){
        if(Key(EKeys::Escape)||Key(EKeys::End))ReedSession->Cancel=true;
        return;
    }
    if(Key(EKeys::Tab)&&Reach->Enabled(EKey::Tab)){
        OpenReed(true,(ReedSession->Example+1)%(ReedArchive::StudyIndex+2));
        return;
    }
    const int Step=Key(EKeys::PageUp)?-1:Key(EKeys::PageDown)?1:0;
    if(Step&&Reach->Enabled(Step<0?EKey::PageUp:EKey::PageDown)){
        OpenReed(Reach->Archived,ReedSession->Example,Reach->Attempt.Index+Step);
        return;
    }
    const struct { FKey KeyCode; EKey Command; } Bindings[]={
        {EKeys::Escape,EKey::Escape},{EKeys::End,EKey::End},{EKeys::Left,EKey::Left},
        {EKeys::Right,EKey::Right},{EKeys::SpaceBar,EKey::Space},{EKeys::One,EKey::One},
        {EKeys::Two,EKey::Two},{EKeys::B,EKey::B},{EKeys::V,EKey::V},
        {EKeys::F5,EKey::F5},{EKeys::F7,EKey::F7},{EKeys::H,EKey::Evidence}
    };
    for(const auto& Binding:Bindings)if(Key(Binding.KeyCode)){
        Reach->View.Input(Binding.Command);break;
    }
}

void ALumeStage::CloseReed()
{
    Lens->SetWorldTransform(ReedSession->Lens);
    Lens->SetFieldOfView(ReedSession->Fov);
    Lens->PostProcessSettings.DepthOfFieldFstop=ReedSession->Aperture;
    Lens->PostProcessSettings.AutoExposureBias=ReedSession->Bias;
    bFreeze=ReedSession->Paused;DisplayGain=ReedSession->Gain;
    Reach.Reset();ReedSession.Reset();Hits.Reset();
    Sound();
    if(Observer->PlayerCameraManager)Observer->PlayerCameraManager->SetGameCameraCutThisFrame();
    const FVector Eye=Lens->GetComponentLocation();
    Shoal.Draw(Simulation.Frame,Eye,Lens->GetForwardVector(),QualityTier);
    Habitat.Draw(Simulation.Frame,Eye,Lens->GetForwardVector(),Film,bCalm,Shoal.WetPads());
    Works.Draw(Simulation.Frame,Eye,QualityTier,Featured);
}

void ALumeStage::UpdateReed(float Dt)
{
    if(ReedSession->Cancel){CloseReed();return;}
    if(!Reach->View.Active()){
        if(!ReedSession->Find(Simulation,*Reach)){
            const bool Archived=Reach->Archived;
            CloseReed();
            if(Archived)SaveError=TEXT("This encounter could not be verified.");
            else Note(TEXT("No verified reed sweep for this Lume in the available history."));
            return;
        }
        if(!Reach->View.Active())return;
    }
    Reach->View.Advance(Dt);
    if(Reach->View.Current()==LumeReach::EPage::Returning){CloseReed();return;}
    const bool Cut=ReedSession->LastFrame<0;
    ReedSession->Project(*Reach);
    const FLumeFrame& Frame=ReedSession->Projector.Frame;
    int32 W=0,H=0;
    Observer->GetViewportSize(W,H);
    const double Aspect=H>0?double(W)/H:16./9.;
    const auto ShotData=Reach->Camera(Aspect);
    FVector Aim;
    double PitchAngle,YawAngle,Distance;
    if(ShotData.Valid()){
        Aim=FVector(ShotData.X,ShotData.Y,ShotData.Z)*10.;
        PitchAngle=ShotData.Altitude;YawAngle=ShotData.Heading;
        Distance=ShotData.Distance*10.;
    }else{
        // A pickup can happen during this very tick. The preceding frame
        // shows a loose reed and no grip, never the next frame's holder.
        if(Frame.Fronds.IsValidIndex(ReedSession->Case.Piece-1)){
            const auto& Reed=Frame.Fronds[ReedSession->Case.Piece-1];
            Aim=Reed.Position+FVector(0,0,32);
            YawAngle=Reed.Angle+1.57079633;
        }else if(const auto* Body=Frame.Get(ReedSession->Case.Holder)){
            Aim=Body->Position+FVector(0,0,32);
            YawAngle=Body->Angle+1.57079633;
        }else{CloseReed();return;}
        PitchAngle=Reach->View.Overhead()?1.4:.68;
        Distance=FMath::Max(1360.,760.*Aspect);
    }
    FVector Eye=Aim-FVector(FMath::Cos(YawAngle)*FMath::Cos(PitchAngle),
        FMath::Sin(YawAngle)*FMath::Cos(PitchAngle),-FMath::Sin(PitchAngle))*Distance;
    for(int32 I=2;I<=36;I++){
        const double U=I/36.;
        const FVector P=FMath::Lerp(Aim,Eye,U);
        const double Floor=Frame.Surface(P.X,P.Y)+22.;
        if(P.Z<Floor)Eye.Z+=(Floor-P.Z)/U;
    }
    Lens->SetWorldLocationAndRotation(Eye,(Aim-Eye).Rotation());
    Lens->SetFieldOfView(float(FMath::RadiansToDegrees(ShotData.Valid()?ShotData.Fov:.91)));
    Lens->PostProcessSettings.DepthOfFieldFstop=8.f;
    Lens->PostProcessSettings.AutoExposureBias=-.72f+.61f*(1.f-Frame.Daylight);
    if(Cut&&Observer->PlayerCameraManager)Observer->PlayerCameraManager->SetGameCameraCutThisFrame();
    Shoal.Draw(Frame,Eye,Lens->GetForwardVector(),QualityTier);
    Habitat.Draw(Frame,Eye,Lens->GetForwardVector(),-1.,bCalm,Shoal.WetPads());
    Works.Draw(Frame,Eye,QualityTier,ReedSession->Case.Piece);
}

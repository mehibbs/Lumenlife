#include "Landfall.h"
#include "LumeNames.h"
#include "Components/AudioComponent.h"
#include "Misc/Paths.h"
#include "UnrealClient.h"

void ALumeStage::FollowCarrier()
{
    const FLumeFrame& F=Simulation.Frame;
    const FLumeBody* Pick=nullptr;
    for(const FLumeBody& B:F.Bodies){
        if(!B.Holding||!F.Fronds.IsValidIndex(B.Holding-1))continue;
        if(!Pick||F.Fronds[B.Holding-1].HeldSince>F.Fronds[Pick->Holding-1].HeldSince)Pick=&B;
    }
    if(!Pick){Note(TEXT("No one is carrying a frond at this moment"));return;}
    Choose(Pick->Id);Shot=0;Pitch=30.;Zoom=8.4;bAutoCamera=false;
    Note(Subject()+FString::Printf(TEXT("    /    Carrying frond %d"),Pick->Holding));
}

void ALumeStage::StartWeave(bool bReplay)
{
    const auto& Site=Simulation.Site;
    if(!Site.Tick||Simulation.Frame.Tick<Site.Tick){
        Note(TEXT("A shared shelter has yet to appear in this world"));return;
    }
    BeforeWeave=Simulation.Frame.Focus;ReturnTime=Simulation.Cursor();
    BeforeRate=Rate;bBeforePause=bFreeze;bBeforeWorks=bWorks;bReplayWeave=bReplay;
    bHelp=bWorks=bJournal=bPanel=bFamily=false;
    bAutoCamera=bCoastCamera=bOpeningControls=bFreeze=false;
    Hints=FlashTime=DiscoveryLeft=0.;WeaveShot=-1;
    Featured=Site.Piece;
    if(Prelude->IsPlaying())Prelude->FadeOut(.4f,0.f);
    WeaveHand=WeaveGen=VisitGen=0;MovingStem=Site.Piece;bSecondGeneration=false;
    // The frond that eventually cast shade might have been stationary when
    // the joint formed. Read the mover from that exact contact, then verify
    // their grip one tick earlier before putting a name on screen.
    if(Site.HasLink){
        Simulation.ShowReel(Site.Link);
        const LLMaterials& M=Simulation.Sample().materials;
        const LLFrond& P=M.pieces[Site.Piece-1];
        if(P.placed!=Site.Link){
            for(int32 Id:P.links)if(Id>0&&M.pieces[Id-1].placed==Site.Link){MovingStem=Id;break;}
        }
        const LLFrond& Placed=M.pieces[MovingStem-1];
        const int32 Worker=Placed.placed==Site.Link?Placed.maker:0;
        Simulation.ShowReel(Site.Link-1.);
        if(const auto* Hand=Simulation.Frame.Get(Worker);Hand&&Hand->Holding==MovingStem){
            WeaveHand=Worker;WeaveGen=Hand->Generation;
        }
    }
    Simulation.ShowReel(Site.Use);
    if(const auto* Guest=Simulation.Frame.Get(Site.Guest)){
        VisitGen=Guest->Generation;
        bSecondGeneration=WeaveHand&&Guest->Parent==WeaveHand;
    }
    SampleWeave(0.);
    ClearContacts(Simulation.Frame.Tick);
    Weave->Stop();Sound();
    // D may have just simulated several minutes on this thread. Start the
    // sound and the film clock together once the seek frame has passed.
    WarmFrames=(bProof||bBench||bWalkthrough)?0:4;
    UE_LOG(LogTemp,Display,TEXT("LUMEN_WEAVE point=%d hand=%d guest=%d parts=%d join=%d use=%d"),Site.Tick,WeaveHand,Site.Guest,Site.Members,Site.Link,Site.Use);
}

void ALumeStage::SampleWeave(double Seconds)
{
    AgeFilm=Seconds;
    const auto& Site=Simulation.Site;
    const int32 Cut=Seconds<5.7?0:Seconds<11.?1:2;
    if(Cut!=WeaveShot){bCut=true;WeaveShot=Cut;}
    // Two angles of a single approach, followed by a later use. The
    // soundtrack's contact is at 9.45 s. The last frame holds on discovery.
    Featured=Cut<2?MovingStem:Site.Piece;
    double Cursor=Site.Link-66.+Seconds*(42./5.7);
    if(Cut==1)Cursor=Site.Link+(Seconds-9.45)*6.4;
    if(Cut==2){
        const double Arrival=FMath::Min(1.,(Seconds-11.)/5.);
        Cursor=Site.Use-FMath::Clamp(double(Site.Use-Site.Link-10),0.,39.)*(1.-Arrival)*(1.-.32*Arrival);
        // Carry the visitor's last few steps through the wide shot. Extend
        // the final four ticks as a continuous slow motion reveal.
        if(Site.Tick==Site.Use&&Site.Use-Site.Link>=49){
            if(Seconds<16.)Cursor-=4.*Arrival;
            else Cursor=Site.Tick-4.*(1.-(Seconds-16.)/8.);
        }else if(Seconds>16.)Cursor=Site.Use+(Site.Tick-Site.Use)*FMath::SmoothStep(16.,20.,Seconds);
    }
    // If the first shared use substantially preceded certification, cut to
    // the last seconds at the title rather than flying through minutes.
    if(Cut==2&&Site.Tick-Site.Use>32&&Seconds>=16.){
        if(WeaveShot==2&&Simulation.Frame.Tick<Site.Tick-32)bCut=true;
        Cursor=Site.Tick-32.*(1.-FMath::SmoothStep(16.,23.,Seconds));
    }
    Simulation.ShowReel(FMath::Min(Cursor,double(Site.Tick)));
    auto& F=Simulation.Frame;
    F.Focus=Cut<2?WeaveHand:(Site.HasUse?Site.Guest:0);
}

void ALumeStage::EndWeave()
{
    const bool Early=AgeFilm<23.6;
    AgeFilm=-1.;Featured=0;WeaveShot=-1;WarmFrames=0;
    if(Early)Weave->FadeOut(.24f,0.f);
    Simulation.Seek(ReturnTime);Simulation.Render();
    ClearContacts(Simulation.Frame.Tick);
    const auto& F=Simulation.Frame;
    const auto& Site=Simulation.Site;
    int32 SubjectId=BeforeWeave;
    if(!bReplayWeave&&!bBeforeWorks&&F.Get(Site.Guest))SubjectId=Site.Guest;
    if(!F.Get(SubjectId)&&F.Bodies.Num())SubjectId=F.Bodies[0].Id;
    Choose(SubjectId);Shot=0;
    if(!bReplayWeave&&SubjectId==Site.Guest){Yaw=56.;Pitch=24.;Zoom=10.;}
    bWorks=bBeforeWorks;bFreeze=bBeforePause;Rate=BeforeRate;
    DisplayGain=0.f;StoryTick=F.Tick;StoryDelay=10.f;Idle=0.f;
    if(!bReplayWeave){
        ShowDiscovery(TEXT("The first shared shelter"),FString::Printf(TEXT("%d fronds, placed by %d Lumes. B opens field notes. U replays this moment."),Site.Members,Site.Builders));
    }
    Sound();
}

void ALumeStage::WeaveCamera(FVector& Aim,double& Distance,double& Heading,double& Altitude,double& Fov,double& Shift)
{
    const auto& F=Simulation.Frame;
    const auto& Site=Simulation.Site;
    const auto* B=F.Get(F.Focus);
    const auto* P=F.Fronds.IsValidIndex(Featured-1)?&F.Fronds[Featured-1]:nullptr;
    const double T=AgeFilm;
    const double R=B?B->Radius:115.;
    FVector Hub(Site.X,Site.Y,F.Surface(Site.X,Site.Y)+85.);
    FVector Reed=P?P->Position+FVector::UpVector*(P->Half*.37):Hub;
    FVector Face=Reed;
    if(B){
        const FVector Ahead(FMath::Cos(B->Angle),FMath::Sin(B->Angle),0.);
        Face=B->Position+FVector::UpVector*(R*(.52+.38*B->Ground))+Ahead*(R*.54);
    }
    const FVector Pair=Face+(Reed-Face).GetClampedToMaxSize(R*4.)*.43;
    const double Separation=FVector::Dist2D(Face,Reed);
    if(T<5.7){
        const double Push=FMath::SmoothStep(0.,4.1,T);
        Aim=Pair;Distance=(9.1-2.42*Push)*R+FMath::Min(Separation,3.*R)*.43;
        Heading=-135.+37.*(T/5.7);Altitude=27.+14.*Push;
        Shift=-1.6;Fov=47.;
    }else if(T<11.){
        const double Lift=FMath::SmoothStep(5.7,10.97,T);
        Aim=FMath::Lerp(Pair,Hub,.16+.43*Lift);
        Heading=87.+51.*Lift;Altitude=31.+12.*Lift;
        Distance=R*(7.7+2.85*Lift);Fov=55.;Shift=-1.6;
    }else{
        const double Arrive=FMath::SmoothStep(11.,16.,T);
        const double Widen=FMath::SmoothStep(15.25,19.6,T);
        const double Settle=FMath::SmoothStep(20.1,24.,T);
        const double Vista=Widen-Settle;
        const FVector LiveAim=B?B->Position+FVector::UpVector*(R*(.42+.61*B->Ground)):Face;
        Aim=FMath::Lerp(FMath::Lerp(Pair,Hub,.1*Arrive+.9*Widen),LiveAim,Settle);
        Heading=44.-22.*Arrive-23.*Widen+57.*Settle;
        Altitude=27.-11.*Arrive-9.5*Widen+17.5*Settle;
        Distance=R*(9.-2.*Arrive+3.*Settle)+3600.*Vista+FMath::Min(Separation,R*5.)*.54*(1.-Widen);
        Fov=51.+20.*Widen-14.*Settle;
        Shift=-1.1*(1.-Widen)+7.6*Vista;
    }
}

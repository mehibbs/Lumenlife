#include "Wildlife.h"
#include "Landfall.h"
#include "LumeNames.h"

FKey FWildlife::RowKey(int32 Row)
{
    static const FKey Keys[Rows]={EKeys::One,EKeys::Two,EKeys::Three,EKeys::Four,EKeys::Five,EKeys::Six};
    return Keys[Row];
}

const TCHAR* FWildlife::Kind(int32 Code)
{
    switch(Code){
        case LL_FEED:return TEXT("Food light");
        case LL_SHARE:return TEXT("Shared pearl");
        case LL_GIVE:return TEXT("Gift");
        case LL_TAKE:return TEXT("Energy drain");
        case LL_BUD:return TEXT("Birth");
        case LL_LOSS:return TEXT("Death");
        case LL_SCAVENGE:return TEXT("Scavenging");
        case LL_PURSUIT:return TEXT("Pursuit");
        default:return TEXT("Encounter");
    }
}

FString FWildlife::Describe(const FLumeBeat& Beat,uint32 Seed)
{
    const FString First=LumeName(Beat.A,Seed),Other=LumeName(Beat.B,Seed);
    switch(Beat.Kind){
        case LL_FEED:return First+TEXT(" ate a food light");
        case LL_SHARE:return First+TEXT(" and ")+Other+TEXT(" opened a pearl");
        case LL_GIVE:return First+TEXT(" gave energy to ")+Other;
        case LL_TAKE:return First+TEXT(" took energy from ")+Other;
        case LL_BUD:return First+TEXT(" was born to ")+Other;
        case LL_LOSS:
            if(Beat.B>0)return First+TEXT(" died after a drain by ")+Other;
            return First+(Beat.Value>.5f?TEXT(" reached old age"):TEXT(" ran out of energy"));
        case LL_SCAVENGE:return First+TEXT(" fed on the remains of ")+Other;
        case LL_PURSUIT:return First+TEXT(" followed ")+Other+TEXT(" and took energy");
        default:return First;
    }
}

void FWildlife::Collect(const FLumeFrame& Frame,int32 Oldest)
{
    // Give the first page a range of stories even in a world where there
    // are hundreds of similar meals. The rest stay available newest first.
    Choices.Reset();
    Index=0;
    int32 Latest[LL_PURSUIT+1]={};
    int32 Recent=INDEX_NONE;
    for(int32 I=Frame.Beats.Num()-1;I>=0;--I){
        const FLumeBeat& B=Frame.Beats[I];
        if(B.Tick<Oldest)break;
        if(B.Tick>Frame.Tick||B.Kind<LL_FEED||B.Kind>LL_PURSUIT)continue;
        const bool Related=Focus>0&&(B.A==Focus||B.B==Focus);
        if(Personal&&!Related)continue;
        if(Hunts){
            if(B.Kind==LL_PURSUIT&&B.Value>0.f)Choices.Add(B);
            continue;
        }
        if(Related&&Recent==INDEX_NONE)Recent=I;
        if(!Latest[B.Kind])Latest[B.Kind]=I+1;
    }
    if(Hunts)return;
    if(Recent>=0)Choices.Add(Frame.Beats[Recent]);
    for(const int32 Type:{LL_PURSUIT,LL_BUD,LL_SCAVENGE,LL_LOSS,LL_SHARE,LL_GIVE,LL_TAKE,LL_FEED}){
        if(Latest[Type]&&Latest[Type]-1!=Recent)Choices.Add(Frame.Beats[Latest[Type]-1]);
    }
    for(int32 I=Frame.Beats.Num()-1;I>=0;--I){
        const FLumeBeat& B=Frame.Beats[I];
        if(B.Tick<Oldest)break;
        if(B.Tick>Frame.Tick||B.Kind<LL_FEED||B.Kind>LL_PURSUIT||I==Recent||Latest[B.Kind]==I+1)continue;
        if(!Personal||B.A==Focus||B.B==Focus)Choices.Add(B);
    }
}

const FLumeBeat* FWildlife::ReturnDrain(const FLumeFrame& Frame,const FLumeBeat& Event)
{
    if(Event.Tick>Frame.Tick||(Event.Kind!=LL_PURSUIT&&Event.Kind!=LL_TAKE))return nullptr;
    for(int32 I=Frame.Beats.Num()-1;I>=0;--I){
        const FLumeBeat& Other=Frame.Beats[I];
        if(Other.Tick<Event.Tick)break;
        if(Other.Tick==Event.Tick&&Other.A==Event.B&&Other.B==Event.A&&
            (Other.Kind==LL_TAKE||Other.Kind==LL_PURSUIT))return &Other;
    }
    return nullptr;
}

int32 FWildlife::Reversal(int32 Choice) const
{
    if(!Hunts||!Choices.IsValidIndex(Choice))return INDEX_NONE;
    const FLumeBeat& E=Choices[Choice];
    int32 Best=INDEX_NONE;
    for(int32 J=0;J<Choices.Num();J++){
        const FLumeBeat& Other=Choices[J];
        if(Other.A!=E.B||Other.B!=E.A||Other.Tick==E.Tick)continue;
        if(Best<0||FMath::Abs(E.Tick-Other.Tick)<FMath::Abs(E.Tick-Choices[Best].Tick))Best=J;
    }
    return Best;
}

bool ALumeStage::WildInput(FKey Button)
{
    auto Key=[&](FKey K){return Button.IsValid()?Button==K:Observer->WasInputKeyJustPressed(K);};
    FLumeFrame& F=Simulation.Frame;
    if(!Wild.Open){
        if(Genesis>=0.||Film>=0.||AgeFilm>=0.||PrimeLeft>0||bHelp)return false;
        if(Key(EKeys::F2)){
            Wild.Captions=!Wild.Captions;
            Note(Wild.Captions?TEXT("Feeding and family captions on"):TEXT("Feeding and family captions off"));
            return true;
        }
        if(!Key(EKeys::A)&&!Key(EKeys::F3)&&!Key(EKeys::F4))return false;
        Wild.Open=true;
        Wild.Hunts=Key(EKeys::F4);Wild.Findings=0;
        Wild.Personal=Wild.Playback=Wild.Playing=false;
        Wild.Focus=F.Focus;
        Wild.Origin=Simulation.Cursor();
        Wild.WasPaused=bFreeze;
        Wild.WasHidden=bHiddenUI;
        Wild.Viewpoint=OrbitPoint;
        Wild.Ancestor=0;
        Wild.Ancestors=Simulation.Forebears(F.Focus);
        Wild.Collect(F,Simulation.Oldest());
        bFreeze=true;bHiddenUI=false;DisplayGain=1.f;ExitWindow=0.f;
        Sound();
        if(!Key(EKeys::F3))return true;
    }
    auto Restore=[&]{
        if(Wild.Playback){
            Wild.Highlights.Reset();
            Simulation.Seek(Wild.Origin);
            F.Focus=Wild.Focus;
            Simulation.Render();
            Wild.Playback=Wild.Playing=false;bHiddenUI=false;
            OrbitPoint=Wild.Viewpoint;
            bCut=true;
        }
    };
    if(Key(EKeys::Escape)&&Wild.Playback){
        Restore();
        return true;
    }
    if(Key(EKeys::Escape)||Key(EKeys::A)||Key(EKeys::End)){
        Restore();
        Wild.Open=false;
        Wild.Choices.Reset();Wild.Ancestors.Reset();
        bFreeze=Wild.WasPaused;bHiddenUI=Wild.WasHidden;
        Idle=0.f;
        if(Key(EKeys::End))SeekForViewer(Simulation.Present(),true);
        else Sound();
        return true;
    }
    if(Key(EKeys::M)){bSilent=!bSilent;Sound();}
    if(Key(EKeys::F2))Wild.Captions=!Wild.Captions;
    if(Wild.Playback){
        if(Key(EKeys::H))bHiddenUI=!bHiddenUI;
        if(Key(EKeys::F3)&&!Wild.Highlights.IsEmpty()){
            if(++Wild.Scene<Wild.Highlights.Num())StartClip(Wild.Highlights[Wild.Scene]);
            else Restore();
            return true;
        }
        if(Key(EKeys::R)){
            Simulation.Seek(Wild.Start);
            Wild.Playing=true;bCut=true;
        }else if(Key(EKeys::SpaceBar)){
            if(Simulation.Cursor()>=Wild.Stop){
                Simulation.Seek(Wild.Start);
                Wild.Playing=true;bCut=true;
            }else Wild.Playing=!Wild.Playing;
        }else if(Key(EKeys::Left)||Key(EKeys::Right)||Key(EKeys::One)){
            const int32 Where=Key(EKeys::One)?Wild.Choices[Wild.Index].Tick:F.Tick+(Key(EKeys::Left)?-1:1);
            Simulation.Seek(FMath::Clamp(Where,Wild.Start,Wild.Stop));
            Wild.Playing=false;
            bCut=true;
        }
        WildAdvance(0.f);
        return true;
    }
    if(Key(EKeys::F4)){
        Wild.Hunts=!Wild.Hunts;
        Wild.Personal=false;Wild.Findings=0;
        Wild.Collect(F,Simulation.Oldest());
        return true;
    }
    if(Wild.Hunts&&Key(EKeys::E)){Wild.Findings=(Wild.Findings+1)%4;return true;}
    if(Key(EKeys::Tab)&&Wild.Focus){
        Wild.Personal=!Wild.Personal;
        Wild.Collect(F,Simulation.Oldest());
    }
    const int32 N=Wild.Ancestors.Num();
    if(N&&(Key(EKeys::Left)||Key(EKeys::Right))){
        Wild.Ancestor=(Wild.Ancestor+N+(Key(EKeys::Left)?1:-1))%N;
    }
    const int32 Count=Wild.Choices.Num();
    if(!Count)return true;
    if(Wild.Hunts&&Key(EKeys::F3)){
        Wild.Highlights.Reset();Wild.Scene=0;
        const int32 Other=Wild.Reversal(Wild.Index);
        if(Other!=INDEX_NONE){
            Wild.Highlights.Add(FMath::Max(Wild.Index,Other));
            Wild.Highlights.Add(FMath::Min(Wild.Index,Other));
        }else{
            for(int32 I=FMath::Min(Count-1,Wild.Index+4);I>=Wild.Index;--I)Wild.Highlights.Add(I);
        }
        StartClip(Wild.Highlights[0]);
        return true;
    }
    if(Key(EKeys::F3)){
        // Build a chronological short film from distinct kinds of encounter.
        // Prefer complete episodes. Avoid replaying the same moment twice.
        Wild.Highlights.Reset();
        Wild.Scene=0;
        for(int32 Kind:{LL_BUD,LL_PURSUIT,LL_SCAVENGE,LL_SHARE,LL_FEED,LL_LOSS,LL_GIVE,LL_TAKE}){
            for(int32 I=0;I<Count;I++){
                const FLumeBeat& E=Wild.Choices[I];
                if(E.Kind!=Kind||E.Tick+24>F.Tick||E.Tick-36<Simulation.Oldest())continue;
                if(Wild.Highlights.ContainsByPredicate([&](int32 J){
                    return FMath::Abs(Wild.Choices[J].Tick-E.Tick)<64;
                }))continue;
                Wild.Highlights.Add(I);
                break;
            }
            if(Wild.Highlights.Num()>=5)break;
        }
        if(Wild.Highlights.IsEmpty())Wild.Highlights.Add(0);
        Wild.Highlights.Sort([this](int32 A,int32 B){return Wild.Choices[A].Tick<Wild.Choices[B].Tick;});
        StartClip(Wild.Highlights[0]);
        return true;
    }
    if(Key(EKeys::Up)||Key(EKeys::Down))Wild.Index=(Wild.Index+Count+(Key(EKeys::Up)?-1:1))%Count;
    const int32 Page=Wild.Index/FWildlife::Rows;
    const int32 Pages=1+(Count-1)/FWildlife::Rows;
    if(Key(EKeys::PageDown)||Key(EKeys::PageUp)){
        Wild.Index=((Page+Pages+(Key(EKeys::PageDown)?1:-1))%Pages)*FWildlife::Rows;
        return true;
    }
    bool Play=Key(EKeys::Enter)||Key(EKeys::SpaceBar);
    for(int32 I=0;I<FWildlife::Rows;++I){
        const int32 Choice=Page*FWildlife::Rows+I;
        if(Choice<Count&&Key(FWildlife::RowKey(I))){Wild.Index=Choice;Play=true;}
    }
    if(Play)StartClip(Wild.Index);
    return true;
}

void ALumeStage::StartClip(int32 Index)
{
    Wild.Index=Index;
    const FLumeBeat& Beat=Wild.Choices[Index];
    Wild.Start=FMath::Max(Simulation.Oldest(),Beat.Tick-(Beat.Kind==LL_PURSUIT?36:20));
    Wild.Stop=FMath::Min(FMath::FloorToInt(Wild.Origin),Beat.Tick+32);
    Wild.Playback=Wild.Playing=true;bCut=true;
    // Compose once from the recorded contact, so neither a crossing nor a
    // sudden turn can spin the camera as the observer scrubs either way.
    Simulation.Seek(FMath::Max(Wild.Start,Beat.Tick-int32(Beat.Kind==LL_LOSS)));
    Simulation.Render();
    const FLumeFrame& F=Simulation.Frame;
    const FLumeBody* SubjectBody=F.Get(Beat.A);
    const FLumeBody* Other=F.Get(Beat.B);
    Wild.ViewRadius=FMath::Max(SubjectBody?SubjectBody->Radius:50.f,Other?Other->Radius:50.f);
    const bool Pair=SubjectBody&&Other;
    const FVector Axis=Pair?Other->Position-SubjectBody->Position:FVector::ZeroVector;
    const double Bearing=Pair?Axis.Rotation().Yaw:SubjectBody?FMath::RadiansToDegrees(double(SubjectBody->Angle)):0.;
    // Pairs are broadside. A single feeding animal is seen obliquely
    // from its front flank, keeping the jaws and lateral stomach visible.
    const double Offset=Pair?90.:116.;
    auto Obstruction=[&](double Angle){
        const FVector Out=FRotator(0.,Angle,0.).Vector();
        double Cost=0.;
        for(int32 I=1;I<=4;I++){
            const FVector P=Beat.Position-Out*(Wild.ViewRadius*I);
            Cost+=FMath::Max(0.,F.Surface(P.X,P.Y)-Beat.Position.Z);
        }
        return Cost;
    };
    Wild.ViewHeading=Bearing+(Obstruction(Bearing+Offset)<=Obstruction(Bearing-Offset)?Offset:-Offset);
    Simulation.Seek(Wild.Start);
    WildAdvance(0.f);
}

void ALumeStage::WildAdvance(float Dt)
{
    if(!Wild.Playback)return;
    // A quarter speed close-up. Clamp to the point where the atlas was
    // opened even if the user entered from an earlier replay.
    if(Wild.Playing){
        if(Dt>0.f&&Simulation.Cursor()>=Wild.Stop&&!Wild.Highlights.IsEmpty()){
            if(Wild.Scene+1<Wild.Highlights.Num())StartClip(Wild.Highlights[++Wild.Scene]);
            else WildInput(EKeys::Escape);
            return;
        }
        const double Next=FMath::Min(double(Wild.Stop),Simulation.Cursor()+Dt*4.);
        Simulation.Seek(Next);
        if(Next>=Wild.Stop&&Wild.Highlights.IsEmpty())Wild.Playing=false;
    }
    Simulation.Render();
    FLumeFrame& F=Simulation.Frame;
    const FLumeBeat& Beat=Wild.Choices[Wild.Index];
    const int32 Lead=Beat.Kind==LL_BUD?Beat.B:Beat.A;
    const int32 Other=Beat.Kind==LL_BUD?Beat.A:Beat.B;
    F.Focus=F.Get(Lead)?Lead:F.Get(Other)?Other:0;
}

void ALumeStage::WildCamera(FVector& Aim,double& Distance,double& Heading,double& Altitude,double& Fov,double& Shift)
{
    const FLumeFrame& F=Simulation.Frame;
    const FLumeBeat& Beat=Wild.Choices[Wild.Index];
    const FLumeBody* FirstBody=F.Get(Beat.A);
    const FLumeBody* SecondBody=F.Get(Beat.B);
    const auto Centre=[&](const FLumeBody* Body){
        if(!Body)return Beat.Position+FVector(0.,0.,46.);
        return Body->Position+FVector(0.,0.,Body->Radius*(.34+.54*Body->Ground));
    };
    FVector FirstPoint=Centre(FirstBody),SecondPoint=Centre(SecondBody);
    // The newborn has no body before this tick. The family shot follows
    // the parent until separation. Lost food and remains hold position.
    const double Seconds=(Simulation.Cursor()-Beat.Tick)/16.;
    if(Beat.Kind==LL_BUD&&!FirstBody&&Seconds<0.){
        FirstPoint=FMath::Lerp(SecondPoint,FirstPoint,FMath::SmoothStep(-.77,0.,Seconds));
    }
    if((Beat.Kind==LL_FEED||Beat.Kind==LL_SCAVENGE)&&Seconds>0.){
        SecondPoint=FMath::Lerp(SecondPoint,FirstPoint,FMath::SmoothStep(.12,1.,Seconds));
    }
    if(Beat.Kind==LL_LOSS&&!Beat.B&&F.Tick<Beat.Tick)SecondPoint=FirstPoint;
    Aim=FMath::Lerp(FirstPoint,SecondPoint,.5);
    const double Radius=Wild.ViewRadius;
    const double Span=FVector::Distance(FirstPoint,SecondPoint);
    Distance=FMath::Max(10.2*Radius,2.12*Span+6.6*Radius);
    Heading=Wild.ViewHeading+Seconds*2.6;
    Altitude=F.Time<180.f?56.:(Beat.Kind==LL_FEED||Beat.Kind==LL_SCAVENGE)?26.:34.;
    Aim.Z+=.10*Radius;
    Fov=54.;Shift=0.;
}

// The matched arm is a change of view at the same step. All arms share a
// scale and orientation, derived only from the start and visible steps.
using FTipArm=LumeTips::EArm;
const auto& Turn=*View.Turn();
const auto& Pose=*View.Pose(View.Arm());
const int Step=View.Step();
const bool Last=Step==Turn.Steps;
const auto Source=Turn.Constructed?TEXT("Constructed turn"):TEXT("Recorded start");
const auto Scope=Turn.Actor.Id?
    FString::Printf(TEXT("%s    ·    Copies of %s #%d    ·    Sea %u    ·    Tick %d    ·    Reed %d"),
        Source,*LumeName(Turn.Actor.Id,Turn.Sea.Seed),Turn.Actor.Id,Turn.Sea.Seed,Turn.Tick,Turn.Piece):
    FString(TEXT("Constructed turn    ·    Same start and commands on each copy"));
Head(TEXT("One turn, one reed"),FString::Printf(TEXT("Test %d of %d    ·    Step %d / 16"),
    View.Index()+1,View.Count(),Step),Scope);

const float Sketch=Wide*.385f,Mid=Sketch*.5f;
Rect(0,169,Sketch,371,Navy);
const auto Shape=View.Arm()==FTipArm::Single?FString(TEXT("One tip    ·    Full area")):
    Turn.Spread?FString::Printf(TEXT("Two tips    ·    Half-spread %+d/8"),Turn.Spread):
    FString(TEXT("Two tips at one site"));
Write(Shape,Mid,178,Small,Sketch-30,Gray,.5f);
const auto& Initial=Turn.Frame[0][0];
const float Angle=std::atan2(Initial.Shoulder.Y-Initial.Centre.Y,Initial.Shoulder.X-Initial.Centre.X);
LumeBlueprint::FPlot Plot{Initial.Centre,{},std::cos(Angle),std::sin(Angle),1};
const auto Axis=[](const LumeTips::FPose& P){
    return FTipPoint{(P.A.X+P.B.X)*.5f,(P.A.Y+P.B.Y)*.5f};
};
float MinX=-1.15f*Turn.Radius,MaxX=2.6f*Turn.Radius,MinY=-1.35f*Turn.Radius,MaxY=-MinY;
const auto Include=[&](FTipPoint Point,float R){
    const auto Q=Plot(Point);
    MinX=std::min(MinX,Q.X-R);MaxX=std::max(MaxX,Q.X+R);
    MinY=std::min(MinY,Q.Y-R);MaxY=std::max(MaxY,Q.Y+R);
};
double Furthest=1.05;
for(int Arm=0;Arm<Turn.Arms();++Arm){
    const auto& P=*View.Pose(FTipArm(Arm));
    Include(P.Centre,Turn.Radius);
    Include(P.Shoulder,0);
    Include(P.Tip[0],0);
    if(Arm!=int(FTipArm::Single))Include(P.Tip[1],0);
    if(P.Primary)Include(P.Anchor[P.Primary-1],Turn.Width*.5f);
    if(P.Second)Include(P.Anchor[2-P.Primary],Turn.Width*.5f);
    for(int I=0;I<=Step;++I)Include(Axis(Turn.Frame[Arm][I]),Turn.Width*.5f);
    Furthest=std::max(Furthest,View.Moved(FTipArm(Arm)));
}
Plot.Scale=std::min((Sketch-36)/(MaxX-MinX),220.f/(MaxY-MinY));
Plot.Centre={Mid-(MinX+MaxX)*.5f*Plot.Scale,349-(MinY+MaxY)*.5f*Plot.Scale};
Circle(Plot(Pose.Centre),Turn.Radius*Plot.Scale,FTipInk::Body,2);
auto L=Plot(Pose.A),R=Plot(Pose.B);
const float Band=std::max(6.f,Turn.Width*Plot.Scale);
if(LumeBlueprint::Trim(L,R,{Mid,349},Mid-6-Band*.5f,123-Band*.5f)){
    Stroke(L,R,FTipInk::Guide,Band);
    Stroke(L,R,FTipInk::Reed,3);
}
if(!View.Reduced)for(int I=0;I<Step;++I){
    const auto& Trail=Turn.Frame[int(View.Arm())];
    Stroke(Plot(Axis(Trail[I])),Plot(Axis(Trail[I+1])),FTipInk::Prior,1.5f);
}
Circle(Plot(Axis(Pose)),4,FTipInk::Reed,2);
for(int J=0;J<(View.Arm()==FTipArm::Single?1:2);++J){
    const FTipPoint Site=Plot(Pose.Tip[J]);
    Stroke(Plot(Pose.Shoulder),Site,FTipInk::Hand,3);
    Circle(Site,5,FTipInk::Hand,2);
    if(Pose.Primary==J+1||Pose.Second){
        const auto Touch=Plot(Pose.Anchor[J]);
        Stroke(Site,Touch,FTipInk::Contact,2);
        if(Pose.Primary==J+1)Diamond(Touch,10,FTipInk::Contact);
        else Circle(Touch,10,FTipInk::Contact,3);
    }
}
Circle(Plot(Pose.Shoulder),4,FTipInk::Body,2);
const bool Released=!Pose.Primary&&(View.Held(View.Arm())||Turn.Frame[int(View.Arm())][0].Primary);
const auto Contact=Pose.Primary?FString::Printf(TEXT("Tip %d holds    ·    %s"),Pose.Primary,
    Pose.Second?TEXT("Two contacts"):TEXT("One contact")):!Step?FString(TEXT("Before pickup")):
    Released?FString::Printf(TEXT("Released at step %d"),View.Held(View.Arm())+1):
    FString(TEXT("Missed the shaft"));
Write(Contact,Mid,485,Small,Sketch-28,Pose.Primary?Mint:Gold,.5f);

// Tappable rows keep effort and motion visible together on every step.
const float Table=Sketch+25,Room=Wide-Table,Hold=Table+.43f*Room,Move=Table+.705f*Room;
const auto Columns=[&](float Y,const FString& Name,const FString& Held,const FString& Distance,
                       const FString& Cost,FLinearColor Ink){
    Write(Name,Table+18,Y,Small,Room*.30f,Ink);
    Write(Held,Hold,Y,Small,Room*.11f,Ink,1);
    Write(Distance,Move,Y,Small,Room*.25f,Ink,1);
    Write(Cost,Wide-18,Y,Small,Room*.25f,Ink,1);
};
Columns(169,TEXT("Hand"),TEXT("Held"),TEXT("Moved (R)"),TEXT("Effort cost"),Gray);
const TCHAR* Names[]={TEXT("1   Split"),TEXT("2   Single"),TEXT("3   Muted"),TEXT("4   Half force")};
const FKey Keys[]={EKeys::One,EKeys::Two,EKeys::Three,EKeys::Four};
for(int Arm=0;Arm<Turn.Arms();++Arm){
    const auto Choice=FTipArm(Arm);
    const float Y=220+Arm*65.f;
    const bool Chosen=Choice==View.Arm(),Hot=Hit(Table,Y,Room,60,Keys[Arm]);
    Rect(Table,Y,Room,60,Hot||Chosen?Petrol:Navy);
    if(Chosen)Rect(Table,Y,4,60,Mint);
    const double Moved=View.Moved(Choice);
    Columns(Y+25-.59f*Small,Names[Arm],FString::Printf(TEXT("%d"),View.Held(Choice)),
        Moved<1&&Moved>=.999995?FString(TEXT("<1.00000")):FString::Printf(TEXT("%.5f"),Moved),
        FString::Printf(TEXT("%.6f"),View.Pose(Choice)->Cost),Chosen||Hot?Mint:White);
    const float BarX=Hold+Room*.04f,Length=Move-BarX;
    Rect(BarX,Y+52,Length,2,Gray);
    if(Moved>0)Rect(BarX,Y+50,Length*float(Moved/Furthest),5,Mint);
    Rect(BarX+Length/float(Furthest)-1,Y+47,2,11,Gold);
}
Write(Released&&!Turn.Constructed?TEXT("Reed and cost readings stop at release."):
    TEXT("Muted keeps full force on the first contact."),Table+16,485,Small,Room-26,Gray);
Write(TEXT("Goal    ·    Hold for 16 ticks and move the reed centre one body radius (R)."),0,554,Small,Wide,White);
FString Result;
if(Last&&Turn.Stop==LumeTips::EStop::Dead)Result=TEXT("The Lume died. No complete turn.");
else if(Last&&Turn.Stop==LumeTips::EStop::Interrupted)Result=TEXT("Replay interrupted. No complete turn.");
else if(!Last)Result=View.Running()?TEXT("Playing at quarter speed"):TEXT("Paused    ·    Pick a row to inspect its grip.");
else{
    const auto Equal=[&](FTipArm Arm){
        const auto* Other=View.Pose(Arm);
        const auto* Split=View.Pose(FTipArm::Split);
        return View.Held(Arm)==View.Held(FTipArm::Split)&&View.Moved(Arm)==View.Moved(FTipArm::Split)&&
            Other->Cost==Split->Cost&&Other->Error==Split->Error;
    };
    if(Equal(FTipArm::Single)&&Equal(FTipArm::Muted))Result=TEXT("Equal result for split, single and muted.");
    else if(!View.Passed(FTipArm::Split)){
        const int Held=View.Held(FTipArm::Split);
        if(Held==1)Result=TEXT("No benefit. Split held for only one tick.");
        else if(Held>1&&Held<LumeTips::TurnTicks)Result=FString::Printf(TEXT("No benefit. Split held for only %d ticks."),Held);
        else Result=TEXT("No benefit on this test. Split fell short.");
    }else if(View.Passed(FTipArm::Single))Result=View.Passed(FTipArm::Muted)?
        TEXT("Split, single and muted all met the goal."):TEXT("Split and single both met the goal.");
    else if(View.Passed(FTipArm::Muted))Result=TEXT("Muted also passed with one contact.");
    else Result=TEXT("Split passed. Single and muted fell short.");
}
Write(Result,0,606,Small,Wide*.64f,Last?Gold:Mint);
const auto Error=Pose.Error<0?FString(TEXT("Angle error unavailable")):
    FString::Printf(TEXT("Angle error   %.5f rad"),Pose.Error);
Write(Error,Wide,606,Small,Wide*.35f,Gray,1);
const double SplitMove=View.Moved(FTipArm::Split);
Write(FString::Printf(TEXT("Split movement    ·    vs single  %+.5f R    ·    vs muted  %+.5f R"),
    SplitMove-View.Moved(FTipArm::Single),SplitMove-View.Moved(FTipArm::Muted)),0,652,Small,Wide,Mint);
const float Unit=(Wide-40)/6;
Control(0,Unit,FTipKey::Left,EKeys::Left,TEXT("←   Step"));
Control(Unit+8,Unit,FTipKey::Right,EKeys::Right,TEXT("→   Step"));
Control(2*(Unit+8),Unit,FTipKey::Space,EKeys::SpaceBar,
    View.Running()?TEXT("Space   Pause"):Last?TEXT("Space   Replay"):TEXT("Space   Play"));
Control(3*(Unit+8),Unit,FTipKey::Tab,EKeys::Tab,TEXT("Tab   Next test"));
Control(4*(Unit+8),Unit,FTipKey::B,EKeys::B,TEXT("B   Births"));
Control(5*(Unit+8),Unit,FTipKey::Escape,EKeys::Escape,TEXT("Esc   Return"));

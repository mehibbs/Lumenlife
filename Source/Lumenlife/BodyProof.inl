// The ordinary comparison starts with Penn. No load or inheritance
// is assigned by this proof. Use the actual life rows and Slate hit grid.
static FGuid BodyRun;
static int32 BodyAudio=0;
const auto Unchanged=[&](){
    return Original()&&BodyRun==Simulation.Ledger.RunId()&&Simulation.Present()==9600&&
        Simulation.Cursor()==9600.25&&F.Focus==83&&HeardTick==BodyAudio&&Rate==3.;
};
if(Capture>=2&&Capture<=14&&!Assert(M&&Unchanged()&&bFreeze,TEXT("Family changed the sea")))return;
switch(Capture++){
case 0:
    IFileManager::Get().MakeDirectory(*Dir,true);
    if(!Assert(Original()&&F.Focus==83&&!Explorer,TEXT("ordinary family")))return;
    Simulation.Seek(9600.25);Simulation.Render();
    BodyRun=Simulation.Ledger.RunId();Rate=3.;
    Act(EKeys::F5);break;
case 1:
    BodyAudio=HeardTick;
    Click(TEXT("LifeNode119"));break;
case 2:
    if(!Assert(M->State.Selected==119&&M->Find(119)&&M->Find(119)->Parent==83&&
        M->Find(119)->bHasBody&&!M->Find(119)->bHasBias,TEXT("historical birth record")))return;
    Click(TEXT("LifeBodies"));break;
case 3:
    if(!Assert(M->Bodies&&M->Bodies->Count==3&&M->Bodies->Members[2].Id==62&&
        !M->State.bBodyMatched&&Find(TEXT("BodyScroll")).IsValid(),TEXT("body comparison")))return;
    Picture(TEXT("01-actual"));break;
case 4: Click(TEXT("BodyMatch"));break;
case 5:
    if(!Assert(M->State.Selected==119&&M->State.bBodyMatched,TEXT("age comparison changed selection")))return;
    Picture(TEXT("02-matched"));break;
case 6: Click(TEXT("LifeSize"));break;
case 7:
    if(!Assert(M->Zoom==1,TEXT("body type size")))return;
    Picture(TEXT("03-large"));break;
case 8: Click(TEXT("LifeSize"));break;
case 9:
    if(!Assert(M->Zoom==2,TEXT("body double size")))return;
    Picture(TEXT("04-double"));break;
case 10: Click(TEXT("LifeSize"));break;
case 11: Key(EKeys::M);break;
case 12: Key(EKeys::Escape);break;
case 13:
    if(!Assert(M->State.Selected==119&&!Find(TEXT("BodyScroll")),TEXT("return from comparison")))return;
    Key(EKeys::B);break;
case 14:
    if(!Assert(Find(TEXT("BodyScroll")).IsValid(),TEXT("keyboard entry")))return;
    Key(EKeys::F5);break;
case 15:
    if(!Assert(!Explorer&&Unchanged()&&Simulation.Library().IsEmpty(),TEXT("body viewer return")))return;
    if(!Assert(VisitCarrier(false),TEXT("two-pair carry")))return;
    break;
case 16: Picture(TEXT("05-pippa"));break;
case 17: Act(EKeys::F5);break;
case 18: Click(TEXT("LifeBodies"));break;
case 19:
    if(!Assert(M&&M->Bodies&&M->Bodies->Count==3&&M->Bodies->Current.Pair==1&&
        M->Bodies->Earlier.Tick==3987&&!M->Bodies->Earlier.Pair&&M->Bodies->Current.Tilt>1.f&&
        M->Bodies->Members[2].Id==23&&F.Focus==52&&F.Tick==3992,TEXT("recorded tilt and free pose")))return;
    Picture(TEXT("06-balance"));break;
case 20: Key(EKeys::F5);break;
case 21:
    if(!Assert(!Explorer&&F.Tick==3992&&F.Focus==52&&bFreeze,TEXT("return to loaded life")))return;
    Simulation.Seek(3997);Simulation.Render();
    if(!Assert(F.Get(52)&&!F.Get(52)->Holding&&F.Get(52)->bHasShoreBody&&
        F.Get(52)->ShoreBody.tilt==0.f,TEXT("unloaded pose")))return;
    Picture(TEXT("07-release"));break;
case 22:
    if(!Assert(VisitCarrier(true),TEXT("middle pair carry")))return;
    break;
case 23: Picture(TEXT("08-gale"));break;
case 24: Act(EKeys::F5);break;
case 25: Key(EKeys::B);break;
case 26:
    if(!Assert(M&&M->Bodies&&M->Bodies->Current.Pair==2&&M->Bodies->Earlier.Tick==4111&&
        !M->Bodies->Earlier.Pair&&M->Bodies->Count==3&&M->Bodies->Members[2].Id==39&&
        M->Bodies->Members[0].HasBias&&F.Focus==51&&F.Tick==4116,TEXT("middle grip and three births")))return;
    Picture(TEXT("09-middle"));break;
case 27: Key(EKeys::F5);break;
case 28:{
    if(!Assert(!Explorer&&F.Tick==4116&&bFreeze&&Simulation.Library().IsEmpty(),TEXT("final return")))return;
    Act(EKeys::Home);Act(EKeys::P);
    if(!Assert(bLibrary&&ReplaceAction==EKeys::P&&F.Tick==4116,TEXT("study confirmation")))return;
    Act(EKeys::Escape);Act(EKeys::Escape);
    if(!Assert(!bLibrary&&bFreeze&&!Simulation.Export().IsEmpty(),TEXT("save a middle grip")))return;
    Simulation.Seek(5562);Simulation.Render();
    FLifeRow Child;
    if(!Assert(Simulation.Ledger.ReadOne(66,5562,Child)&&Child.Parent==51,TEXT("later child")))return;
    Act(EKeys::Home);Act(EKeys::P);Act(EKeys::Enter);
    if(!Assert(!bLibrary&&F.Rules==LL_RULE_WORKING_SHORE_V2&&!F.Tick,TEXT("body study entry")))return;
    const uint32 StudySeed=F.Seed;
    Act(EKeys::Home);Act(EKeys::R);
    if(!Assert(F.Rules==LL_RULE_WORKING_SHORE_V2&&F.Seed==StudySeed,TEXT("restart body study")))return;
    if(!Assert(Simulation.ResumeLatest()&&F.Tick==4116&&F.Focus==51&&F.Get(51)&&F.Get(51)->Holding==18&&
        F.Get(51)->ShoreGrip.activePair==2&&!Simulation.Ledger.ReadOne(66,4116,Child),TEXT("resume body study")))return;
    break;
}
default:{
    const FString Report=TEXT("LUMEN_BODIES_DONE seed=709 tick=4116 frames=9");
    FFileHelper::SaveStringToFile(Report,*(Dir/TEXT("Bodies.txt")));
    UE_LOG(LogTemp,Display,TEXT("%s"),*Report);
    FPlatformMisc::RequestExit(false);
}}

// Invoked only by the dedicated offscreen proof. Reuse the explorer's real
// hit grid and event routing without advancing a running player's history.
static int32 AudioCursor=0;
static FGuid OriginalRun;
const auto* Group=M?M->Siblings.Get():nullptr;
const auto Person=[Group](int Id)->const LumeSiblings::FMember*{
    if(Group)for(const auto& Item:Group->Members)if(Item.Id==Id)return &Item;
    return nullptr;
};
const auto Untouched=[&]{
    return Original()&&Simulation.Ledger.RunId()==OriginalRun&&Simulation.Present()==9600&&
           Simulation.Cursor()==9600.25&&F.Focus==83&&HeardTick==AudioCursor&&Rate==3.&&
           ContactWait==0.f&&DuckLeft==0.f;
};
const auto SocialWorld=[&]{
    return F.Tick==9600&&Simulation.StateHash()==2582052840u&&
        Simulation.TideHash()==2560111041u&&Simulation.SocialHash()==1353585997u;
};
const auto CompareFrame=[&](const TCHAR* Name){
    const auto Area=StaticCastSharedPtr<SScrollBox>(Find(TEXT("SiblingRows")));
    if(!Assert(Area&&M&&(M->Zoom>0||Area->GetScrollOffsetOfEnd()<=1.f),TEXT("entire comparison visible at normal size")))return;
    Picture(Name);
};
if(Capture>=2&&Capture<=26&&!Assert(M&&bFreeze&&Untouched(),TEXT("comparison changed sea")))return;
switch(Capture++){
case 0:
    IFileManager::Get().MakeDirectory(*Dir,true);
    if(!Assert(Original()&&F.Focus==83&&!Explorer,TEXT("ordinary setup")))return;
    OriginalRun=Simulation.Ledger.RunId();Rate=3.;
    Simulation.Seek(9600.25);Simulation.Render();
    Act(EKeys::F5);break;
case 1:
    AudioCursor=HeardTick;
    Click(TEXT("LifeNode104"));break;
case 2:
    if(!Assert(M->State.Selected==104&&Find(TEXT("LifeSiblings")),TEXT("life card")))return;
    Click(TEXT("LifeSiblings"));break;
case 3:
    if(!Assert(Group&&Group->Parent==83&&Group->Members.size()==3&&Person(104)&&Person(115)&&Person(119)&&
        Person(104)->Decisions==241&&Person(104)->Lessons==3&&Person(115)->Decisions==113&&Person(115)->Lessons==7&&
        Person(119)->Observed&&Person(119)->Decisions==49&&!Person(119)->Lessons&&
        FMath::Abs(Person(115)->Step()-.03718796)<.000001&&Person(115)->HasTurn()&&
        FMath::Abs(Person(115)->Preference+.00492917)<.000001,TEXT("three children of Willa")))return;
    Key(EKeys::F7);
    if(!Assert(!Mapping()&&!SettingsMenu,TEXT("map shortcuts isolated")))return;
    CompareFrame(TEXT("01-siblings"));break;
case 4: Click(TEXT("LifeSize"));break;
case 5: Picture(TEXT("02-large"));break;
case 6: Click(TEXT("LifeSize"));break;
case 7:
    if(!Assert(Group&&M->Zoom==2&&M->State.ComparisonPage==0,TEXT("large first page")))return;
    Click(TEXT("SiblingsNext"));break;
case 8:
    if(!Assert(Group&&M->State.ComparisonPage==1&&Person(119),TEXT("older subject pinned")))return;
    Key(EKeys::PageDown);break;
case 9:{
    const auto Area=StaticCastSharedPtr<SScrollBox>(Find(TEXT("SiblingRows")));
    if(!Assert(Area&&Area->GetScrollOffset()>0,TEXT("keyboard scroll")))return;
    Picture(TEXT("03-double"));break;
}
case 10: Key(EKeys::Left);break;
case 11:
    if(!Assert(M->State.ComparisonPage==0,TEXT("page left")))return;
    Click(TEXT("LifeSize"));break;
case 12: Key(EKeys::F1);break;
case 13: Key(EKeys::Escape);break;
case 14:
    if(!Assert(Group&&M->Zoom==0&&Find(TEXT("SiblingRows")),TEXT("help return")))return;
    M->At(8923);break;
case 15:
    if(!Assert(Group&&Group->Members.size()==2&&Person(115)&&Person(115)->Observed&&
        !Person(115)->Decisions&&!Person(115)->HasTurn()&&!Person(119)&&!M->Find(119),TEXT("newborn before a decision")))return;
    CompareFrame(TEXT("04-newborn"));break;
case 16: M->At(8922);break;
case 17:
    if(!Assert(Group&&Group->Members.size()==1&&!M->Find(115),TEXT("later sibling hidden")))return;
    CompareFrame(TEXT("05-single"));break;
case 18: Click(TEXT("LifeLatest"));break;
case 19:
    if(!Assert(Person(119)&&M->State.Tick==9600,TEXT("entry restored")))return;
    M->Select(80);break;
case 20: Key(EKeys::S);break;
case 21:
    if(!Assert(Group&&Person(72)&&Person(72)->Death==8806&&!Person(72)->Observed&&Person(80)&&Person(80)->Observed,
        TEXT("deceased sibling has no current readings")))return;
    CompareFrame(TEXT("06-dead"));break;
case 22: M->At(8805);break;
case 23:
    if(!Assert(Person(72)&&!Person(72)->Death&&Person(72)->Observed&&Person(72)->Decisions>0,TEXT("before death")))return;
    M->At(8806);break;
case 24:
    if(!Assert(Person(72)&&Person(72)->Death==8806&&!Person(72)->Observed,TEXT("death boundary")))return;
    Key(EKeys::Escape);break;
case 25:
    if(!Assert(Group&&Group->Tick==8805&&M->State.Selected==80,TEXT("back one cursor")))return;
    Click(TEXT("LifeFamily"));break;
case 26:
    if(!Assert(!Group&&M->State.Tick==8805&&M->State.Selected==80,TEXT("tree return")))return;
    Key(EKeys::F5);break;
case 27:
    if(!Assert(!Explorer&&!SettingsMenu&&!bFreeze&&Untouched(),TEXT("fractional cursor, focus, sound and speed")))return;
    Act(EKeys::F7);
    if(!Assert(Mapping()&&bFreeze&&Untouched(),TEXT("Places after siblings")))return;
    Act(EKeys::Escape);
    if(!Assert(!Mapping()&&!SettingsMenu&&!bFreeze&&Untouched(),TEXT("close Places")))return;
    // The explicit visit to #83 can still own the lens after Places closes.
    if (WatchMode() == LumeWatch::EMode::Follow)
    {
        Act(EKeys::Escape);
        if (!Assert(WatchMode() == LumeWatch::EMode::FreeRoam && !SettingsMenu && !bFreeze && Untouched(),
                    TEXT("release follow after siblings"))) return;
    }
    Act(EKeys::Escape);
    if (!Assert(SettingsMenu && bFreeze && Untouched(), TEXT("open settings after siblings"))) return;
    Act(EKeys::Q);
    if(!Assert(SettingsMenu&&ExitWindow>0.f&&bFreeze&&Untouched(),TEXT("quit confirmation after siblings")))return;
    Act(EKeys::Escape);Act(EKeys::Escape);
    if(!Assert(!SettingsMenu&&!bFreeze&&Untouched(),TEXT("cancel quit and leave settings")))return;
    OpenExplorer(41,false);Explorer->Model->At(4548);break;
case 28: Key(EKeys::S);break;
case 29:
    if(!Assert(Group&&M->State.Tick<M->Oldest&&Person(41)&&!Person(41)->Death&&!Person(41)->Observed&&
        !M->Find(57)&&Untouched(),TEXT("outside rewind")))return;
    CompareFrame(TEXT("07-record"));break;
case 30: Key(EKeys::F5);break;
case 31:
    if(!Assert(!Explorer&&Untouched(),TEXT("records preserved")))return;
    Visit(70020,11520,false,true);OpenExplorer(54,false);Explorer->Model->At(7930);break;
case 32: Key(EKeys::S);break;
case 33:
    if(!Assert(Group&&Group->Era==2&&!Group->Parent&&Group->Members.size()==1&&Person(54)&&
        Person(54)->Entered==7930&&Person(54)->Birth==7576,TEXT("independent founders")))return;
    CompareFrame(TEXT("08-founder"));break;
case 34: M->At(7929);break;
case 35:
    if(!Assert(M&&!Group&&!M->Find(54)&&!M->State.bSiblings,TEXT("era boundary")))return;
    Key(EKeys::F5);break;
case 36:
    if(!Assert(!Explorer,TEXT("close second sea")))return;
    Visit(709,9600,false,true,true);OpenExplorer(68,false);break;
case 37: Click(TEXT("LifeSiblings"));break;
case 38:
    if(!Assert(Group&&Group->Social&&Group->Parent==52&&Person(68)&&Person(73)&&
        Person(68)->Lessons==5&&Person(73)->Lessons==3&&SocialWorld(),TEXT("Second Nature siblings")))return;
    CompareFrame(TEXT("09-social"));break;
case 39: Key(EKeys::Escape);break;
case 40:
    if(!Assert(M&&!Group&&M->State.Selected==68&&M->State.Tick==9600,TEXT("family restored")))return;
    Key(EKeys::M);break;
case 41:
    if(!Assert(M&&M->Social&&M->Social->id==68&&SocialWorld(),TEXT("social memory still available")))return;
    Key(EKeys::F5);break;
case 42:
    if(!Assert(!Explorer&&SocialWorld(),TEXT("social world unchanged")))return;
    Visit(709,9600,false,true);Choose(83);Act(EKeys::Left);
    OpenExplorer(104,false);break;
case 43: Key(EKeys::S);break;
case 44:
    if(!Assert(Group&&M->Entry==9440&&Group->Tick==9440&&!M->Find(121),TEXT("rewind ceiling")))return;
    Key(EKeys::F5);break;
default:{
    if(!Assert(!Explorer&&Simulation.InPast()&&F.Tick==9440&&Simulation.Present()==9600,TEXT("return to rewind")))return;
    Act(EKeys::End);
    if(!Assert(Original()&&Simulation.Library().IsEmpty(),TEXT("live continuation and no saves")))return;
    const FString Report=TEXT("LUMEN_SIBLINGS_DONE seed=709 world=3312381551 tide=3506400662 frames=9");
    FFileHelper::SaveStringToFile(Report,*(Dir/TEXT("Siblings.txt")));
    UE_LOG(LogTemp,Display,TEXT("%s"),*Report);
    FPlatformMisc::RequestExit(false);
}}

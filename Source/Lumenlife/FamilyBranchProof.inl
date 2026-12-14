// Continue after the original geometry checks. Keep their 165 samples and
// 23 pictures intact. Optional extra pictures use distinct filenames.
static int32 BranchStep=0;
if(!Assert(M&&Explorer->Window&&Exploring()&&Original()&&bFreeze&&F.Focus==83&&
    Simulation.Cursor()==9600.25&&Lens->GetComponentTransform().Equals(Explorer->Lens)&&
    Lens->FieldOfView==Explorer->Fov,TEXT("branch changed the sea or lens")))return;
const auto Focused=[&](const TCHAR* Tag){
    const auto Widget=Find(Tag);
    return Widget&&Widget==Slate.GetKeyboardFocusedWidget();
};
const auto Dates=[&](const TCHAR* Tag,const TCHAR* Expected){
    const auto Label=Find(Tag);
    return Label&&Label->GetType()==FName(TEXT("STextBlock"))&&
        StaticCastSharedPtr<STextBlock>(Label)->GetText().ToString()==Expected;
};
const bool Pictures=FParse::Param(FCommandLine::Get(),TEXT("LumeBranchPictures"));
const auto& Page=M->State;
switch(BranchStep++){
case 0:
    if(!Assert(M->Zoom==2&&Page.Selected==83,TEXT("double-size family entry")))return;
    Click(TEXT("LifeLinear"));
    break;
case 1:
    if(!Assert(Page.bLinear&&Focused(TEXT("LifeNode83"))&&Find(TEXT("LifeNode104"))&&
        Dates(TEXT("LifeDates119"),TEXT("Born 9307   ·   Alive")),TEXT("three dated children")))return;
    Click(TEXT("LifePeers"));
    break;
case 2:
    if(!Assert(Focused(TEXT("LifePeers"))&&!Find(TEXT("LifeNode104"))&&
        Dates(TEXT("LifeDates100"),TEXT("Born 8014   ·   Alive")),TEXT("one sibling group")))return;
    if(Pictures)Picture(TEXT("Branch-siblings-large"));
    break;
case 3:
    Click(TEXT("LifeNode100"));
    break;
case 4:
    if(!Assert(Page.Selected==100&&Find(TEXT("LifeNode118")),TEXT("sibling child")))return;
    Key(EKeys::Escape);
    break;
case 5:
    if(!Assert(Page.Selected==83&&Focused(TEXT("LifeNode100")),TEXT("return to sibling")))return;
    Click(TEXT("LifeSize"));
    break;
case 6:
    Click(TEXT("LifeAncestors"));
    break;
case 7:
    if(!Assert(!M->Zoom&&!Find(TEXT("LifeNode8"))&&Dates(TEXT("LifeDates62"),TEXT("Born 5219   ·   Died 8735")),
        TEXT("dated parent and bounded first page")))return;
    if(Pictures)Picture(TEXT("Branch-parents"));
    break;
case 8:
    Click(TEXT("LifeBranchNext"));
    break;
case 9:
    if(!Assert(Page.RelativePage==1&&Dates(TEXT("LifeDates8"),TEXT("Joined 0   ·   Died 2687")),TEXT("founder arrival")))return;
    Click(TEXT("LifeNode8"));
    break;
case 10:
    if(!Assert(Page.Selected==8&&!Find(TEXT("LifeBranchEnded")),TEXT("surviving descendants")))return;
    Click(TEXT("LifeBack"));
    break;
case 11:
    if(!Assert(Page.Selected==83&&Page.RelativePage==1&&Focused(TEXT("LifeNode8")),TEXT("restore ancestor page")))return;
    Click(TEXT("LifeBranchPrev"));
    break;
case 12:
    Click(TEXT("LifeNode62"));
    break;
case 13:
    if(!Assert(Page.Selected==62&&Focused(TEXT("LifeNode62"))&&Find(TEXT("LifeNode83")),TEXT("parent branch")))return;
    Key(EKeys::Down);
    break;
case 14:
    if(!Assert(Page.Selected==83&&Find(TEXT("LifeNode115")),TEXT("keyboard child")))return;
    M->At(6510);
    break;
case 15:
    if(!Assert(Page.Selected==83&&Find(TEXT("LifeBranchEmpty"))&&!Find(TEXT("LifeNode104"))&&
        !Find(TEXT("LifeBranchEnded")),TEXT("no children at birth")))return;
    M->At(6509);
    break;
case 16:
    if(!Assert(Page.Selected==62&&Find(TEXT("LifeBeforeEntry"))&&!M->Find(83)&&
        Dates(TEXT("LifeDates62"),TEXT("Born 5219   ·   Alive")),TEXT("earlier parent without future death")))return;
    if(Pictures)Picture(TEXT("Branch-early"));
    break;
case 17:
    Key(EKeys::Escape);
    break;
case 18:
    if(!Assert(Page.Selected==83&&Page.Tick==6510,TEXT("return to birth")))return;
    Key(EKeys::Escape);
    break;
case 19:
    if(!Assert(Page.Selected==83&&Page.Tick==9600,TEXT("return to entry date")))return;
    Edit(TEXT("LifeSearch"),TEXT("#71"));
    break;
case 20:
    Click(TEXT("LifeRow71"));
    break;
case 21:
    if(!Assert(Page.Selected==71&&Find(TEXT("LifeBranchEnded"))&&Find(TEXT("LifeBranchEmpty"))&&
        Dates(TEXT("LifeDates71"),TEXT("Born 5834   ·   Died 9190")),TEXT("lost branch")))return;
    if(Pictures)Picture(TEXT("Branch-ended"));
    break;
case 22:
    Key(EKeys::Escape);
    break;
case 23:
    if(!Assert(Page.Selected==83&&Page.bLinear&&Page.Filter.Search==TEXT("#71")&&Focused(TEXT("LifeRow71"))&&
        Find(TEXT("LifeNode119"))&&!Find(TEXT("LifeBranchEnded")),TEXT("return from lost branch to filtered row")))return;
    M->At(0);
    break;
case 24:
    if(!Assert(Page.Selected==8&&Focused(TEXT("LifeNode8"))&&Find(TEXT("LifeRecordOnly"))&&
        !Find(TEXT("LifeNode33"))&&Dates(TEXT("LifeDates8"),TEXT("Joined 0   ·   Alive")),TEXT("founder before replay")))return;
    Key(EKeys::O);
    break;
case 25:
    if(!Assert(!Page.bLinear&&Page.Selected==8&&Find(TEXT("LifeNode8")),TEXT("keyboard tree toggle")))return;
    Key(EKeys::Escape);
    break;
case 26:
    if(!Assert(Page.bLinear&&Page.Tick==0&&Focused(TEXT("LifeNode8")),TEXT("restore founder outline")))return;
    if(!Assert(FFileHelper::SaveStringToFile(TEXT("LUMEN_BRANCHES_DONE sea=709 tick=9600 subject=83"),
        *(Dir/TEXT("Branches.txt"))),TEXT("branch receipt")))return;
    BranchStep=0;
    Key(EKeys::F5);
    return;
default:
    Assert(false,TEXT("unexpected branch step"));
    return;
}
--Capture;

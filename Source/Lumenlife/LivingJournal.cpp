#include "Landfall.h"
#include "JournalWords.h"

// Only the read-only history supplies identities, milestones and place names.
// The journal never trains or issues an action to a creature.
void ALumeStage::OpenMemory(int32 Page){
    if(!bJournal||Page<0||Page>=LL_PAGES||bFamily)return;
    const LLMemory Marked=Simulation.Record().marks[Page];
    if(!Marked.tick){Note(TEXT("This has not happened yet"));return;}
    if(Marked.tick<Simulation.Oldest()){
        Note(TEXT("The journal remembers this. Replay keeps the last five minutes."));return;
    }
    const FString Caption=LumeBook::Title(Page,Simulation.Record(),Simulation.Frame.Seed);
    if(Page==LL_LANDFALL&&Landing-96>=Simulation.Oldest()){
        bJournal=false;Replay(true);return;
    }
    bJournal=false;
    SeekForViewer(FMath::Max(Simulation.Oldest(),Marked.tick-38),false);
    const int32 Watch=Simulation.Frame.Get(Marked.a)?Marked.a:Marked.b;
    if(Simulation.Frame.Get(Watch))Choose(Watch);
    Shot=Watch?0:2;Rate=1.;bFreeze=false;Sound();
    Note(TEXT("Replay    /    ")+Caption);FlashTime=4.9f;
}
void ALumeStage::VisitReach()
{
    if(!Simulation.Record().marks[LL_LANDFALL].tick){Note(TEXT("The shore is still unnamed"));return;}
    if(Shot==3){Shot=0;Choose(Simulation.Frame.Focus);}
    else {Shot=3;bCoastCamera=false;bAutoCamera=false;bOpeningControls=false;DiscoveryLeft=0.f;bPanel=false;bJournal=false;bWorks=false;}
    bCut=true;Idle=0.f;bHiddenUI=false;
}

bool ALumeStage::ObserveStories(float Dt)
{
    const LLHistory& H=Simulation.Record();
    const auto& F=Simulation.Frame;
    const int32 Previous=StoryTick;
    StoryTick=H.tick;
    StoryDelay-=Dt;
    if(Previous<0||H.tick<=Previous||Simulation.InPast()||bHiddenUI||bPanel||bJournal||bWorks||AgeFilm>=0.||Shot==2||Shot==3)return false;
    const FLumeBody* Animal=F.Get(F.Focus);
    if(!Animal)return false;
    // The first child's arrival is already covered by the opening.
    if(H.tick<460&&!F.bWild)return false;
    const LLPerson* Focus=Simulation.Person(Animal->Id);
    auto Name=[&](int32 Id){return LumeName(Id,F.Seed);};
    // Prefer a watched event to a world record. Show a single caption even
    // when birth, food and a lesson all happened on the same tick.
    int32 Rank=0;
    FString Head,Story;
    auto Pick=[&](int32 Priority,const FString& Title,const FString& Detail){
        if(Priority<=Rank)return;
        Rank=Priority;Head=Title;Story=Detail;
    };
    if(F.bWild&&StoryDelay<=0.f&&Wild.Captions){
        for(int32 J=F.Beats.Num()-1;J>=0&&F.Beats[J].Tick>Previous;--J){
            const auto& E=F.Beats[J];
            if(E.Kind==LL_PURSUIT)Pick(4,FWildlife::Describe(E,F.Seed),TEXT("A opens the chase in slow motion. F3 plays highlights."));
            if(E.Kind==LL_SCAVENGE)Pick(2,FWildlife::Describe(E,F.Seed),TEXT("Unconsumed tissue slowly feeds the habitat."));
        }
    }
    for(int32 I=0;I<LL_PAGES;I++){
        const auto& M=H.marks[I];
        if(M.tick<=Previous||M.tick<=0||I==LL_LANDFALL)continue;
        Pick(5,LumeBook::Title(I,H,F.Seed),LumeBook::Detail(I,H,F.Seed));
    }
    // At high playback speeds several encounters can pass in one frame.
    // Only attribute a first to a named Lume if that record still matches.
    const LLMaterials& Reeds=Simulation.Sample().materials;
    if(Reeds.firstMove>Previous&&Reeds.movePiece>0&&Reeds.movePiece<=Reeds.count){
        const LLFrond& P=Reeds.pieces[Reeds.movePiece-1];
        const FString Title=P.moveTick==Reeds.firstMove&&P.owner?
            Name(P.owner)+TEXT(" moved a frond"):FString(TEXT("A frond has moved"));
        Pick(6,Title,TEXT("Press B for field notes or X to follow a carrier."));
    }
    if(Reeds.firstTool>Previous)
        Pick(7,TEXT("A patch of shade"),TEXT("A Lume spent less energy where a frond was moved."));
    if(Reeds.firstBuild>Previous)
        Pick(6,TEXT("The first bond"),TEXT("Two wet fronds caught together. Will the bond hold?"));
    if(Reeds.firstRepair>Previous)
        Pick(5,TEXT("Joined again"),TEXT("A frond from a broken bond has caught another."));
    if(Reeds.firstShared>Previous&&Reeds.sharedPiece>0&&Reeds.sharedPiece<=Reeds.count){
        const LLFrond& P=Reeds.pieces[Reeds.sharedPiece-1];
        const FString Detail=P.foreignTick==Reeds.firstShared&&P.foreignUser&&P.maker?
            Name(P.foreignUser)+TEXT(" found shade under a frond ")+Name(P.maker)+TEXT(" moved."):
            FString(TEXT("Another Lume saved energy beneath a moved frond."));
        Pick(8,TEXT("Shade for another"),Detail);
    }
    const int32 Id=F.Focus;
    const int32 Kin=Relative()?Relative()->Id:0;
    for(int32 I=H.total-1;I>=FMath::Max(0,H.total-LL_HISTORY_CAP);--I){
        const LLMemory& E=H.events[I%LL_HISTORY_CAP];
        if(E.tick<=Previous)break;
        if(E.type==LL_BORN&&E.detail>10&&E.detail%5==0&&E.detail==H.generation){
            Pick(2,FString::Printf(TEXT("Generation %d"),E.detail),Name(E.a)+TEXT(" has joined ")+Name(E.b)+TEXT("'s family."));
        }
        if(E.type==LL_BORN&&E.b==Id){
            Pick(11,Name(E.a)+TEXT(" is born"),FString::Printf(TEXT("A child of %s, born into generation %d."),*Name(Id),E.detail));
        }else if(E.type==LL_DIED&&Focus&&E.root==Focus->root&&E.a!=Id){
            bool Child=false;
            for(int32 J=I-1;J>=FMath::Max(0,H.total-LL_HISTORY_CAP);--J){
                const LLMemory& Born=H.events[J%LL_HISTORY_CAP];
                if(Born.type==LL_BORN&&Born.a==E.a){Child=Born.b==Id;break;}
            }
            if(Child||Animal->Parent==E.a){
                const FString Link=Child?TEXT("child"):TEXT("parent");
                Pick(10,Name(E.a)+TEXT(" has died"),FString::Printf(TEXT("%s's %s %s."),*Name(Id),*Link,E.detail?TEXT("reached old age"):TEXT("ran out of energy")));
            }
        }else if(E.type==LL_MEAL&&(E.a==Id||E.a==Kin)){
            Pick(7,Name(E.a)+TEXT(" found a first meal"),E.a==Id?FString(TEXT("Watch the light spread through the body.")):TEXT("Press J to follow ")+Name(E.a)+TEXT("."));
        }else if(E.type==LL_TAUGHT&&(E.b==Id||E.a==Id)){
            bool bNewLesson=true;
            for(int32 J=I-1;J>=FMath::Max(0,H.total-LL_HISTORY_CAP);--J){
                const LLMemory& Last=H.events[J%LL_HISTORY_CAP];
                if(Last.type==LL_TAUGHT&&Last.a==E.a&&Last.b==E.b){bNewLesson=false;break;}
            }
            const LLPerson* Tutor=Simulation.Person(E.b);
            if(E.a==Id&&Tutor&&Tutor->parent&&Tutor->parent==Animal->Parent&&bNewLesson&&
               E.tick-Animal->Birth<16*8&&DiscoveryLeft>0&&Discovery==Name(Animal->Parent)+TEXT(" has died")){
                Observation=Name(E.b)+TEXT(" has just taught ")+Name(Id)+TEXT(", a younger sibling.");
                DiscoveryLeft=7.1f;
            }
            if(bNewLesson)Pick(E.b==Id?6:3,Name(E.a)+TEXT(" copied ")+Name(E.b),
                TEXT("Did the next turn change? Press Z to compare the paths."));
        }else if(E.type==LL_GIFT&&E.a==Id&&StoryDelay<=-10.f){
            Pick(1,Name(Id)+TEXT(" shared energy"),Name(E.b)+TEXT(" received a gift. Watch their energy levels."));
        }else if(E.type==LL_PAIR&&(E.a==Id||E.b==Id)){
            Pick(3,TEXT("A meal for two"),Name(E.a)+TEXT(" and ")+Name(E.b)+TEXT(" opened a food pearl together."));
        }
    }
    if(Rank==0||DiscoveryLeft>0.f||(Rank<5&&StoryDelay>0.f))return false;
    ShowDiscovery(Head,Story);StoryDelay=Rank>4?14.f:21.f;
    return true;
}

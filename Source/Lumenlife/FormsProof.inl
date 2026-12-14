// Launch through the ordinary library, then use the same controls on a
// reproducible sea. Restore the parent mid-grip and follow its next bud.
void ALumeStage::FormsTest()
{
    const FString Dir=FPaths::ConvertRelativePathToFull(FPaths::ProjectSavedDir()/TEXT("FormsStudy"));
    const auto Fail=[&](const TCHAR* Reason){
        const FString Message=FString::Printf(TEXT("Step %d at %d, %s"),Capture,Simulation.Frame.Tick,Reason);
        FFileHelper::SaveStringToFile(Message,*(Dir/TEXT("Failure.txt")));
        UE_LOG(LogTemp,Error,TEXT("%s"),*Message);
        FPlatformMisc::RequestExitWithStatus(false,8);
    };
    if(FScreenshotRequest::IsScreenshotRequested()){Draws=0;return;}
    if(Draws<(Capture?7:60))return;
    if(Blueprint&&!Blueprint->Active()&&Capture!=11){
        if(Draws>750)return Fail(TEXT("Family timeout"));
        return;
    }
    Draws=0;
    auto& Slate=FSlateApplication::Get();
    const auto Press=[&](FKey Key){
        FKeyEvent Event(Key,FModifierKeysState(),0,false,0,0);
        Slate.ProcessKeyDownEvent(Event);Slate.ProcessKeyUpEvent(Event);
    };
    const auto Click=[&](FKey Key){
        for(const auto& Hit:Hits)if(Hit.Key==Key){
            const auto Point=Hit.Area.GetCenter();
            if(PickAction(Point.X,Point.Y)==Key){Act(Key);return true;}
        }
        return false;
    };
    const auto Snap=[&](const TCHAR* Name,bool UI=false){
        FScreenshotRequest::RequestScreenshot(Dir/(FString(Name)+TEXT(".png")),UI,false);
    };
    static FGuid Initial,RestoredRun;
    static uint32 DNA;
    uint32 Digest=0;
    const auto& F=Simulation.Frame;
    if(Capture>=4&&Capture<=16&&(!Simulation.IsBlueprint()||F.Seed!=71038||F.Focus!=47||
       F.Tick!=3857||Simulation.Cursor()!=3857.5||Simulation.Present()!=4699||Simulation.Ledger.RunId()!=Initial||
       Simulation.StateHash()!=980691589u||!Simulation.BlueprintHash(Digest)||Digest!=3923767216u||
       !bFreeze||!F.Get(47)||F.Get(47)->Holding!=157))return Fail(TEXT("Parent cursor changed"));
    switch(Capture++){
    case 0:
        IFileManager::Get().MakeDirectory(*Dir,true);
        if(Simulation.IsBlueprint()||F.Rules!=LL_RULE_WILD)return Fail(TEXT("Wild default"));
        Act(EKeys::Home);break;
    case 1:
        if(!Click(EKeys::E)||!Simulation.IsBlueprint()||bLibrary)return Fail(TEXT("Endless Forms entry"));
        if(!VisitYael())return Fail(TEXT("Guided start"));
        Simulation.Seek(4699);Simulation.Render();Choose(52);bFreeze=true;
        if(Simulation.StateHash()!=4223637421u||!Simulation.BlueprintHash(DNA)||DNA!=1068889018u)
            return Fail(TEXT("Child state"));
        break;
    case 2:
        Snap(TEXT("Child"));break;
    case 3:
        Initial=Simulation.Ledger.RunId();
        Simulation.Seek(3857.5);Simulation.Render();Choose(47);break;
    case 4:
        if(!F.Get(47)->bHasShoreGrip||!F.Get(47)->bHasShoreBody)return Fail(TEXT("Missing developed hand"));
        Snap(TEXT("Held"));break;
    case 5:Act(EKeys::Home);break;
    case 6:
        if(!Click(EKeys::E)||ReplaceAction!=EKeys::E)return Fail(TEXT("Unsaved change"));
        Snap(TEXT("Confirm"));break;
    case 7:
        Act(EKeys::Escape);Act(EKeys::Home);Act(EKeys::F5);break;
    case 8:
        if(!Exploring())return Fail(TEXT("Family entry"));
        Press(EKeys::B);break;
    case 9:
        if(!Exploring()||!Explorer->Model->bShowGrips||!Explorer->Model->State.bBodies)
            return Fail(TEXT("Bodies entry"));
        Snap(TEXT("Bodies"),true);break;
    case 10:Press(EKeys::U);break;
    case 11:
        if(!Blueprint||Blueprint->Active())return Fail(TEXT("Reading"));
        Act(EKeys::Escape);break;
    case 12:
        if(Blueprint||!Exploring())return Fail(TEXT("Cancellation"));
        Press(EKeys::U);break;
    case 13:
        if(!Blueprint||!Blueprint->Bodies()||Blueprint->Archived()||Blueprint->Id()!=47||
           Blueprint->Sea().Rules!=LL_RULE_BLUEPRINT||Blueprint->Enabled(LumeBlueprint::EKey::I))
            return Fail(TEXT("Unexpected recording"));
        Snap(TEXT("Inherited"));break;
    case 14:
        Act(EKeys::A);break;
    case 15:
        if(!Blueprint||Blueprint->Grip().Tick!=3857||Blueprint->Grip().Released||
           Blueprint->Grip().Growth.From!=.0625f||Blueprint->Grip().Growth.To!=0||
           Blueprint->Grip().Growth.Copy.Result!=LumeBlueprint::EResult::Miss||!Click(EKeys::G)||
           !Blueprint->Growing())return Fail(TEXT("Suppression"));
        Snap(TEXT("Neutral"));break;
    case 16:Act(EKeys::End);break;
    case 17:
        if(Blueprint||!Exploring())return Fail(TEXT("Return"));
        Press(EKeys::F5);break;
    case 18:
        if(Explorer||Simulation.Export().IsEmpty()||Simulation.Library().Num()!=1)
            return Fail(TEXT("Held save"));
        Act(EKeys::Home);Act(EKeys::R);Act(EKeys::Enter);break;
    case 19:
        if(!Simulation.IsBlueprint()||F.Seed!=71038||Simulation.Present()!=0||Initial==Simulation.Ledger.RunId())
            return Fail(TEXT("Restart"));
        Act(EKeys::Home);break;
    case 20:
        if(!bLibrary||Seas.Num()!=1||Seas[0].Rules!=LL_RULE_BLUEPRINT)return Fail(TEXT("Forms listing"));
        Snap(TEXT("Save"));break;
    case 21:
        Act(EKeys::Enter);
        if(!Simulation.IsBlueprint()||F.Tick!=3857||!F.Get(47)||F.Focus!=47||F.Get(47)->Holding!=157||
           !bFreeze||Simulation.StateHash()!=980691589u||!Simulation.BlueprintHash(Digest)||Digest!=3923767216u)
            return Fail(TEXT("Restored grip"));
        RestoredRun=Simulation.Ledger.RunId();
        Simulation.Seek(3894);Simulation.Render();break;
    case 22:
        if(!F.Get(47)||F.Get(47)->Holding||Simulation.StateHash()!=713265064u)return Fail(TEXT("Release"));
        Snap(TEXT("Released"));break;
    case 23:{
        Simulation.Seek(4699);Simulation.Render();Choose(52);
        LLBlueprintBirth B{};
        if(Initial==RestoredRun||RestoredRun!=Simulation.Ledger.RunId()||Simulation.StateHash()!=4223637421u||
           !Simulation.BlueprintHash(Digest)||Digest!=DNA||!Simulation.Ledger.ReadInstruction(52,4699,B)||
           B.origin!=39||B.parent!=47||B.birth!=4133||B.units!=2)return Fail(TEXT("Continued inheritance"));
        Act(EKeys::F5);break;
    }
    case 24:Press(EKeys::B);break;
    case 25:Press(EKeys::U);break;
    case 26:
        if(!Blueprint||Blueprint->Id()!=52||Blueprint->Family().Count!=3||
           Blueprint->Family().Members[2].Id!=39)return Fail(TEXT("Restored branch"));
        Snap(TEXT("Line"));break;
    case 27:Act(EKeys::Escape);break;
    case 28:Press(EKeys::F5);break;
    case 29:
        if(Explorer||Blueprint||Simulation.StateHash()!=4223637421u||Simulation.Library().Num()!=1)
            return Fail(TEXT("Player return"));
        if(!FFileHelper::SaveStringToFile(TEXT("PASS FORMS"),*(Dir/TEXT("Verified.txt"))))return Fail(TEXT("Output"));
        FPlatformMisc::RequestExitWithStatus(false,0);break;
    default:break;
    }
}

// Exercise both routes with the player stopped two ticks before a release.
void ALumeStage::BlueprintTest()
{
    const FString Dir=FPaths::ConvertRelativePathToFull(FPaths::ProjectSavedDir()/TEXT("BlueprintStudy"));
    const auto Fail=[&](const TCHAR* Why){
        const FString Message=FString::Printf(TEXT("Step %d, tick %d, %s"),Capture,Blueprint?Blueprint->Tick():-1,Why);
        FFileHelper::SaveStringToFile(Message,*(Dir/TEXT("Failure.txt")));
        UE_LOG(LogTemp,Error,TEXT("%s"),*Message);
        FPlatformMisc::RequestExitWithStatus(false,8);
    };
    if(FScreenshotRequest::IsScreenshotRequested()){Draws=0;return;}
    if(Draws<(Capture?6:60))return;
    if((Blueprint&&!Blueprint->Active()&&Capture!=2)||(BlueprintLine&&!BlueprintLine->Ready())){
        if(Draws>700)return Fail(TEXT("Family read timed out"));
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
    static FGuid Run;
    static uint32 World,Tide;
    static FTransform Original;
    static TWeakPtr<SWidget> Sheet;
    static int32 InheritanceStep=0;
    if(Capture&&(Simulation.Cursor()!=5505.375||Simulation.Present()!=5507||Simulation.Frame.Focus!=56||
       Simulation.StateHash()!=World||Simulation.TideHash()!=Tide||Simulation.Ledger.RunId()!=Run||
       !bFreeze||Rate!=3.))return Fail(TEXT("Host changed"));
    if(((Capture>=4&&Capture<=18)||(Capture>=23&&Capture<=25))&&(!Blueprint||!Blueprint->Active()))
        return Fail(TEXT("Missing comparison"));
    if(Capture==16){
        switch(InheritanceStep++){
        case 0:
            if(!Click(EKeys::I)||!BlueprintLine)return Fail(TEXT("Study entry"));
            return;
        case 1:
            if(!BlueprintLine||BlueprintEvent||BlueprintLine->Pickup(0)->picked!=157||
               BlueprintLine->Outcome(0)->Released!=3894)return Fail(TEXT("Inherited grip"));
            Snap(TEXT("Inherited"));return;
        case 2:
            if(!Click(EKeys::Two)||BlueprintEvent!=1||!BlueprintLine||BlueprintLine->Pickup(1)->picked||
               BlueprintLine->Pickup(1)->comparison.winner!=111)return Fail(TEXT("Inherited miss"));
            Snap(TEXT("Child"));return;
        case 3:Act(EKeys::Escape);return;
        default:
            if(BlueprintLine||!Blueprint->Matched()||!Blueprint->Bodies()||Blueprint->Tick()!=5507)
                return Fail(TEXT("Study return"));
        }
    }
    switch(Capture++){
    case 0:
        IFileManager::Get().MakeDirectory(*Dir,true);
        Visit(71038,5507,false,true,false,LL_RULE_WORKING_SHORE_V1);
        Simulation.Seek(5505.375);Simulation.Render();Choose(56);
        Rate=3.;bFreeze=true;
        Run=Simulation.Ledger.RunId();World=Simulation.StateHash();Tide=Simulation.TideHash();
        Act(EKeys::Home);break;
    case 1:
        if(!bLibrary)return Fail(TEXT("Home"));
        Snap(TEXT("Menu"));break;
    case 2:
        Act(EKeys::U);
        if(!Blueprint||Blueprint->Active())return Fail(TEXT("Loading"));
        Act(EKeys::Escape);break;
    case 3:
        Original=Lens->GetComponentTransform();
        if(Blueprint||!Click(EKeys::U))return Fail(TEXT("Cancel and reopen"));
        break;
    case 4:
        if(!Blueprint->Archived()||Blueprint->Tick()!=5302||Blueprint->Id()!=56||Blueprint->Piece()||
           Blueprint->Grip().Tick||Blueprint->Attempt().Piece!=68||Blueprint->Attempt().Pressure>=0)
            return Fail(TEXT("Pre-grip state"));
        Snap(TEXT("Before"));break;
    case 5:Act(EKeys::Right);break;
    case 6:
        if(Blueprint->Grip().Tick!=5303||Blueprint->Piece()!=68||Blueprint->Grip().Released)
            return Fail(TEXT("Juvenile grip"));
        Snap(TEXT("Young"));break;
    case 7:Act(EKeys::A);Act(EKeys::Left);break;
    case 8:
        if(Blueprint->Tick()!=5504||Blueprint->Piece()||Blueprint->Observed(0,true)||
           Blueprint->Attempt().Test.Original.Result!=LumeBlueprint::EResult::Miss||
           Blueprint->Attempt().Test.Copy.Result!=LumeBlueprint::EResult::SameReed)
            return Fail(TEXT("Mature miss"));
        Snap(TEXT("Miss"));break;
    case 9:
        if(!Click(EKeys::C)||!Blueprint->Comparing())return Fail(TEXT("Parent reach"));
        Snap(TEXT("KitReach"));break;
    case 10:
        Act(EKeys::G);
        if(!Blueprint->Growing()||Blueprint->Tick()!=5504)return Fail(TEXT("Growth comparison"));
        Snap(TEXT("Growth"));break;
    case 11:Act(EKeys::Right);break;
    case 12:
        if(Blueprint->Grip().Tick!=5505||Blueprint->Piece()!=55||Blueprint->Grip().Released||
           Blueprint->Grip().Test.Donor!=51||Blueprint->Comparing())return Fail(TEXT("Mature grip"));
        Snap(TEXT("Adult"));break;
    case 13:Act(EKeys::V);Act(EKeys::R);break;
    case 14:
        if(!Blueprint->Overhead()||Blueprint->Tick()!=5507||Blueprint->Piece()||Blueprint->Grip().Released!=5507)
            return Fail(TEXT("Release"));
        Snap(TEXT("Release"));break;
    case 15:
        Act(EKeys::B);Act(EKeys::M);
        if(!Blueprint->Matched()||Blueprint->Family().Count!=3)return Fail(TEXT("Matched family"));
        Snap(TEXT("Matched"));break;
    case 16:Act(EKeys::Three);break;
    case 17:
        if(Blueprint->Id()!=46||Blueprint->Grip().Tick!=3854||Blueprint->Piece()!=76)
            return Fail(TEXT("Grandparent"));
        Snap(TEXT("Uma"));break;
    case 18:Act(EKeys::Escape);break;
    case 19:
        if(Blueprint||BlueprintStudy||!bLibrary||!Original.Equals(Lens->GetComponentTransform()))
            return Fail(TEXT("Home return"));
        Act(EKeys::Home);Act(EKeys::F5);break;
    case 20:
        if(!Exploring())return Fail(TEXT("Family"));
        Press(EKeys::B);break;
    case 21:
        if(!Explorer||!Explorer->Model->State.bBodies||!Explorer->Window)return Fail(TEXT("Bodies"));
        Sheet=Explorer->Window;
        Snap(TEXT("Bodies"),true);break;
    case 22:
        if(!Explorer||!Explorer->Window||!ClickLife(Slate,Locate(Explorer->Window.ToSharedRef(),TEXT("BodyGrips"))))
            return Fail(TEXT("Grips button"));
        break;
    case 23:
        if(Blueprint->Archived()||!Blueprint->Bodies()||Blueprint->Tick()!=5505)return Fail(TEXT("Live cut"));
        Snap(TEXT("Live"));break;
    case 24:Act(EKeys::A);break;
    case 25:
        if(Blueprint->Grip().Tick!=5505||Blueprint->Grip().Released||Blueprint->Enabled(LumeBlueprint::EKey::Right))
            return Fail(TEXT("Future visible"));
        Act(EKeys::End);break;
    case 26:
        if(Blueprint||!Exploring()||Explorer->Window!=Sheet.Pin()||Explorer->Model->State.Selected!=56)
            return Fail(TEXT("Sheet return"));
        Press(EKeys::F5);break;
    case 27:
        if(Explorer||!Simulation.Library().IsEmpty())return Fail(TEXT("Exit"));
        if(!FFileHelper::SaveStringToFile(TEXT("PASS BLUEPRINT"),*(Dir/TEXT("Verified.txt"))))
            return Fail(TEXT("Output"));
        FPlatformMisc::RequestExitWithStatus(false,0);break;
    default:break;
    }
}

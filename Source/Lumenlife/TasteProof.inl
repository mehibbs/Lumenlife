// Stop the live rule one tick before the first altered meal in this
// sea. The world and tide still match the unmodified growing hand.
bool ALumeStage::VisitBram()
{
    Visit(71038u,1001,false,true,false,LL_RULE_TASTE);
    const auto& F=Simulation.Frame;
    const auto* Body=F.Get(32);
    if(F.Rules!=LL_RULE_TASTE||!Body||Body->Parent!=29||Body->DietUnits!=-1||
       Body->Flecks||Body->Grains||Simulation.StateHash()!=3593752462u||
       Simulation.TideHash()!=200513332u)return false;
    bool Grain=false;
    for(const auto& Light:F.Food){
        if(Light.Profile==811&&FMath::Abs(Light.Position.X-8831.46423)<.01&&
           FMath::Abs(Light.Position.Y-6360.87646)<.01)Grain=true;
    }
    if(!Grain)return false;
    Choose(32);Shot=0;Pitch=56.;Zoom=9.;Rate=.25;bFreeze=true;bAutoCamera=false;
    bPanel=true;
    Sound();
    Note(TEXT("Bram   /   Space to watch the first grain   /   Home then F to compare meals"));
    return true;
}

void ALumeStage::TasteTest()
{
    const FString Dir=FPaths::ConvertRelativePathToFull(FPaths::ProjectSavedDir()/TEXT("TasteStudy"));
    const auto Fail=[&](const TCHAR* Reason){
        const FString Message=FString::Printf(TEXT("Step %d at %d, %s"),Capture,Simulation.Frame.Tick,Reason);
        FFileHelper::SaveStringToFile(Message,*(Dir/TEXT("Failure.txt")));
        UE_LOG(LogTemp,Error,TEXT("%s"),*Message);
        FPlatformMisc::RequestExitWithStatus(false,8);
    };
    if(FScreenshotRequest::IsScreenshotRequested()){Draws=0;return;}
    if(Draws<(Capture?7:60))return;
    if(Blueprint&&!Blueprint->Active()){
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
    const auto Snap=[&](const TCHAR* Name){
        FScreenshotRequest::RequestScreenshot(Dir/(FString(Name)+TEXT(".png")),false,false);
    };
    static FGuid Initial;
    static uint32 Start,After,Future;
    const auto& F=Simulation.Frame;
    const auto Check=[&](int Tick,int Flecks,int Grains){
        const auto* B=F.Get(32);
        return B&&F.Seed==71038&&F.Tick==Tick&&F.Rules==LL_RULE_TASTE&&B->Parent==29&&
            B->DietUnits==-1&&!B->ParentDietUnits&&B->Flecks==Flecks&&B->Grains==Grains&&
            FMath::Abs(B->FleckEnergy-9.828238f*Flecks)<.00002f&&
            FMath::Abs(B->GrainEnergy-10.044597f*Grains)<.00002f;
    };
    const auto Go=[&](double T){Simulation.Seek(T);Simulation.Render();Choose(32);};
    uint32 Current=0;
    switch(Capture++){
    case 0:
        IFileManager::Get().MakeDirectory(*Dir,true);
        if(F.Rules!=LL_RULE_WILD)return Fail(TEXT("Wild default"));
        Act(EKeys::Home);break;
    case 1:
        if(!Click(EKeys::J)||F.Rules!=LL_RULE_TASTE||bLibrary)return Fail(TEXT("Two Lights entry"));
        if(!VisitBram()||!Check(1001,0,0)||!Simulation.TasteHash(Start)||Start!=3280616227u)return Fail(TEXT("Bram"));
        Initial=Simulation.Ledger.RunId();
        if(FParse::Param(FCommandLine::Get(),TEXT("LumeTasteLarge")))ExplorerZoom=2;
        break;
    case 2:{
        int Flecks=0,Grains=0;
        for(const auto& P:F.Food){
            if(P.Type==2){if(P.Profile||P.SourceId)return Fail(TEXT("Pearl marked"));continue;}
            if(P.Profile==37&&P.SourceId==17&&P.PartA==900)++Flecks;
            else if(P.Profile==811&&P.SourceId==439&&P.PartA==100)++Grains;
            else return Fail(TEXT("Unknown profile"));
        }
        if(!Flecks||!Grains||!bFreeze||!bPanel)return Fail(TEXT("Light supply"));
        Snap(TEXT("Bram"));break;
    }
    case 3:
        Go(1002);
        if(!Check(1002,0,1)||!Simulation.TasteHash(After)||After!=874508958u||
           Simulation.StateHash()!=1655843010u)return Fail(TEXT("First grain"));
        break;
    case 4:Snap(TEXT("Grain"));break;
    case 5:
        Go(1187);
        if(!Check(1187,0,1))return Fail(TEXT("Used the earlier recording"));
        Go(1188);
        if(!Check(1188,0,2))return Fail(TEXT("Second grain"));
        Go(1193);
        if(!Check(1193,1,2)||!Simulation.TasteHash(Future)||Future!=3960363673u||
           Simulation.StateHash()!=306818601u)return Fail(TEXT("Two profiles"));
        break;
    case 6:Snap(TEXT("Both"));break;
    case 7:
        Go(1001.5);
        if(!Check(1001,0,0)||!Simulation.TasteHash(Current)||Current!=Start)return Fail(TEXT("Future meal visible"));
        Go(1002);
        if(!Check(1002,0,1)||!Simulation.TasteHash(Current)||Current!=After)return Fail(TEXT("Rewind"));
        Act(EKeys::I);Act(EKeys::Home);break;
    case 8:
        if(!Click(EKeys::J)||ReplaceAction!=EKeys::J)return Fail(TEXT("Replacement guard"));
        Snap(TEXT("Confirm"));break;
    case 9:
        Act(EKeys::Escape);Act(EKeys::Home);Act(EKeys::F5);break;
    case 10:Press(EKeys::B);break;
    case 11:
        if(!Exploring()||!Explorer->Model->bShowGrips||!Explorer->Model->State.bBodies)
            return Fail(TEXT("Family entry"));
        Press(EKeys::U);break;
    case 12:
        if(!Blueprint||!Blueprint->Bodies()||Blueprint->Id()!=32||Blueprint->Sea().Rules!=LL_RULE_TASTE||
           Blueprint->Family().Count!=2||Blueprint->Family().Members[1].Id!=29)
            return Fail(TEXT("Family growth"));
        Snap(TEXT("Family"));break;
    case 13:Act(EKeys::End);break;
    case 14:
        if(Blueprint||!Exploring())return Fail(TEXT("Back to family"));
        Press(EKeys::F5);break;
    case 15:
        if(Explorer||!Check(1002,0,1)||!Simulation.TasteHash(Current)||Current!=After||
           Simulation.Export().IsEmpty()||Simulation.Library().Num()!=1)return Fail(TEXT("Save before second grain"));
        Act(EKeys::Home);Act(EKeys::R);Act(EKeys::Enter);break;
    case 16:
        if(F.Rules!=LL_RULE_TASTE||F.Seed!=71038||Simulation.Present()||Simulation.Ledger.RunId()==Initial)
            return Fail(TEXT("Restart"));
        Act(EKeys::Home);break;
    case 17:
        if(Seas.Num()!=1||Seas[0].Rules!=LL_RULE_TASTE||!bLibrary)return Fail(TEXT("Save listing"));
        Snap(TEXT("Save"));break;
    case 18:
        Act(EKeys::Enter);
        if(!bFreeze||!Check(1002,0,1)||F.Focus!=32||!Simulation.TasteHash(Current)||Current!=After)
            return Fail(TEXT("Restore"));
        Go(1187);
        if(!Check(1187,0,1))return Fail(TEXT("Second grain too early after restore"));
        Go(1188);
        if(!Check(1188,0,2))return Fail(TEXT("Second grain after restore"));
        Go(1193);
        if(!Check(1193,1,2)||!Simulation.TasteHash(Current)||Current!=Future)return Fail(TEXT("Continue"));
        if(!FFileHelper::SaveStringToFile(TEXT("PASS TASTE"),*(Dir/TEXT("Verified.txt"))))return Fail(TEXT("Output"));
        FPlatformMisc::RequestExitWithStatus(false,0);break;
    default:break;
    }
}

// Exercise the public observation paths, including genuine Slate clicks and
// the exact same save verification used when continuing a player's sea.
void ALumeStage::SocialTest()
{
    if(FScreenshotRequest::IsScreenshotRequested()||Draws<7)return;
    Draws=0;
    const FString Dir=FPaths::ConvertRelativePathToFull(FPaths::ProjectSavedDir()/TEXT("Social"));
    IFileManager::Get().MakeDirectory(*Dir,true);
    const auto Fail=[&](const TCHAR* Reason){
        const FString Why=FString::Printf(TEXT("Step %d failed at %s"),Capture-1,Reason);
        FFileHelper::SaveStringToFile(Why,*(Dir/TEXT("Failure.txt")));
        UE_LOG(LogTemp,Error,TEXT("LUMEN_SOCIAL_FAILED %s"),*Why);
        FPlatformMisc::RequestExitWithStatus(false,9);
    };
    const auto Picture=[&](const TCHAR* Name){
        FScreenshotRequest::RequestScreenshot(Dir/(FString(Name)+TEXT(".png")),true,false);
    };
    FSlateApplication& Slate=FSlateApplication::Get();
    const auto Click=[&](const TCHAR* Tag){
        if(!Explorer||!Explorer->Window||!ClickLife(Slate,Locate(Explorer->Window.ToSharedRef(),Tag)))Fail(Tag);
    };
    const auto Key=[&](FKey K){
        FKeyEvent Event(K,FModifierKeysState(),0,false,0,0);
        Slate.ProcessKeyDownEvent(Event);Slate.ProcessKeyUpEvent(Event);
    };
    auto M=Explorer?Explorer->Model.ToSharedPtr():TSharedPtr<FLifeExplorer>();
    const auto& F=Simulation.Frame;
    const auto Otis=[&]{
        return F.Seed==709&&F.Tick==1744&&Simulation.StateHash()==2698317306u&&
               Simulation.TideHash()==1883847961u&&Simulation.SocialHash()==176570252u;
    };
    switch(Capture++){
    case 0:
        if(!Otis()||F.Focus!=1||!Simulation.HasSocialMemory())return Fail(TEXT("native reference"));
        Rate=3.;bPanel=true;break;
    case 1: Picture(TEXT("01-inspect"));break;
    case 2: Act(EKeys::F10);break;
    case 3:{
        if(!M||!M->Social||!bFreeze||!Otis()||M->SocialPeer!=2)return Fail(TEXT("open memory"));
        const LLSocialView& V=*M->Social;
        if(V.id!=1||V.neighbour!=2||V.decision!=1744||V.count!=5)return Fail(TEXT("last decision"));
        bool Found=false;
        for(const LLSocialMemory& R:V.peers)if(R.id==2)
            Found=R.returns==4&&R.first==190&&FMath::Abs(R.received-3.13)<.01&&FMath::Abs(R.lost-17.68)<.01;
        if(!Found)return Fail(TEXT("two different kinds of encounter"));
        Picture(TEXT("02-otis"));break;
    }
    case 4: Click(TEXT("SocialPeer1"));break;
    case 5:
        if(!M||!M->Social||M->SocialPeer!=M->Social->peers[1].id||M->Social->neighbour!=2)return Fail(TEXT("independent selection"));
        Picture(TEXT("03-peer"));break;
    case 6: Click(TEXT("LifeSize"));break;
    case 7: Picture(TEXT("04-large"));break;
    case 8: Click(TEXT("LifeSize"));break;
    case 9: Click(TEXT("SocialPane0"));break;
    case 10: Picture(TEXT("05-neighbours"));break;
    case 11: Click(TEXT("SocialPane1"));break;
    case 12: Key(EKeys::PageDown);break;
    case 13: Picture(TEXT("06-encounters"));break;
    case 14: Click(TEXT("SocialPane2"));break;
    case 15: Picture(TEXT("07-decision"));break;
    case 16: Click(TEXT("LifeSize"));break;
    case 17: Key(EKeys::F1);break;
    case 18: Key(EKeys::Escape);break;
    case 19: Click(TEXT("SocialBack"));break;
    case 20:
        if(!M||M->Social||M->State.Selected!=1||!Otis())return Fail(TEXT("return to family"));
        Picture(TEXT("08-family"));break;
    case 21: Click(TEXT("LifeSocial"));break;
    case 22:
        if(!M||!M->Social||M->SocialPeer!=2)return Fail(TEXT("card button"));
        Key(EKeys::Escape);break;
    case 23: if(!M)return Fail(TEXT("keyboard focus"));M->At(0);break;
    case 24: Key(EKeys::M);break;
    case 25:
        if(!M||!M->Social||M->Social->id!=1||M->Social->count||M->Social->decision||!Otis())return Fail(TEXT("empty memory at birth"));
        Picture(TEXT("09-founder"));break;
    case 26: Key(EKeys::Escape);break;
    case 27:
        if(!M)return Fail(TEXT("family history"));
        M->At(1726);break;
    case 28: Key(EKeys::M);break;
    case 29:{
        if(!M||!M->Social||M->Social->decision!=1726||M->Social->neighbour!=2)return Fail(TEXT("earlier decision"));
        bool Found=false;
        for(const auto& R:M->Social->peers)if(R.id==2)Found=FMath::Abs(R.lost-8.47)<.01;
        if(!Found||!Otis())return Fail(TEXT("later drain hidden"));
        Picture(TEXT("10-before"));break;
    }
    case 30: Key(EKeys::F5);break;
    case 31:{
        if(M||bFreeze||Rate!=3.||F.Focus!=1||!Otis())return Fail(TEXT("live observer restored"));
        Simulation.Seek(9600);Simulation.Render();
        if(Simulation.StateHash()!=2582052840u||Simulation.TideHash()!=2560111041u||
           Simulation.SocialHash()!=1353585997u)return Fail(TEXT("unobserved continuation"));
        LLSocialView Old{};
        if(Simulation.Remember(1,1744,Old))return Fail(TEXT("expired memory"));
        Choose(F.Bodies[0].Id);
        const int32 SubjectId=F.Focus;
        LLSocialView A{},B{};
        if(!Simulation.Remember(SubjectId,9600,A)||Simulation.Export().IsEmpty())return Fail(TEXT("social save"));
        auto Library=Simulation.Library();
        auto* Save=Library.FindByPredicate([](const FSeaSave& Item){return Item.bSocial&&Item.Tick==9600;});
        if(!Save)return Fail(TEXT("save missing"));
        FLumeClock Resumed;
        FSeaSave Wrong=*Save;Wrong.bSocial=false;
        if(Resumed.Restore(Wrong)||!Resumed.Restore(*Save)||Resumed.Ledger.RunId()==Simulation.Ledger.RunId()||
            !Resumed.Remember(SubjectId,9600,B)||FMemory::Memcmp(&A,&B,sizeof A))return Fail(TEXT("restore recognition"));
        for(int32 T:{9599,9440,9600,9571,9600,11520}){
            Resumed.Seek(T);Resumed.Render();Simulation.Seek(T);Simulation.Render();
            if(Simulation.StateHash()!=Resumed.StateHash()||Simulation.SocialHash()!=Resumed.SocialHash()||
                Simulation.TideHash()!=Resumed.TideHash()||FMemory::Memcmp(&Simulation.Record(),&Resumed.Record(),sizeof(LLHistory)))
                return Fail(TEXT("rewind after restore"));
        }
        if(Simulation.SocialHash()!=2071478969u)return Fail(TEXT("memory checksum"));
        SeekForViewer(9600,false);
        if(!Simulation.InPast()||Simulation.Export().IsEmpty())return Fail(TEXT("past save"));
        Act(EKeys::F10);break;
    }
    case 32:
        if(!M||!M->Social||M->Social->tick!=9600||M->Entry!=9600)return Fail(TEXT("past ceiling"));
        Picture(TEXT("11-past"));break;
    case 33:
        Key(EKeys::H);UpdateExplorer();
        if(!M||!M->Faces||M->Faces->first!=7681||M->Faces->tick!=9600||
           Simulation.Present()!=11520||F.Tick!=9600)return Fail(TEXT("history above rewind cursor"));
        for(int I=0;I<M->Faces->count;I++){
            const auto& Pair=M->Faces->peers[I];
            if(Pair.reverse.tick>9600)return Fail(TEXT("future reverse memory"));
            for(int J=0;J<Pair.count;J++)if(Pair.rows[J].through>9600)return Fail(TEXT("future encounter"));
        }
        Key(EKeys::Escape);break;
    case 34:
        if(!M)return Fail(TEXT("past return"));
        M->At(1744);break;
    case 35:
        if(!M)return Fail(TEXT("select early life"));
        M->Select(1);break;
    case 36: Key(EKeys::M);break;
    case 37:
        if(!M||!M->Social||M->Social->id)return Fail(TEXT("expired view"));
        Picture(TEXT("12-expired"));break;
    case 38: Key(EKeys::F5);break;
    case 39:{
        if(Explorer||Simulation.Present()!=11520||!Simulation.InPast()||F.Tick!=9600||
           Simulation.SocialHash()!=1353585997u)return Fail(TEXT("return to past"));
        // A save from the past has its own endpoint, with no future records.
        const auto Files=Simulation.Library();
        if(Files.Num()!=2)return Fail(TEXT("expected two saves"));
        FLumeClock Earlier;
        for(const auto& File:Files)if(!Earlier.Restore(File)||Earlier.Present()!=9600||
           Earlier.SocialHash()!=Simulation.SocialHash()||Earlier.Ledger.Num()!=Earlier.Record().serial)
            return Fail(TEXT("restore saved past"));
        Act(EKeys::Home);break;
    }
    case 40: Picture(TEXT("13-worlds"));break;
    case 41:
        Act(EKeys::B);
        if(!bLibrary||ReplaceAction!=EKeys::B||!Simulation.InPast())return Fail(TEXT("confirm second nature"));
        Act(EKeys::Escape);Act(EKeys::Escape);
        if(bLibrary||F.Tick!=9600||Simulation.SocialHash()!=1353585997u)return Fail(TEXT("cancel keeps sea"));
        Act(EKeys::Home);Act(EKeys::N);Act(EKeys::Enter);
        if(!F.bWild||F.Tick||Simulation.HasSocialMemory())return Fail(TEXT("ordinary default"));
        Act(EKeys::Home);Act(EKeys::B);
        if(!F.bWild||F.Tick||!Simulation.HasSocialMemory())return Fail(TEXT("fresh social sea"));
        break;
    case 42:{
        const uint32 Seed=F.Seed;
        Act(EKeys::Home);Act(EKeys::R);
        if(!Simulation.HasSocialMemory()||Seed!=F.Seed)return Fail(TEXT("restart respects social rules"));
        Visit(71009,6273,false,true,true);
        if(F.Bodies.Num()||Simulation.Record().epoch!=1)return Fail(TEXT("extinction"));
        OpenExplorer(1,false);break;
    }
    case 43: Key(EKeys::M);break;
    case 44:
        if(!M||!M->Social||M->Social->count||!M->Find(1)||!M->Find(1)->Death)return Fail(TEXT("dead memory"));
        Picture(TEXT("14-dead"));break;
    case 45: Key(EKeys::F5);break;
    case 46:{
        Simulation.Seek(6321);Simulation.Render();
        if(Explorer||F.Bodies.Num()!=30||Simulation.Record().epoch!=2)return Fail(TEXT("new founders"));
        for(const auto& Body:F.Bodies){
            LLSocialView V{};
            if(!Simulation.Remember(Body.Id,6321,V)||V.epoch!=2)return Fail(TEXT("new identity"));
            for(int32 I=0;I<V.count;I++)if(!F.Get(V.peers[I].id))return Fail(TEXT("old record crossed eras"));
        }
        LLSocialView V{};
        LLFaceHistory New{};
        if(!Simulation.Remember(F.Bodies[0].Id,6321,V)||!Simulation.Encounters(V,New)||New.epoch!=2||New.first!=6321)
            return Fail(TEXT("second era history"));
        for(int I=0;I<New.count;I++)for(int J=0;J<New.peers[I].count;J++)
            if(New.peers[I].rows[J].tick<6321)return Fail(TEXT("prior era encounter"));
        Visit(709,1744,false,true,true);
        Simulation.Seek(1744.625);Simulation.Render();Choose(1);Shot=0;Rate=3.;
        Act(EKeys::F10);break;
    }
    case 47: Click(TEXT("SocialHistory"));break;
    case 48:{
        if(!M||!M->bHistory||!M->Faces||!Otis()||M->Faces->tick!=1744||M->Faces->first!=1||
           M->State.Selected!=1||M->SocialPeer!=2)return Fail(TEXT("opened encounter history"));
        const auto* Pair=M->HistoryFor(2);
        if(!Pair||Pair->reverse.id!=2||Pair->returns[0]!=2||Pair->returns[1]!=2||Pair->count!=18||
           Pair->rows[8].first[0]!=1312||Pair->rows[8].first[1]!=1304)return Fail(TEXT("directional sightings"));
        Picture(TEXT("15-history"));break;
    }
    case 49: Key(EKeys::PageDown);break;
    case 50: Picture(TEXT("16-earlier"));break;
    case 51: Click(TEXT("FaceReverse"));break;
    case 52:
        if(!M||!M->bReverse||M->SocialPeer!=2||M->Social->id!=1||!Otis())return Fail(TEXT("reverse memory"));
        Picture(TEXT("17-reverse"));break;
    case 53: Key(EKeys::V);break;
    case 54: Click(TEXT("FaceFilter"));break;
    case 55:
        if(!M||M->bReverse||!M->bRepeated||Locate(Explorer->Window.ToSharedRef(),TEXT("SocialPeer3")))
            return Fail(TEXT("repeated filter"));
        Key(EKeys::Right);break;
    case 56:{
        const auto* Pair=M?M->HistoryFor(30):nullptr;
        if(!Pair||M->SocialPeer!=30||Pair->returns[0]!=1||Pair->returns[1])return Fail(TEXT("one-sided sighting"));
        Picture(TEXT("18-filter"));break;
    }
    case 57: Click(TEXT("LifeSize"));break;
    case 58: Picture(TEXT("19-medium"));break;
    case 59: Click(TEXT("FacePrevious"));break;
    case 60: Click(TEXT("LifeSize"));break;
    case 61:
        if(!M||M->Zoom!=2||M->SocialPeer!=2||!M->bRepeated)return Fail(TEXT("large history"));
        Picture(TEXT("20-large-history"));break;
    case 62: Key(EKeys::V);break;
    case 63: Key(EKeys::PageDown);break;
    case 64: Picture(TEXT("21-large-reverse"));break;
    case 65: Click(TEXT("LifeSize"));break;
    case 66: Key(EKeys::H);break;
    case 67:
        if(!M||M->bHistory||M->bReverse||M->bRepeated||M->SocialPeer!=2)return Fail(TEXT("original memory"));
        Key(EKeys::Escape);break;
    case 68: if(!M||M->Faces)return Fail(TEXT("history lifetime"));M->At(1726);break;
    case 69: Key(EKeys::M);break;
    case 70: Key(EKeys::H);break;
    case 71:{
        const auto* Pair=M?M->HistoryFor(2):nullptr;
        if(!Pair||Pair->reverse.tick!=1726||!Pair->count||Pair->rows[Pair->count-1].through!=1726)
            return Fail(TEXT("history through selection"));
        Picture(TEXT("22-before-drain"));break;
    }
    case 72: Key(EKeys::Escape);break;
    case 73: if(!M)return Fail(TEXT("past family"));M->At(395);break;
    case 74: Key(EKeys::M);break;
    case 75: Key(EKeys::H);break;
    case 76: Click(TEXT("SocialPeer1"));break;
    case 77:{
        const auto* Pair=M?M->HistoryFor(2):nullptr;
        if(!Pair||M->SocialPeer!=2||Pair->count!=2||Pair->rows[1].kind!=LL_FACE_APART||
           Pair->rows[1].through!=395||Pair->returns[0]||Pair->returns[1])return Fail(TEXT("no future return"));
        Picture(TEXT("23-apart"));break;
    }
    case 78: Key(EKeys::F12);Key(EKeys::F10);break;
    case 79:
        if(!M||!M->bHistory||Learning()||!Otis()||F.Focus!=1||Simulation.Cursor()!=1744.625||
           HeardTick!=1744||ContactWait!=0.f||DuckLeft!=0.f)return Fail(TEXT("inspection or sound cursor moved"));
        Key(EKeys::F5);break;
    case 80:
        if(M||bFreeze||!Otis()||Rate!=3.||F.Focus!=1||Simulation.Cursor()!=1744.625)
            return Fail(TEXT("live return after history"));
        Simulation.Seek(9600);Simulation.Render();Choose(91);Act(EKeys::F10);break;
    case 81: Key(EKeys::H);break;
    case 82: Key(EKeys::R);break;
    case 83:
        if(!M||!M->bRepeated||M->SocialPeer)return Fail(TEXT("empty filter"));
        Picture(TEXT("24-none"));break;
    case 84: Key(EKeys::R);break;
    case 85: Click(TEXT("SocialPeer3"));break;
    case 86: Click(TEXT("FaceReverse"));break;
    case 87:
        if(!M||!M->bReverse||M->SocialPeer!=83)return Fail(TEXT("missing reciprocal record"));
        Picture(TEXT("25-no-record"));break;
    case 88: Key(EKeys::F5);break;
    case 89: Choose(92);Act(EKeys::F10);break;
    case 90: Key(EKeys::H);break;
    case 91: Click(TEXT("SocialPeer0"));break;
    case 92:{
        const auto* Pair=M?M->HistoryFor(88):nullptr;
        if(!Pair||M->SocialPeer!=88)return Fail(TEXT("shared meal selection"));
        bool Found=false;
        for(int I=0;I<Pair->count;I++)Found|=Pair->rows[I].kind==LL_FACE_MEAL;
        if(!Found)return Fail(TEXT("shared meal missing"));
        Picture(TEXT("26-meal"));break;
    }
    case 93: Click(TEXT("SocialPeer4"));break;
    case 94:
        if(!M||M->SocialPeer!=65||!M->Find(65)->Death||Locate(Explorer->Window.ToSharedRef(),TEXT("FaceReverse")))
            return Fail(TEXT("dead peer offered current memory"));
        Picture(TEXT("27-dead-peer"));break;
    case 95: Key(EKeys::F5);break;
    default:{
        if(Explorer||Simulation.StateHash()!=2582052840u||Simulation.TideHash()!=2560111041u||
           Simulation.SocialHash()!=1353585997u)return Fail(TEXT("continuation after histories"));
        const FString Report=TEXT("LUMEN_SOCIAL_DONE seed=709 tick=9600 world=2582052840 tide=2560111041 memory=1353585997 frames=27");
        FFileHelper::SaveStringToFile(Report,*(Dir/TEXT("Verified.txt")));
        UE_LOG(LogTemp,Display,TEXT("%s"),*Report);
        FPlatformMisc::RequestExit(false);
    }}
}

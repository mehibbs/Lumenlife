// Separate opt-in run using the existing map proof's real input and hash
// checks. No fixture or setup enters a player's observer.
if(FParse::Param(FCommandLine::Get(),TEXT("LumePlaceHistoryProof"))){
    using ERecorded=LumePlaces::EEntry;
    const auto HistoryAt=[&](int32 Id,int32 Tick){
        if(!Select(0,Id,Tick)||!Click(EKeys::R))return false;
        const auto& H=Places->History;
        return H.Open&&H.Complete&&H.Entries[H.Selected].Tick==Tick&&H.Entries[H.Selected].Id==Id&&Same();
    };
    const auto Reveal=[&](int32 Tick,ERecorded Kind){
        const auto& H=Places->History;
        for(int32 I=0;I<H.Pages();I++){
            for(int32 J=H.Offset();J<H.End();J++)if(H.Entries[J].Tick==Tick&&H.Entries[J].Kind==Kind)return true;
            Act(EKeys::Right);
        }
        return false;
    };
    switch(Capture++){
    case 0:
        IFileManager::Get().MakeDirectory(*Folder,true);
        if(!Start()||Paused||Speed!=10.)return Fail(TEXT("history start"));
        break;
    case 1:
        if(!HistoryAt(89,8290)||Places->History.Longest!=1043)return Fail(TEXT("history gap"));
        Snap(TEXT("Selected"));break;
    case 2:{
        const int32 Prev=Places->History.Page;
        if(!Click(EKeys::Left)||Places->History.Page==Prev||!Click(EKeys::Right)||
           Places->History.Page!=Prev||!Click(EKeys::R)||Places->History.Open||!Same())
            return Fail(TEXT("history paging and route"));
        Snap(TEXT("Route"));break;
    }
    case 3:
        if(!Click(EKeys::Right)||Places->Selection.Trip.End!=9720||!Close())return Fail(TEXT("history restore route"));
        Visit(71003,13894,false,true);Shot=0;
        bFreeze=true;SeekForViewer(12584.,false);
        if(!Start())return Fail(TEXT("history rewind"));
        break;
    case 4:
        if(!HistoryAt(105,10132)||Reveal(12585,ERecorded::Repair)||!Same())return Fail(TEXT("future repair"));
        Snap(TEXT("Before"));break;
    case 5:
        if(!Close()||!bFreeze||!Simulation.InPast())return Fail(TEXT("history past close"));
        SeekForViewer(12585.,false);
        if(!Start())return Fail(TEXT("history release"));
        break;
    case 6:
        if(!HistoryAt(105,10132)||!Reveal(12585,ERecorded::Repair)||!Reveal(12585,ERecorded::Death)||
           Reveal(13894,ERecorded::Visit)||!Same())return Fail(TEXT("history release events"));
        Snap(TEXT("Repair"));break;
    case 7:
        if(!Close())return Fail(TEXT("history release close"));
        SeekForViewer(Simulation.Present(),true);
        if(!Start())return Fail(TEXT("history live"));
        break;
    case 8:{
        if(!HistoryAt(105,10132)||!Reveal(13894,ERecorded::Visit))return Fail(TEXT("history later guest"));
        const auto& Last=Places->History.Entries.back();
        if(Last.Id!=148||Last.Other!=105||Last.Shared!=4||Last.Total!=5||Last.Same||!Same())
            return Fail(TEXT("history material identity"));
        Snap(TEXT("Later"));break;
    }
    case 9:
        if(!Click(EKeys::W)||Places->History.Open||Places->Selection.Tab!=1)return Fail(TEXT("history food tab"));
        Act(EKeys::R);
        if(Places->History.Open||!Close())return Fail(TEXT("history food input"));
        Visit(71012,21946,false,true,true);Shot=0;
        if(!Start())return Fail(TEXT("history vacancy"));
        break;
    case 10:
        if(!HistoryAt(214,19553)||Places->History.Longest!=2067)return Fail(TEXT("history fixed location"));
        Snap(TEXT("Vacancy"));break;
    case 11:
        if(!Reveal(21946,ERecorded::Visit)||!Same())return Fail(TEXT("history after vacancy"));
        Snap(TEXT("Changed"));break;
    case 12:
        if(!Close())return Fail(TEXT("history vacancy close"));
        Visit(71009,7824,false,true,true);Shot=0;
        if(!Start())return Fail(TEXT("history new population"));
        break;
    case 13:
        if(!HistoryAt(88,7417)||Places->Reader->Book.Start!=6321)return Fail(TEXT("history era"));
        for(const auto& E:Places->History.Entries)
            if(E.Tick<6321||E.Id==42||(E.Kind==ERecorded::Visit&&E.Other==42))return Fail(TEXT("history earlier era"));
        Snap(TEXT("Era"));break;
    case 14:
        if(!Close())return Fail(TEXT("history era close"));
        Visit(709,9600,false,true,true);Shot=0;
        if(!Start())return Fail(TEXT("history reference"));
        break;
    case 15:
        if(!Click(EKeys::R)||!Places->History.Complete)return Fail(TEXT("history reference events"));
        Act(EKeys::F7);
        if(Mapping()||!Same()||bFreeze||World!=2582052840u||Tide!=2560111041u||Memory!=1353585997u)
            return Fail(TEXT("history final hashes"));
        break;
    case 16:
        if(!Hit(EKeys::F7)||!Same())return Fail(TEXT("history final controls"));
        if(!FFileHelper::SaveStringToFile(TEXT("LUMEN_PLACE_HISTORY_DONE seed=709 tick=9600 world=2582052840 tide=2560111041 memory=1353585997 frames=8"),
            *FPaths::Combine(Folder,TEXT("Verified.txt")),FFileHelper::EEncodingOptions::ForceUTF8WithoutBOM))return Fail(TEXT("record history"));
        FPlatformMisc::RequestExit(false);break;
    }
    return;
}

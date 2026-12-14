#pragma once
// Save before the discontinuity, resume through it, inspect, reload the
// endpoint, then rewind on the rebuilt ring. Never import a native snapshot.
static void Selected(LumePlaces::FHistory& H,const LumePlaces::FReader& R,int Id,int Tick){
    const auto& B=R.Book;
    for(int I=0;I<int(B.Pages[0].size());I++){
        const auto& Uses=B.Sites[B.Pages[0][I]].Uses;
        for(int J=0;J<int(Uses.size());J++)if(Uses[J].Tick==Tick&&Uses[J].Id==Id){
            LumePlaces::FSelection S;
            S.Select(B,0,I,J);
            H.Build(R,S);
            assert(H.Open&&H.Complete&&H.Through==B.Through);
            return;
        }
    }
    assert(false);
}

static void Timeline(const LumePlaces::FHistory& H,unsigned Seed,bool Final){
    using LumePlaces::EEntry;
    int Repairs=0,Death=0,Visits=0,Empty=0;
    for(const auto& E:H.Entries){
        assert(E.Tick<=H.Through&&E.MoverDied<=H.Through&&E.Released<=H.Through);
        if(Seed==71003){
            if(E.Kind==EEntry::Repair&&E.Id==105&&E.Piece==118&&E.Tick==12585){
                assert(E.Other==115&&E.MoverDied==12585&&E.Released==12585);
                assert(E.bCauseKnown&&E.Causes==(LL_RELEASE_AGE|LL_RELEASE_REJOIN));
                Repairs++;
            }
            if(E.Kind==EEntry::Death&&E.Id==105&&E.Tick==12585)Death++;
            if(E.Kind==EEntry::Visit&&E.Tick==13894&&E.Id==148){
                assert(E.Other==105&&E.Piece==118&&E.Shared==4&&E.MoverDied==12585);
                Visits++;
            }
        }else if(Seed==71012){
            if(E.Kind==EEntry::Empty&&E.Tick==19645&&E.Other==21711)Empty++;
            if(E.Kind==EEntry::Visit&&E.Id==234&&E.Tick==21946&&E.Shared==7)Visits++;
        }
    }
    if(Seed==71003)assert(Repairs==int(Final)&&Death==int(Final)&&Visits==int(Final));
    if(Seed==71012)assert(Empty==int(Final)&&Visits==int(Final)&&(!Final||H.Longest==2067));
    if(Seed==71028)assert(H.Longest==1043);
}

struct FCase {unsigned Seed;int Mode,Before,Through,Id,Visit;};
static void Story(const FCase& C,int Round,int Order){
    FLumeClock Live;
    assert(Live.ResetRules(C.Seed,Rules[C.Mode]));
    FControl Ref(C.Seed,C.Mode,Round==2);
    Visit(Live,C.Before);
    Ref.To(C.Before);
    const int Focus=C.Seed==71003?105:C.Seed==71014?312:0;
    const auto Entry=FDistrictSession::RoundTrip(Live,Ref,Focus);
    assert(Entry.Bytes>0);
    if(C.Seed==71003)assert(Live.Frame.Get(105)->Holding==118);
    Visit(Live,C.Through);
    Ref.To(C.Through);
    FDistrictSession::Equal(Live,Ref);
    const auto Saved=FDistrictSession::RoundTrip(Live,Ref);
    const auto Token=Live.Ledger.RunId();
    const auto FocusAfter=Live.Frame.Focus;
    for(int Pass=0;Pass<=(C.Before==C.Through?0:1);Pass++){
        if(Pass)Visit(Live,C.Before);
        FMeasures M;
        auto View=FDistrictSession::Observe(Live,M);
        auto& R=*View->Reader;
        LumePlaces::FHistory H;
        double History=0,Jump=0,Archive=0,Build=0,Clip=0;
        size_t ArchiveBytes=0;
        int Receipts=0,Trips=0;
        if(C.Seed!=71014){
            const auto Begin=NowUs();
            Selected(H,R,C.Id,C.Visit);
            History=NowUs()-Begin;
            Timeline(H,C.Seed,!Pass);
            if(C.Seed==71003){
                FLifeRow Maker;
                assert(Live.Ledger.ReadOne(105,Live.Frame.Tick,Maker)&&Maker.Death==(Pass?0:12585));
            }
        }else{
            FLumeClock Camera;
            const auto Begin=NowUs();
            assert(Live.ProjectDistrict(*View,312,22017,Camera));
            Jump=NowUs()-Begin;
            assert(Camera.StateHash()==908631804u&&Camera.TideHash()==552554427u);
            assert(Camera.Frame.Focus==312&&Camera.Frame.Get(312)->Birth==21331);
            if(!Pass){
                // Compare the independent recording with the resumed live
                // world. Its fixed centres differ from the automatic map.
                const auto Start=NowUs();
                auto Recording=std::make_unique<JourneyArchive::FRecording>();
                assert(Recording->Begin());
                while(!Recording->Book.Ready)assert(Recording->Advance());
                Archive=NowUs()-Start;
                assert(Recording->State==Ref.State&&Recording->Checked==11);
                Receipts=int(Recording->Evidence.Guests.size());
                ArchiveBytes=Recording->Stamps.size()*ll_size();
                LumeDistrict::FMap Map;
                const auto Ready=NowUs();
                assert(Map.Build(Recording->Book,&Recording->Evidence));
                Build=NowUs()-Ready;
                Trips=Map.TripCount;
                assert(Map.Complete&&Map.SiteCount==2&&Trips==8&&Receipts==28);
                const auto& Hold=Map.Trips[5];
                assert(Hold.Id==280&&Hold.Birth==19474&&Hold.Carry==91&&Hold.CarryBorn==3887);
                assert(Map.Trips[6].Id==312&&Map.Trips[7].Id==324&&Map.Trips[7].ToUse==23187);
                TArray<uint8> Copy;
                Copy.SetNumZeroed(ll_size());
                const auto JumpStart=NowUs();
                assert(Recording->Restore(Copy.GetData(),22270));
                Clip=NowUs()-JumpStart;
                assert(ll_hash(Copy.GetData())==1306306965u&&ll_tide_hash(Copy.GetData())==3726853840u);
            }
        }
        assert(Token==Live.Ledger.RunId()&&Live.Frame.Focus==FocusAfter&&Live.Present()==C.Through);
        std::printf("%d,%d,%u,%u,%d,%d,%u,%u,%u,%u,%u,%d,%d,%d,%d,%d,%zu,%zu,%d,%d,%d,%d,%zu,"
                    "%.4f,%.4f,%.4f,%.4f,%.4f,%.4f,%.4f,%.4f\n",
            Round,Order,C.Seed,Live.Frame.Rules,Live.Frame.Tick,Pass,Live.StateHash(),Live.TideHash(),Live.SocialHash(),
            Entry.Json,Saved.Json,M.Slices,M.Tracks,M.Sites,M.Trips,M.Complete,M.TrackCapacity,H.Entries.size(),
            H.Longest,int(H.bCauseGap),Receipts,Trips,ArchiveBytes,M.FamilyUs,M.PlacesUs,M.MapUs,History,
            Jump,Archive,Build,Clip);
        if(Pass)Visit(Live,C.Through);
        FDistrictSession::Equal(Live,Ref);
    }
}
static void Stories(){
    const FCase Cases[]={
        {71003,0,12584,13894,105,10132},
        {71028,1,9720,9720,89,8290},
        {71012,1,19644,21946,214,19553},
        {71014,0,22017,23203,312,22017}
    };
    puts("round,order,seed,rule,tick,past,world,tide,memory,startJson,endJson,slices,tracks,sites,trips,complete,trackCapacity,entries,longest,causeGap,receipts,recorded,stampBytes,familyUs,placesUs,mapUs,historyUs,jumpUs,archiveUs,buildUs,clipUs");
    for(int Round=1;Round<=2;Round++)for(int Order=1;Order<=4;Order++){
        Story(Cases[Round==1?Order-1:4-Order],Round,Order);
        std::fflush(stdout);
    }
}

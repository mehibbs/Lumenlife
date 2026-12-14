namespace CheckForms
{
static_assert(sizeof(FLifeRow)==112);
constexpr uint32 Seed=71038;

// Keep full admission records only in this independent test process. Compare
// the compact ledger even for a body that died before the rewind interval.
struct FAdmissions
{
    uint32 Sea;
    TArray<uint8> World;
    LLHistory Notes{};
    LLLifeWatch Watch{};
    TArray<LLBlueprintBirth> Births;
    TArray<int> Entered,Death;
    static int Capture(void* User,int Tick,int Id,const LLEntry* Entry)
    {
        auto& A=*static_cast<FAdmissions*>(User);
        if(!Entry){
            assert(Id>0&&Id<=A.Births.Num()&&!A.Death[Id-1]&&Tick>A.Entered[Id-1]);
            A.Death[Id-1]=Tick;
            return 1;
        }
        LLBlueprintBirth B{};
        assert(Id==A.Births.Num()+1&&ll_blueprint_birth(A.World.GetData(),Id,&B));
        assert(B.id==Id&&B.birth==Entry->birth&&B.parent==Entry->parent&&B.epoch==Entry->epoch);
        assert(B.seed==A.Sea&&B.rules==LL_RULE_BLUEPRINT&&B.version==LL_BLUEPRINT_ABI);
        A.Births.Add(B);A.Entered.Add(Tick);A.Death.Add(0);
        return 1;
    }
    explicit FAdmissions(uint32 InSeed=Seed):Sea(InSeed)
    {
        World.SetNumZeroed(ll_size());
        assert(ll_init_rules(World.GetData(),Sea,LL_RULE_BLUEPRINT));
        assert(ll_lives_init(World.GetData(),&Notes,&Watch,&Capture,this));
    }
    void CheckLives(const FLumeClock& C) const
    {
        const int T=C.Frame.Tick;
        int Visible=0,Dead=0;
        assert(C.Ledger.Num()==Births.Num());
        for(int I=0;I<Births.Num();++I){
            LLBlueprintBirth B{};
            FLifeRow Life;
            if(Entered[I]>T){
                assert(!C.Ledger.ReadInstruction(I+1,T,B)&&!B.version&&!C.Ledger.ReadOne(I+1,T,Life));
                continue;
            }
            ++Visible;
            const int End=Death[I]<=T?Death[I]:0;
            Dead+=End!=0;
            assert(C.Ledger.ReadOne(I+1,T,Life)&&Life.Entered==Entered[I]&&Life.Death==End);
            assert(Life.Birth==Births[I].birth&&Life.Era==Births[I].epoch&&Life.Parent==Births[I].parent);
            assert(C.Ledger.ReadInstruction(I+1,Entered[I],B)&&!std::memcmp(&B,&Births[I],sizeof B));
            assert(C.Ledger.ReadInstruction(I+1,T,B)&&!std::memcmp(&B,&Births[I],sizeof B));
            assert(!C.Ledger.ReadInstruction(I+1,Entered[I]-1,B)&&!B.version&&!B.id&&!B.mutationKey);
        }
        assert(Visible==C.Record().serial&&Dead==C.Record().deaths&&Visible-Dead==C.Record().count);
    }
    void Match(const FLumeClock& C)
    {
        const int T=C.Frame.Tick;
        assert(T>=Notes.tick&&ll_lives_step(World.GetData(),&Notes,T-Notes.tick,&Watch,&Capture,this));
        assert(C.IsBlueprint()&&!C.IsWorkingShore()&&C.Frame.bWild&&!C.HasSocialMemory());
        TArray<uint8> Copy;
        assert(C.CopyShore(Copy)&&Copy==World&&!std::memcmp(&C.Record(),&Notes,sizeof Notes));
        assert(C.CopyShoreAt(T,Copy)&&Copy==World);
        uint32 Hash=0,Native=0;
        assert(C.BlueprintHash(Hash)&&ll_blueprint_hash(World.GetData(),&Native)&&Hash==Native);
        CheckLives(C);
        for(const auto& Actor:C.Frame.Bodies){
            const auto& B=Births[Actor.Id-1];
            assert(Actor.bHasShoreBody&&Actor.bHasShoreGrip&&Actor.ShoreBody.scope.rules==110);
            LLBlueprintBody Body{};
            assert(ll_blueprint_body(Copy.GetData(),Actor.Id,&Body)&&Body.birth==B.birth&&Body.d==B.applied/32.f);
            assert(Body.targetX==Actor.ShoreGrip.handX&&Body.targetY==Actor.ShoreGrip.handY);
        }
    }
};

void Family(FLumeClock& C)
{
    const FSnapshot Original(C);
    FRecord Reader;
    FView View;
    assert(Reader.Begin(C,52));
    Finish(Reader,&C);
    assert(Reader.ReadAt(4699,View,&C)&&View.Count==3&&View.Rules==110&&View.Run==C.Ledger.RunId());
    for(int I=0;I<3;++I){
        const auto& M=View.Members[I];
        const auto& B=M.Instruction;
        assert(B.id==(I==0?52:I==1?47:39)&&B.id==M.Life.Id&&B.birth==M.Life.Birth);
        assert(B.parent==M.Life.Parent&&B.origin==39&&B.units==2&&B.applied==2);
        assert(B.operation==(I==2?LL_BLUEPRINT_CHANGE:LL_BLUEPRINT_COPY));
    }
    const auto Hold=View.Members[1].Adult;
    assert(Hold.Id==47&&Hold.Piece==157&&Hold.Tick==3857&&Hold.Released==3894&&Hold.Cause==LL_SHORE_RELEASE_GRIP);
    assert(Reader.Resolve(Hold,4699,&C)&&!Reader.Resolve(Hold,3893,&C));
    assert(Reader.ReadAt(4132,View,&C)&&View.Count==2&&View.Members[0].Instruction.id==47);
    assert(!View.Members[2].Instruction.version);
    assert(Reader.ReadAt(3856,View,&C)&&!View.Members[0].Adult.Tick);
    assert(Reader.ReadAt(3857,View,&C)&&!View.Members[0].Adult.Released);
    FLumeClock Camera;
    assert(Camera.ResetStudy(Seed,LL_RULE_BLUEPRINT)&&Camera.IsBlueprint()&&!Camera.CanResume());
    FDistrictSession::Project(Camera,Reader,3857,C);
    const auto* Hand=Camera.Frame.Get(47);
    assert(Hand&&Hand->Holding==157&&Hand->bHasShoreBody&&Hand->ShoreGrip.activePair==1);
    LLShoreBody Body{};
    assert(C.ReadBodyAt(47,3857,Body)&&!std::memcmp(&Body,&Hand->ShoreBody,sizeof Body));
    assert(!Camera.Ledger.Complete()&&Camera.Export().IsEmpty()&&Camera.Library().IsEmpty());
    TArray<uint8> Before,After;
    assert(!Camera.CopyShoreAt(3857,After)&&!Camera.CopyShore(After));
    assert(Reader.CopyAt(4698,Before,&C)&&Reader.CopyAt(4699,After,&C));
    LLBlueprintPickup P{};
    const LLBlueprintSwap Mask{LL_BLUEPRINT_GROWTH,0};
    assert(ll_blueprint_step(Before.GetData(),52,111,&Mask,&P,nullptr)&&Before==After);
    assert(P.scope.complete&&P.actual.body.d==.0625f&&!P.picked&&P.comparison.winner==111);
    Original.Check(C);
}

void RotationAndDamage(FLumeClock& C)
{
    FLumeClock Other;
    FSeaSave Manual;
    FString Json;
    for(uint32 Rule:{LL_RULE_WORKING_SHORE_V1,LL_RULE_BLUEPRINT}){
        assert(Other.ResetRules(Seed,Rule));
        for(int I=1;I<=5;++I){
            Visit(Other,I*32);
            Other.Frame.Focus=Other.Frame.Bodies[0].Id;
            const auto Auto=Other.Export(true);
            assert(!Auto.IsEmpty());
            if(Other.IsBlueprint())assert(FPaths::GetCleanFilename(Auto).StartsWith("Lumenlife-125FormsAuto-71038-"));
        }
        if(Other.IsBlueprint()){
            const FManual Save(Other);
            Manual=Save.Item;Json=Save.Json;
            assert(Manual.Leaf.StartsWith("Lumenlife-125Forms-71038-160-"));
        }
    }
    IFileManager::Get().FailMove=true;
    assert(Other.Export(true).IsEmpty());
    IFileManager::Get().FailMove=false;
    int Reach=0,Forms=0,Autos=0;
    for(const auto& Item:Other.Library()){
        if(!Item.bAuto)continue;
        ++Autos;
        assert(Item.bWild&&!Item.bSocial&&Item.Seed==Seed&&Item.Tick>=64&&Item.Tick<=160);
        assert(Item.Rules==100||Item.Rules==110);
        (Item.Rules==100?Reach:Forms)|=1<<(Item.Tick/32);
        if(Item.Rules==110&&Item.Tick==160)assert(Other.Restore(Item)&&Other.IsBlueprint());
    }
    assert(Autos==8&&Reach==60&&Forms==60&&Other.Restore(Manual));
    const FSnapshot Before(C);
    auto Reject=[&](const FString& Text){
        auto Bad=Manual;
        const auto Nonce=FGuid::NewGuid().ToString().Left(8);
        Bad.Leaf=SaveLeaf("Lumenlife-125Forms-",Bad.Seed,Bad.Tick,Bad.Focus,Nonce,Text);
        const auto File=FPaths::Combine(SaveFolder(),Bad.Leaf);
        assert(!FS::exists(*File)&&FFileHelper::SaveStringToFile(Text,*File,FFileHelper::EEncodingOptions::ForceUTF8WithoutBOM));
        assert(!C.Restore(Bad));
        Before.Check(C);
    };
    uint32 Hash=0;
    assert(Other.BlueprintHash(Hash)&&Hash);
    const auto Field=FString::Printf(",\"blueprintHash\":%u",Hash);
    const auto At=Json.find(Field);
    assert(At!=FString::npos);
    FString Text=Json;
    Text.replace(At,Field.size(),FString::Printf(",\"blueprintHash\":%u",Hash^1u));Reject(Text);
    Text=Json;Text.erase(At,Field.size());Reject(Text);
    Text=Json;Text.insert(At,Field);Reject(Text);
    Text=Json;Text.replace(Text.find("\"rules\":110"),11,"\"rules\":11002");Reject(Text);
    for(uint32 Rule:{LL_RULE_BLUEPRINT_MARKER,LL_RULE_BLUEPRINT_FIXED}){
        assert(!SaveFormat(Rule)&&!C.ResetRules(Seed,Rule));
        auto Wrong=Manual;Wrong.Rules=Rule;
        assert(!C.Restore(Wrong));
        Before.Check(C);
    }
    LLBlueprintBirth B{};
    assert(Other.Ledger.ReadInstruction(1,0,B)&&Other.ResetRules(Seed,100));
    assert(!Other.IsBlueprint()&&Other.IsWorkingShore()&&!Other.Ledger.ReadInstruction(1,0,B)&&!B.version);
    std::puts("PASS separate Forms and Reach rotation, manual retained, failed move, resealed changed/missing/duplicate hash and study rejection");
}

void Run()
{
    FCommandLine::Flags="-LumeProof";
    auto Truth=MakeUnique<FAdmissions>();
    FLumeClock C;
    assert(C.ResetRules(Seed,LL_RULE_BLUEPRINT));
    Visit(C,0);
    Truth->Match(C);
    assert(Truth->Births.Num()==30);
    for(const auto& B:Truth->Births)assert(!B.parent&&B.operation==LL_BLUEPRINT_FOUNDER&&B.origin==B.id);
    Visit(C,4699);
    C.Frame.Focus=52;
    Truth->Match(C);
    const FSnapshot Final(C);
    Family(C);
    Visit(C,3857.75);
    C.Frame.Focus=47;
    const FSnapshot Held(C);
    assert(C.Frame.Get(47)->Holding==157&&C.StateHash()==980691589u&&C.Export(true).IsEmpty());
    assert(C.IsBlueprint()&&!C.IsWorkingShore()&&!C.HasSocialMemory());
    LLBlueprintBirth Future{};
    LLShoreBody Missing{};
    assert(!C.Ledger.ReadInstruction(52,3857,Future)&&!C.ReadBodyAt(52,4133,Missing));
    uint32 Hash=0;
    assert(C.BlueprintHash(Hash)&&Hash==3923767216u);
    const FManual Past(C);
    assert(Past.Item.Rules==110&&Past.Item.Tick==3857&&Past.Item.Focus==47);
    assert(Past.Json.find("\"blueprintHash\":3923767216,\"origin\":\"")!=FString::npos);
    RotationAndDamage(C);
    Held.Check(C);
    FLumeClock Cold;
    assert(Cold.Restore(Past.Item));
    Held.Check(Cold,true);
    assert(Cold.IsBlueprint()&&Cold.Frame.Get(47)->Holding==157&&FManual(Cold).Json==Past.Json);
    assert(!Cold.Ledger.ReadInstruction(52,4699,Future));
    Visit(Cold,3893);
    assert(Cold.Frame.Get(47)->Holding==157);
    Visit(Cold,3894);
    assert(!Cold.Frame.Get(47)->Holding&&Cold.StateHash()==713265064u);
    Visit(Cold,4133);
    assert(Cold.Ledger.ReadInstruction(52,4133,Future)&&Future.parent==47&&Future.origin==39&&Future.units==2);
    Visit(Cold,4699);
    Cold.Frame.Focus=52;
    Final.Check(Cold,true);
    Truth->Match(Cold);
    Family(Cold);
    std::puts("PASS rule 110 founder, #39 -> #47 -> #52, projection and live reads, cold past save at 3857, release 3894 and admission 4133");
    Visit(Cold,9600);
    Cold.Frame.Focus=Cold.Frame.Bodies.IsEmpty()?0:Cold.Frame.Bodies[0].Id;
    Truth->Match(Cold);
    const FSnapshot Late(Cold);
    const FManual Save(Cold);
    assert(Cold.BlueprintHash(Hash)&&Hash==3934307313u&&Cold.StateHash()==850338290u&&Cold.TideHash()==2823720450u);
    assert(review_hash(&Cold.Record(),sizeof(LLHistory))==140672679u&&review_rng(Truth->World.GetData())==3533225267u);
    assert(Cold.Oldest()==4800&&Cold.Ledger.Num()==131);
    FRecord R;
    FView View;
    assert(R.Begin(Cold,31));
    Finish(R,&Cold);
    assert(R.ReadAt(9600,View,&Cold)&&View.Members[0].Instruction.id==31);
    assert(Cold.Restore(Save.Item)&&FManual(Cold).Json==Save.Json);
    assert(!R.ReadAt(9600,View,&Cold)&&!View.Count&&!View.Members[0].Instruction.version);
    Late.Check(Cold,true);
    Truth->Match(Cold);
    int Lost=0;
    for(const auto& Life:Late.Rows)if(Life.Death&&Life.Death<=Cold.Oldest()&&Life.Parent){Lost=Life.Id;break;}
    assert(Lost);
    assert(R.Begin(Cold,Lost));
    Finish(R,&Cold);
    assert(R.ReadAt(9600,View,&Cold)&&View.Members[0].Coverage==ECoverage::RecordOnly);
    assert(!std::memcmp(&View.Members[0].Instruction,&Truth->Births[Lost-1],sizeof Future));
    assert(!Cold.ReadBodyAt(Lost,Cold.Oldest(),Missing));
    assert(Cold.BlueprintHash(Hash));
    std::printf("PASS 71038 Forms 9600 world %u tide %u blueprint %u history %u rng %u, %d admission records, dead #%d, save %d bytes json %u\n",
                Cold.StateHash(),Cold.TideHash(),Hash,review_hash(&Cold.Record(),sizeof(LLHistory)),
                review_rng(Truth->World.GetData()),Truth->Births.Num(),Lost,Save.Json.Len(),review_hash(*Save.Json,Save.Json.Len()));
}
}

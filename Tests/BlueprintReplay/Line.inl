namespace CheckLine
{
using LumeBlueprint::FLineReplay;

// Independent history path. These checkpoints include the ordinary draw
// stream, which is part of the world bytes but has no public query of its own.
void Hashes(const TArray<uint8>& Data,const LLHistory& Notes,uint32 Rng)
{
    const auto* D=Data.GetData();
    LLShoreHashes H{};
    uint32 Blueprint=0;
    assert(ll_tick(D)==Notes.tick&&ll_rules(D)==LL_RULE_BLUEPRINT&&review_rng(D)==Rng);
    assert(ll_shore_hashes(D,&H)&&ll_blueprint_hash(D,&Blueprint)&&Blueprint&&!ll_social_hash(D));
    std::printf("tick %d world %u tide %u social %u rules %u body %u lights %u blueprint %u history %u rng %u\n",
                ll_tick(D),ll_hash(D),ll_tide_hash(D),ll_social_hash(D),H.rules,H.body,H.lights,Blueprint,
                review_hash(&Notes,sizeof Notes),review_rng(D));
}

uint32 Mix(uint32 X)
{
    X=(X^(X>>16))*0x7feb352du;
    X=(X^(X>>15))*0x846ca68bu;
    return X^(X>>16);
}

void Compare(const FLineReplay& Line)
{
    TArray<uint8> Data,Probe;
    Data.SetNumZeroed(ll_size());
    auto Notes=MakeUnique<LLHistory>();
    auto Shore=MakeUnique<LLShoreTick>();
    auto Picture=MakeUnique<LLPicture>();
    assert(ll_init_rules(Data.GetData(),71038,LL_RULE_BLUEPRINT));
    ll_history_init(Data.GetData(),Notes.Get());
    const uint32 Draws[]={3176688447u,2466230251u,2750169653u,1109638126u,1781833615u,1049869441u,3801164032u,1442581521u};
    int Mark=0;
    for(int Tick:{1388,2812,3856,4133,4698}){
        ll_history_step(Data.GetData(),Notes.Get(),Tick-Notes->tick);
        Hashes(Data,*Notes,Draws[Mark++]);
        if(Tick==1388||Tick==2812||Tick==4133){
            const int Index=Tick==1388?0:Tick==2812?1:2;
            LLBlueprintBirth B{},Parent{};
            assert(ll_blueprint_birth(Data.GetData(),Tick==1388?39:Tick==2812?47:52,&B));
            assert(Line.Birth(Index)&&!std::memcmp(&B,Line.Birth(Index),sizeof B));
            assert(ll_blueprint_birth(Data.GetData(),B.parent,&Parent));
            if(Index)assert(!std::memcmp(&Parent,Line.Birth(Index-1),sizeof Parent));
            assert(B.birth==Tick&&B.seed==71038&&B.epoch==1&&B.rules==110&&B.origin==39);
            uint32 Key=Mix(B.seed^0x47525701u);
            for(uint32 Part:{uint32(B.epoch),uint32(B.parent),uint32(B.id),0u})Key=Mix(Key^Part);
            const int Delta=Key%16==0?-1:Key%16==1?1:0;
            assert(B.mutationKey==Key&&B.delta==Delta&&B.inherited==Parent.units&&B.parentOrigin==Parent.origin);
            assert(B.units==Parent.units+Delta&&B.units==2&&B.applied==2);
            assert(B.operation==(Index?LL_BLUEPRINT_COPY:LL_BLUEPRINT_CHANGE));
            std::printf("id %d parent %d birth %d origin %d parentOrigin %d op %d key %u inherited %d delta %d units %d applied %d\n",
                B.id,B.parent,B.birth,B.origin,B.parentOrigin,B.operation,B.mutationKey,B.inherited,B.delta,B.units,B.applied);
            continue;
        }
        const int Index=Tick==3856?0:1;
        const int Id=Index?52:47;
        const int Piece=Id==47?157:111;
        const auto* Outcome=Line.Outcome(Index);
        assert(Outcome&&Line.Pickup(Index));
        Probe=Data;
        LLBlueprintPickup P{};
        const LLBlueprintSwap Swap{LL_BLUEPRINT_GROWTH,0};
        assert(ll_blueprint_step(Probe.GetData(),Id,Piece,&Swap,&P,Shore.Get()));
        assert(!std::memcmp(&P,Line.Pickup(Index),sizeof P));
        const auto& A=P.actual.body;
        const auto& C=P.comparison.body;
        assert(A.id==Id&&A.birth==Line.Birth(Index+1)->birth&&A.d==2.f/32&&C.d==0&&A.stage==1);
        assert(A.angle==C.angle&&A.x==C.x&&A.y==C.y&&A.reach==C.reach&&A.power==C.power);
        assert(A.extension>C.extension&&A.pickupRadius<C.pickupRadius);
        assert(P.grip>.15f&&!P.disabled&&!P.holding&&!P.shaft.owner&&P.shaft.reed.slot==Piece);
        assert(P.picked==(Index?0:157)&&P.comparison.winner==(Index?111:0));
        assert(Index?(P.actual.gap>.25f&&P.comparison.gap<-.54f):(P.actual.gap<-.09f&&P.comparison.gap>.24f));
        std::printf("id %d reed %d born %d rev %d grab %d actual %d cmp %d, gap %.9g %.9g, centre %d %d, "
                    "grip %.9g stage %.9g pickupHash %u\n",
                    Id,P.shaft.reed.slot,P.shaft.reed.born,P.shaft.revision,P.shaft.grabTick,P.picked,P.comparison.winner,
                    P.actual.gap,P.comparison.gap,P.actual.centreEligible,P.comparison.centreEligible,P.grip,P.actual.body.stage,
                    review_hash(&P,sizeof P));
        double Grip=0,Carry=0;
        const int Last=Index?4699:3894;
        for(int T=Tick+1;T<=Last;++T){
            const auto& Prior=ll_materials(T==Tick+1?Data.GetData():Probe.GetData())->pieces[Piece-1];
            int Links=0;
            for(int Link:Prior.links)Links+=(Link!=0);
            if(T!=Tick+1)assert(ll_shore_step(Probe.GetData(),Shore.Get()));
            assert(Shore->scope.complete&&Shore->scope.tick==T&&Shore->scope.rules==LL_RULE_BLUEPRINT);
            LLShoreGrip G{};
            LLBlueprintBody B{};
            assert(ll_shore_grip(Probe.GetData(),Id,&G)&&ll_blueprint_body(Probe.GetData(),Id,&B));
            assert(G.reed.slot==(T<Last?Piece:0)&&G.activePair==int(T<Last));
            LLShoreEffort E{};
            for(int I=0;I<Shore->efforts;++I)if(Shore->effort[I].id==Id)E=Shore->effort[I];
            assert(E.id==Id&&E.piece==P.picked);
            ll_view(Probe.GetData(),Picture.Get());
            const auto* Actor=std::find_if(Picture->actors,Picture->actors+Picture->count,
                [Id](const LLActor& L){return L.id==Id;});
            assert(Actor<Picture->actors+Picture->count&&Actor->holding==G.reed.slot);
            const float Pressure=std::max(0.f,Actor->grip);
            assert(E.grip==.011f*(Pressure*Pressure)/16);
            assert(E.carry==(Index?0.f:(.028f+.022f*Links)/(16*(.66f+.58f*Actor->power))));
            if(T==Tick+1){
                assert(!std::memcmp(&E,&Outcome->Cost,sizeof E)&&E.grip>0);
                assert(!std::memcmp(&G,&Outcome->Completed,sizeof G)&&!std::memcmp(&B,&Outcome->Body,sizeof B));
                assert(B.angle==A.angle&&(B.x!=A.x||B.y!=A.y));
            }
            Grip+=E.grip;Carry+=E.carry;
            ll_history_step(Data.GetData(),Notes.Get(),1);
            assert(Probe==Data);
            int Cause=0;
            for(int I=0;I<Shore->hauls;++I)if(Shore->haul[I].holder==Id)Cause=Shore->haul[I].release;
            assert(Cause==(Index?LL_SHORE_UNKNOWN:T==Last?LL_SHORE_RELEASE_GRIP:LL_SHORE_HELD));
            if(T==Tick+1||T==Last){
                Hashes(Data,*Notes,Draws[Mark++]);
                std::printf("completed %d held %d pair %d cause %d grip %.9g carry %.9g total %.17g %.17g "
                            "effortHash %u gripHash %u poseHash %u\n",T,G.reed.slot,G.activePair,Cause,E.grip,E.carry,Grip,Carry,
                            review_hash(&E,sizeof E),review_hash(&G,sizeof G),review_hash(&B,sizeof B));
            }
        }
        assert(Outcome->HeldTicks==Last-Tick-1&&Outcome->Released==(Index?0:3894));
        assert(Outcome->Cause==(Index?LL_SHORE_UNKNOWN:LL_SHORE_RELEASE_GRIP));
        assert(Grip==Outcome->GripTotal&&Carry==Outcome->CarryTotal);
    }
    assert(Mark==8);
}

void Hidden(const FLineReplay& R)
{
    assert(!R.Ready());
    for(int I=0;I<3;++I)assert(!R.Birth(I)&&!R.Pickup(I)&&!R.Outcome(I));
}

void Next(FLineReplay& R)
{
    Hidden(R);
    const int Tick=R.ScannedTick();
    assert(R.Advance()&&R.ScannedTick()>Tick&&R.ScannedTick()<=Tick+64);
    assert(R.Ready()==(R.ScannedTick()==4699));
}

void Run()
{
    FCommandLine::Flags="-LumeProof";
    FLumeClock Player,Study;
    assert(Player.ResetRules(71038,LL_RULE_WORKING_SHORE_V1));
    Visit(Player,4699);
    Visit(Player,3856.75);
    Player.Frame.Focus=Player.Frame.Bodies[0].Id;
    const FSnapshot Original(Player);
    const auto Saves=Player.Library();
    for(uint32 Rule:{LL_RULE_BLUEPRINT,LL_RULE_BLUEPRINT_FIXED,LL_RULE_BLUEPRINT_MARKER}){
        assert(!Player.ResetRules(71038,Rule)&&!Study.ResetStudy(71038,Rule));
    }
    FLineReplay Line,Other;
    assert(!Line.Advance()&&Line.Begin()&&Other.Begin());
    const auto First=Line.RunId(),Second=Other.RunId();
    assert(First!=Second&&First!=FGuid{}&&Second!=FGuid{});
    while(Line.ScannedTick()<3894){
        Next(Line);
        Next(Other);
    }
    // Two births and the full first hold are still private at cancellation.
    Other.Cancel();
    Hidden(Other);
    assert(!Other.Advance()&&Other.RunId()==FGuid{}&&Other.ScannedTick()==0);
    assert(Other.Begin()&&Other.RunId()!=First&&Other.RunId()!=Second);
    while(!Other.Ready()){
        if(!Line.Ready())Next(Line);
        Next(Other);
    }
    assert(Line.Ready()&&Line.RunId()==First&&Line.ScannedTick()==4699);
    assert(!Line.Birth(-1)&&!Line.Birth(3)&&!Line.Pickup(-1)&&!Line.Pickup(2)&&!Line.Outcome(-1)&&!Line.Outcome(2));
    for(int I=0;I<3;++I)assert(!std::memcmp(Line.Birth(I),Other.Birth(I),sizeof(LLBlueprintBirth)));
    for(int I=0;I<2;++I){
        assert(!std::memcmp(Line.Pickup(I),Other.Pickup(I),sizeof(LLBlueprintPickup)));
        assert(Line.Outcome(I)->Released==Other.Outcome(I)->Released);
    }
    Other.Cancel();
    Hidden(Other);
    Compare(Line);
    Line.Cancel();
    Hidden(Line);
    Original.Check(Player);
    const auto After=Player.Library();
    assert(Saves.Num()==After.Num());
    for(int I=0;I<Saves.Num();++I)assert(After[I].Leaf==Saves[I].Leaf&&After[I].When==Saves[I].When);
    std::puts("PASS rule 110 #39 -> #47 -> #52, 8 checkpoints, 39 completed steps, masked choices, paid effort, release, cancellation and same-seed isolation");
}
}

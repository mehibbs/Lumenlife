// Opt in with -Phase Long. The reference never rewinds or restores. The
// player clock continues from a fresh restore at both manual checkpoints.
namespace CheckForms
{
// Checked against the unbroken native path when the optional rule was
// admitted. Keep a regression visible even if both paths change together.
struct FLongPoint
{
    int Tick,Lives,Dead;
    uint32 World,Tide,Body,Lights,Blueprint,Rng,History;
};
constexpr FLongPoint LongPoints[]={
    {9600,115,79,3920709257u,995989397u,680851209u,26825831u,2206190320u,335741058u,3017972444u},
    {110400,1664,1610,1562742940u,1434268089u,35325075u,1657892870u,3115593305u,491645476u,3502376665u},
    {115199,1729,1689,2967030228u,2499476754u,266455021u,1759975219u,1902073107u,3661672860u,2843159825u},
    {115200,1729,1689,3748419570u,2765433325u,266455021u,1759975219u,1902073107u,4161955677u,2240238967u},
    {116080,1744,1703,3569529865u,4104751689u,1447920524u,484571204u,3805799006u,3636238659u,3346451196u}
};

void Long()
{
    FCommandLine::Flags="-LumeProof";
    FLumeClock C;
    assert(C.ResetRules(709,LL_RULE_BLUEPRINT));
    auto Reference=MakeUnique<FAdmissions>(709);
    const auto Stop=[&](const FLongPoint& X){
        const int Tick=X.Tick;
        Visit(C,Tick);
        assert(!C.InPast()&&C.Present()==Tick&&C.Oldest()==Tick-4800);
        C.Frame.Focus=C.Frame.Bodies.IsEmpty()?0:C.Frame.Bodies[0].Id;
        Reference->Match(C);
        LLShoreHashes H{};
        uint32 Hash=0;
        assert(C.ShoreHashes(H)&&C.BlueprintHash(Hash));
        assert(C.Record().epoch==1&&C.Record().serial==X.Lives&&C.Record().deaths==X.Dead);
        assert(C.StateHash()==X.World&&C.TideHash()==X.Tide&&!C.SocialHash()&&H.rules==655854939u);
        assert(H.body==X.Body&&H.lights==X.Lights&&Hash==X.Blueprint);
        assert(review_rng(Reference->World.GetData())==X.Rng&&review_hash(&C.Record(),sizeof(LLHistory))==X.History);
        std::printf("709 Forms tick %d world %u tide %u social %u rules %u body %u lights %u blueprint %u "
                    "rng %u history %u era %d admissions %d dead %d alive %d\n",Tick,
                    C.StateHash(),C.TideHash(),C.SocialHash(),H.rules,H.body,H.lights,Hash,
                    review_rng(Reference->World.GetData()),review_hash(&C.Record(),sizeof(LLHistory)),
                    C.Record().epoch,C.Record().serial,C.Record().deaths,C.Record().count);
        return MakeUnique<FSnapshot>(C);
    };
    const auto Resume=[&](const FSnapshot& Original){
        const FManual Save(C);
        assert(Save.Item.Seed==709&&Save.Item.Rules==110&&!Save.Item.bAuto&&Save.Item.Tick==Original.Present);
        FLumeClock Cold;
        assert(Cold.Restore(Save.Item));
        Original.Check(Cold,true);
        Reference->Match(Cold);
        const auto Ring=FDistrictSession::Stamps(Cold);
        assert(Ring==size_t(32)*(ll_size()+sizeof(LLHistory))&&Cold.Oldest()==C.Oldest());
        const FManual Again(Cold);
        assert(Again.Item.Leaf!=Save.Item.Leaf&&Again.Json==Save.Json);
        assert(Save.Json.Len()==(Save.Item.Tick==9600?3476454:3476461));
        // Normalize just the version fields for the original Forms hashes.
        FString Historical=Save.Json;
        assert(Historical.StartsWith("{\"format\":\"lumen-12.1\",\"schema\":121001,"));
        Historical.replace(Historical.find("lumen-12.1"),10,"lumen-11.0");
        Historical.replace(Historical.find("121001"),6,"110001");
        assert(review_hash(*Historical,Historical.Len())==(Save.Item.Tick==9600?2441695306u:2522995410u));
        std::printf("PASS 709 Forms cold restore tick %d manual and re-export %d identical bytes json %u ring %zu\n",
                    Save.Item.Tick,Save.Json.Len(),review_hash(*Save.Json,Save.Json.Len()),Ring);
        C=MoveTemp(Cold);
    };

    Resume(*Stop(LongPoints[0]));
    const auto Oldest=Stop(LongPoints[1]);
    const auto Previous=Stop(LongPoints[2]);
    const auto Live=Stop(LongPoints[3]);
    Resume(*Live);
    const auto Run=C.Ledger.RunId();
    for(const auto* Point:{Previous.Get(),Oldest.Get()}){
        Visit(C,Point->Present);
        assert(C.InPast()&&C.Present()==115200&&C.Oldest()==110400&&C.Ledger.RunId()==Run);
        assert(FDistrictSession::Source(C)==Point->Data&&!std::memcmp(&C.Record(),&Point->Notes,sizeof(LLHistory)));
        assert(FDistrictSession::Active(C)==Live->Data&&!std::memcmp(&FDistrictSession::LiveRecord(C),&Live->Notes,sizeof(LLHistory)));
        Reference->CheckLives(C);
        TArray<uint8> Copy;
        assert(C.CopyShoreAt(Point->Present,Copy)&&Copy==Point->Data);
        assert(!C.CopyShoreAt(Point->Present+1,Copy)&&!C.CopyShoreAt(110399,Copy)&&Copy.IsEmpty());
        Visit(C,115200);
        Live->Check(C,true);
        assert(C.Ledger.RunId()==Run);
        std::printf("PASS 709 Forms rewind %d with live bytes, history and admission cut preserved\n",Point->Present);
    }
    Stop(LongPoints[4]);
    assert(C.Ledger.RunId()==Run);
    std::puts("PASS 709 Forms resumed through 116080 with every admission and death checked against the unbroken run");
}
}

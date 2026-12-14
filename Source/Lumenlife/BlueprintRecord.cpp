#include "BlueprintRecord.h"
#include "GrowthRules.h"
#include "LumeClock.h"

namespace LumeBlueprint
{
namespace
{
// Verified on the rule 100 haul stream. These are checks on a reconstruction,
// never inputs to a step. Retain only the five worlds just before pickup.
struct FCheck
{
    int32 Tick;
    uint32 World,Tide,Body,Lights;

    bool Matches(const void* Data) const
    {
        LLShoreHashes H{};
        return ll_tick(Data)==Tick&&ll_rules(Data)==LL_RULE_WORKING_SHORE_V1&&
            ll_shore_hashes(Data,&H)&&H.rules==89986737u&&H.body==Body&&H.lights==Lights&&
            ll_hash(Data)==World&&ll_tide_hash(Data)==Tide;
    }
};
struct FHold
{
    int32 Member,Id,Birth,Piece;
    bool Adult;
    FCheck Before,Pickup,Release;
};
constexpr FHold Holds[]={
    {2,46,2263,76,true, {3853,3519043112u,3808412263u,3481649518u,2004020436u},
                        {3854,3630119681u,2040692485u,3481649518u,2004020436u},
                        {3932,3218340931u,1893096029u,2305649u,3942628500u}},
    {1,51,3978,81,false,{3991,244608389u,2269932471u,2305649u,2295702710u},
                        {3992,3584113431u,73777045u,2305649u,2295702710u},
                        {4017,1689374283u,1928445411u,2305649u,1804841968u}},
    {1,51,3978,87,true, {4664,3720169669u,463415501u,3481649518u,2011740021u},
                        {4665,4195019865u,885921017u,3481649518u,2011740021u},
                        {4743,78417794u,4040849724u,3481649518u,2411421879u}},
    {0,56,4978,68,false,{5302,1977446537u,2240377766u,1515740455u,3350724705u},
                        {5303,2379673624u,689558113u,1515740455u,3350724705u},
                        {5351,15997317u,2403293279u,1515740455u,2577904690u}},
    {0,56,4978,55,true, {5504,3714509751u,1979991890u,2305649u,292051461u},
                        {5505,521073005u,2262357802u,2305649u,292051461u},
                        {5507,3864933547u,3318896537u,2305649u,432068532u}}
};
constexpr int32 HoldCount=sizeof Holds/sizeof *Holds;
static_assert(Holds[0].Before.Tick==FRecord::RecordingFirst&&Holds[HoldCount-1].Release.Tick==FRecord::RecordingThrough);

bool Same(const FReceipt& A,const FReceipt& B)
{
    return A.Tick>0&&A.Run==B.Run&&A.Rules==B.Rules&&A.Seed==B.Seed&&A.Era==B.Era&&
        A.Id==B.Id&&A.Birth==B.Birth&&A.Tick==B.Tick&&A.Piece==B.Piece&&A.Born==B.Born&&
        A.Revision==B.Revision&&A.GrabTick==B.GrabTick&&A.Pair==B.Pair&&A.Tip==B.Tip&&
        A.Released==B.Released&&A.Cause==B.Cause;
}

void Clip(FReceipt& R,int32 Tick)
{
    if(R.Tick>Tick)R={};
    else if(R.Released>Tick)R.Released=R.Cause=0;
}

bool Follow(FReceipt& R,const LLShoreTick& Step,const LLMaterials& M)
{
    if(!R.Tick||R.Released)return true;
    if(R.Era!=Step.scope.epoch||R.Piece>M.count)return false;
    const auto& P=M.pieces[R.Piece-1];
    if(P.born!=R.Born||P.grabTick!=R.GrabTick)return false;
    for(int32 I=0;I<Step.hauls;++I){
        const auto& H=Step.haul[I];
        if(H.holder!=R.Id)continue;
        if(H.reed.slot!=R.Piece||H.reed.born!=R.Born||H.pair!=R.Pair||H.revision!=P.revision)return false;
        if(H.release==LL_SHORE_HELD)return P.owner==R.Id&&P.revision==R.Revision;
        // Placement can advance the revision on the release tick itself.
        if(P.owner||P.revision<R.Revision||P.revision-R.Revision>1||
           H.release<LL_SHORE_RELEASE_GRIP||H.release>LL_SHORE_RELEASE_DISABLED)return false;
        R.Released=Step.scope.tick;
        R.Cause=H.release;
        return true;
    }
    return false;
}
}

struct FRecord::FState
{
    struct FWork
    {
        TArray<uint8> Data;
        LLShoreTick Step{};
        // The recording owns its own admission stream. Live reads instead
        // use the existing ledger and compare with the paused player's bytes.
        TArray<uint8> Control;
        TUniquePtr<FLifeLedger> Ledger;
        TUniquePtr<LLHistory> History;
    };
    TUniquePtr<FWork> Work;
    TArray<uint8> Stamps[HoldCount];
    struct FRelative { int32 Entered,Death; uint8 Lines,Direct; };
    TArray<FRelative> Kin;
    FView Line;
    double Cursor=0;
    int32 Present=0,Scanned=0,First=INDEX_NONE;
    bool bRecording=false;

    bool Matches(const FLumeClock* Clock) const
    {
        if(bRecording)return !Clock;
        return Clock&&!Clock->Review&&Clock->Ledger.Complete()&&Clock->Ledger.RunId()==Line.Run&&
            Clock->Frame.Seed==Line.Seed&&Clock->Frame.Rules==Line.Rules&&Clock->Frame.Tick==Line.Tick&&
            Clock->Cursor()==Cursor&&Clock->Present()==Present&&Clock->Record().tick==Line.Tick;
    }

    bool Family(const FLifeLedger& Ledger,int32 Id,int32 Serial)
    {
        if(!Ledger.Complete()||Ledger.RunId()!=Line.Run||Id<=0||Id>Serial||Serial>Ledger.Num())return false;
        int32 Count=0;
        while(Count<3&&Id){
            auto& Life=Line.Members[Count].Life;
            if((bRecording&&Id!=Life.Id)||!Ledger.ReadOne(Id,Line.Tick,Life))return false;
            if(Count&&Life.Era!=Line.Members[0].Life.Era)return false;
            if(LumeHasGrowth(Line.Rules)){
                auto& Instruction=Line.Members[Count].Instruction;
                if(!Ledger.ReadInstruction(Id,Line.Tick,Instruction)||Instruction.seed!=Line.Seed)return false;
            }
            Id=Life.Parent;
            ++Count;
        }
        Line.Count=Count;

        // Serial order places every parent before its children. Carry three
        // membership bits down the tree, retaining only the related dates.
        const int32 Base=Line.Members[Count-1].Life.Id;
        TArray<uint8> Lines;
        Lines.SetNumZeroed(Serial-Base+1);
        for(int32 I=Base;I<=Serial;++I){
            FLifeRow Row;
            if(!Ledger.ReadOne(I,Line.Tick,Row))return false;
            if(Row.Era!=Line.Members[0].Life.Era)break;
            uint8 Mask=Row.Parent>=Base?Lines[Row.Parent-Base]:0;
            uint8 Direct=0;
            for(int32 J=0;J<Count;++J){
                const int32 Key=Line.Members[J].Life.Id;
                if(I==Key)Mask|=uint8(1<<J);
                if(Row.Parent==Key)Direct|=uint8(1<<J);
            }
            Lines[I-Base]=Mask;
            if(Mask)Kin.Add({Row.Entered,Row.Death,Mask,Direct});
        }
        return true;
    }

    bool Observe(const FLifeLedger& Ledger,bool Stepped)
    {
        auto* Data=Work->Data.GetData();
        const auto& M=*ll_materials(Data);
        if(M.count<0||M.count>MAT_MAX||ll_tick(Data)!=Scanned||ll_rules(Data)!=Line.Rules)return false;
        if(Stepped){
            const auto& Step=Work->Step;
            const auto& S=Step.scope;
            if(S.version!=LL_SHORE_ABI||S.complete!=1||S.rules!=Line.Rules||S.seed!=Line.Seed||
               S.tick!=Scanned||Step.hauls<0||Step.hauls>MAT_MAX)return false;
            for(int32 I=0;I<Line.Count;++I){
                auto& Member=Line.Members[I];
                if(!Follow(Member.Juvenile,Step,M)||!Follow(Member.Adult,Step,M))return false;
            }
        }
        // A new end-of-tick hold is identifiable even on the oldest stamp.
        // Never infer a pickup from the first sight of an ongoing hold.
        for(int32 Slot=1;Slot<=M.count;++Slot){
            const auto& P=M.pieces[Slot-1];
            if(!P.owner||P.grabTick!=Scanned)continue;
            for(int32 I=0;I<Line.Count;++I){
                auto& Member=Line.Members[I];
                if(P.owner!=Member.Life.Id)continue;
                FLifeRow Life;
                LLShoreBody Body{};
                if(!Ledger.ReadOne(P.owner,Scanned,Life)||Life.Death||!Life.bHasBody||
                   (Life.Parent&&Life.Entered==Scanned)||!ll_shore_body(Data,P.owner,&Body))return false;
                if(LumeHasGrowth(Line.Rules)){
                    LLBlueprintBirth Observed{};
                    if(!ll_blueprint_birth(Data,P.owner,&Observed)||
                       FMemory::Memcmp(&Observed,&Member.Instruction,sizeof Observed))return false;
                }
                const auto& S=Body.scope;
                const auto& G=Body.grip;
                if(S.version!=LL_SHORE_BODY_ABI||S.complete!=1||S.rules!=Line.Rules||S.seed!=Line.Seed||
                   S.epoch!=Life.Era||S.tick!=Scanned||G.id!=Life.Id||G.birth!=Life.Birth||G.pairs!=Life.Pairs||
                   G.reed.slot!=Slot||G.reed.born!=P.born||G.activePair<1||G.activePair>G.pairs||G.activePair!=G.boundPair||
                   Body.birth.reach!=Life.Reach||Body.birth.power!=Life.Power||!(Body.growth>=0&&Body.growth<=1))return false;
                FReceipt& R=Body.growth==1?Member.Adult:Member.Juvenile;
                if(!R.Tick)R={Line.Run,Line.Rules,Line.Seed,Life.Era,Life.Id,Life.Birth,Scanned,
                              Slot,P.born,P.revision,P.grabTick,G.activePair,1};
            }
        }
        return true;
    }

    bool CheckRecording()
    {
        for(int32 I=0;I<HoldCount;++I){
            const auto& H=Holds[I];
            const auto& Member=Line.Members[H.Member];
            const auto& R=H.Adult?Member.Adult:Member.Juvenile;
            if(Scanned==H.Before.Tick){
                if(R.Tick||!H.Before.Matches(Work->Data.GetData()))return false;
                Stamps[I]=Work->Data;
            }
            if(Scanned==H.Pickup.Tick){
                if(!H.Pickup.Matches(Work->Data.GetData())||R.Tick!=Scanned||R.Id!=H.Id||R.Birth!=H.Birth||
                   R.Era!=1||R.Piece!=H.Piece||R.Born!=3852||R.Revision||R.Pair!=1||R.Tip!=1)return false;
            }
            if(Scanned==H.Release.Tick&&(!H.Release.Matches(Work->Data.GetData())||
               R.Released!=Scanned||R.Cause!=LL_SHORE_RELEASE_GRIP))return false;
        }
        return true;
    }

    bool Advance(const FLumeClock* Clock)
    {
        if(!Matches(Clock))return false;
        if(!Work)return true;
        const int32 End=Scanned+FMath::Min(SliceTicks,Line.Tick-Scanned);
        if(bRecording){
            Work->Ledger->Advance(Work->Control.GetData(),*Work->History,End-Scanned);
            if(!Work->Ledger->Complete()||Work->History->tick!=End)return false;
        }
        const auto& Ledger=bRecording?*Work->Ledger:Clock->Ledger;
        while(Scanned<End){
            ++Scanned;
            if(!ll_shore_step(Work->Data.GetData(),&Work->Step)||!Observe(Ledger,true))return false;
            if(bRecording&&!CheckRecording())return false;
        }
        if(Scanned!=Line.Tick)return true;
        if(!ll_valid(Work->Data.GetData()))return false;
        if(bRecording){
            if(Work->History->epoch!=1||Work->History->serial!=Ledger.Num()||
               !Family(Ledger,56,Ledger.Num())||Line.Count!=3||Line.Members[2].Juvenile.Tick)return false;
            for(const auto& Member:Line.Members)if(Member.Life.Pairs!=4||Member.Life.bHasBias)return false;
        }else if(!Clock->CopyShore(Work->Control))return false;
        if(Work->Data!=Work->Control)return false;
        Work.Reset();
        return true;
    }
};

FRecord::FRecord()=default;
FRecord::~FRecord()=default;
FRecord::FRecord(FRecord&&)=default;
FRecord& FRecord::operator=(FRecord&&)=default;
void FRecord::Cancel(){State.Reset();}
bool FRecord::Ready() const{return State&&!State->Work;}
int32 FRecord::ScannedTick() const{return State?State->Scanned:0;}
int32 FRecord::FirstCopyTick() const{return State?State->First:INDEX_NONE;}

bool FRecord::BeginRecording()
{
    Cancel();
    auto S=MakeUnique<FState>();
    S->bRecording=true;
    S->First=RecordingFirst;
    auto& Line=S->Line;
    Line.Seed=71038;Line.Rules=LL_RULE_WORKING_SHORE_V1;Line.Tick=RecordingThrough;
    Line.Count=3;
    for(const auto& H:Holds)Line.Members[H.Member].Life.Id=H.Id;
    S->Work=MakeUnique<FState::FWork>();
    auto& W=*S->Work;
    W.Data.SetNumUninitialized(ll_size());
    if(!ll_init_rules(W.Data.GetData(),Line.Seed,Line.Rules))return false;
    W.Control=W.Data;
    W.Ledger=MakeUnique<FLifeLedger>();
    W.History=MakeUnique<LLHistory>();
    W.Ledger->Begin(W.Control.GetData(),*W.History);
    if(!W.Ledger->Complete())return false;
    Line.Run=W.Ledger->RunId();
    State=MoveTemp(S);
    return true;
}

bool FRecord::Begin(const FLumeClock& Clock,int32 Id)
{
    Cancel();
    LLShoreHashes Hashes{};
    if(!Clock.Ledger.Complete()||Clock.Review||Clock.Frame.Tick!=FMath::FloorToInt(Clock.Cursor())||
       Clock.Frame.Tick!=Clock.Record().tick||Clock.Frame.Tick!=Clock.Sample().tick||
       Clock.Frame.Seed!=Clock.Sample().seed||Clock.Frame.Epoch!=Clock.Record().epoch||
       Clock.Record().count!=Clock.Sample().count||!Clock.ShoreHashes(Hashes))return false;
    auto S=MakeUnique<FState>();
    auto& Line=S->Line;
    Line.Run=Clock.Ledger.RunId();Line.Seed=Clock.Frame.Seed;Line.Rules=Clock.Frame.Rules;
    S->Cursor=Clock.Cursor();S->Present=Clock.Present();S->Scanned=Line.Tick=Clock.Frame.Tick;
    if(!S->Family(Clock.Ledger,Id,Clock.Record().serial))return false;
    if(Clock.IsWorkingShore()||Clock.IsBlueprint()){
        S->First=Clock.Oldest();
        int32 Start=Line.Tick;
        bool Any=false;
        for(int32 I=0;I<Line.Count;++I){
            const auto& Life=Line.Members[I].Life;
            if(Life.Death&&Life.Death<=S->First)continue;
            Start=FMath::Min(Start,Life.Entered);
            Any=true;
        }
        if(Any){
            S->Scanned=FMath::Max(S->First,Start);
            S->Work=MakeUnique<FState::FWork>();
            if(!Clock.CopyShoreAt(S->Scanned,S->Work->Data)||!S->Observe(Clock.Ledger,false))return false;
        }
    }
    State=MoveTemp(S);
    return true;
}

bool FRecord::Advance(const FLumeClock* Clock)
{
    if(State&&State->Advance(Clock))return true;
    Cancel();
    return false;
}

bool FRecord::ReadAt(int32 Tick,FView& Out,const FLumeClock* Clock) const
{
    Out={};
    if(!Ready()||!State->Matches(Clock)||Tick<0||Tick>State->Line.Tick)return false;
    const auto& Line=State->Line;
    for(int32 I=0;I<Line.Count;++I){
        const auto& Source=Line.Members[I];
        if(Source.Life.Entered>Tick)continue;
        auto& M=Out.Members[Out.Count++];
        M=Source;
        if(M.Life.Death>Tick)M.Life.Death=0;
        Clip(M.Juvenile,Tick);Clip(M.Adult,Tick);
        const int32 Start=State->bRecording?0:State->First;
        const int32 End=M.Life.Death?M.Life.Death-1:Tick;
        if(Start!=INDEX_NONE&&End>=Start){
            M.From=FMath::Max(Start,M.Life.Entered);M.Through=End;
            M.Coverage=M.From==M.Life.Entered?ECoverage::Complete:ECoverage::Clipped;
        }
        for(const auto& K:State->Kin){
            if(K.Entered>Tick)break;
            if(!(K.Lines&(1<<I)))continue;
            if(K.Direct&(1<<I))++M.Children;
            if(!K.Death||K.Death>Tick)++M.Living;
            else M.LostAt=FMath::Max(M.LostAt,K.Death);
        }
        if(M.Living)M.LostAt=0;
    }
    if(!Out.Count)return false;
    Out.Run=Line.Run;Out.Seed=Line.Seed;Out.Rules=Line.Rules;Out.Tick=Tick;
    return true;
}

bool FRecord::CopyAt(int32 Tick,TArray<uint8>& Out,const FLumeClock* Clock) const
{
    Out.Reset();
    if(!Ready()||!State->Matches(Clock)||State->First==INDEX_NONE||
       Tick<State->First||Tick>State->Line.Tick)return false;
    if(Clock)return Clock->CopyShoreAt(Tick,Out);
    int32 I=HoldCount-1;
    while(I>0&&Holds[I].Before.Tick>Tick)--I;
    const auto& H=Holds[I];
    const auto& Stamp=State->Stamps[I];
    if(Stamp.Num()!=int32(ll_size())||ll_tick(Stamp.GetData())!=H.Before.Tick)return false;
    Out=Stamp;
    if(Tick>H.Before.Tick)ll_step(Out.GetData(),Tick-H.Before.Tick);
    if(ll_tick(Out.GetData())==Tick&&ll_rules(Out.GetData())==State->Line.Rules&&ll_valid(Out.GetData()))return true;
    Out.Reset();
    return false;
}

bool FRecord::Resolve(const FReceipt& Key,int32 Cursor,const FLumeClock* Clock) const
{
    FView View;
    if(!ReadAt(Cursor,View,Clock))return false;
    for(int32 I=0;I<View.Count;++I)
        if(Same(Key,View.Members[I].Juvenile)||Same(Key,View.Members[I].Adult))return true;
    return false;
}
}

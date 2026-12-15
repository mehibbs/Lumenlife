// The same isolated platform adapter as ShoreReplay. Compile the original
// clock, lifetime ledger, pins and retained sites without a game process.
#include "../ShoreReplay/Standalone.h"
#include "LumeClock.cpp"
#include "LifeLedger.cpp"
#include "LessonMemory.cpp"
#include "SiteMemory.cpp"

#ifdef NDEBUG
#error This test requires assertions
#endif

static_assert(LL_RULE_TASTE==112&&LL_TASTE_ABI==112001&&sizeof(FLifeRow)==112);
extern "C" unsigned review_rng(const void*);
extern "C" unsigned review_hash(const void*,unsigned);

struct FDistrictSession
{
    static const auto& Image(const FLumeClock& C){return C.Source();}
    static const auto& Live(const FLumeClock& C){return C.Active;}
    static const auto& Notes(const FLumeClock& C){return *C.LiveNotes;}
    static int Stamps(const FLumeClock& C){return C.Rewind.Num();}
};

namespace
{
using World=TArray<uint8>;

void Visit(FLumeClock& C,double Cursor)
{
    C.Seek(Cursor);
    C.Render();
    assert(C.Cursor()==Cursor&&C.Frame.Tick==int(Cursor)&&C.Record().tick==C.Frame.Tick);
    assert(C.Sample().tick==C.Frame.Tick&&C.Frame.Epoch==C.Record().epoch);
    assert(C.Ledger.Complete()&&C.Frame.Bodies.Num()==C.Record().count);
}

unsigned Mix(unsigned X)
{
    X=(X^(X>>16))*0x7feb352du;
    X=(X^(X>>15))*0x846ca68bu;
    return X^(X>>16);
}

void CheckFood(unsigned Seed,const LLTasteFood& Food)
{
    unsigned Key=Mix(Seed^110001u^0x464f4f44u);
    for(unsigned Field:{unsigned(Food.era),unsigned(Food.slot),unsigned(Food.born),Food.generation})
        Key=Mix(Key^Field);
    const bool Fleck=Mix(Key^0x53524331u)<0x80000000u;
    assert(Food.profile==(Fleck?37:811)&&Food.source==(Fleck?17:439)&&Food.partA==(Fleck?900:100));
}

// Check the presentation against the completed native source. Slot keys
// address the full pool while picture indices skip all empty slots.
void CheckFrame(const FLumeClock& C)
{
    const auto& Frame=C.Frame;
    const auto& Picture=C.Sample();
    const void* Data=FDistrictSession::Image(C).GetData();
    LLTasteFrame Taste{};
    assert(C.IsBlueprint()&&!C.IsWorkingShore()&&Frame.bWild&&!C.HasSocialMemory());
    assert(ll_taste_frame(Data,&Taste)&&Taste.version==LL_TASTE_ABI&&Taste.rules==LL_RULE_TASTE);
    assert(Taste.tick==Frame.Tick&&Taste.seed==Frame.Seed&&Taste.epoch==Frame.Epoch);
    assert(Taste.count==Frame.Bodies.Num()&&Taste.numFood==Frame.Food.Num());
    assert(Picture.count==Taste.count&&Picture.numFood==Taste.numFood);
    int Previous=0;
    for(int I=0;I<Taste.numFood;++I){
        const auto& P=Picture.food[I];
        const auto& R=Taste.food[I];
        const auto& F=Frame.Food[I];
        assert(R.slot>Previous&&R.slot<=320&&R.generation&&R.born<=Taste.tick);
        Previous=R.slot;
        assert(F.Type==P.kind&&F.Position.X==10*P.x&&F.Position.Y==10*P.y);
        assert(F.Profile==R.profile&&F.SourceId==R.source&&F.PartA==R.partA);
        if(P.kind==1){
            CheckFood(Frame.Seed,R);
            LLShoreLight Key{};
            float X=0,Y=0;
            assert(ll_shore_light(Data,R.slot,&Key,&X,&Y)&&X==P.x&&Y==P.y);
            assert(Key.slot==R.slot&&Key.born==R.born&&Key.generation==R.generation);
        }else assert(P.kind==2&&!F.Profile&&!F.SourceId&&!F.PartA);
    }
    for(int I=0;I<Taste.count;++I){
        const auto& A=Taste.actors[I];
        const auto& B=Frame.Bodies[I];
        assert(A.id==B.Id&&A.birth==B.Birth&&A.units==B.DietUnits&&A.parentUnits==B.ParentDietUnits);
        assert(A.flecks==B.Flecks&&A.grains==B.Grains&&A.flecks+A.grains==B.Meals);
        assert(A.fleckEnergy==B.FleckEnergy&&A.grainEnergy==B.GrainEnergy);
        assert(B.bHasShoreBody&&B.bHasShoreGrip&&B.ShoreBody.scope.rules==LL_RULE_TASTE);
        assert(B.ShoreBody.scope.tick==Frame.Tick&&B.ShoreGrip.boundPair==1);
    }
}

struct FLife
{
    LLBlueprintBirth Growth{};
    int Entered=0,Death=0;
    LLTasteActor Diet{};
};

// Forward only. Rebuild digestive allocations at each admission and add
// the actual credits in contact order, before any death swap on that tick.
struct FTruth
{
    unsigned Seed;
    World Data,Tape;
    LLHistory History{};
    LLLifeWatch Watch{};
    LLTasteTick Events{};
    LLShoreTick Shore{};
    TArray<FLife> Lives;
    int Meals=0,Zero=0,Pushes=0;

    static int Admit(void* User,int Tick,int Id,const LLEntry* Entry)
    {
        auto& R=*static_cast<FTruth*>(User);
        if(!Entry){
            assert(Id>0&&Id<=R.Lives.Num()&&!R.Lives[Id-1].Death);
            R.Lives[Id-1].Death=Tick;
            return 1;
        }
        assert(Id==R.Lives.Num()+1);
        auto& Life=R.Lives.AddDefaulted_GetRef();
        auto& Growth=Life.Growth;
        assert(ll_blueprint_birth(R.Data.GetData(),Id,&Growth));
        assert(Growth.rules==LL_RULE_TASTE&&Growth.seed==R.Seed&&Growth.id==Id);
        assert(Growth.epoch==Entry->epoch&&Growth.parent==Entry->parent&&Growth.birth==Entry->birth);
        Life.Entered=Tick;
        auto& Diet=Life.Diet;
        Diet.id=Id;
        Diet.birth=Entry->birth;
        if(Entry->parent){
            Diet.parentUnits=R.Lives[Entry->parent-1].Diet.units;
            unsigned Key=Mix(R.Seed^0x44494701u);
            for(unsigned Field:{unsigned(Entry->epoch),unsigned(Entry->parent),unsigned(Id),0u})
                Key=Mix(Key^Field);
            int Step=Key%16==0?-1:Key%16==1?1:0;
            Diet.units=Diet.parentUnits+Step;
            if(Diet.units>8||Diet.units< -8)Diet.units=Diet.parentUnits-Step;
        }
        return 1;
    }

    explicit FTruth(unsigned InSeed):Seed(InSeed)
    {
        Data.SetNumZeroed(ll_size());
        assert(ll_init_rules(Data.GetData(),Seed,LL_RULE_TASTE));
        assert(ll_lives_init(Data.GetData(),&History,&Watch,&Admit,this));
        Tape=Data;
    }

    void To(int Tick)
    {
        assert(Tick>=History.tick);
        while(History.tick<Tick){
            assert(ll_taste_step(Tape.GetData(),&Events,&Shore));
            assert(ll_lives_step(Data.GetData(),&History,1,&Watch,&Admit,this));
            assert(Events.scope.complete&&Events.scope.tick==History.tick&&Events.scope.rules==LL_RULE_TASTE);
            assert(Shore.scope.complete&&Shore.meals==Events.meals);
            Pushes+=Shore.effects;
            for(int I=0;I<Events.meals;I++){
                const auto& M=Events.meal[I];
                auto& Diet=Lives[M.id-1].Diet;
                assert(M.id==Shore.meal[I].eater&&M.absorbed==Shore.meal[I].absorbed);
                assert(M.birth==Diet.birth&&M.units==Diet.units&&M.food.slot==Shore.meal[I].light.slot);
                CheckFood(Seed,M.food);
                ++Meals;
                Zero+=M.absorbed==0;
                if(M.food.profile==LL_TASTE_FLECK){
                    ++Diet.flecks;
                    Diet.fleckEnergy+=M.absorbed;
                }else{
                    ++Diet.grains;
                    Diet.grainEnergy+=M.absorbed;
                }
            }
        }
        assert(Tape==Data);
    }

    void CheckLedger(const FLumeClock& C) const
    {
        const int Tick=C.Frame.Tick;
        assert(C.Ledger.Num()==Lives.Num());
        int Visible=0,Dead=0;
        for(const auto& Life:Lives){
            const int Id=Life.Growth.id;
            LLBlueprintBirth B{};
            FLifeRow Row;
            assert(!C.Ledger.ReadInstruction(Id,Life.Entered-1,B)&&!B.version);
            if(Life.Entered>Tick){
                assert(!C.Ledger.ReadOne(Id,Tick,Row)&&!C.Ledger.ReadInstruction(Id,Tick,B));
                continue;
            }
            assert(C.Ledger.ReadOne(Id,Tick,Row)&&Row.Entered==Life.Entered);
            assert(Row.Death==(Life.Death<=Tick?Life.Death:0));
            assert(C.Ledger.ReadInstruction(Id,Tick,B)&&!std::memcmp(&B,&Life.Growth,sizeof B));
            ++Visible;
            Dead+=Row.Death!=0;
        }
        assert(Visible==C.Record().serial&&Dead==C.Record().deaths);
    }

    void Match(const FLumeClock& C)
    {
        assert(FDistrictSession::Image(C)==Data&&!std::memcmp(&C.Record(),&History,sizeof History));
        uint32 Growth=0,Taste=0,Hash=0;
        assert(C.BlueprintHash(Growth)&&ll_blueprint_hash(Data.GetData(),&Hash)&&Growth==Hash);
        assert(C.TasteHash(Taste)&&ll_taste_hash(Data.GetData(),&Hash)&&Taste==Hash);
        CheckFrame(C);
        CheckLedger(C);
        for(const auto& B:C.Frame.Bodies){
            const auto& Life=Lives[B.Id-1];
            assert(!Life.Death&&Life.Diet.units==B.DietUnits&&Life.Diet.parentUnits==B.ParentDietUnits);
            assert(Life.Diet.flecks==B.Flecks&&Life.Diet.grains==B.Grains);
            assert(Life.Diet.fleckEnergy==B.FleckEnergy&&Life.Diet.grainEnergy==B.GrainEnergy);
            LLBlueprintBody Body{};
            assert(ll_blueprint_body(Data.GetData(),B.Id,&Body)&&Body.d==Life.Growth.applied/32.f);
            assert(Body.targetX==B.ShoreGrip.handX&&Body.targetY==B.ShoreGrip.handY);
        }
    }
};

struct FPoint
{
    World Bytes;
    LLHistory Notes;
    int Focus;
    uint32 Taste=0,Growth=0;

    explicit FPoint(const FLumeClock& C):
        Bytes(FDistrictSession::Image(C)),Notes(C.Record()),Focus(C.Frame.Focus)
    {
        assert(C.TasteHash(Taste)&&C.BlueprintHash(Growth));
    }
    void Check(const FLumeClock& C) const
    {
        assert(FDistrictSession::Image(C)==Bytes&&!std::memcmp(&C.Record(),&Notes,sizeof Notes));
        assert(C.Frame.Tick==Notes.tick&&C.Ledger.Complete());
        uint32 Hash=0;
        assert(C.TasteHash(Hash)&&Hash==Taste&&C.BlueprintHash(Hash)&&Hash==Growth);
        CheckFrame(C);
    }
};

struct FFile
{
    FSeaSave Item;
    FString Json;
    explicit FFile(const FLumeClock& C,bool Auto=false)
    {
        const auto File=C.Export(Auto);
        assert(!File.IsEmpty()&&FFileHelper::LoadFileToString(Json,*File));
        const auto Library=C.Library();
        const auto* Entry=Library.FindByPredicate([&](const auto& E){return E.Leaf==FPaths::GetCleanFilename(File);});
        assert(Entry&&Entry->bAuto==Auto&&Entry->Rules==C.Frame.Rules&&Entry->Seed==C.Frame.Seed);
        assert(Entry->Focus==C.Frame.Focus&&Entry->Tick==C.Frame.Tick&&Entry->bWild&&!Entry->bSocial);
        Item=*Entry;
        assert(Json.StartsWith("{\"format\":\"lumen-12.9\",\"schema\":129001,"));
    }
};

void Resume(FLumeClock& C,const FPoint& Original)
{
    const FFile Written(C);
    assert(Written.Item.Leaf.StartsWith("Lumenlife-129Taste-"));
    const auto Fields=FString::Printf(",\"blueprintHash\":%u,\"tasteHash\":%u,\"origin\":\"",Original.Growth,Original.Taste);
    assert(Written.Json.find(Fields)!=FString::npos);
    FLumeClock Cold;
    assert(Cold.Restore(Written.Item)&&Cold.Ledger.RunId()!=C.Ledger.RunId());
    assert(!Cold.InPast()&&Cold.Present()==Original.Notes.tick&&Cold.Frame.Focus==Original.Focus);
    Original.Check(Cold);
    const FFile Repeated(Cold);
    assert(Written.Item.Leaf!=Repeated.Item.Leaf&&Written.Json==Repeated.Json);
    std::printf("PASS %u cold manual %d world %u tide %u growth %u taste %u history %u rng %u bytes %d json %u\n",
        C.Frame.Seed,C.Frame.Tick,C.StateHash(),C.TideHash(),Original.Growth,Original.Taste,
        review_hash(&C.Record(),sizeof(LLHistory)),review_rng(Original.Bytes.GetData()),
        Written.Json.Len(),review_hash(*Written.Json,Written.Json.Len()));
    C=MoveTemp(Cold);
}

// Use a valid name and recompute the outer CRC for each damaged payload.
// The live clock must only be replaced after the whole reconstruction agrees.
void Damage(FLumeClock& C,const FFile& Saved)
{
    const auto Original=MakeUnique<FPoint>(C);
    const auto Run=C.Ledger.RunId();
    auto Reject=[&](const FString& Text,uint32 Rules){
        auto Bad=Saved.Item;
        Bad.Rules=Rules;
        const auto Nonce=FGuid::NewGuid().ToString().Left(8);
        Bad.Leaf=SaveLeaf(SaveFormat(Rules)->Manual,Bad.Seed,Bad.Tick,Bad.Focus,Nonce,Text);
        const auto File=FPaths::Combine(SaveFolder(),Bad.Leaf);
        assert(!FS::exists(*File)&&FFileHelper::SaveStringToFile(Text,*File,FFileHelper::EEncodingOptions::ForceUTF8WithoutBOM));
        assert(!C.Restore(Bad)&&Run==C.Ledger.RunId());
        Original->Check(C);
    };
    const FString Fields[]={FString::Printf(",\"blueprintHash\":%u",Original->Growth),
                            FString::Printf(",\"tasteHash\":%u",Original->Taste)};
    for(const auto& Field:Fields){
        auto At=Saved.Json.find(Field);
        assert(At!=FString::npos);
        auto Text=Saved.Json;
        auto& Digit=Text[At+Field.size()-1];
        Digit=Digit=='9'?'8':'9';
        Reject(Text,112);
        Text=Saved.Json;
        Text.erase(At,Field.size());
        Reject(Text,112);
        Text=Saved.Json;
        Text.insert(At,Field);
        Reject(Text,112);
    }
    Reject(Saved.Json,110);
    auto Wrong=Saved.Item;
    Wrong.Rules=110;
    assert(!C.Restore(Wrong));
    auto Text=Saved.Json;
    Text.replace(Text.find("\"rules\":112"),11,"\"rules\":110");
    Reject(Text,112);
    auto Mismatched=Saved.Json;
    Mismatched.replace(Mismatched.find("129001"),6,"128001");
    Reject(Mismatched,112);
    Reject(Saved.Json.Left(Saved.Json.Len()-1),112);
    assert(!C.ResetRules(C.Frame.Seed,LL_RULE_BLUEPRINT_MARKER)&&!C.ResetStudy(C.Frame.Seed,112));
    assert(C.Ledger.RunId()==Run);
    Original->Check(C);
    std::puts("PASS independently resealed changed, missing and duplicate hashes, wrong rule, old schema and truncation");
}

void CheckDisabled(const FLumeClock& C)
{
    uint32 Hash=1;
    assert(C.TasteHash(Hash)&&!Hash);
    for(const auto& P:C.Frame.Food)assert(!P.Profile&&!P.SourceId&&!P.PartA);
    for(const auto& B:C.Frame.Bodies)
        assert(!B.DietUnits&&!B.ParentDietUnits&&!B.Flecks&&!B.Grains&&!B.FleckEnergy&&!B.GrainEnergy);
}

void Boundaries()
{
    // The first fixture uses only this isolated proof directory.
    FLumeClock C;
    for(uint32 Rule:{LL_RULE_BLUEPRINT,LL_RULE_TASTE}){
        assert(C.ResetRules(71038,Rule));
        for(int I=1;I<=5;I++){
            Visit(C,I*32);
            C.Frame.Focus=C.Frame.Bodies[0].Id;
            const auto File=C.Export(true);
            const char* Prefix=Rule==112?"Lumenlife-129TasteAuto-":"Lumenlife-129FormsAuto-";
            assert(!File.IsEmpty()&&FPaths::GetCleanFilename(File).StartsWith(Prefix));
        }
    }
    int Taste=0,Forms=0;
    FSeaSave Latest;
    for(const auto& S:C.Library()){
        if(!S.bAuto)continue;
        assert((S.Rules==110||S.Rules==112)&&S.Tick>=64&&S.Tick<=160);
        (S.Rules==112?Taste:Forms)|=1<<(S.Tick/32);
        if(S.Rules==112&&S.Tick==160)Latest=S;
    }
    assert(Taste==60&&Forms==60&&C.Restore(Latest));
    CheckFrame(C);
    IFileManager::Get().FailMove=true;
    assert(C.Export(true).IsEmpty());
    IFileManager::Get().FailMove=false;
    Damage(C,FFile(C));
    assert(C.ResetRules(71038,110));
    Visit(C,9600);
    CheckDisabled(C);
    assert(C.IsBlueprint()&&!C.IsWorkingShore());
    C.Frame.Focus=C.Frame.Bodies[0].Id;
    const FFile FormsSave(C);
    // Rule 110, same version and canonical fields as before Taste support.
    FString Expected=FString::Printf("{\"format\":\"lumen-12.9\",\"schema\":129001,\"rules\":110,"
        "\"shore\":1,\"wild\":1,\"policy\":\"civilisation-5\",\"hz\":16,\"cells\":10,\"mask\":1023,"
        "\"seed\":71038,\"name\":\"Sea 71038\",\"tick\":9600,\"focus\":%d,\"pins\":\"\","
        "\"tide\":2823720450,\"social\":0,\"checksum\":850338290,\"rulesHash\":655854939,"
        "\"bodyHash\":352620193,\"lightsHash\":3724902761,\"blueprintHash\":3934307313,\"origin\":\"",C.Frame.Focus);
    Expected+=FBase64::Encode(ll_bytes(FDistrictSession::Image(C).GetData()),ll_state_size());
    Expected+="\"}";
    assert(FormsSave.Json==Expected&&FormsSave.Item.Leaf.StartsWith("Lumenlife-129Forms-"));
    assert(C.ResetRules(71038,112)&&C.Restore(FormsSave.Item));
    CheckDisabled(C);
    LLBlueprintBirth B{};
    assert(C.Ledger.ReadInstruction(1,0,B)&&B.rules==110);
    assert(C.ResetRules(71038,100)&&C.IsWorkingShore()&&!C.IsBlueprint());
    Visit(C,1);
    assert(!C.Ledger.ReadInstruction(1,0,B)&&!B.version);
    CheckDisabled(C);
    assert(C.Reset(71038,true)&&C.Frame.Rules==LL_RULE_WILD);
    FLumeClock Study;
    assert(Study.ResetStudy(71038,112)&&Study.IsBlueprint()&&!Study.CanResume());
    Study.Render();
    CheckFrame(Study);
    assert(!Study.Ledger.Complete()&&Study.Library().IsEmpty()&&Study.Export().IsEmpty());
    assert(!Study.Restore(FormsSave.Item)&&!Study.ResetRules(71038,112));
    std::puts("PASS isolated Taste/Forms rotation, automatic restore, unchanged 110 JSON, growth ledger reset and disposable camera");
}

void CheckRewind(FLumeClock& C,const FTruth& Truth,const FPoint& Past,const FPoint& Live)
{
    const auto Run=C.Ledger.RunId();
    Visit(C,Past.Notes.tick+.75);
    assert(C.InPast()&&C.Present()==Live.Notes.tick&&C.Export(true).IsEmpty());
    Past.Check(C);
    Truth.CheckLedger(C);
    assert(FDistrictSession::Live(C)==Live.Bytes);
    assert(!std::memcmp(&FDistrictSession::Notes(C),&Live.Notes,sizeof Live.Notes));
    World Copy;
    assert(C.CopyShore(Copy)&&Copy==Past.Bytes);
    assert(C.CopyShoreAt(Past.Notes.tick,Copy)&&Copy==Past.Bytes);
    assert(!C.CopyShoreAt(Past.Notes.tick+1,Copy)&&Copy.IsEmpty());
    assert(!C.CopyShoreAt(C.Oldest()-1,Copy)&&Copy.IsEmpty());
    Visit(C,Live.Notes.tick);
    Live.Check(C);
    assert(!C.InPast()&&C.Ledger.RunId()==Run);
}

void Focus(FLumeClock& C)
{
    C.Frame.Focus=C.Frame.Bodies.IsEmpty()?0:C.Frame.Bodies[0].Id;
}

// World, tide and ordinary random state from the active copy in
// Tests/MealCore/Expected.csv. The native extensions have their own hashes.
void CheckPilot(const FLumeClock& C,const FTruth& Truth)
{
    const bool First=C.Frame.Seed==71038;
    if(C.Frame.Tick==1920){
        assert(C.StateHash()==(First?474575319u:1578677078u));
        assert(C.TideHash()==(First?3048077710u:208928324u));
        assert(review_rng(Truth.Data.GetData())==(First?3484326601u:2974310974u));
        assert(Truth.Meals==(First?200:198));
    }else{
        assert(C.Frame.Tick==9600&&C.Oldest()==4800&&FDistrictSession::Stamps(C)==32);
        assert(C.StateHash()==(First?907768291u:3618537334u));
        assert(C.TideHash()==(First?1141970864u:774083005u));
        assert(review_rng(Truth.Data.GetData())==(First?2515058472u:866664509u));
        assert(Truth.Meals==(First?796:998)&&Truth.Zero==(First?0:1)&&Truth.Pushes==(First?330:1110));
        assert(C.Ledger.Num()==(First?102:115));
    }
}

void Pilot(unsigned Seed)
{
    auto Truth=MakeUnique<FTruth>(Seed);
    FLumeClock C;
    assert(C.ResetRules(Seed,LL_RULE_TASTE));
    const int FirstMeal=Seed==71038?1002:612;
    TUniquePtr<FPoint> Before,Oldest,Previous;
    int Samples=0;
    for(int Tick=0;Tick<=9600;Tick++){
        const int PreviousSerial=Truth->History.serial;
        const int Deaths=Truth->History.deaths;
        Truth->To(Tick);
        if(Tick%160&&Tick!=9599&&Tick!=FirstMeal-1&&Tick!=FirstMeal&&Tick!=1193&&
           PreviousSerial==Truth->History.serial&&Deaths==Truth->History.deaths&&
           !Truth->Events.meals&&!Truth->Shore.effects)continue;
        Visit(C,Tick);
        Truth->Match(C);
        ++Samples;
        if(Tick==1920||Tick==9600)CheckPilot(C,*Truth);
        if(Tick==FirstMeal-1){
            Visit(C,Tick+.75);
            Truth->Match(C);
            Focus(C);
            Before=MakeUnique<FPoint>(C);
        }
        if(Tick==FirstMeal){
            const auto& Event=Truth->Events;
            assert(Event.meals>0);
            const auto& M=Event.meal[0];
            assert(M.id==(Seed==71038?32:33)&&M.offered!=M.ordinary);
            const auto* Body=C.Frame.Get(M.id);
            assert(Body&&Body->DietUnits==M.units);
            C.Frame.Focus=M.id;
            const auto Live=MakeUnique<FPoint>(C);
            LLShoreBody Pose{};
            assert(C.ReadBodyAt(M.id,Tick,Pose)&&Pose.scope.rules==112&&Pose.scope.tick==Tick);
            CheckRewind(C,*Truth,*Before,*Live);
            Visit(C,Tick-1);
            C.Frame.Focus=M.id;
            const auto Paused=MakeUnique<FPoint>(C);
            Resume(C,*Paused);
            assert(!C.InPast()&&C.Present()==Tick-1);
            Visit(C,Tick);
            Live->Check(C);
            Truth->Match(C);
            std::printf("PASS %u #%d tick %d slot %d generation %u credit %.9g after rewound cold save\n",
                Seed,M.id,Tick,M.food.slot,M.food.generation,M.absorbed);
        }
        if(Tick==4800)Oldest=MakeUnique<FPoint>(C);
        if(Tick==9599)Previous=MakeUnique<FPoint>(C);
    }
    Focus(C);
    const auto Live=MakeUnique<FPoint>(C);
    Resume(C,*Live);
    CheckRewind(C,*Truth,*Previous,*Live);
    CheckRewind(C,*Truth,*Oldest,*Live);
    Truth->Match(C);
    std::printf("PASS %u through 9600, %d frames, %d lives, %d meals, %d zero, %d pushes and full rewind\n",
        Seed,Samples,C.Ledger.Num(),Truth->Meals,Truth->Zero,Truth->Pushes);
}

void Long()
{
    constexpr unsigned Seed=71038;
    auto Truth=MakeUnique<FTruth>(Seed);
    FLumeClock C;
    assert(C.ResetRules(Seed,LL_RULE_TASTE));
    auto Stop=[&](int Tick){
        Truth->To(Tick);
        Visit(C,Tick);
        Focus(C);
        Truth->Match(C);
        assert(C.Oldest()==Tick-4800&&FDistrictSession::Stamps(C)==32);
        std::printf("PASS %u taste tick %d, %d lives, %d deaths, %d solitary credits, world %u\n",
            Seed,Tick,C.Ledger.Num(),C.Record().deaths,Truth->Meals,C.StateHash());
        return MakeUnique<FPoint>(C);
    };
    Resume(C,*Stop(9600));
    const auto Oldest=Stop(110400);
    const auto Previous=Stop(115199);
    const auto Live=Stop(115200);
    Resume(C,*Live);
    CheckRewind(C,*Truth,*Previous,*Live);
    CheckRewind(C,*Truth,*Oldest,*Live);
    const auto Run=C.Ledger.RunId();
    Stop(116080);
    assert(Run==C.Ledger.RunId());
    std::puts("PASS two-hour Taste restore, rewind, return and continuation through 116080");
}
}

int main(int argc,char** argv)
{
    std::setvbuf(stdout,nullptr,_IONBF,0);
    assert(argc==2&&!FS::exists(*FPaths::ProjectSavedDir()));
    FCommandLine::Flags="-LumeProof";
    assert(SaveFolder().EndsWith("ProofWorlds137",ESearchCase::CaseSensitive));
    if(std::string(argv[1])=="Long")Long();
    else{
        assert(std::string(argv[1])=="Pilot");
        Boundaries();
        Pilot(71038);
        Pilot(71013);
    }
}

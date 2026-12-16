#include "LumeClock.h"
#include "WorldFolders.h"
#include "LumeTaste.h"
#include "PlaceView.h"
#include "Misc/Base64.h"
#include "Misc/CommandLine.h"
#include "Misc/Parse.h"
#include "Misc/Crc.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"
#include "HAL/FileManager.h"
#include <cmath>

namespace
{
    bool FlowRule(uint32 Rules)
    {
        return Rules==LL_RULE_FLOW||Rules==LL_RULE_FLOW_CURRENT||Rules==LL_RULE_FLOW_UNTOUCHED;
    }
    bool FootingRule(uint32 Rules)
    {
        return Rules==LL_RULE_FOOTING||Rules==LL_RULE_FOOTING_FLOW;
    }
    bool ShoreMode()
    {
        return !FParse::Param(FCommandLine::Get(),TEXT("LumeReference"));
    }
    FString SaveFolder()
    {
        for(const TCHAR* Param:{TEXT("LumeProof"),TEXT("LumeAudioProof"),TEXT("LumeDawnProof"),TEXT("LumeLearnProof"),
            TEXT("LumeWatch"),TEXT("LumeCapture"),TEXT("LumeBench"),TEXT("LumeTour")})
        {
            if (FParse::Param(FCommandLine::Get(), Param))
            {
                return FPaths::Combine(FPaths::ProjectSavedDir(),
                    FString::Printf(TEXT("ProofWorlds%u"), LumeWorlds::FolderVersion));
            }
        }
        return FPaths::Combine(FPaths::ProjectSavedDir(),
            FString::Printf(TEXT("Worlds%u"), LumeWorlds::FolderVersion));
    }
    struct FSaveFormat
    {
        uint32 Rules;
        const TCHAR* Manual;
        const TCHAR* Automatic;
        bool Wild,Social;
        bool Shore() const{return Rules!=LL_RULE_REFERENCE;}
    };
    constexpr FSaveFormat SaveFormats[]={
        {LL_RULE_REFERENCE,       TEXT("Lumenlife-129R-"),    nullptr,                        false,false},
        {LL_RULE_SHORE,           TEXT("Lumenlife-129S-"),    nullptr,                        false,false},
        {LL_RULE_WILD,            TEXT("Lumenlife-129V-"),    TEXT("Lumenlife-129H-"),        true,false},
        {LL_RULE_SOCIAL,          TEXT("Lumenlife-129W-"),    TEXT("Lumenlife-129A-"),        true,true},
        {LL_RULE_WORKING_SHORE_V1,TEXT("Lumenlife-129Reach-"),TEXT("Lumenlife-129ReachAuto-"),true,false},
        {LL_RULE_WORKING_SHORE_V2,TEXT("Lumenlife-129Weight-"),TEXT("Lumenlife-129WeightAuto-"),true,false},
        {LL_RULE_BLUEPRINT,       TEXT("Lumenlife-129Forms-"), TEXT("Lumenlife-129FormsAuto-"), true,false},
        {LL_RULE_TASTE,           TEXT("Lumenlife-129Taste-"), TEXT("Lumenlife-129TasteAuto-"), true,false}
    };
    const FSaveFormat* SaveFormat(uint32 Rules)
    {
        for(const auto& Format:SaveFormats)if(Format.Rules==Rules)return &Format;
        return nullptr;
    }
    FString SaveKey(const TCHAR* Prefix,uint32 Seed,int32 Tick,int32 Focus,const FString& Nonce)
    {
        return FString::Printf(TEXT("%s%u-%d-%d-%s"),Prefix,Seed,Tick,Focus,*Nonce);
    }
    FString SaveLeaf(const TCHAR* Prefix,uint32 Seed,int32 Tick,int32 Focus,const FString& Nonce,const FString& Json)
    {
        const FString Key=SaveKey(Prefix,Seed,Tick,Focus,Nonce);
        return FString::Printf(TEXT("%s-%08X.lumen"),*Key,FCrc::StrCrc32(*Json,FCrc::StrCrc32(*Key)));
    }
    // Listing, rotation and restore all accept exactly the same file names.
    const FSaveFormat* ReadSaveName(const FString& Leaf,FSeaSave& Item,FString& Nonce)
    {
        if(FPaths::GetCleanFilename(Leaf)!=Leaf)return nullptr;
        TArray<FString> Parts;
        if(Leaf.ParseIntoArray(Parts,TEXT("-"),false)!=7||Parts[5].Len()!=8||Parts[6].Len()!=14||
           !Leaf.EndsWith(TEXT(".lumen"),ESearchCase::CaseSensitive))return nullptr;
        for(int32 I=0;I<8;++I)if(!FChar::IsHexDigit(Parts[5][I])||!FChar::IsHexDigit(Parts[6][I]))return nullptr;
        if(!LexTryParseString(Item.Seed,*Parts[2])||!LexTryParseString(Item.Tick,*Parts[3])||
           !LexTryParseString(Item.Focus,*Parts[4])||Item.Tick<0||Item.Tick>FLumeClock::MaxReplayTicks||Item.Focus<0)return nullptr;
        Nonce=Parts[5];
        const bool Shore=ShoreMode();
        for(const auto& Format:SaveFormats){
            if(Format.Shore()!=Shore)continue;
            const bool Auto=Format.Automatic&&Leaf.StartsWith(Format.Automatic,ESearchCase::CaseSensitive);
            const TCHAR* Prefix=Auto?Format.Automatic:Format.Manual;
            if(!Leaf.StartsWith(SaveKey(Prefix,Item.Seed,Item.Tick,Item.Focus,Nonce)+TEXT("-"),ESearchCase::CaseSensitive))continue;
            Item.Leaf=Leaf;Item.Rules=Format.Rules;Item.bAuto=Auto;Item.bWild=Format.Wild;Item.bSocial=Format.Social;
            return &Format;
        }
        return nullptr;
    }
    FString SaveHeader(const FSaveFormat& Format,uint32 Seed,int32 Tick,int32 Focus)
    {
        const FString Name=Seed==306?TEXT("Opal Deep"):Seed==101?TEXT("Sapphire"):FString::Printf(TEXT("World %u"),Seed);
        return FString::Printf(TEXT("{\"format\":\"lumen-12.9\",\"schema\":129001,\"rules\":%u,\"shore\":%d,\"wild\":%d,\"policy\":\"%s\",\"hz\":16,\"cells\":10,\"mask\":1023,\"seed\":%u,\"name\":\"%s\",\"tick\":%d,\"focus\":%d,\"pins\":\""),
            Format.Rules,int32(Format.Shore()),int32(Format.Wild),Format.Social?TEXT("second-nature-9"):TEXT("civilisation-5"),
            Seed,*Name,Tick,Focus);
    }
    FString SaveChecks(uint32 Tide,uint32 Social,uint32 World,LLShoreHashes Shore,
                       uint32 Rules=LL_RULE_UNKNOWN,uint32 Blueprint=0,uint32 Taste=0)
    {
        FString Extra;
        if(Rules==LL_RULE_BLUEPRINT||Rules==LL_RULE_TASTE)
            Extra=FString::Printf(TEXT(",\"blueprintHash\":%u"),Blueprint);
        if(Rules==LL_RULE_TASTE)Extra+=FString::Printf(TEXT(",\"tasteHash\":%u"),Taste);
        return FString::Printf(TEXT("\",\"tide\":%u,\"social\":%u,\"checksum\":%u,\"rulesHash\":%u,\"bodyHash\":%u,\"lightsHash\":%u%s,\"origin\":\""),
            Tide,Social,World,Shore.rules,Shore.body,Shore.lights,*Extra);
    }
    void RotateAutosaves(const TArray<FSeaSave>& Sorted,const FString& Dir,const FString& Newest,uint32 Rules)
    {
        // Count the completed write first, even on a coarse filesystem clock.
        int32 Kept=1;
        for(const auto& Item:Sorted)if(Item.bAuto&&Item.Rules==Rules&&Item.Leaf!=Newest&&++Kept>4)
            IFileManager::Get().Delete(*FPaths::Combine(Dir,Item.Leaf));
    }

    FLinearColor Lineage(int32 Family, float Hue)
    {
        const uint8 Pal[5]={130,186,241,25,111};
        return FLinearColor::MakeFromHSV8(uint8(int32(Pal[FMath::Clamp(Family,0,4)])+FMath::RoundToInt(Hue*.708f)),153,255);
    }
    void Inheritance(FLumeBody& Body,const LLActor& A)
    {
        Body.Id=A.id;Body.Generation=A.gen;Body.Family=A.clan;Body.Parent=A.parent;
        Body.Pairs=A.pairs;Body.Birth=A.birthTick;
        Body.Colour=Lineage(A.clan,A.hue);
        FMemory::Memcpy(Body.Traits,A.gene,sizeof A.gene);
        Body.Fang=A.fang;Body.Plate=A.plate;Body.Veil=A.veil;
        Body.Burst=A.burst;Body.Rot=A.rot;
    }
    // The completed image supplies both compact arrays. Never pair a
    // label or lifetime credit with a neighbour in the lookahead frame.
    void ProjectTaste(const void* Image,FLumeFrame& Frame)
    {
        LLTasteFrame Taste;
        if(!ll_taste_frame(Image,&Taste)||Taste.version!=LL_TASTE_ABI||
           Taste.rules!=Frame.Rules||Taste.seed!=Frame.Seed||Taste.tick!=Frame.Tick||
           Taste.epoch!=Frame.Epoch||Taste.count!=Frame.Bodies.Num()||Taste.numFood!=Frame.Food.Num())return;
        for(int32 I=0;I<Taste.count;++I){
            const auto& Actor=Taste.actors[I];
            if(Actor.id!=Frame.Bodies[I].Id||Actor.birth!=Frame.Bodies[I].Birth)return;
        }
        for(int32 I=0;I<Taste.numFood;++I){
            auto& Item=Frame.Food[I];
            const auto& Food=Taste.food[I];
            Item.Profile=Food.profile;
            Item.SourceId=Food.source;
            Item.PartA=Food.partA;
        }
        for(int32 I=0;I<Taste.count;++I){
            auto& Body=Frame.Bodies[I];
            const auto& Actor=Taste.actors[I];
            Body.DietUnits=Actor.units;
            Body.ParentDietUnits=Actor.parentUnits;
            Body.Flecks=Actor.flecks;
            Body.Grains=Actor.grains;
            Body.FleckEnergy=Actor.fleckEnergy;
            Body.GrainEnergy=Actor.grainEnergy;
        }
    }
    bool BodySample(void* World,const FLumeFrame& Frame,int32 Tick,int32 Era,int32 Id,int32 Birth,
                    int32 Pairs,LLShoreBody& Out)
    {
        const auto& S=Out.scope;
        const auto& G=Out.grip;
        if(!ll_shore_body(World,Id,&Out)||!S.complete||S.version!=LL_SHORE_BODY_ABI||
           S.seed!=Frame.Seed||S.rules!=Frame.Rules||S.tick!=Tick||S.epoch!=Era||
           G.id!=Id||G.birth!=Birth||G.pairs!=Pairs||G.boundPair<0||G.boundPair>Pairs||
           Out.birth.version!=LL_SHORE_BODY_ABI||!(Out.growth>=0.f&&Out.growth<=1.f))return false;
        // A free v2 animal can have no reachable sensor target at all.
        if(!G.activePair)return G.reed.slot==0&&(G.boundPair||S.rules==LL_RULE_WORKING_SHORE_V2);
        const LLMaterials& M=*ll_materials(World);
        if(G.activePair<1||G.activePair!=G.boundPair||G.reed.slot<1||G.reed.slot>M.count)return false;
        const LLFrond& P=M.pieces[G.reed.slot-1];
        return P.born==G.reed.born&&P.owner==Id;
    }
}
bool FLumeClock::Reset(uint32 Seed,bool Wild,bool Social,bool Working)
{
    if(Working)return Wild&&!Social&&ResetRules(Seed,LL_RULE_WORKING_SHORE_V1);
    return ResetRules(Seed,!ShoreMode()?LL_RULE_REFERENCE:!Wild?LL_RULE_SHORE:Social?LL_RULE_SOCIAL:LL_RULE_WILD);
}
bool FLumeClock::ResetRules(uint32 Seed,uint32 Rules)
{
    if(bStudy)return false;
    const auto* Format=SaveFormat(Rules);
    if(!Format||Format->Shore()!=ShoreMode())return false;
    TArray<uint8> Fresh;
    Fresh.SetNumUninitialized(ll_size());
    if(!ll_init_rules(Fresh.GetData(),Seed,Rules)||ll_rules(Fresh.GetData())!=Rules)return false;
    Review.Reset();Bookmarks.Reset();
    Active=MoveTemp(Fresh);
    LookAhead.SetNumUninitialized(ll_size());
    Now=MakeUnique<LLPicture>(); Next=MakeUnique<LLPicture>();
    bShore=Format->Shore();
    LiveNotes=MakeUnique<LLHistory>();PastNotes=MakeUnique<LLHistory>();
    Ledger.Begin(Active.GetData(),*LiveNotes);
    Frame=FLumeFrame();
    Frame.Rules=Rules;Frame.bWild=Format->Wild;
    Frame.Seed=Seed;
    Frame.Height.SetNumUninitialized(181*118);
    ll_map(Active.GetData(),Frame.Height.GetData());
    LastTick=INDEX_NONE;
    Site=FSite();Reel.Reset();Rewind.Reset();At=0;bPreview=false;Store();
    return true;
}
bool FLumeClock::ResetStudy(uint32 Seed,uint32 Rules)
{
    if((Rules!=LL_RULE_WILD&&Rules!=LL_RULE_SOCIAL&&Rules!=LL_RULE_WORKING_SHORE_V1&&Rules!=LL_RULE_BLUEPRINT&&
        Rules!=LL_RULE_TASTE&&!FlowRule(Rules)&&!FootingRule(Rules))||
       (!Active.IsEmpty()&&!bStudy))return false;
    TArray<uint8> Fresh;
    Fresh.SetNumUninitialized(ll_size());
    if(!ll_init_rules(Fresh.GetData(),Seed,Rules)||ll_rules(Fresh.GetData())!=Rules)return false;
    // No player ledger, saves, history ring or lookahead simulation. The
    // study session supplies one already verified, completed tick at a time.
    Active=MoveTemp(Fresh);bStudy=true;At=0;LastTick=INDEX_NONE;
    if(!Now||DistrictRun!=FGuid{})Now=MakeUnique<LLPicture>();
    if(!LiveNotes||DistrictRun!=FGuid{})LiveNotes=MakeUnique<LLHistory>();
    DistrictRun=FGuid{};
    Frame=FLumeFrame();
    Frame.Seed=Seed;Frame.Rules=Rules;Frame.bWild=true;
    Frame.Height.SetNumUninitialized(181*118);
    ll_map(Active.GetData(),Frame.Height.GetData());
    return true;
}
bool FLumeClock::ProjectDistrict(const FPlaceView& View,int32 Id,int32 Tick,FLumeClock& Camera) const
{
    if(&Camera==this||(!Camera.bStudy&&!Camera.Active.IsEmpty())||bStudy||Review||
       !Frame.bWild||!Ledger.Complete()||Rewind.IsEmpty()||!View.Reader||View.Run!=Ledger.RunId()||
       Source().Num()!=int32(ll_size())||Frame.Tick!=FMath::FloorToInt(At)||Frame.Tick!=Record().tick||
       Frame.Tick!=ll_tick(Source().GetData())||Frame.Rules!=ll_rules(Source().GetData()))return false;
    const auto& Reader=*View.Reader;
    const auto& Book=Reader.Book;
    if(Reader.Failed||!Book.Ready||Reader.Rules!=Frame.Rules||Reader.Social!=HasSocialMemory()||
       Book.Seed!=Frame.Seed||Book.Epoch!=Frame.Epoch||Book.Epoch!=Record().epoch||
       Book.From!=Oldest()||Book.Through!=Frame.Tick||Tick<Book.Start||Tick<Oldest()||Tick>Frame.Tick||
       Id<Book.FirstId||!Reader.MatchesCursor(Source().GetData(),Source().Num()))return false;
    const auto It=Book.Tracks.find(Id);
    if(It==Book.Tracks.end())return false;
    const auto& Track=It->second;
    FLifeRow Life;
    if(!Track.HoldsKnown||Tick<Track.First||Tick>Track.Last()||!Ledger.ReadOne(Id,Tick,Life)||
       Life.Death||Life.Era!=Book.Epoch||Life.Birth!=Track.Birth||Life.Gen!=Track.Generation)return false;

    // Never reinitialise from seed. Reuse the player's latest checkpoint,
    // including any influences already present. A jump costs at most 159 steps.
    int32 I=Rewind.Num()-1;
    while(I>0&&Rewind[I].Tick>Tick)--I;
    const FStamp& Stamp=Rewind[I];
    if(Stamp.Tick>Tick||Tick-Stamp.Tick>=160||!Stamp.Notes)return false;
    const bool Continue=Camera.bStudy&&Camera.DistrictRun==View.Run&&
        Camera.Frame.Tick>=Stamp.Tick&&Camera.Frame.Tick<=Tick&&Camera.Frame.Rules==Frame.Rules&&
        Camera.Frame.Seed==Frame.Seed&&Camera.Frame.Epoch==Frame.Epoch&&Camera.LiveNotes;
    const auto& Data=Tick==Frame.Tick?Source():Continue?Camera.Active:Stamp.Data;
    const auto& Notes=Tick==Frame.Tick?Record():Continue?*Camera.LiveNotes:*Stamp.Notes;
    if(Data.Num()!=int32(ll_size())||ll_rules(Data.GetData())!=Frame.Rules||
       Notes.tick<Stamp.Tick||Notes.tick>Tick||ll_tick(Data.GetData())!=Notes.tick)return false;

    // Stage the candidate away from both published images. Recycle only the
    // spare capacity of the disposable camera, never the player's preview.
    auto Scratch=MoveTemp(Camera.Preview);
    Scratch=Data;
    auto History=MakeUnique<LLHistory>(Notes);
    if(Tick>Notes.tick)ll_history_step(Scratch.GetData(),History.Get(),Tick-Notes.tick);
    if(History->tick!=Tick||History->epoch!=Book.Epoch||ll_tick(Scratch.GetData())!=Tick||
       ll_rules(Scratch.GetData())!=Frame.Rules||!ll_valid(Scratch.GetData()))return false;
    auto Picture=MakeUnique<LLPicture>();
    ll_view(Scratch.GetData(),Picture.Get());
    if(Picture->seed!=Book.Seed||Picture->epoch!=Book.Epoch||Picture->tick!=Tick)return false;
    const auto Point=Track.At(Tick);
    const LLActor* Actor=nullptr;
    for(int32 J=0;J<Picture->count;++J)if(Picture->actors[J].id==Id)Actor=Picture->actors+J;
    if(!Actor||Actor->birthTick!=Track.Birth||Actor->gen!=Track.Generation||
       Actor->x!=Point.X||Actor->y!=Point.Y)return false;
    const auto Hold=std::lower_bound(Track.Holds.begin(),Track.Holds.end(),Tick,
        [](const LumePlaces::FHold& H,int32 T){return H.Last<T;});
    const bool Holding=Hold!=Track.Holds.end()&&Hold->First<=Tick;
    if(Holding){
        if(Hold->Piece!=Actor->holding||Hold->Piece<1||Hold->Piece>Picture->materials.count)return false;
        const auto& Reed=Picture->materials.pieces[Hold->Piece-1];
        if(Reed.owner!=Id||Reed.born!=Hold->Born||Reed.grabTick!=Hold->Grab)return false;
    }else if(Actor->holding)return false;

    Camera.Preview=MoveTemp(Camera.Active);Camera.Preview.Reset();
    Camera.Active=MoveTemp(Scratch);Camera.LiveNotes=MoveTemp(History);
    Camera.Now=MoveTemp(Picture);Camera.DistrictRun=View.Run;
    Camera.bStudy=true;Camera.At=Tick;Camera.LastTick=INDEX_NONE;
    Camera.Frame.Seed=Frame.Seed;Camera.Frame.Rules=Frame.Rules;Camera.Frame.bWild=true;
    Camera.Frame.Height.SetNumUninitialized(181*118);
    ll_map(Camera.Active.GetData(),Camera.Frame.Height.GetData());
    Camera.RenderPicture(nullptr,true);
    Camera.Frame.Focus=Id;
    return true;
}
bool FLumeClock::CopyShore(TArray<uint8>& Out) const
{
    Out.Reset();
    if((!IsWorkingShore()&&!IsBlueprint())||Review||!Ledger.Complete()||Source().Num()!=int32(ll_size())||
       ll_rules(Source().GetData())!=Frame.Rules||ll_tick(Source().GetData())!=FMath::FloorToInt(At))return false;
    Out=Source();
    return true;
}
bool FLumeClock::CopyShoreAt(int32 Tick,TArray<uint8>& Out) const
{
    Out.Reset();
    if((!IsWorkingShore()&&!IsBlueprint())||Review||!Ledger.Complete()||Rewind.IsEmpty()||Tick<Oldest()||
       Tick>FMath::FloorToInt(At)||Tick>Record().tick)return false;
    for(int32 I=Rewind.Num()-1;I>=0;--I){
        const FStamp& Stamp=Rewind[I];
        if(Stamp.Tick>Tick)continue;
        if(Tick-Stamp.Tick>=160||Stamp.Data.Num()!=int32(ll_size())||
           ll_tick(Stamp.Data.GetData())!=Stamp.Tick||ll_rules(Stamp.Data.GetData())!=Frame.Rules)return false;
        Out=Stamp.Data;
        if(Tick>Stamp.Tick)ll_step(Out.GetData(),Tick-Stamp.Tick);
        if(ll_tick(Out.GetData())==Tick&&ll_rules(Out.GetData())==Frame.Rules&&ll_valid(Out.GetData()))return true;
        Out.Reset();
        return false;
    }
    return false;
}
namespace
{
    bool SameSingle(const LLShoreLight& A,const LLShoreLight& B)
    {
        return A.slot>0&&A.generation&&A.slot==B.slot&&A.born==B.born&&A.generation==B.generation;
    }
    bool NativePoint(float X,float Y)
    {
        return X>=0&&X<=FLumeFrame::Width/10&&Y>=0&&Y<=FLumeFrame::Depth/10;
    }
    bool Nonnegative(float X){return X>=0&&std::isfinite(X);}
    bool Fraction(float X){return X>=0&&X<=1;}
    bool BearingValid(const LLFootingTick& Step,int32 Slot,int32 Owner)
    {
        if(Slot<1||Slot>Step.pieces)return false;
        const auto& B=Step.bearing[Slot-1];
        auto Time=[&](int32 Tick){return Tick==0||(Tick>=B.reed.born&&Tick<=Step.scope.tick);};
        return B.reed.slot==Slot&&B.reed.born>=0&&B.reed.born<=Step.scope.tick&&B.owner==Owner&&
            B.maker>=0&&B.revision>=0&&Time(B.grabTick)&&Time(B.placed)&&Time(B.joined)&&
            NativePoint(B.pose.x,B.pose.y)&&std::isfinite(B.pose.angle)&&
            B.half>=14&&B.half<=27&&B.width>=6&&B.width<=10&&Fraction(B.wet)&&Fraction(B.wear0)&&
            Fraction(B.strength)&&Nonnegative(B.demand)&&Nonnegative(B.wearDemand)&&Fraction(B.wear);
    }
    bool LinkedOnce(const LLFootingBearing& B,int32 Slot)
    {
        int32 Count=0;
        for(int32 Link:B.links)if(Link==Slot)++Count;
        return Count==1;
    }
    bool FootingValid(const LLFootingTick& Step,const LLFootingActor& A)
    {
        if(A.pairs<2||A.pairs>LL_SHORE_PAIRS||A.heldPair<0||A.heldPair>A.pairs||
           !NativePoint(A.x0,A.y0)||!NativePoint(A.x1,A.y1)||!std::isfinite(A.angle)||
           !(A.radius>0&&std::isfinite(A.radius))||!Fraction(A.dry)||!Nonnegative(A.weight)||
           !(A.support>=0&&A.support<=1.000001f)||!Fraction(A.balanceSlip)||
           !Nonnegative(A.contact)||(A.contact>0&&!Fraction(A.slip))||
           !Fraction(A.edge)||!(A.relief>=0&&A.relief<=.5f)||(!A.contact&&A.relief)||
           !std::isfinite(A.baseSpeed)||!std::isfinite(A.speed)||!Nonnegative(A.cost)||!Nonnegative(A.wear)||
           A.shadeKnown<0||A.shadeKnown>1||(A.shadeKnown&&!Nonnegative(A.shade))||
           !std::isfinite(A.energy0)||!std::isfinite(A.energy1)||A.died<0||A.died>1)return false;
        if(A.heldPair){
            if(!BearingValid(Step,A.held.slot,A.id)||Step.bearing[A.held.slot-1].reed.born!=A.held.born)return false;
        }else if(A.held.slot||A.held.born)return false;
        float Support=0,Contact=0;
        for(int32 I=0;I<LL_FOOTING_FEET;++I){
            const auto& F=A.foot[I];
            if(!F.support){
                if(F.piece||F.peer||F.load)return false;
                continue;
            }
            if(I>=2*A.pairs||I/2+1==A.heldPair||!Fraction(F.support)||!(F.load>0&&std::isfinite(F.load))||
               !std::isfinite(F.x)||!std::isfinite(F.y))return false;
            Support+=F.support;
            if(!F.piece){
                if(F.peer)return false;
                continue;
            }
            if(F.piece==F.peer||!BearingValid(Step,F.piece,0)||!BearingValid(Step,F.peer,0))return false;
            const auto& P=Step.bearing[F.piece-1];
            const auto& Q=Step.bearing[F.peer-1];
            // Both links must exist. The peer can have a stronger joint of its own.
            if(P.peer!=F.peer||!LinkedOnce(P,F.peer)||!LinkedOnce(Q,F.piece)||
               !P.wet||!Q.wet||P.wear0>=1||Q.wear0>=1||P.demand<F.load)return false;
            Contact+=F.support;
        }
        return std::abs(Support-A.support)<=.000001f&&std::abs(Contact-A.contact)<=.000001f;
    }
    double FlowDistance2(float X,float Y,float U,float V)
    {
        return FMath::Square(double(U)-X)+FMath::Square(double(V)-Y);
    }
    bool FlowPathValid(const LLFlowPath& P,const LLShoreScope& S)
    {
        if(!NativePoint(P.x0,P.y0)||!NativePoint(P.freeX,P.freeY)||!NativePoint(P.x1,P.y1))return false;
        // The current is bounded to three units per second. Obstructions
        // can shorten that step, including a zero-length resolved motion.
        const double Free2=FlowDistance2(P.x0,P.y0,P.freeX,P.freeY);
        const double Actual2=FlowDistance2(P.x0,P.y0,P.x1,P.y1);
        if(Free2<=0||Free2>FMath::Square(3.0/double(LL_SHORE_HZ))||Actual2>Free2)return false;
        if(!P.reed.slot)return P.x1==P.freeX&&P.y1==P.freeY&&!P.reed.born&&!P.revision&&!P.grabTick&&
            !P.kind&&!P.contenders&&!P.limit&&!P.maker&&!P.placed;
        if(S.rules==LL_RULE_FLOW_CURRENT||(S.rules==LL_RULE_FLOW_UNTOUCHED&&P.kind!=LL_FLOW_UNTOUCHED))return false;
        if(P.kind==LL_FLOW_PLACED&&(!P.revision||!P.maker||!P.placed||P.grabTick>P.placed))return false;
        return P.reed.slot>0&&P.reed.slot<=MAT_MAX&&P.reed.born>=0&&P.reed.born<=S.tick&&P.revision>=0&&
            (!P.grabTick||(P.grabTick>=P.reed.born&&P.grabTick<=S.tick))&&
            P.maker>=0&&(!P.placed||(P.placed>=P.reed.born&&P.placed<=S.tick))&&
            P.kind>=LL_FLOW_UNTOUCHED&&P.kind<=LL_FLOW_PLACED&&P.contenders>=1&&P.contenders<=MAT_MAX&&
            P.limit>=LL_FLOW_CLEAR&&P.limit<=LL_FLOW_ROUNDING&&(!P.limit||Actual2==0)&&
            P.fraction>=0&&P.fraction<=1&&std::isfinite(P.contactX)&&std::isfinite(P.contactY)&&
            NativePoint(P.pose.x,P.pose.y)&&std::isfinite(P.pose.angle)&&P.half>=14&&P.half<=27&&
            P.width>=6&&P.width<=10&&P.radius>0&&P.radius<=P.width*.5f&&
            P.wet>0&&P.wet<=1&&P.wear>=0&&P.wear<1;
    }
    void InterruptLight(FLightEncounter& Row,int32 Tick)
    {
        if(!Row.Interrupted)Row.Interrupted=Tick;
        Row.bAmbiguous=true;
    }
    const LLShoreHaul* FindHaul(const LLShoreTick& Step,int32 Id)
    {
        for(int32 I=0;I<Step.hauls;++I)if(Step.haul[I].holder==Id)return &Step.haul[I];
        return nullptr;
    }
}

bool FLumeClock::ReadFootingSample(const LLFootingTick& Footing,const LLShoreTick& Shore,
                                  int32 Id,int32 Birth,FFootingSample& Out,const LLFootingOmit* Omit)
{
    Out={};
    const auto& S=Footing.scope;
    const auto& H=Shore.scope;
    if(S.complete!=1||H.complete!=1||S.version!=LL_FOOTING_ABI||H.version!=LL_SHORE_ABI||
       !FootingRule(S.rules)||S.rules!=H.rules||S.seed!=H.seed||S.epoch<1||S.epoch!=H.epoch||
       S.tick!=H.tick||S.tick<1||S.tick>2000000000||Id<1||Birth< -24*LL_SHORE_HZ||Birth>S.tick||
       Footing.count<1||Footing.count>MAT_VISITORS||Footing.pieces<0||Footing.pieces>MAT_MAX||
       Footing.level<0||Footing.level>256||Footing.masked<0||Footing.masked>1)return false;
    if(Footing.masked&&!Omit)return false;
    if(Omit){
        const auto& K=Omit->scope;
        if(K.version!=S.version||K.complete!=1||K.rules!=S.rules||K.seed!=S.seed||K.epoch!=S.epoch||
           K.tick<1||K.tick>S.tick||Omit->id<1||Omit->birth< -24*LL_SHORE_HZ||Omit->birth>K.tick)return false;
    }
    const LLFootingActor* Found=nullptr;
    const LLFootingActor* Masked=nullptr;
    for(int32 I=0;I<Footing.count;++I){
        const auto& A=Footing.actor[I];
        if(Omit&&A.id==Omit->id&&A.birth==Omit->birth&&S.tick-Omit->scope.tick<LL_FOOTING_TICKS){
            if(Masked||A.relief||A.wear||A.speed!=A.baseSpeed)return false;
            Masked=&A;
        }
        if(A.id!=Id)continue;
        if(Found||A.birth!=Birth)return false;
        Found=&A;
    }
    if(bool(Footing.masked)!=(Masked!=nullptr)||!Found||!FootingValid(Footing,*Found))return false;
    Out.Scope=S;Out.Actor=*Found;
    Out.Level=Footing.level;Out.Pieces=Footing.pieces;Out.bMasked=Found==Masked;
    return true;
}

bool FLumeClock::ReadFlowSample(const LLFlowTick& Flow,const LLShoreTick& Shore,
                               LLShoreLight Key,FFlowSample& Out)
{
    Out={};
    const auto& S=Flow.scope;
    const auto& H=Shore.scope;
    if(S.complete!=1||H.complete!=1||S.version!=LL_FLOW_ABI||H.version!=LL_SHORE_ABI||
       !FlowRule(S.rules)||S.rules!=H.rules||S.seed!=H.seed||S.epoch<1||S.epoch!=H.epoch||
       S.tick!=H.tick||S.tick<1||S.tick>2000000000||Key.slot<1||Key.slot>LL_FLOW_LIGHTS||
       !Key.generation||Key.born<0||Key.born>S.tick||Flow.count<0||Flow.count>Flow.shallow||
       Flow.shallow>Flow.singles||Flow.singles>LL_FLOW_LIGHTS||Flow.contacts<0||Flow.contacts>Flow.count||
       Flow.reeds<0||Flow.reeds>MAT_MAX||Flow.stalled<0||Flow.stalled>Flow.contacts||
       Flow.jams<0||Flow.jams>Flow.stalled||Flow.masked<0||Flow.masked>1||Shore.unresolved<0||
       Shore.hauls<0||Shore.hauls>MAT_MAX||Shore.meals<0||Shore.meals>LL_FLOW_LIGHTS||
       Shore.effects<0||Shore.effects>LL_FLOW_LIGHTS)return false;
    FFlowSample Sample;
    Sample.Scope=S;Sample.Light=Key;
    Sample.Expiry=(Key.born/LL_SHORE_HZ+87)*LL_SHORE_HZ;
    if(S.tick>Sample.Expiry)return false;
    Sample.bExpired=S.tick==Sample.Expiry;
    for(int32 I=0;I<Flow.count;++I){
        const LLFlowPath& P=Flow.move[I];
        if(P.light.slot!=Key.slot)continue;
        if(Sample.bHasDrift||Sample.bExpired||!SameSingle(P.light,Key)||
           P.expires!=Sample.Expiry||!FlowPathValid(P,S))return false;
        Sample.Path=P;Sample.bHasDrift=Sample.bHasEndpoint=true;
        Sample.StartX=P.x0;Sample.StartY=P.y0;Sample.FreeX=P.freeX;Sample.FreeY=P.freeY;
        Sample.EndX=Sample.DriftX=P.x1;Sample.EndY=Sample.DriftY=P.y1;
        Sample.Piece=P.reed.slot;Sample.Born=P.reed.born;Sample.Revision=P.revision;Sample.GrabTick=P.grabTick;
        Sample.Kind=P.kind;Sample.Limit=P.limit;Sample.Contenders=P.contenders;
        Sample.bObstructed=P.reed.slot!=0;
        Sample.bAmbiguous=P.contenders>1||P.limit!=LL_FLOW_CLEAR;
    }
    // A meal occurs after drift and before a possible held sweep. Keep
    // the actual receipt even when attribution to a reed is ambiguous.
    for(int32 I=0;I<Shore.meals;++I){
        const LLShoreMeal& M=Shore.meal[I];
        if(M.light.slot!=Key.slot)continue;
        if(Sample.bExpired||Sample.bMeal||!SameSingle(M.light,Key)||M.eater<1||
           !NativePoint(M.x,M.y)||!std::isfinite(M.absorbed)||M.absorbed<0||
           (Sample.bHasDrift&&(M.x!=Sample.DriftX||M.y!=Sample.DriftY)))return false;
        Sample.bMeal=Sample.bHasEndpoint=true;
        Sample.Eater=M.eater;Sample.Absorbed=M.absorbed;Sample.EndX=M.x;Sample.EndY=M.y;
    }
    for(int32 I=0;I<Shore.effects;++I){
        const LLShoreEffect& E=Shore.effect[I];
        if(E.light.slot!=Key.slot)continue;
        const auto* Haul=FindHaul(Shore,E.holder);
        const double D2=FlowDistance2(E.fromX,E.fromY,E.toX,E.toY);
        if(Sample.bExpired||Sample.bMeal||Sample.bHeldMove||!SameSingle(E.light,Key)||
           !NativePoint(E.fromX,E.fromY)||!NativePoint(E.toX,E.toY)||D2<=0||D2>4||
           (Sample.bHasDrift&&(E.fromX!=Sample.DriftX||E.fromY!=Sample.DriftY))||
           !Haul||Haul->release!=LL_SHORE_HELD||E.holder<1||E.pair<1||E.pair>LL_SHORE_PAIRS||E.pair!=Haul->pair||
           E.reed.slot<1||E.reed.slot>MAT_MAX||E.reed.born<0||E.reed.born>S.tick||E.revision<0||
           E.contenders<1||E.contenders>MAT_MAX||!(E.fraction>=0&&E.fraction<=1)||
           !std::isfinite(E.contactX)||!std::isfinite(E.contactY)||
           E.reed.slot!=Haul->reed.slot||E.reed.born!=Haul->reed.born||E.revision!=Haul->revision)return false;
        Sample.HeldMove=E;Sample.bHeldMove=Sample.bHasEndpoint=Sample.bAmbiguous=true;
        Sample.EndX=E.toX;Sample.EndY=E.toY;
    }
    if(Sample.bObstructed)for(int32 I=0;I<Shore.hauls;++I){
        const auto& Haul=Shore.haul[I];
        if(Haul.reed.slot==Sample.Piece&&Haul.reed.born==Sample.Born)Sample.bRegripped=true;
    }
    if(!Sample.bMeal&&(Sample.bRegripped||Shore.unresolved))Sample.bAmbiguous=true;
    Out=Sample;
    return true;
}

bool FLightIndex::FScan::Advance(FLightIndex& Index,const FLumeFrame& Frame)
{
    // An effect identifies its slot only after the haul. Retain the previous
    // singles for this step so new supply and same-slot replacements cannot
    // masquerade as a light the animal could see one tick earlier.
    void* World=Data.GetData();
    const int32 T=Index.Scanned+1;
    const LLActor* Actor=nullptr;
    if(!Index.Death||T<=Index.Death){
        ll_view(World,&Before);
        if(Before.tick!=T-1||Before.epoch!=Index.Era||Before.seed!=Index.Seed)return false;
        for(int32 I=0;I<Before.count;++I)if(Before.actors[I].id==Index.Id)Actor=&Before.actors[I];
        if(!Actor||Actor->birthTick!=Index.Birth)return false;
        for(int32 I=0;I<320;++I){
            auto& P=Singles[I];
            ll_shore_light(World,I+1,&P.Key,&P.X,&P.Y);
        }
    }
    if(!ll_shore_step(World,&Step)||!Step.scope.complete||Step.scope.version!=LL_SHORE_ABI||
       Step.scope.tick!=T||Step.scope.rules!=Index.Rules||Step.scope.seed!=Index.Seed||
       Step.scope.epoch!=Index.Era||Step.hauls<0||Step.hauls>192||Step.effects<0||Step.effects>320||
       Step.meals<0||Step.meals>320)return false;
    const LLShoreHaul* Haul=FindHaul(Step,Index.Id);
    const LLMaterials& Materials=*ll_materials(World);

    // Feeding precedes the haul. A release can occur after a meal and is
    // still useful to the viewer. It cannot transfer ownership of the meal.
    for(auto& Row:Pending){
        if(T>Row.First+LL_SHORE_OUTCOME_TICKS)continue;
        Row.Through=T;
        if(!Row.ReleaseTick&&Haul&&Haul->release!=LL_SHORE_HELD&&
           Haul->reed.slot==Row.Piece&&Haul->reed.born==Row.Born&&Haul->pair==Row.Pair&&
           Row.Piece<=Before.materials.count&&Before.materials.pieces[Row.Piece-1].grabTick==Row.HeldSince){
            Row.ReleaseTick=T;
            Row.ReleaseCause=Haul->release;
        }
        if(Row.MealTick||Row.Expired||Row.bAmbiguous)continue;
        for(int32 J=0;J<Step.meals;++J){
            const auto& Meal=Step.meal[J];
            if(!SameSingle(Meal.light,Row.Light))continue;
            Row.MealTick=T;Row.Eater=Meal.eater;Row.Absorbed=Meal.absorbed;
            break;
        }
        if(Row.MealTick)continue;
        LLShoreLight Key{};
        float X=0,Y=0;
        if(!ll_shore_light(World,Row.Light.slot,&Key,&X,&Y)||!SameSingle(Key,Row.Light)){
            if(T==(Row.Light.born/LL_SHORE_HZ+87)*LL_SHORE_HZ)Row.Expired=T;
            else {Row.bImpossible=true;InterruptLight(Row,T);}
        }else if(Step.unresolved){
            // The solver reports unresolved geometry for the tick as a whole.
            // It cannot tell us which pending light was unaffected.
            Row.bUnresolved=true;InterruptLight(Row,T);
        }
    }

    for(int32 I=0;I<Step.effects;++I){
        const auto& E=Step.effect[I];
        if(E.light.slot<1||E.light.slot>320)return false;
        const LLFrond* Piece=E.reed.slot>0&&E.reed.slot<=Materials.count?&Materials.pieces[E.reed.slot-1]:nullptr;
        FLightEncounter* Group=nullptr;
        for(auto& Row:Pending){
            if(T>Row.First+LL_SHORE_OUTCOME_TICKS||Row.MealTick||Row.Expired||!SameSingle(E.light,Row.Light))continue;
            if(E.holder!=Index.Id){
                Row.bForeign=true;InterruptLight(Row,T);
            }else if(!Piece||Row.ReleaseTick||E.reed.slot!=Row.Piece||E.reed.born!=Row.Born||
                     Piece->grabTick!=Row.HeldSince||E.pair!=Row.Pair||E.revision!=Row.Revision){
                Row.bOtherHold=true;InterruptLight(Row,T);
            }else Group=&Row;
        }
        if(E.holder!=Index.Id)continue;
        const FSingle& Prior=Singles[E.light.slot-1];
        LLShoreLight After{};
        float X=0,Y=0;
        if(!Actor||!Haul||Haul->release!=LL_SHORE_HELD||Haul->pair!=E.pair||E.pair<1||
           Haul->reed.slot!=E.reed.slot||Haul->reed.born!=E.reed.born||Haul->revision!=E.revision||
           !Piece||Piece->born!=E.reed.born||Piece->owner!=Index.Id||Piece->revision!=E.revision||
           Piece->grabTick>T||Piece->grabTick<Index.Entered||!SameSingle(Prior.Key,E.light)||
           Prior.X!=E.fromX||Prior.Y!=E.fromY||(E.fromX==E.toX&&E.fromY==E.toY)||
           !ll_shore_light(World,E.light.slot,&After,&X,&Y)||!SameSingle(After,E.light)||X!=E.toX||Y!=E.toY){
            ++Index.Excluded;
            if(Group){Group->bImpossible=true;InterruptLight(*Group,T);}
            continue;
        }
        if(!Group){
            if(Pending.Num()==MaxRows){
                Pending.RemoveAt(0,1,EAllowShrinking::No);
                Index.bTruncated=true;
            }
            Group=&Pending.AddDefaulted_GetRef();
            Group->First=T;Group->Holder=Index.Id;Group->Piece=E.reed.slot;Group->Born=E.reed.born;
            Group->Revision=E.revision;Group->Pair=E.pair;Group->HeldSince=Piece->grabTick;
            Group->Light=E.light;Group->FirstEffect=E;Group->FirstHaul=*Haul;
            Group->bHeldBefore=Actor->holding==E.reed.slot&&Piece->grabTick<T;
            const float DX=Prior.X-Actor->x,DY=Prior.Y-Actor->y;
            Group->StartGap=std::sqrt(DX*DX+DY*DY)-(Actor->radius+7.f);
            Group->StartHeight=Frame.Elevation(10.*Prior.X,10.*Prior.Y)-Before.level;
            auto& Known=Seen[E.light.slot-1];
            if(!SameSingle(Known,E.light)){
                Known=E.light;Group->bFirstLight=true;++Index.DistinctLights;
            }
        }
        Group->Last=Group->Through=T;
        Group->LastEffect=E;Group->LastHaul=*Haul;++Group->Pushes;
        if(E.contenders!=1){Group->bContested=true;InterruptLight(*Group,T);}
        if(Step.unresolved){Group->bUnresolved=true;InterruptLight(*Group,T);}
    }
    Index.Scanned=T;
    return true;
}

bool FLumeClock::ReadLightEncounters(int32 Id,FLightIndex& Out) const
{
    const auto Fail=[&](bool Gap){Out=FLightIndex{};Out.bGap=Gap;return false;};
    if(!IsWorkingShore()||Review||Id<1)return Fail(false);
    if(!Ledger.Complete()||Rewind.IsEmpty()||Source().Num()!=int32(ll_size())||
       Frame.Tick!=FMath::FloorToInt(At)||Frame.Tick!=Record().tick||Frame.Tick!=ll_tick(Source().GetData())||
       Frame.Tick<Oldest()||Frame.Epoch!=Record().epoch||Frame.Height.Num()!=181*118)return Fail(true);
    if(Out.Scan||Out.bReady){
        if(Out.Run!=Ledger.RunId()||Out.Id!=Id||Out.Focus!=Frame.Focus||Out.Live!=Present()||
           Out.Cursor!=At||Out.Through!=Frame.Tick||Out.Seed!=Frame.Seed||Out.Era!=Frame.Epoch||
           Out.Rules!=Frame.Rules)return Fail(false);
        if(Out.bReady)return true;
    }else{
        FLifeRow Life;
        if(!Ledger.ReadOne(Id,Frame.Tick,Life))return Fail(false);
        if(Life.Era!=Frame.Epoch||(Life.Death&&Life.Death<=Oldest()))return Fail(true);
        Out=FLightIndex{};
        Out.Run=Ledger.RunId();Out.Id=Id;Out.Focus=Frame.Focus;Out.Live=Present();Out.Cursor=At;
        Out.Seed=Frame.Seed;Out.Rules=Frame.Rules;Out.Era=Life.Era;
        Out.Birth=Life.Birth;Out.Entered=Life.Entered;Out.Death=Life.Death;
        Out.Start=FMath::Max(Oldest(),Life.Entered);Out.Through=Frame.Tick;
        Out.bClipped=Out.Start>Life.Entered;
        Out.Scan=MakeUnique<FLightIndex::FScan>();
        // Charge the initial partial checkpoint to the first call's budget.
        int32 I=Rewind.Num()-1;
        while(I>0&&Rewind[I].Tick>Out.Start)--I;
        const FStamp& Stamp=Rewind[I];
        if(Stamp.Tick>Out.Start||Out.Start-Stamp.Tick>=FLightIndex::SliceTicks||
           Stamp.Data.Num()!=int32(ll_size())||ll_tick(Stamp.Data.GetData())!=Stamp.Tick||
           ll_rules(Stamp.Data.GetData())!=Out.Rules)return Fail(true);
        Out.Scan->Data=Stamp.Data;
        Out.Scanned=Stamp.Tick;
    }
    const int32 End=FMath::Min(Out.Through,Out.Scanned+FLightIndex::SliceTicks);
    if(Out.Scanned<Out.Start){
        ll_step(Out.Scan->Data.GetData(),Out.Start-Out.Scanned);
        Out.Scanned=Out.Start;
    }
    while(Out.Scanned<End)if(!Out.Scan->Advance(Out,Frame))return Fail(true);
    if(End==Out.Through){
        if(Out.Scan->Data!=Source()||!ll_valid(Out.Scan->Data.GetData()))return Fail(true);
        Out.Rows=MoveTemp(Out.Scan->Pending);
        Out.Scan.Reset();
        Out.bReady=true;
    }
    return true;
}

bool FLumeClock::ReadBodyAt(int32 Id,int32 Tick,LLShoreBody& Out) const
{
    Out={};
    FLifeRow Life;
    TArray<uint8> Scratch;
    if(Tick>Frame.Tick||!Ledger.ReadOne(Id,Tick,Life)||Life.Death||!CopyShoreAt(Tick,Scratch))return false;
    if(IsBlueprint()){
        LLBlueprintBirth Admission{},NowAtTick{};
        if(!Ledger.ReadInstruction(Id,Tick,Admission)||!ll_blueprint_birth(Scratch.GetData(),Id,&NowAtTick)||
           FMemory::Memcmp(&Admission,&NowAtTick,sizeof Admission))return false;
    }
    LLShoreBody Sample{};
    if(!BodySample(Scratch.GetData(),Frame,Tick,Life.Era,Id,Life.Birth,Life.Pairs,Sample))return false;
    Out=Sample;
    return true;
}
bool FLumeClock::ReadOppositeLoad(int32 Id,int32 Tick,LLShoreBody& Out) const
{
    Out={};
    FLifeRow Life;
    if(!IsWorkingShore()||Review||Tick>Frame.Tick||Tick>FMath::FloorToInt(At)||
       !Ledger.ReadOne(Id,Tick,Life)||Life.Death||Rewind.IsEmpty())return false;
    int32 First=FMath::Max(Oldest(),Life.Entered);
    // If a retained checkpoint already has the opposite hold, the last
    // transition must be at or after it. Do not replay the older prefix.
    const auto* Current=Tick==Frame.Tick?Frame.Get(Id):nullptr;
    if(Current&&Current->bHasShoreBody&&Current->Birth==Life.Birth){
        for(int32 I=Rewind.Num()-1;I>=0&&Rewind[I].Tick>First;--I){
            const auto& Stamp=Rewind[I];
            if(Stamp.Tick>=Tick)continue;
            const LLMaterials& M=*ll_materials(Stamp.Data.GetData());
            bool Held=false;
            for(int32 J=0;J<M.count;++J)if(M.pieces[J].owner==Id){Held=true;break;}
            if(Held!=bool(Current->Holding)){First=Stamp.Tick;break;}
        }
    }
    TArray<uint8> Scratch;
    if(First>=Tick||!CopyShoreAt(First,Scratch))return false;
    // One forward pass, one copy. Keep only the last adjacent transition.
    // A gap breaks continuity even if the same animal appears on both sides.
    LLShoreBody Previous{},Opposite{};
    for(int32 T=First;T<=Tick;++T){
        if(T>First)ll_step(Scratch.GetData(),1);
        LLShoreBody Sample{};
        if(!BodySample(Scratch.GetData(),Frame,T,Life.Era,Id,Life.Birth,Life.Pairs,Sample)){
            Previous={};Opposite={};
            continue;
        }
        if(Previous.scope.complete&&bool(Previous.grip.activePair)!=bool(Sample.grip.activePair))Opposite=Previous;
        Previous=Sample;
    }
    if(!Opposite.scope.complete)return false;
    Out=Opposite;
    return true;
}
bool FLumeClock::Remember(int32 Id,int32 Tick,LLSocialView& View) const
{
    View={};
    if(!HasSocialMemory()||!Ledger.Complete()||Id<1||Tick<Oldest()||Tick>Record().tick)return false;
    if(Tick==Record().tick)return ll_social(Source().GetData(),Id,&View)!=0;
    // Family can inspect an earlier tick without moving the camera, advancing
    // the journal or even changing the player's rewind cursor. At most 159
    // ordinary ticks separate the requested view and its checkpoint.
    for(int32 I=Rewind.Num()-1;I>=0;--I){
        const FStamp& Stamp=Rewind[I];
        if(Stamp.Tick>Tick)continue;
        TArray<uint8> Readback=Stamp.Data;
        ll_step(Readback.GetData(),Tick-Stamp.Tick);
        return ll_social(Readback.GetData(),Id,&View)!=0;
    }
    return false;
}
bool FLumeClock::Encounters(const LLSocialView& View,LLFaceHistory& Out) const
{
    Out={};
    if(!HasSocialMemory()||!Ledger.Complete()||View.seed!=Frame.Seed||
        View.tick<Oldest()||View.tick>Record().tick)return false;
    const int32 After=FMath::Max(Oldest(),View.tick-LL_FACE_TICKS);
    for(int32 I=Rewind.Num()-1;I>=0;--I){
        const FStamp& Stamp=Rewind[I];
        if(Stamp.Tick>After)continue;
        TArray<uint8> Scratch;
        Scratch.SetNumUninitialized(ll_size());
        return ll_faces(Stamp.Data.GetData(),Scratch.GetData(),After,&View,&Out)!=0;
    }
    return false;
}
TArray<FLumeBody> FLumeClock::Forebears(int32 Id) const
{
    // Keep one admission record per life. Project only the five requested
    // ancestors, with no borrowed load, grip, position or later death.
    TArray<FLumeBody> Result;
    const FLumeBody* Subject=Frame.Get(Id);
    FLifeRow Child;
    if(!Subject||!Ledger.ReadOne(Id,Frame.Tick,Child)||Child.Death||Child.Era!=Frame.Epoch||
       Child.Birth!=Subject->Birth||Child.Parent!=Subject->Parent)return Result;
    while(Child.Parent&&Result.Num()<5){
        FLifeRow Parent;
        if(!Ledger.ReadOne(Child.Parent,Child.Entered,Parent)||Parent.Death||
           Parent.Era!=Child.Era||Parent.Gen+1!=Child.Gen)break;
        FLumeBody& Body=Result.AddDefaulted_GetRef();
        Body.Id=Parent.Id;Body.Parent=Parent.Parent;Body.Generation=Parent.Gen;Body.Family=Parent.Clan;
        Body.Pairs=Parent.Pairs;Body.Birth=Parent.Birth;Body.Colour=Lineage(Parent.Clan,Parent.Hue);
        FMemory::Memcpy(Body.Traits,Parent.Gene,sizeof Parent.Gene);
        Body.Fang=Parent.Wild[0];Body.Plate=Parent.Wild[1];Body.Veil=Parent.Wild[2];
        Body.Burst=Parent.Wild[3];Body.Rot=Parent.Wild[4];
        if(Parent.bHasBody){Body.Reach=Parent.Reach;Body.Power=Parent.Power;}
        Child=Parent;
    }
    return Result;
}
void FLumeClock::Store()
{
    if(Rewind.Num()==32)
    {
        FStamp Reuse=MoveTemp(Rewind[0]);
        Rewind.RemoveAt(0,1,EAllowShrinking::No);
        Rewind.Add(MoveTemp(Reuse));
    }
    else Rewind.AddDefaulted();
    Rewind.Last().Tick=Present();
    Rewind.Last().Data=Active;
    if(!Rewind.Last().Notes)Rewind.Last().Notes=MakeUnique<LLHistory>();
    *Rewind.Last().Notes=*LiveNotes;
}
void FLumeClock::Seek(double Tick)
{
    if(bStudy)return;
    At=FMath::Clamp(Tick,double(Oldest()),2000000000.);
    const int32 Wanted=FMath::FloorToInt(At);
    if(Wanted<Present())
    {
        int32 I=Rewind.Num()-1;
        while(I>0 && Rewind[I].Tick>Wanted)--I;
        if(!bPreview || ll_tick(Preview.GetData())>Wanted || ll_tick(Preview.GetData())<Rewind[I].Tick)
        {
            Preview=Rewind[I].Data;
            *PastNotes=*Rewind[I].Notes;
        }
        ll_history_step(Preview.GetData(),PastNotes.Get(),Wanted-ll_tick(Preview.GetData()));
        bPreview=true;
    }
    else
    {
        bPreview=false;
        while(Present()<Wanted)
        {
            const int32 End=FMath::Min(Wanted,Present()+160-Present()%160);
            Ledger.Advance(Active.GetData(),*LiveNotes,End-Present());
            if(End%160==0)Store();
            if(!Site.Tick){
                const int32 Trigger=ll_materials(Active.GetData())->firstSite;
                if(Trigger && Trigger >= Oldest())Preserve(Trigger);
            }
        }
    }
}
void FLumeClock::Render(FLessonClip::FBranch* Footage)
{
    RenderPicture(Footage,false);
}
void FLumeClock::RenderPicture(FLessonClip::FBranch* Footage,bool bPrepared,
                               const LLPicture* Previous,float PreviousWeight)
{
    auto& Image=Footage?Footage->Data:(bPreview?Preview:Active);
    const int32 Tick=ll_tick(Image.GetData());
    const double CursorTime=bStudy?double(Tick):Footage?Review->Position:At;
    const bool NewSample=Tick!=LastTick||bPreview!=bLastPreview;
    const bool Working=IsWorkingShore()||IsBlueprint()||FlowRule(Frame.Rules)||FootingRule(Frame.Rules);
    // Engine views blend back toward the preceding completed picture. Keep
    // identity, decisions and event dates on the newest observed tick.
    const LLPicture* Following=Previous?Previous:bStudy?Now.Get():Next.Get();
    if(NewSample)
    {
        LastTick=Tick;bLastPreview=bPreview;
        if(!bPrepared)ll_view(Image.GetData(),Now.Get());
        if(!bStudy){
            LookAhead=Image;
            if(Footage){
                if(Tick<Review->End){
                    LL6Trial Probe=Footage->Trial;
                    LLHistory Notes=*Footage->Notes;
                    if(!ll6_step(LookAhead.GetData(),&Notes,&Probe))Review->Failed=true;
                }
            }else ll_step(LookAhead.GetData(),1);
            ll_view(LookAhead.GetData(),Next.Get());
        }
        for(int32 I=0;I<Now->count;I++)
        {
            Neighbours[I]=INDEX_NONE;
            if(I<Following->count&&Following->actors[I].id==Now->actors[I].id)Neighbours[I]=I;
            else for(int32 J=0;J<Following->count;++J)
                if(Following->actors[J].id==Now->actors[I].id){Neighbours[I]=J;break;}
        }
        Frame.Tick=Tick;Frame.FirstLanding=Now->firstLanding;Frame.Pioneer=Now->pioneer;
        Frame.Level=Now->level;Frame.Epoch=Now->epoch;
        Frame.Beats.Reset(Now->numBeats);
        for(int32 I=0;I<Now->numBeats;I++){
            const LLBeat& E=Now->beats[I];
            Frame.Beats.Add(FLumeBeat{E.tick,E.kind,E.a,E.b,
                FVector(10*E.x,10*E.y,Frame.Surface(10*E.x,10*E.y)),E.value});
        }
        Frame.Remains.Reset(Now->numRemains);
        for(int32 I=0;I<Now->numRemains;I++){
            const LLRemains& R=Now->remains[I];
            Frame.Remains.Add(FLumeRemains{R.id,FVector(10*R.x,10*R.y,Frame.Surface(10*R.x,10*R.y)),
                R.radius*10.f,R.fresh,Lineage(R.clan,R.hue)});
        }
        Frame.Food.Reset(Now->numFood);
        for(int32 I=0;I<Now->numFood;++I)
        {
            const LLMote& P=Now->food[I];
            FLumeFood& Item=Frame.Food.AddDefaulted_GetRef();
            Item.Type=P.kind;
            Item.Position=FVector(10*P.x,10*P.y,Frame.Surface(10*P.x,10*P.y));
        }
    }
    const float T=Previous?PreviousWeight:float(CursorTime-double(Tick));
    Frame.Time=float((CursorTime-PreviousWeight)/16.);
    Frame.Daylight=FMath::Lerp(Now->daylight,Following->daylight,T);
    const LLMaterials& M=Now->materials;
    const auto SameReed=[&](int32 I){
        if(I<0||I>=M.count||I>=Following->materials.count)return false;
        const LLFrond& A=M.pieces[I];
        const LLFrond& B=Following->materials.pieces[I];
        if(A.born!=B.born)return false;
        return !Working||(Now->epoch==Following->epoch&&A.owner==B.owner&&A.revision==B.revision&&
            A.grabTick==B.grabTick&&!FMemory::Memcmp(A.links,B.links,sizeof A.links));
    };
    Frame.Fronds.Reset(M.count);
    for(int32 I=0;I<M.count;++I)
    {
        const LLFrond& A=M.pieces[I];
        const LLFrond& B=SameReed(I)?Following->materials.pieces[I]:A;
        FLumeFrond& P=Frame.Fronds.AddDefaulted_GetRef();
        P.Id=I+1;P.Owner=A.owner;P.Maker=A.maker;P.Generation=A.gen;P.Builder=A.builder;
        P.Born=A.born;P.Revision=A.revision;P.Placed=A.placed;
        P.User=A.user;P.Uses=A.uses;P.Shared=A.shared;P.Returns=A.returns;P.HeldSince=A.grabTick;
        for(int32 J=0;J<3;++J)P.Links[J]=A.links[J];
        const double X=10.*FMath::Lerp(A.x,B.x,T),Y=10.*FMath::Lerp(A.y,B.y,T);
        P.Position=FVector(X,Y,Frame.Surface(X,Y));
        P.Angle=A.angle+FMath::FindDeltaAngleRadians(A.angle,B.angle)*T;
        P.Half=10*A.half;P.Width=10*A.width;P.Wet=A.wet;P.Wear=A.wear;
        P.GrabOffset=10*A.grabOffset;P.Age=float((CursorTime-A.born)/16.);P.bSite=M.sitePiece==P.Id;
    }
    if(NewSample)Frame.Bodies.Reset(Now->count);
    for(int32 I=0;I<Now->count;++I)
    {
        const LLActor& A=Now->actors[I];
        const LLActor& Future=Neighbours[I]<0?A:Following->actors[Neighbours[I]];
        FLumeBody& Body=NewSample?Frame.Bodies.AddDefaulted_GetRef():Frame.Bodies[I];
        if(Working&&NewSample){
            LLShoreBody SampleBody{};
            if(BodySample(Image.GetData(),Frame,Tick,Frame.Epoch,A.id,A.birthTick,A.pairs,SampleBody)&&
               SampleBody.grip.reed.slot==A.holding){
                Body.bHasShoreBody=true;
                Body.ShoreBody=SampleBody;
                Body.ShoreGrip=SampleBody.grip;
                Body.bHasShoreGrip=SampleBody.grip.boundPair!=0;
            }
        }
        const bool Continuous=!Working||(Now->epoch==Following->epoch&&A.birthTick==Future.birthTick&&
            A.holding==Future.holding&&(!A.holding||SameReed(A.holding-1)));
        const LLActor& B=Continuous?Future:A;
        Inheritance(Body,A);
        Body.Decisions=A.decisions;
        Body.Children=A.children;Body.Meals=A.meals;Body.Gifts=A.gifts;Body.Lessons=A.lessons;
        Body.Juvenile=FMath::Lerp(A.juvenile,B.juvenile,T);
        Body.Raids=A.raids;Body.Pursuits=A.pursuits;Body.Scavenges=A.scavenges;
        Body.Gathered=A.gathered;Body.Stolen=A.stolen;Body.Recycled=A.recycled;
        Body.Reach=A.reach;Body.Power=A.power;Body.Grip=FMath::Lerp(A.grip,B.grip,T);Body.Holding=A.holding;
        Body.Radius=10*FMath::Lerp(A.radius,B.radius,T);
        const float X=10*FMath::Lerp(A.x,B.x,T), Y=10*FMath::Lerp(A.y,B.y,T);
        Body.Position=FVector(X,Y,Frame.Surface(X,Y));
        Body.Velocity=FVector(10*FMath::Lerp(A.vx,B.vx,T),10*FMath::Lerp(A.vy,B.vy,T),0.);
        Body.Angle=A.angle+FMath::FindDeltaAngleRadians(A.angle,B.angle)*T;
        Body.Flash=FMath::Lerp(A.flash,B.flash,T);
        Body.Ground=FMath::Lerp(A.ground,B.ground,T);
        Body.Stride=FMath::Lerp(A.stride,B.stride,T);
        Body.Signal=FMath::Lerp(A.signal,B.signal,T);
        Body.Energy=A.energy;Body.bOnLand=A.walking!=0;
        Body.TrailCount=A.trailCount;
        for(int32 J=0;J<A.trailCount;J++)Body.Trail[J]=FVector2D(A.trail[J][0]*10,A.trail[J][1]*10);
        FMemory::Memcpy(Body.Memory,A.memory,sizeof A.memory);
        FMemory::Memcpy(Body.Inherited,A.prior,sizeof A.prior);
        FMemory::Memcpy(Body.Preference,A.prob,sizeof A.prob);
        FMemory::Memcpy(Body.Motor,A.motor,sizeof A.motor);
    }
    if(NewSample&&Frame.Rules==LL_RULE_TASTE)ProjectTaste(Image.GetData(),Frame);
}
int32 FLumeClock::Score() const
{
    return Record().score;
}
bool FLumeClock::ShoreHashes(LLShoreHashes& Out) const
{
    Out={};
    return Source().Num()==int32(ll_size())&&ll_rules(Source().GetData())==Frame.Rules&&
        ll_shore_hashes(Source().GetData(),&Out)!=0;
}
bool FLumeClock::BlueprintHash(uint32& Out) const
{
    Out=0;
    return Source().Num()==int32(ll_size())&&ll_rules(Source().GetData())==Frame.Rules&&
        ll_blueprint_hash(Source().GetData(),&Out)!=0;
}
bool FLumeClock::TasteHash(uint32& Out) const
{
    Out=0;
    return Source().Num()==int32(ll_size())&&ll_rules(Source().GetData())==Frame.Rules&&
        ll_taste_hash(Source().GetData(),&Out)!=0;
}
FString FLumeClock::SnapshotJson(int32 Focus) const
{
    // The observer stores identities, never the results of a counterfactual.
    // The private terrain cache, render interpolation and replay stay here.
    LLShoreHashes Shore{};
    uint32 Blueprint=0,Taste=0;
    if(!ShoreHashes(Shore)||(IsBlueprint()&&!BlueprintHash(Blueprint))||
       (Frame.Rules==LL_RULE_TASTE&&!TasteHash(Taste)))return FString();
    FString Json=SaveHeader(*SaveFormat(Frame.Rules),Frame.Seed,Frame.Tick,Focus);
    Json+=PinList();
    Json+=SaveChecks(TideHash(),SocialHash(),StateHash(),Shore,Frame.Rules,Blueprint,Taste);
    Json+=FBase64::Encode(ll_bytes(Source().GetData()),ll_state_size());
    Json+=TEXT("\"}");
    return Json;
}
FString FLumeClock::Export(bool Auto) const
{
    if(bStudy)return FString();
    const auto* Format=SaveFormat(Frame.Rules);
    if(!Format||Format->Shore()!=bShore||Format->Wild!=Frame.bWild||Source().Num()!=int32(ll_size())||
       Format->Social!=HasSocialMemory()||!Ledger.Complete()||Frame.Tick!=Record().tick||Frame.Tick!=LastTick||
       Frame.Tick!=ll_tick(Source().GetData())||Frame.Tick!=Now->tick||Frame.Seed!=Now->seed)return FString();
    if(Auto&&(!Format->Automatic||InPast()||Review||!CanResume()))return FString();
    if(Review&&Review->Showing>=0)return FString();
    const int32 Focus=Frame.Get(Frame.Focus)?Frame.Focus:(Frame.Bodies.IsEmpty()?0:Frame.Bodies[0].Id);
    const FString Json=SnapshotJson(Focus);
    if(Json.IsEmpty())return FString();
    const FString Dir=SaveFolder();
    IFileManager& Files=IFileManager::Get();
    Files.MakeDirectory(*Dir,true);
    const FString Nonce=FGuid::NewGuid().ToString().Left(8);
    const FString Leaf=CanResume()?SaveLeaf(Auto?Format->Automatic:Format->Manual,Frame.Seed,Frame.Tick,Focus,Nonce,Json):
        FString::Printf(TEXT("Lumenlife-129Export-%u-%d-%s.lumen"),Frame.Seed,Frame.Tick,*Nonce);
    const FString File=FPaths::Combine(Dir,Leaf);
    // Only a complete write can become the latest save.
    const FString Temp=File+TEXT(".part");
    if(!FFileHelper::SaveStringToFile(Json,*Temp,FFileHelper::EEncodingOptions::ForceUTF8WithoutBOM)
        || !Files.Move(*File,*Temp,false))
    {
        Files.Delete(*Temp);
        return FString();
    }
    if(Auto)RotateAutosaves(Library(),Dir,Leaf,Frame.Rules);
    return FPaths::ConvertRelativePathToFull(File);
}

TArray<FSeaSave> FLumeClock::Library() const
{
    if(bStudy)return {};
    const FString Dir=SaveFolder();
    IFileManager& Files=IFileManager::Get();
    TArray<FString> Leaves;
    Files.FindFiles(Leaves,*FPaths::Combine(Dir,TEXT("Lumenlife-129*.lumen")),true,false);
    TArray<FSeaSave> Result;
    for(const FString& Item:Leaves)
    {
        FSeaSave Entry;
        FString Nonce;
        if(!ReadSaveName(Item,Entry,Nonce))continue;
        Entry.When=Files.GetTimeStamp(*FPaths::Combine(Dir,Item));
        Result.Add(Entry);
    }
    Result.Sort([](const FSeaSave& A,const FSeaSave& B){
        if(A.When!=B.When)return A.When>B.When;
        // Some filesystems report only whole seconds. Prefer the permanent
        // save if the observer saved and opened the library together.
        if(A.bAuto!=B.bAuto)return !A.bAuto;
        if(A.Seed!=B.Seed)return A.Seed<B.Seed;
        if(A.Tick!=B.Tick)return A.Tick>B.Tick;
        return A.Leaf<B.Leaf;
    });
    return Result;
}
bool FLumeClock::ResumeLatest()
{
    for(const FSeaSave& Item:Library())if(Restore(Item))return true;
    return false;
}
bool FLumeClock::Restore(const FSeaSave& Save)
{
    if(bStudy)return false;
    FSeaSave Item;
    FString Nonce;
    const auto* Format=ReadSaveName(Save.Leaf,Item,Nonce);
    if(!Format||Item.Rules!=Save.Rules||Item.bWild!=Save.bWild||Item.bSocial!=Save.bSocial||
       Item.bAuto!=Save.bAuto||Item.Seed!=Save.Seed||Item.Tick!=Save.Tick||Item.Focus!=Save.Focus)return false;
    const FString File=FPaths::Combine(SaveFolder(),Item.Leaf);
    IFileManager& Files=IFileManager::Get();
    // Canonical UTF-8 is ASCII. Bound the variable part (four pins and
    // decimal hashes) before reading. The final two bytes close origin and the object.
    const FString Header=SaveHeader(*Format,Item.Seed,Item.Tick,Item.Focus);
    const int64 Bytes=Files.FileSize(*File),Payload=FBase64::GetEncodedDataSize(ll_state_size());
    const int64 Variable=Bytes-Payload-Header.Len()-2;
    if(Variable<SaveChecks(0,0,0,{},Item.Rules).Len()||
       Variable>96+SaveChecks(~0u,~0u,~0u,{~0u,~0u,~0u},Item.Rules,~0u,~0u).Len())return false;
    FString Json;
    const TCHAR* Prefix=Item.bAuto?Format->Automatic:Format->Manual;
    if(!FFileHelper::LoadFileToString(Json,*File)||Json.Len()!=Bytes||!Json.StartsWith(Header,ESearchCase::CaseSensitive)||
       !Item.Leaf.Equals(SaveLeaf(Prefix,Item.Seed,Item.Tick,Item.Focus,Nonce,Json),ESearchCase::CaseSensitive))return false;
    FString Pins,Rest;
    if(!Json.Mid(Header.Len(),int32(Variable)).Split(TEXT("\""),&Pins,&Rest))return false;

    // No bytes from disk enter the native simulation. Re-run the exact
    // random stream, storing only the last five minutes of replay history.
    FLumeClock Candidate;
    if(!Candidate.ResetRules(Item.Seed,Item.Rules)||!Candidate.RestorePins(Pins,Item.Tick))return false;
    Candidate.Seek(Item.Tick);
    if(Candidate.Present()!=Item.Tick||Candidate.Record().tick!=Item.Tick||!ll_valid(Candidate.Active.GetData())||
       !Candidate.Ledger.Complete()||Candidate.Ledger.Num()!=Candidate.Record().serial)return false;
    Candidate.Render();
    if(Item.Focus?!Candidate.Frame.Get(Item.Focus):!Candidate.Frame.Bodies.IsEmpty())return false;
    const FString Expected=Candidate.SnapshotJson(Item.Focus);
    if(Json.Len()!=Expected.Len()||FMemory::Memcmp(*Json,*Expected,Json.Len()*sizeof(TCHAR))!=0)return false;
    Candidate.Frame.Focus=Item.Focus;
    *this=MoveTemp(Candidate);
    return true;
}

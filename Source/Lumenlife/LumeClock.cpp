#include "LumeClock.h"
#include "Misc/Base64.h"
#include "Misc/CommandLine.h"
#include "Misc/Parse.h"
#include "Misc/Crc.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"
#include "HAL/FileManager.h"

namespace
{
    // Saves identify the milestone and the ecology. Resume verifies the full replay.
    const TCHAR* SavePrefix(bool Shore){return Shore?TEXT("Lumenlife-6S-"):TEXT("Lumenlife-6R-");}
    FString SaveLeaf(bool Shore,uint32 Seed,int32 Tick,int32 Focus,const FString& Nonce,const FString& Json)
    {
        const FString Key=FString::Printf(TEXT("%s%u-%d-%d-%s"),SavePrefix(Shore),Seed,Tick,Focus,*Nonce);
        return FString::Printf(TEXT("%s-%08X.lumen"),*Key,FCrc::StrCrc32(*Json,FCrc::StrCrc32(*Key)));
    }

    FLinearColor Lineage(int32 Family, float Hue)
    {
        const uint8 Pal[5]={130,186,241,25,111};
        return FLinearColor::MakeFromHSV8(uint8(int32(Pal[FMath::Clamp(Family,0,4)])+FMath::RoundToInt(Hue*.708f)),153,255);
    }
}
void FLumeClock::Reset(uint32 Seed)
{
    Review.Reset();Bookmarks.Reset();
    Active.SetNumZeroed(ll_size());
    LookAhead.SetNumUninitialized(ll_size());
    Now=MakeUnique<LLPicture>(); Next=MakeUnique<LLPicture>();
    bShore=!FParse::Param(FCommandLine::Get(),TEXT("LumeReference"));
    if(bShore)ll_init_shore(Active.GetData(),Seed);
    else ll_init(Active.GetData(),Seed);
    LiveNotes=MakeUnique<LLHistory>();PastNotes=MakeUnique<LLHistory>();
    ll_history_init(Active.GetData(),LiveNotes.Get());
    Frame=FLumeFrame();
    Frame.Seed=Seed;
    Frame.Height.SetNumUninitialized(181*118);
    ll_map(Active.GetData(),Frame.Height.GetData());
    LastTick=INDEX_NONE;
    Site=FSite();Reel.Reset();Rewind.Reset();At=0;bPreview=false;Store();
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
            ll_history_step(Active.GetData(),LiveNotes.Get(),End-Present());
            if(End%160==0)Store();
            if(!Site.Tick){
                const int32 Trigger=ll_materials(Active.GetData())->firstSite;
                if(Trigger)Preserve(Trigger);
            }
        }
    }
}
void FLumeClock::Render(FLessonClip::FBranch* Footage)
{
    auto& Image=Footage?Footage->Data:(bPreview?Preview:Active);
    const int32 Tick=ll_tick(Image.GetData());
    const double CursorTime=Footage?Review->Position:At;
    if(Tick!=LastTick||bPreview!=bLastPreview)
    {
        LastTick=Tick;bLastPreview=bPreview;
        ll_view(Image.GetData(),Now.Get());
        LookAhead=Image;
        if(Footage){
            if(Tick<Review->End){
                LL6Trial Probe=Footage->Trial;
                LLHistory Notes=*Footage->Notes;
                if(!ll6_step(LookAhead.GetData(),&Notes,&Probe))Review->Failed=true;
            }
        }else ll_step(LookAhead.GetData(),1);
        ll_view(LookAhead.GetData(),Next.Get());
        for(int32 I=0;I<Now->count;I++)
        {
            Neighbours[I]=INDEX_NONE;
            if(I<Next->count&&Next->actors[I].id==Now->actors[I].id)Neighbours[I]=I;
            else for(int32 J=0;J<Next->count;++J)
                if(Next->actors[J].id==Now->actors[I].id){Neighbours[I]=J;break;}
        }
        Frame.Tick=Tick;Frame.FirstLanding=Now->firstLanding;Frame.Pioneer=Now->pioneer;
        Frame.Level=Now->level;
        Frame.Food.Reset(Now->numFood);
        for(int32 I=0;I<Now->numFood;++I)
        {
            const LLMote& P=Now->food[I];
            FLumeFood& Item=Frame.Food.AddDefaulted_GetRef();
            Item.Type=P.kind;
            Item.Position=FVector(10*P.x,10*P.y,Frame.Surface(10*P.x,10*P.y));
        }
    }
    const float T=float(CursorTime-double(Tick));
    Frame.Time=float(CursorTime/16.);
    Frame.Daylight=FMath::Lerp(Now->daylight,Next->daylight,T);
    const LLMaterials& M=Now->materials;
    Frame.Fronds.Reset(M.count);
    for(int32 I=0;I<M.count;++I)
    {
        const LLFrond& A=M.pieces[I];
        const LLFrond& B=I<Next->materials.count&&Next->materials.pieces[I].born==A.born?Next->materials.pieces[I]:A;
        FLumeFrond& P=Frame.Fronds.AddDefaulted_GetRef();
        P.Id=I+1;P.Owner=A.owner;P.Maker=A.maker;P.Generation=A.gen;P.Builder=A.builder;
        P.User=A.user;P.Uses=A.uses;P.Shared=A.shared;P.Returns=A.returns;P.HeldSince=A.grabTick;
        for(int32 J=0;J<3;++J)P.Links[J]=A.links[J];
        const double X=10.*FMath::Lerp(A.x,B.x,T),Y=10.*FMath::Lerp(A.y,B.y,T);
        P.Position=FVector(X,Y,Frame.Surface(X,Y));
        P.Angle=A.angle+FMath::FindDeltaAngleRadians(A.angle,B.angle)*T;
        P.Half=10*A.half;P.Width=10*A.width;P.Wet=A.wet;P.Wear=A.wear;
        P.GrabOffset=10*A.grabOffset;P.Age=float((CursorTime-A.born)/16.);P.bSite=M.sitePiece==P.Id;
    }
    Frame.Bodies.Reset(Now->count);
    for(int32 I=0;I<Now->count;++I)
    {
        const LLActor& A=Now->actors[I];
        const LLActor& B=Neighbours[I]<0?A:Next->actors[Neighbours[I]];
        FLumeBody& Body=Frame.Bodies.AddDefaulted_GetRef();
        Body.Id=A.id;Body.Generation=A.gen;Body.Family=A.clan;Body.Parent=A.parent;
        Body.Pairs=A.pairs;Body.Decisions=A.decisions;
        Body.Birth=A.birthTick;Body.Children=A.children;Body.Meals=A.meals;Body.Gifts=A.gifts;Body.Lessons=A.lessons;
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
        Body.Colour=Lineage(A.clan,A.hue);
        Body.TrailCount=A.trailCount;
        for(int32 J=0;J<A.trailCount;J++)Body.Trail[J]=FVector2D(A.trail[J][0]*10,A.trail[J][1]*10);
        FMemory::Memcpy(Body.Memory,A.memory,sizeof A.memory);
        FMemory::Memcpy(Body.Traits,A.gene,sizeof A.gene);
        FMemory::Memcpy(Body.Inherited,A.prior,sizeof A.prior);
        FMemory::Memcpy(Body.Preference,A.prob,sizeof A.prob);
        FMemory::Memcpy(Body.Motor,A.motor,sizeof A.motor);
    }
}
int32 FLumeClock::Score() const
{
    return Record().score;
}
FString FLumeClock::SnapshotJson() const
{
    // The observer stores identities, never the results of a counterfactual.
    // The private terrain cache, render interpolation and replay stay here.
    const void* World=Source().GetData();
    const FString Data=FBase64::Encode(ll_bytes(World),ll_state_size());
    const uint32 Check=StateHash();
    const FString Name=Frame.Seed==306?TEXT("Opal Deep"):Frame.Seed==101?TEXT("Sapphire"):FString::Printf(TEXT("Sea %u"),Frame.Seed);
    const FString Json=FString::Printf(TEXT("{\"format\":\"lumen-6\",\"schema\":60001,\"shore\":%d,\"policy\":\"civilisation-5\",\"hz\":16,\"cells\":10,\"mask\":1023,\"pins\":\"%s\",\"seed\":%u,\"name\":\"%s\",\"tick\":%d,\"origin\":\"%s\",\"checksum\":%u}"),
        int32(bShore),*PinList(),Frame.Seed,*Name,Frame.Tick,*Data,Check);
    return Json;
}
FString FLumeClock::Export() const
{
    if(Review&&Review->Showing>=0)return FString();
    const FString Json=SnapshotJson();
    const FString Dir=FPaths::Combine(FPaths::ProjectSavedDir(),TEXT("Worlds6"));
    IFileManager& Files=IFileManager::Get();
    Files.MakeDirectory(*Dir,true);
    const FString Nonce=FGuid::NewGuid().ToString().Left(8);
    const FString Leaf=CanResume()?SaveLeaf(bShore,Frame.Seed,Frame.Tick,Frame.Focus,Nonce,Json):
        FString::Printf(TEXT("Lumenlife-6Export-%u-%d-%s.lumen"),Frame.Seed,Frame.Tick,*Nonce);
    const FString File=FPaths::Combine(Dir,Leaf);
    // Only a complete write can become the latest save.
    const FString Temp=File+TEXT(".part");
    if(!FFileHelper::SaveStringToFile(Json,*Temp,FFileHelper::EEncodingOptions::ForceUTF8WithoutBOM)
        || !Files.Move(*File,*Temp,false))
    {
        Files.Delete(*Temp);
        return FString();
    }
    return FPaths::ConvertRelativePathToFull(File);
}

bool FLumeClock::ResumeLatest()
{
    const FString Dir=FPaths::Combine(FPaths::ProjectSavedDir(),TEXT("Worlds6"));
    IFileManager& Files=IFileManager::Get();
    TArray<FString> Leaves;
    Files.FindFiles(Leaves,*FPaths::Combine(Dir,FString(SavePrefix(bShore))+TEXT("*.lumen")),true,false);
    FDateTime Latest=FDateTime::MinValue();
    FString Leaf;
    for(const FString& Item:Leaves)
    {
        const FDateTime When=Files.GetTimeStamp(*FPaths::Combine(Dir,Item));
        if(When>Latest){Latest=When;Leaf=Item;}
    }
    TArray<FString> Parts;
    if(Leaf.ParseIntoArray(Parts,TEXT("-"),false)!=7 || Parts[5].Len()!=8)return false;
    const uint32 Seed=uint32(FCString::Atoi64(*Parts[2]));
    const int32 Tick=FCString::Atoi(*Parts[3]),Focus=FCString::Atoi(*Parts[4]);
    const FString File=FPaths::Combine(Dir,Leaf);
    const int64 Bytes=Files.FileSize(*File),Payload=FBase64::GetEncodedDataSize(ll_state_size());
    if(Tick<0||Tick>MaxReplayTicks||Focus<0||Bytes<Payload||Bytes>Payload+768)return false;
    FString Json;
    if(!FFileHelper::LoadFileToString(Json,*File)
        || !Leaf.Equals(SaveLeaf(bShore,Seed,Tick,Focus,Parts[5],Json),ESearchCase::CaseSensitive))return false;

    // No bytes from disk enter the native simulation. Re-run the exact
    // random stream, storing only the last five minutes of replay history.
    FLumeClock Candidate;
    Candidate.Reset(Seed);
    if(Candidate.bShore!=bShore)return false;
    FString Left,Right,Pins;
    if(!Json.StartsWith(TEXT("{\"format\":\"lumen-6\",\"schema\":60001,"))||
       !Json.Split(TEXT("\"pins\":\""),&Left,&Right)||!Right.Split(TEXT("\""),&Pins,&Left)||
       !Candidate.RestorePins(Pins,Tick))return false;
    Candidate.Seek(Tick);
    Candidate.Render();
    const FString Expected=Candidate.SnapshotJson();
    if(Json.Len()!=Expected.Len()||FMemory::Memcmp(*Json,*Expected,Json.Len()*sizeof(TCHAR))!=0)return false;
    Candidate.Frame.Focus=Candidate.Frame.Get(Focus)?Focus:
        (Candidate.Frame.Bodies.IsEmpty()?0:Candidate.Frame.Bodies[0].Id);
    *this=MoveTemp(Candidate);
    return true;
}

#include "LumeClock.h"

// Checkpoints never move the live or rewind cursor. A pin pays for one
// checkpoint; a comparison pays for three working copies only while open.
const FLumeClock::FStamp* FLumeClock::LessonSource(const LL6Key& Key) const
{
    for(const FBookmark& B:Bookmarks)if(B.Key.sequence==Key.sequence)return &B.Stamp;
    const int32 Need=FMath::Max(0,Key.tick-LL6_PRE);
    for(int32 I=Rewind.Num()-1;I>=0;--I)if(Rewind[I].Tick<=Need)return &Rewind[I];
    return nullptr;
}
bool FLumeClock::IsPinned(int32 Sequence) const
{
    for(const FBookmark& B:Bookmarks)if(B.Key.sequence==Sequence)return true;
    return false;
}
bool FLumeClock::TogglePin(const LL6Key& Key)
{
    for(int32 J=0;J<Bookmarks.Num();J++)if(Bookmarks[J].Key.sequence==Key.sequence){
        Bookmarks.RemoveAt(J);return true;
    }
    const FStamp* Src=LessonSource(Key);
    if(!Src||Bookmarks.Num()>=4||Key.tick>Record().tick)return false;
    FBookmark& New=Bookmarks.AddDefaulted_GetRef();
    New.Key=Key;New.Stamp.Data=Src->Data;New.Stamp.Tick=Src->Tick;
    New.Stamp.Notes=MakeUnique<LLHistory>(*Src->Notes);
    Bookmarks.Sort([](const FBookmark& A,const FBookmark& B){return A.Key.sequence<B.Key.sequence;});
    return true;
}
FString FLumeClock::PinList() const
{
    FString Text;
    for(const FBookmark& B:Bookmarks)if(B.Key.tick<=Frame.Tick)
        Text+=FString::Printf(TEXT("%d.%d,"),B.Key.tick,B.Key.sequence);
    return Text;
}
bool FLumeClock::RestorePins(const FString& Text,int32 Limit)
{
    if(Text.Len()>96)return false;
    TArray<FString> Items;
    if(Text.ParseIntoArray(Items,TEXT(","),true)>4)return false;
    for(const FString& Item:Items){
        FString A,B;
        if(!Item.Split(TEXT("."),&A,&B)||!A.IsNumeric()||!B.IsNumeric())return false;
        const int32 Tick=FCString::Atoi(*A),Seq=FCString::Atoi(*B);
        if(Tick<Present()||Tick<1||Tick>Limit||Seq<1)return false;
        Seek(Tick);
        const LLHistory& H=Record();
        if(Seq>H.total||Seq<=H.total-LL_HISTORY_CAP)return false;
        const LLMemory& E=H.events[(Seq-1)%LL_HISTORY_CAP];
        if(E.tick!=Tick||E.type!=LL_TAUGHT||IsPinned(Seq)||
           !TogglePin({Frame.Seed,int(bShore),H.epoch,Tick,E.a,E.b,Seq}))return false;
    }
    return true;
}

bool FLumeClock::StartReview(int32 Preferred,bool Local,int32 Offset)
{
    const LLHistory& H=Record();
    auto NextClip=MakeUnique<FLessonClip>();
    FLessonClip& C=*NextClip;
    if(Review&&Offset){
        C.Choices=Review->Choices;
        C.Index=(Review->Index+Offset+C.Choices.Num())%C.Choices.Num();
    }else{
        // Keep at most 24 distinct entries. Expired footage is available
        // only if explicitly pinned. Never borrow the live journal in rewind.
        for(const FBookmark& B:Bookmarks)if(B.Key.tick<=H.tick)C.Choices.Add(B.Key);
        const auto& Place=H.marks[LL_LANDFALL];
        for(int32 Seq=H.total;Seq>FMath::Max(0,H.total-LL_HISTORY_CAP)&&C.Choices.Num()<24;--Seq){
            const LLMemory& E=H.events[(Seq-1)%LL_HISTORY_CAP];
            if(E.type==LL_START)break;
            if(E.type!=LL_TAUGHT||IsPinned(Seq))continue;
            if(Local&&(!Place.tick||E.tick<Place.tick||
                FMath::Square(E.x-Place.x)+FMath::Square(E.y-Place.y)>LL_RADIUS*LL_RADIUS))continue;
            LL6Key Key{Frame.Seed,int(bShore),H.epoch,E.tick,E.a,E.b,Seq};
            if(LessonSource(Key))C.Choices.Add(Key);
        }
        if(C.Choices.IsEmpty())return false;
        C.Choices.Sort([](const LL6Key& A,const LL6Key& B){return A.sequence>B.sequence;});
        int32 Best=0;
        for(int32 J=0;J<C.Choices.Num();J++){
            const auto& E=C.Choices[J];
            const int32 Rank=Preferred?(E.pupil==Preferred?5:E.teacher==Preferred?4:0):
                IsPinned(E.sequence)?3:0;
            if(Rank>Best){Best=Rank;C.Index=J;}
        }
    }
    const LL6Key Key=C.Key();
    const FStamp* Src=LessonSource(Key);
    if(!Src)return false;
    C.End=FMath::Min(H.tick,Key.tick+LL6_POST);
    C.Start=FMath::Max(1,Key.tick-LL6_PRE+1);
    C.Position=Key.tick;
    for(int32 I=0;I<3;I++){
        auto& B=C.Branches[I];
        B.Data=Src->Data;B.Notes=MakeUnique<LLHistory>(*Src->Notes);
        if(I!=2){
            B.Path.Reserve(C.End-C.Start+1);
            if(!ll6_start(B.Data.GetData(),B.Notes.Get(),&B.Trial,Key,I?LL6_BOTH:LL6_KEEP))return false;
        }
    }
    Review=MoveTemp(NextClip);
    return true;
}
void FLumeClock::LeaveFootage()
{
    if(Review&&Review->Showing>=0){
        Review->Showing=-1;Review->Cinema=false;LastTick=INDEX_NONE;Render();
    }
}
void FLumeClock::DevelopReview(float Dt)
{
    if(!Review||Review->Failed)return;
    FLessonClip& C=*Review;
    if(C.Ready()){
        if(C.Playing){
            const int32 T=C.Key().tick;
            const double Step=Dt*(C.Position<T+8?8.:C.Cinema?16.:C.Position<T+192?32.:96.);
            if(C.Position<T&&C.Position+Step>=T){C.Position=T;C.Playing=false;}
            else C.Position=FMath::Min(double(C.End),C.Position+Step);
            if(C.Position>=C.End)C.Playing=false;
        }
        if(C.Cinema){
            // The verification buffer is free once every sample has matched.
            // The live, preview and journal sources are never rebound to it.
            auto& ReelCopy=C.Branches[2];
            const int32 Side=C.Compare?1:0;
            if(C.Showing!=Side||ReelCopy.Notes->tick>C.AtTick()){
                const FStamp* Checkpoint=LessonSource(C.Key());
                if(!Checkpoint){C.Failed=true;LeaveFootage();return;}
                ReelCopy.Data=Checkpoint->Data;*ReelCopy.Notes=*Checkpoint->Notes;
                C.Showing=Side;LastTick=INDEX_NONE;
                if(!ll6_start(ReelCopy.Data.GetData(),ReelCopy.Notes.Get(),&ReelCopy.Trial,C.Key(),Side?LL6_BOTH:LL6_KEEP)){
                    C.Failed=true;LeaveFootage();return;
                }
            }
            while(ReelCopy.Notes->tick<C.AtTick()){
                if(!ll6_step(ReelCopy.Data.GetData(),ReelCopy.Notes.Get(),&ReelCopy.Trial)){
                    C.Failed=true;LeaveFootage();return;
                }
            }
            const LL6Moment& M=C.Moment(Side,C.AtTick());
            if(FMemory::Memcmp(&M,&ReelCopy.Trial.moment,sizeof M)){C.Failed=true;LeaveFootage();return;}
            Render(&ReelCopy);
        }
        return;
    }
    // Distribute replay cost across frames. Verify the unedited path
    // against a completely uninstrumented run from the same checkpoint.
    for(int32 I=0;I<12&&!C.Ready();I++){
        auto& A=C.Branches[0];auto& B=C.Branches[1];auto& Plain=C.Branches[2];
        ll_history_step(Plain.Data.GetData(),Plain.Notes.Get(),1);
        if(!ll6_step(A.Data.GetData(),A.Notes.Get(),&A.Trial)||
           !ll6_step(B.Data.GetData(),B.Notes.Get(),&B.Trial)||
           FMemory::Memcmp(A.Data.GetData(),Plain.Data.GetData(),ll_size())||
           FMemory::Memcmp(A.Notes.Get(),Plain.Notes.Get(),sizeof(LLHistory))){
            C.Failed=true;return;
        }
        const LL6Moment& X=A.Trial.moment;
        const LL6Moment& Y=B.Trial.moment;
        if(X.tick==C.Key().tick){
            const auto& D=A.Trial.decision;
            const auto& O=B.Trial.decision;
            if(!D.example.tick||X.rng!=Y.rng||
               FMemory::Memcmp(D.input,O.input,sizeof D.input)||
               FMemory::Memcmp(D.memory,O.memory,sizeof D.memory)||
               FMemory::Memcmp(D.local,O.local,sizeof D.local)||
               FMemory::Memcmp(D.exploration,O.exploration,sizeof D.exploration)){
                C.Failed=true;return;
            }
        }
        if(X.tick>=C.Start){
            A.Path.Add(X);B.Path.Add(Y);
            if(!C.FirstMove&&(X.alive!=Y.alive||X.x!=Y.x||X.y!=Y.y))C.FirstMove=X.tick;
            if(!C.FirstSplit&&X.rng!=Y.rng)C.FirstSplit=X.tick;
        }
    }
}

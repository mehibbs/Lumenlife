#include "SiblingComparison.h"
#include "LumeClock.h"

void FLumeClock::ObserveSiblings(LumeSiblings::FGroup& Group) const
{
    if(!Ledger.Complete()||!Group.InRecording(Oldest(),Record().tick)||
       Group.Seed!=Frame.Seed||Group.Wild!=Frame.bWild||Group.Social!=HasSocialMemory())return;
    if(Group.Tick==Record().tick){
        Group.Observe(Sample(),HasSocialMemory());
        return;
    }
    // Reconstruct one shared picture on demand, never one replay per animal.
    // Keep the clock, presentation frames, history and live sound queues intact.
    for(int32 I=Rewind.Num()-1;I>=0;--I){
        const FStamp& Stamp=Rewind[I];
        if(Stamp.Tick>Group.Tick)continue;
        const int32 Delta=Group.Tick-Stamp.Tick;
        if(Delta>=160||ll_tick(Stamp.Data.GetData())!=Stamp.Tick)return;
        TArray<uint8> Copy=Stamp.Data;
        ll_step(Copy.GetData(),Delta);
        auto Picture=MakeUnique<LLPicture>();
        ll_view(Copy.GetData(),Picture.Get());
        Group.Observe(*Picture,ll_is_social(Copy.GetData())!=0);
        return;
    }
}

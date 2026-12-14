#pragma once
#include "FamilyPosture.h"
#include "LumeClock.h"

namespace LumeBodies
{
// The explorer checks its run token before supplying the ledger cut. Only
// the selected animal needs a pose. Fetch its earlier transition once.
inline bool ReadFamily(const FLumeClock& Clock,const TArray<FLifeRow>& Rows,int Id,int Tick,FRecord& Record)
{
    Record={};
    if(Tick>Clock.Frame.Tick||!Clock.Ledger.Complete()||
       !Record.Build(Rows.GetData(),Rows.Num(),Id,Tick,Clock.Frame.Seed,Clock.Frame.Rules))return false;
    if(Tick==Clock.Frame.Tick)Record.Observe(Clock.Sample(),Clock.Frame.Rules);
    else if(!Record.Members[0].Death&&(Clock.IsWorkingShore()||Clock.IsBlueprint())){
        TArray<uint8> Copy;
        if(Clock.CopyShoreAt(Tick,Copy)){
            auto Picture=MakeUnique<LLPicture>();
            ll_view(Copy.GetData(),Picture.Get());
            Record.Observe(*Picture,ll_rules(Copy.GetData()));
        }
    }
    Record.ReadPosture(Clock);
    return true;
}
}

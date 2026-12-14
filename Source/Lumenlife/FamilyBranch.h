#pragma once

#include "LifeLedger.h"

namespace LumeFamily
{
    // Read only the ledger projection at the explorer cursor. IDs are dense,
    // in admission order. A founder's birth may predate its first observation.
    struct FBranch
    {
        static constexpr int32 PageSize=4;
        TArray<int32> Ancestors;
        TArray<int32> Siblings;
        TArray<int32> Children;
        bool bMissingParent=false;

        FBranch(const TArray<FLifeRow>& Rows,const FLifeRow& Subject,int32 Tick)
        {
            if(Subject.Entered>Tick)return;
            const FLifeRow* Child=&Subject;
            while(Child->Parent){
                const int32 ParentId=Child->Parent;
                if(ParentId<1||ParentId>=Child->Id||ParentId>Rows.Num()){
                    bMissingParent=true;
                    break;
                }
                const FLifeRow& Parent=Rows[ParentId-1];
                if(Parent.Id!=ParentId||Parent.Era!=Child->Era||Parent.Entered>Child->Entered){
                    bMissingParent=true;
                    break;
                }
                Ancestors.Add(ParentId);
                Child=&Parent;
            }
            for(const FLifeRow& Relative:Rows){
                if(Relative.Entered>Tick)break;
                if(Relative.Era!=Subject.Era||Relative.Id==Subject.Id)continue;
                if(Relative.Parent==Subject.Id&&Relative.Id>Subject.Id&&Relative.Entered>=Subject.Entered)
                    Children.Add(Relative.Id);
                else if(!Ancestors.IsEmpty()&&Relative.Parent==Subject.Parent)Siblings.Add(Relative.Id);
            }
        }

        static int32 LastPage(int32 Count)
        {
            return Count>0?(Count-1)/PageSize:0;
        }
    };

    enum class EBranchState { Unknown, Alive, Descendants, Ended };

    inline EBranchState BranchState(const FLifeRow& Subject,int32 Tick,int32 LivingBelow,bool Complete)
    {
        if(!Complete||Subject.Entered>Tick)return EBranchState::Unknown;
        if(!Subject.Death||Subject.Death>Tick)return EBranchState::Alive;
        return LivingBelow?EBranchState::Descendants:EBranchState::Ended;
    }
}

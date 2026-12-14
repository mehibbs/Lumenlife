#include "../ShoreReplay/Standalone.h"
#include "../../Source/Lumenlife/LifeLedger.cpp"
#include "../../Source/Lumenlife/FamilyBranch.h"
#include "LumenCore.h"

#ifdef NDEBUG
#error Assertions required
#endif

using namespace LumeFamily;

static void Inspect(const FLifeLedger& Ledger)
{
    constexpr int32 Present=9600;
    constexpr int32 Willa=83;
    constexpr int32 Lyra=62;
    constexpr int32 LastChild=119;
    constexpr int32 Lost=71;
    TArray<FLifeRow> Rows;
    Ledger.ReadAt(Present,Rows);
    const auto Life=[&](int32 Id)->const FLifeRow& {
        const auto& Row=Rows.at(Id-1);
        assert(Row.Id==Id);
        return Row;
    };
    const FBranch Branch(Rows,Life(Willa),Present);
    assert(!Branch.bMissingParent);
    assert(Branch.Ancestors==std::vector<int32>({Lyra,54,46,33,8}));
    assert(Branch.Siblings==std::vector<int32>({100}));
    assert(Branch.Children==std::vector<int32>({104,115,LastChild}));
    assert(FBranch::LastPage(Branch.Ancestors.Num())==1);
    assert(Branch.Ancestors[FBranch::PageSize]==8);
    assert(Life(8).Birth<0&&Life(8).Entered==0);
    assert(Life(Lyra).Birth==5219&&Life(Lyra).Death==8735);
    int32 LivingBelow=0;
    for(const auto& Row:Rows){
        if(Row.Death)continue;
        int32 Parent=Row.Parent;
        while(Parent>Lyra)Parent=Life(Parent).Parent;
        if(Parent==Lyra)++LivingBelow;
    }
    assert(LivingBelow==7&&BranchState(Life(Lyra),Present,LivingBelow,true)==EBranchState::Descendants);
    const FBranch Ended(Rows,Life(Lost),Present);
    assert(Ended.Children.IsEmpty()&&Life(Lost).Death==9190);
    assert(BranchState(Life(Lost),Present,0,true)==EBranchState::Ended);
    assert(BranchState(Life(Lost),Present,0,false)==EBranchState::Unknown);
    assert(BranchState(Life(Lost),9189,0,true)==EBranchState::Alive);
    std::puts("PASS Willa, five ancestors, sibling, three children, death with descendants and ended branch");

    // Even a longer input must not leak a later admission into a branch.
    const FBranch Early(Rows,Life(Willa),6510);
    assert(Early.Children.IsEmpty()&&Early.Siblings.IsEmpty());
    assert(BranchState(Life(Willa),6509,0,true)==EBranchState::Unknown);
    Ledger.ReadAt(9306,Rows);
    assert(FBranch(Rows,Life(Willa),9306).Children.Num()==2);
    Ledger.ReadAt(9307,Rows);
    assert(FBranch(Rows,Life(Willa),9307).Children.Last()==LastChild);
    Ledger.ReadAt(8734,Rows);
    assert(!Life(Lyra).Death);
    Ledger.ReadAt(6510,Rows);
    assert(Life(Willa).Birth==6510&&FBranch(Rows,Life(Willa),6510).Siblings.IsEmpty());
    Ledger.ReadAt(6509,Rows);
    assert(Rows.Num()<Willa&&FBranch(Rows,Life(Lyra),6509).Children.IsEmpty());
    Ledger.ReadAt(0,Rows);
    const FBranch Founder(Rows,Life(8),0);
    assert(!Founder.bMissingParent&&Founder.Ancestors.IsEmpty()&&Founder.Siblings.IsEmpty());
    assert(Founder.Children.IsEmpty());
    std::puts("PASS founder arrival, early cuts, exact birth tick and hidden later death");

    Ledger.ReadAt(Present,Rows);
    Rows[Lyra-1].Era++;
    const FBranch Gap(Rows,Life(Willa),Present);
    assert(Gap.bMissingParent&&Gap.Ancestors.IsEmpty()&&Gap.Siblings.IsEmpty());
    assert(Gap.Children==Branch.Children);
    Rows[Lyra-1].Era--;
    Rows[Lyra-1].Parent=Willa;
    const FBranch Cycle(Rows,Life(Willa),Present);
    assert(Cycle.bMissingParent&&Cycle.Ancestors.Num()==1);
    assert(Cycle.Children==Branch.Children);
    std::puts("PASS no cross-era parent, sibling inference or cyclic path");
}

int main()
{
    auto History=std::make_unique<LLHistory>();
    std::vector<unsigned char> World(ll_size());
    ll_init_wild(World.data(),709);
    FLifeLedger Ledger;
    Ledger.Begin(World.data(),*History);
    Ledger.Advance(World.data(),*History,9600);
    assert(Ledger.Complete()&&Ledger.Num()==121);
    const auto Before=World;
    Inspect(Ledger);
    assert(World==Before);
    assert(ll_hash(World.data())==3312381551u&&ll_tide_hash(World.data())==3506400662u);
    std::puts("PASS wild 709 tick 9600, 121 records, unchanged world 3312381551 tide 3506400662");
}

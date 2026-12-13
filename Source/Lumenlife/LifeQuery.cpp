#include "LifeQuery.h"
#include "LifeExplorer.h"

namespace
{
    // LumeName repeats its deck every 389 serial numbers. Compare a search
    // term once per deck entry, including in worlds with many repeated names.
    constexpr int32 DeckSize=389;
    int32 DeckSlot(int32 Id){return (Id-1)%DeckSize;}

    // Zero means a name search. A malformed or out-of-range explicit ID
    // deliberately matches no animal.
    int32 ExactId(const FString& Term)
    {
        if(Term.IsEmpty())return 0;
        const bool Explicit=Term[0]=='#';
        int64 Parsed=0;
        for(int32 I=Explicit?1:0;I<Term.Len();++I){
            if(Term[I]<'0'||Term[I]>'9')return Explicit?INDEX_NONE:0;
            Parsed=Parsed*10+Term[I]-'0';
            if(Parsed>MAX_int32)return INDEX_NONE;
        }
        return Parsed?int32(Parsed):INDEX_NONE;
    }
}

void FLifeQuery::Rebuild(const FLifeExplorer& Explorer)
{
    const FLifePage& State=Explorer.State;
    const FLifeFilter& Filter=State.Filter;
    const TArray<FLifeRow>& Rows=Explorer.Rows;
    const int32 Size=Rows.Num()+1;
    Results.Reset(Rows.Num());
    Direct.Init(0,Size);
    LivingBelow.Init(0,Size);
    MatchingBelow.Init(0,Size);
    Matches.Init(0,Size);
    const FString Term=Filter.Search.TrimStartAndEnd();
    const int32 Exact=ExactId(Term);
    const bool FindName=Exact==0&&!Term.IsEmpty();

    TArray<FString> Names;
    TArray<uint8> NameHit;
    if(FindName||State.Sort==ByName){
        for(int32 I=1;I<=FMath::Min(DeckSize,Rows.Num());++I){
            Names.Add(Explorer.Name(I));
            NameHit.Add(Names.Last().Contains(Term,ESearchCase::IgnoreCase));
        }
    }
    TArray<uint8> InBranch;
    if(Filter.DescendantOf)InBranch.Init(0,Size);
    const auto TraitsMatch=[&](const FLifeRow& Row){
        for(int32 I=0;I<5;++I){
            if(Filter.Min[I]==0&&Filter.Max[I]==100)continue;
            const int32 Value=Explorer.Percent(Row,I);
            if(Value<Filter.Min[I]||Value>Filter.Max[I])return false;
        }
        return true;
    };

    for(const FLifeRow& Row:Rows){
        const int32 Id=Row.Id,Parent=Row.Parent;
        if(Parent)++Direct[Parent];
        if(Filter.DescendantOf){
            InBranch[Id]=Id==Filter.DescendantOf||InBranch[Parent];
            if(!InBranch[Id]||Id==Filter.DescendantOf)continue;
        }
        if((Exact&&Id!=Exact)||(FindName&&!NameHit[DeckSlot(Id)]))continue;
        if((Filter.Status==1&&Row.Death)||(Filter.Status==2&&!Row.Death))continue;
        if((Filter.Root&&Row.Root!=Filter.Root)||Row.Gen<Filter.MinGen||Row.Gen>Filter.MaxGen)continue;
        if(Filter.bTracked&&!Explorer.Tracked.Contains(Id))continue;
        if(!TraitsMatch(Row))continue;
        Matches[Id]=1;
        Results.Add(Id);
    }

    // The parent always has an earlier serial. Folding in reverse counts
    // descendants exactly once, regardless of the depth of the family.
    for(int32 I=Rows.Num()-1;I>=0;--I){
        const FLifeRow& Row=Rows[I];
        if(!Row.Parent)continue;
        LivingBelow[Row.Parent]+=LivingBelow[Row.Id]+int32(Row.Death==0);
        MatchingBelow[Row.Parent]+=MatchingBelow[Row.Id]+Matches[Row.Id];
    }

    // Input is already in entry order with stable serials within each tick.
    if(State.Sort==FirstSeen)return;
    if(State.Sort==Newest){
        for(int32 L=0,R=Results.Num()-1;L<R;++L,--R)Results.Swap(L,R);
        return;
    }
    if(State.Sort==ByName){
        Results.Sort([&](int32 A,int32 B){
            const int32 Order=Names[DeckSlot(A)].Compare(Names[DeckSlot(B)]);
            return Order==0?A<B:Order<0;
        });
        return;
    }
    TArray<int32> Keys;
    Keys.SetNumUninitialized(Size);
    for(int32 Id:Results){
        const FLifeRow& Row=Rows[Id-1];
        Keys[Id]=State.Sort==Generation?Row.Gen:State.Sort==ChildrenFirst?Direct[Id]:
            Explorer.Percent(Row,FMath::Clamp(State.Sort-int32(Trait0),0,4));
    }
    Results.Sort([&](int32 A,int32 B){return Keys[A]==Keys[B]?A<B:Keys[A]>Keys[B];});
}

TArray<int32> FLifeQuery::Children(const FLifeExplorer& Explorer,int32 ParentId) const
{
    TArray<int32> List;
    if(!Explorer.Find(ParentId)||!Direct[ParentId])return List;
    List.Reserve(Direct[ParentId]);
    for(const FLifeRow& Row:Explorer.Rows)if(Row.Parent==ParentId)List.Add(Row.Id);
    return List;
}

#pragma once
// Only the default order and the ExplorerTiming trait filter are measured.
// All query code and the synthetic generator come from the pinned game.
#include "LifeQuery.h"
#include "FamilyModel.inl"

struct FLifeExplorer
{
    FLifePage State;
    TArray<FLifeRow> Rows;
    struct { bool Contains(int) const {assert(false);return false;} } Tracked;
    bool bWild=true;
    const FLifeRow* Find(int Id) const {return Id>0&&Id<=Rows.Num()?&Rows[Id-1]:nullptr;}
    FString Name(int) const {assert(false);return {};}
    int Percent(const FLifeRow& Row,int I) const;
};
#include "Query.inl"

struct FExplorerSample
{
    TArray<FLifeRow> History;
#include "Synthetic.inl"
};

static unsigned Family(FLifeExplorer& Data)
{
    FLifeQuery Query;
    Query.Rebuild(Data);
    assert(Query.Results.Num()==Data.Rows.Num());
    return Data.Rows.IsEmpty()?0:Query.MatchingBelow[1];
}

static void Synthetic(bool Check)
{
    // Reuse the published model's 20 unfiltered/filtered pairs. Exclude
    // layout, paging, population and first paint. Check never allocates it.
    if(Check)return;
    FExplorerSample Source;
    assert(Source.History.Num()==150000&&Source.History.Last().Gen==3000);
    puts("trial,filtered,rows,results,rowBytes,us");
    for(int Trial=0;Trial<=20;Trial++){
        FLifeExplorer Data;
        FLifeQuery Query;
        auto Start=NowUs();
        Data.Rows=Source.History;
        Query.Rebuild(Data);
        auto Elapsed=NowUs()-Start;
        assert(Query.Results.Num()==150000&&Query.MatchingBelow[1]==2999&&Query.LivingBelow[1]==1);
        std::printf("%d,0,150000,150000,%zu,%.4f\n",Trial,sizeof(FLifeRow),Elapsed);
        if(!Trial)continue;
        Data.State.Filter.Status=2;
        Data.State.Filter.Min[1]=50+(4*Trial-2)%17;
        Data.State.Filter.Max[2]=85;
        Start=NowUs();
        Query.Rebuild(Data);
        Elapsed=NowUs()-Start;
        int Count=0;
        for(int Id=149950;Id>=1;--Id){
            if((Id*17+41)%101<Data.State.Filter.Min[1]||(Id*17+82)%101>85)continue;
            assert(Count<Query.Results.Num()&&Query.Results[Count++]==Id);
        }
        assert(Count==Query.Results.Num());
        std::printf("%d,1,150000,%d,%zu,%.4f\n",Trial,Count,sizeof(FLifeRow),Elapsed);
    }
}

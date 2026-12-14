#include "../../Source/Lumenlife/DistrictRoutes.h"
#include <cassert>
#include <cstdio>
#include <fstream>

namespace
{
using namespace LumeDistrict;
using LumePlaces::FBook;
using LumePlaces::EKind;

// The interval file contains exact membership and guest dates, no XY trails.
// For this test only, represent inside by the pin and outside by (-500,-500).
// Synthetic birth keys use the recorded entry tick.
void Historical(const char* File)
{
    std::ifstream Input(File);
    FBook B(71014,2,51,18500,23203);
    FArchive A;
    A.Seed=B.Seed;A.Epoch=B.Epoch;
    struct FExpected {int Id,From,To,Depart,Arrive,Back,Before,After;};
    std::vector<FExpected> Expected;
    char Tag;
    while(Input>>Tag){
        if(Tag=='C'){
            auto& S=A.Centres.emplace_back();
            Input>>S.Site>>S.Enrol>>S.Pin.X>>S.Pin.Y;
        }else if(Tag=='P'){
            int Site,Id,Gen,Entry,Death,First,Last;
            Input>>Site>>Id>>Gen>>Entry>>Death>>First>>Last;
            auto& Track=B.Tracks[Id];
            Track.First=std::max(Entry,B.From);Track.Birth=Entry;Track.Generation=Gen;
            const int End=Death?std::min(B.Through,Death-1):B.Through;
            Track.Points.resize(End-Track.First+1,{-500,-500});
            assert(First>=Track.First&&Last<=End&&A.Centres.at(Site-3).Site==Site);
            for(int T=First;T<=Last;++T){
                auto& P=Track.Points.at(T-Track.First);
                assert(P.X==-500);
                P=A.Centres[Site-3].Pin;
            }
        }else if(Tag=='U'){
            auto& U=A.Guests.emplace_back();
            Input>>U.Site>>U.Id>>U.Birth>>U.Tick>>U.Piece>>U.Maker>>U.Start;
        }else{
            assert(Tag=='T');
            auto& R=Expected.emplace_back();
            Input>>R.Id>>R.From>>R.To>>R.Depart>>R.Arrive>>R.Back>>R.Before>>R.After;
        }
        assert(Input);
    }
    assert(A.Centres.size()==2&&A.Guests.size()==28&&Expected.size()==8);
    B.Start=B.From;B.SeenThrough=B.Through;
    assert(B.Finish());
    FMap M;
    assert(M.Build(B,&A)&&M.Archived&&M.Ready&&M.Complete);
    assert(M.SiteCount==2&&M.Sites[0].Shade==20&&M.Sites[1].Shade==8);
    assert(M.TotalTrips==8&&M.TripCount==8);
    for(int I=0;I<M.TripCount;++I){
        const FTrip& J=M.Trips[I];
        const FExpected& R=Expected[I];
        assert(J.Id==R.Id&&M.Sites[J.From].Site==R.From&&M.Sites[J.To].Site==R.To);
        assert(J.Depart==R.Depart&&J.Arrive==R.Arrive&&J.Returned==bool(R.Back));
        assert(J.FromUse==R.Before&&J.ToUse==R.After&&!J.HoldKnown);
        assert(J.First<J.Depart&&J.Depart<=J.Arrive&&J.Last>=J.Arrive);
        assert((!R.Before||R.Before>=J.First)&&(!R.After||R.After<=J.Last));
        FPoint P;
        for(int Tick=J.First;Tick<=J.Last;++Tick){
            assert(M.Sample(B,I,Tick,P));
            assert(P.Squared(B.Tracks.at(J.Id).At(Tick))==0);
        }
        assert(!M.Sample(B,I,J.First-1,P)&&!M.Sample(B,I,J.Last+1,P));
        std::printf("#%d %d -> %d  %d..%d  guest %d/%d  clip %d..%d\n",J.Id,R.From,R.To,
            J.Depart,J.Arrive,J.FromUse,J.ToUse,J.First,J.Last);
    }
    assert(M.Trips[6].Id==312&&M.Trips[6].FromPiece==182&&M.Trips[6].ToPiece==176);
    assert(M.Trips[7].Id==324&&M.Trips[7].FromPiece==166&&M.Trips[7].ToPiece==50);
    FPoint P;
    ++B.Tracks.at(312).Birth;
    assert(!M.Sample(B,6,22198,P)&&!M.Build(B,&A)&&!M.Ready&&!M.TripCount);
    --B.Tracks.at(312).Birth;
    A.Guests.push_back(A.Guests.front());
    assert(M.Build(B,&A)&&M.Sites[0].Shade==20);
    ++A.Guests.back().Piece;
    assert(!M.Build(B,&A));
    A.Guests.pop_back();
    ++A.Epoch;
    assert(!M.Build(B,&A));
}

void Live()
{
    // Construct a real Places book from ordered pictures without creating a sea.
    FBook B(17,1,1,0,30);
    auto P=std::make_unique<LLPicture>();
    P->wild=1;P->epoch=1;P->seed=17;P->count=1;
    auto& Actor=P->actors[0];
    Actor.id=7;Actor.gen=2;Actor.birthTick=-9;
    for(int T=0;T<=30;++T){
        P->tick=T;
        Actor.x=T<=3||T>=20?0.f:T<=5?499.f:T<=9?0.f:T<=12?96.f:T==13?120.f:499.f;
        if(T==2||T==8)Actor.gathered+=10;
        Actor.walking=T>=4;
        assert(B.Observe(*P));
    }
    assert(B.Finish());
    FMap M;
    auto& Track=B.Tracks.at(7);
    Track.Holds={{10,14,9,1,10},{19,19,9,1,17},{20,21,9,1,20}};
    assert(M.Build(B)&&M.Ready&&!M.Archived&&M.SiteCount==2);
    assert(M.Sites[0].Enrol==2&&M.Sites[0].Food==2&&M.Sites[1].Crossings==1);
    assert(M.TripCount==3&&M.Trips[0].From==1&&M.Trips[0].Arrive==6);
    assert(M.Trips[1].Depart==13&&M.Trips[1].Arrive==14&&M.Trips[1].Carry==9);
    assert(M.Trips[2].HoldKnown&&!M.Trips[2].Carry&&M.Carries==1&&M.Returns==2);
    assert(M.Trips[0].Birth==-9&&M.Trips[0].Generation==2&&M.Sites[0].Occupants==1);
    assert(M.Sites[1].Occupants==0&&M.Sites[1].LastOccupied==19);
    assert(M.Exits[0].Reason==EExit::BeforeEnrol);
    // The same unheld geometry can disappear and be replaced. Each episode
    // contributes once to its own disk, even with several uses.
    LumePlaces::FSite Group;
    Group.Pin={0,0};Group.Kind=EKind::Shelter;Group.Last=17;
    Group.Pieces.push_back({27,1,1,{},{0,0}});
    Group.Uses={{10,7,27,3},{11,7,27,3}};
    B.Sites.push_back(Group);
    Group.Last=B.Through;Group.Uses={{24,7,27,4}};
    B.Sites.push_back(Group);
    assert(M.Build(B)&&M.Sites[0].LastLost==18&&M.Sites[0].Groups==1&&M.Sites[0].Shade==3);
    assert(M.Trips[1].FromUse==11&&M.Trips[2].ToUse==24);
    FArchive A{17,1,{{3,2,{0,0}},{4,4,{499,0}}},{{3,7,-9,24,27,4,22}}};
    assert(M.Build(B,&A)&&M.Sites[0].Groups==1&&M.Sites[0].LastLost==18);
    assert(M.Sites[0].Shade==1&&M.Trips[1].FromUse==0&&M.Trips[2].ToUse==24);
    Track.HoldsKnown=false;
    assert(M.Build(B)&&!M.Trips[1].HoldKnown&&!M.Carries);
    B.Ready=false;
    assert(!M.Build(B)&&!M.Ready&&!M.SiteCount);
}

void Limits()
{
    FArchive A{17,1,{{2,1,{300,0}},{1,1,{0,0}},{3,1,{0,192}},{4,2000,{1000,0}}},{}};
    FBook B(17,1,1,0,100);
    B.Start=0;B.SeenThrough=100;
    auto& T=B.Tracks[7];
    T.First=1;T.Birth=1;T.Generation=1;
    for(int Tick=1;Tick<=100;++Tick)T.Points.push_back({Tick%2?0.f:300.f,0});
    // Lower ID is processed first, latest arrival still wins the last row.
    auto& Later=B.Tracks[2];
    Later.First=98;Later.Points={{300,0},{150,0},{0,0}};
    for(int Id=11;Id<=31;++Id){
        auto& Exit=B.Tracks[Id];
        Exit.First=Id;Exit.Points={{0,0},{150,0}};
    }
    assert(B.Finish());
    FMap M;
    assert(M.Build(B,&A)&&M.Complete&&M.SiteCount==2&&M.Overlaps==1);
    assert(M.Sites[0].Site==1&&M.Sites[1].Site==2);
    assert(M.TotalTrips==99&&M.TripCount==32&&M.TotalExits==21&&M.ExitCount==16);
    for(int I=1;I<M.TripCount;++I)assert(M.Trips[I-1].Arrive<=M.Trips[I].Arrive);
    assert(M.Trips[30].Id==2&&M.Trips[31].Id==7&&M.Trips[30].Arrive==100);
    assert(M.Exits[0].Id==16&&M.Exits[15].Id==31&&M.Exits[15].Reason==EExit::Died);
    for(int I=0;I<8;++I)A.Centres.push_back({I+10,2,{float(700+300*I),0}});
    assert(M.Build(B,&A)&&M.Ready&&!M.Complete&&M.SiteCount==8&&M.ClippedSites==2);
    assert(M.TotalTrips==99&&M.TripCount==32);
    assert(M.Sites[2].EmptyTicks==0&&M.Sites[2].LastOccupied==-1);
}

void VacancyAndRewind()
{
    FArchive A{17,1,{{1,0,{0,0}},{2,1500,{240,0}}},{{1,4,0,990,4,3,987}}};
    for(int Last:{970,971,989,990}){
        FBook B(17,1,1,0,Last);
        B.Start=0;B.SeenThrough=Last;
        auto& T=B.Tracks[4];
        T.Points.assign(Last+1,{150,0});
        T.Points[10]={0,0};
        if(Last==990)T.Points[990]={0,0};
        assert(B.Finish());
        FMap M;
        assert(M.Build(B,&A)&&M.SiteCount==1&&!M.TripCount&&M.ExitCount==1);
        const auto& S=M.Sites[0];
        assert(S.EmptyFirst==11&&S.Vacancies==int(Last>970)&&S.EmptyTicks==std::min(Last,989)-10);
        assert(S.Shade==int(Last==990)&&S.Occupants==int(Last==990));
        assert(M.Exits[0].Reason==(Last==990?EExit::Reentered:EExit::Pending));
    }
}
}

int main(int argc,char** argv)
{
    assert(argc==2);
    Historical(argv[1]);
    Live();
    Limits();
    VacancyAndRewind();
    std::printf("PASS intervals, live pins, guest use, limits, rewind, vacancies and pickups (%zu bytes)\n",
        sizeof(LumeDistrict::FMap));
}

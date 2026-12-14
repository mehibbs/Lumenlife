#pragma once
#include "PlaceRoutes.h"

// Read-only projection of one authenticated Places book, built on pause.
// Times are inclusive completed ticks. No pointers into the book are retained.
namespace LumeDistrict
{
using LumePlaces::FPoint;
constexpr int Radius=96, MaxSites=8, MaxTrips=32, MaxExits=16;

// Optional study input. Site is an external positive key. The caller verifies
// the source run and supplies only clean guest receipts for the recorded disks.
struct FCentre
{
    int Site=0,Enrol=0;
    FPoint Pin;
};
struct FGuest
{
    int Site=0,Id=0,Birth=0,Tick=0,Piece=0,Maker=0,Start=0;
};
struct FArchive
{
    unsigned Seed=0;
    int Epoch=0;
    std::vector<FCentre> Centres;
    std::vector<FGuest> Guests;
};

struct FSite
{
    int Site=0,Enrol=0;
    FPoint Pin;
    int Occupants=0,LastOccupied=-1,EmptyFirst=-1,EmptyTicks=0,Vacancies=0;
    // Longest empty stretch after presence. Vacancies counts stretches >960 ticks.
    // Observations, not services. Crossings are transitions to walking.
    // Groups counts known shelter episodes still standing at the cursor.
    int Shade=0,Food=0,Crossings=0,LastLost=0,Groups=0;
    int Departures=0,Arrivals=0,Returns=0;
};
struct FTrip
{
    int Id=0,Birth=0,Generation=0;
    int From=-1,To=-1; // zero-based indices into FMap::Sites
    int Depart=0,Arrive=0; // first outside, first inside
    int First=0,Last=0; // clip endpoints in the same track
    int FromUse=0,ToUse=0,FromPiece=0,ToPiece=0; // zero if no observed guest use
    int Carry=0,CarryBorn=0; // same piece throughout transit, if known
    bool HoldKnown=false,Returned=false;
};
enum class EExit { Pending, Died, Reentered, BeforeEnrol };
struct FExit
{
    int Id=0,Birth=0,Generation=0,From=-1,Depart=0,Stop=0;
    EExit Reason=EExit::Pending;
};
struct FMap
{
    unsigned Seed=0;
    int Epoch=0,First=0,Through=0;
    bool Ready=false,Complete=false,Archived=false;
    int SiteCount=0,TripCount=0,ExitCount=0,ClippedSites=0,Overlaps=0;
    int TotalTrips=0,TotalExits=0,Returns=0,Carries=0;
    std::array<FSite,MaxSites> Sites{};
    std::array<FTrip,MaxTrips> Trips{}; // oldest to newest arrival
    std::array<FExit,MaxExits> Exits{}; // oldest to newest stop

    bool Build(const LumePlaces::FBook& Book,const FArchive* Archive=nullptr);
    bool Sample(const LumePlaces::FBook& Book,int Trip,int Tick,FPoint& Out) const;
};

namespace Detail
{
inline bool Finite(FPoint P) {return std::isfinite(P.X)&&std::isfinite(P.Y);}

inline int Inside(const FMap& M,FPoint P,int Tick)
{
    for(int I=0;I<M.SiteCount;++I){
        const FSite& S=M.Sites[I];
        if(Tick>=S.Enrol&&S.Pin.Squared(P)<=Radius*Radius)return I;
    }
    return -1;
}

inline bool Select(FMap& M,const LumePlaces::FBook& B,const FArchive* Archive)
{
    std::vector<FCentre> Pins;
    if(Archive){
        if(Archive->Seed!=B.Seed||Archive->Epoch!=B.Epoch||Archive->Centres.size()>65536||
           Archive->Guests.size()>65536)return false;
        for(const auto& C:Archive->Centres)if(C.Enrol<=M.Through)Pins.push_back(C);
    }else{
        // Pages are ranked by later returns. Select by the first observed
        // visit instead, keeping the original insertion order for ties.
        for(int I=0;I<int(B.Sites.size());++I){
            const auto& S=B.Sites[I];
            if(!S.Uses.empty()&&S.Uses.front().Tick<=M.Through)
                Pins.push_back({I+1,S.Uses.front().Tick,S.Pin});
        }
    }
    std::sort(Pins.begin(),Pins.end(),[](const FCentre& A,const FCentre& Other){
        return A.Enrol!=Other.Enrol?A.Enrol<Other.Enrol:A.Site<Other.Site;
    });
    std::map<int,bool> Keys;
    std::vector<FPoint> Centres;
    for(const auto& C:Pins){
        if(!Finite(C.Pin)||C.Site<=0||C.Enrol<0||!Keys.emplace(C.Site,true).second)return false;
        // Both disks are closed. Even tangency could count one body twice.
        if(std::any_of(Centres.begin(),Centres.end(),[&](FPoint P){
            return C.Pin.Squared(P)<=4*Radius*Radius;
        })){++M.Overlaps;continue;}
        Centres.push_back(C.Pin);
        if(M.SiteCount==MaxSites){++M.ClippedSites;continue;}
        auto& S=M.Sites[M.SiteCount++];
        S.Site=C.Site;S.Pin=C.Pin;S.Enrol=C.Enrol;
    }
    return true;
}

using FReceipts=std::map<int,std::vector<FGuest>>;

inline bool Collect(FMap& M,const LumePlaces::FBook& B,const FArchive* Archive,FReceipts& ById)
{
    using LumePlaces::EKind;
    for(const auto& S:B.Sites){
        if(S.Uses.empty()||S.Uses.front().Tick>M.Through)continue;
        // A shelter's pin belongs to one disk. A changed episode stops
        // standing on Last+1. It can still have a successor at that pin.
        if(S.Kind==EKind::Shelter){
            const int Index=Inside(M,S.Pin,std::min(S.Last,M.Through));
            if(Index>=0){
                FSite& Site=M.Sites[Index];
                if(S.Last>=M.Through)++Site.Groups;
                else Site.LastLost=std::max(Site.LastLost,S.Last+1);
            }
            if(Archive)continue; // only supplied guest receipts in study mode
        }
        for(const auto& U:S.Uses){
            if(U.Tick<M.First||U.Tick>M.Through)continue;
            const auto It=B.Tracks.find(U.Id);
            if(It==B.Tracks.end()||U.Tick<It->second.First||U.Tick>It->second.Last())return false;
            const auto& Track=It->second;
            const int Index=Inside(M,Track.At(U.Tick),U.Tick);
            if(Index<0)continue;
            FSite& Site=M.Sites[Index];
            if(S.Kind==EKind::Food)++Site.Food;
            else if(S.Kind==EKind::Crossing)++Site.Crossings;
            else{
                const auto Piece=std::find_if(S.Pieces.begin(),S.Pieces.end(),
                    [&](const LumePlaces::FPiece& P){return P.Number==U.Piece;});
                if(Piece==S.Pieces.end()||U.Maker<B.FirstId||U.Maker==U.Id)return false;
                if(Inside(M,Piece->Centre,U.Tick)==Index)
                    ById[U.Id].push_back({Site.Site,U.Id,Track.Birth,U.Tick,U.Piece,U.Maker});
            }
        }
    }
    if(Archive)for(const auto& U:Archive->Guests){
        if(U.Tick<M.First||U.Tick>M.Through)continue;
        const auto It=B.Tracks.find(U.Id);
        if(It==B.Tracks.end()||U.Birth!=It->second.Birth||U.Tick<It->second.First||
           U.Tick>It->second.Last()||U.Piece<=0||U.Maker==U.Id||U.Start>U.Tick)return false;
        const int Index=Inside(M,It->second.At(U.Tick),U.Tick);
        if(Index<0||M.Sites[Index].Site!=U.Site){
            // An omitted or not-yet-enrolled centre contributes no receipts.
            for(int I=0;I<M.SiteCount;++I)
                if(M.Sites[I].Site==U.Site&&M.Sites[I].Enrol<=U.Tick)return false;
            continue;
        }
        ById[U.Id].push_back(U);
    }
    for(auto& Pair:ById){
        auto& Rows=Pair.second;
        std::sort(Rows.begin(),Rows.end(),[](const FGuest& A,const FGuest& Other){return A.Tick<Other.Tick;});
        const FGuest* Prev=nullptr;
        for(const auto& U:Rows){
            if(Prev&&Prev->Tick==U.Tick){
                if(Prev->Piece!=U.Piece||Prev->Maker!=U.Maker||Prev->Start!=U.Start)return false;
                continue;
            }
            Prev=&U;
            for(int I=0;I<M.SiteCount;++I)if(M.Sites[I].Site==U.Site)++M.Sites[I].Shade;
        }
    }
    return true;
}

// Merge the actor-ordered input into a bounded, chronological tail.
template<typename T,size_t N,typename F>
inline void Keep(std::array<T,N>& Rows,int& Count,int& Total,const T& Row,F Date)
{
    ++Total;
    const auto Earlier=[&](const T& A,const T& B){
        return Date(A)!=Date(B)?Date(A)<Date(B):A.Id<B.Id;
    };
    if(Count==int(N)){
        if(!Earlier(Rows[0],Row))return;
        std::move(Rows.begin()+1,Rows.end(),Rows.begin());
        --Count;
    }
    int I=Count++;
    while(I>0&&Earlier(Row,Rows[I-1])){Rows[I]=Rows[I-1];--I;}
    Rows[I]=Row;
}

struct FStay
{
    int Site,First,Last;
};

// Each span represents one continuous pickup, never joined by slot.
inline void Carry(const LumePlaces::FTrack& Track,FTrip& Trip)
{
    Trip.HoldKnown=Track.HoldsKnown;
    if(!Trip.HoldKnown)return;
    for(const auto& H:Track.Holds){
        if(H.First>Trip.Depart-1||H.Last<Trip.Arrive)continue;
        if(H.Piece<=0||H.Grab<H.Born||H.Grab>H.First||H.Grab<Track.Birth||
           H.First<Track.First||H.Last>Track.Last()){Trip.HoldKnown=false;return;}
        Trip.Carry=H.Piece;Trip.CarryBorn=H.Born;
        return;
    }
}
inline void Follow(FMap& M,int Id,const LumePlaces::FTrack& Track,const std::vector<FStay>& Stays,
                   const std::vector<FGuest>& Uses)
{
    int PriorFrom=-1,PriorTo=-1;
    for(size_t I=0;I<Stays.size();++I){
        const FStay& A=Stays[I];
        const int Depart=A.Last+1;
        if(Depart>Track.Last())break; // no witnessed living exit
        const FStay* B=I+1<Stays.size()?&Stays[I+1]:nullptr;
        if(!B||B->Site==A.Site||A.Last<=M.Sites[B->Site].Enrol){
            const EExit Reason=!B?(Track.Last()<M.Through?EExit::Died:EExit::Pending):
                (B->Site==A.Site?EExit::Reentered:EExit::BeforeEnrol);
            const int Stop=B?B->First:std::min(Track.Last()+1,M.Through);
            const FExit Exit{Id,Track.Birth,Track.Generation,A.Site,Depart,Stop,Reason};
            Keep(M.Exits,M.ExitCount,M.TotalExits,Exit,[](const FExit& E){return E.Stop;});
            continue;
        }
        FTrip Trip;
        Trip.Id=Id;Trip.Birth=Track.Birth;Trip.Generation=Track.Generation;
        Trip.From=A.Site;Trip.To=B->Site;Trip.Depart=Depart;Trip.Arrive=B->First;
        auto& Origin=M.Sites[A.Site];
        auto& Destination=M.Sites[B->Site];
        ++Origin.Departures;++Destination.Arrivals;
        Trip.Returned=PriorFrom==B->Site&&PriorTo==A.Site;
        if(Trip.Returned){++Destination.Returns;++M.Returns;}
        PriorFrom=A.Site;PriorTo=B->Site;
        // Remember the last local guest credit before leaving and the first
        // on arrival. A repeat credit on one stay does not create a new trip.
        const auto FromTick=[](const FGuest& U,int Tick){return U.Tick<Tick;};
        const auto After=std::lower_bound(Uses.begin(),Uses.end(),Depart,FromTick);
        int Begin=A.Last;
        if(After!=Uses.begin()){
            const auto& U=*(After-1);
            if(U.Site==Origin.Site&&U.Tick>=A.First&&U.Tick>Destination.Enrol){
                Trip.FromUse=U.Tick;Trip.FromPiece=U.Piece;
                Begin=U.Start>0?U.Start:U.Tick;
            }
        }
        const auto Next=std::lower_bound(After,Uses.end(),B->First,FromTick);
        if(Next!=Uses.end()&&Next->Site==Destination.Site&&Next->Tick<=B->Last){
            Trip.ToUse=Next->Tick;Trip.ToPiece=Next->Piece;
        }
        Trip.First=std::max(A.First,Begin-16);
        const int End=std::max(Trip.Arrive,Trip.ToUse);
        Trip.Last=End+std::min(16,B->Last-End);
        Carry(Track,Trip);
        if(Trip.Carry)++M.Carries;
        Keep(M.Trips,M.TripCount,M.TotalTrips,Trip,[](const FTrip& J){return J.Arrive;});
    }
}

inline bool Read(FMap& M,const LumePlaces::FBook& B,const FArchive* Archive)
{
    if(!B.Ready||B.SeenThrough!=B.Through||B.From<0||B.Start<B.From||B.Through<B.Start||
       B.Through-B.From>LumePlaces::Window||B.Through>=2147483647||
       B.FirstId<1||B.Epoch<1||B.Sites.size()>65536)return false;
    M.First=B.Start;M.Through=B.Through;M.Seed=B.Seed;M.Epoch=B.Epoch;M.Archived=Archive!=nullptr;
    if(!Select(M,B,Archive))return false;
    FReceipts Receipts;
    if(!Collect(M,B,Archive,Receipts))return false;
    std::array<std::vector<int>,MaxSites> Presence;
    for(int I=0;I<M.SiteCount;++I)Presence[I].resize(M.Through-M.First+1);
    std::vector<FStay> Stays;
    const std::vector<FGuest> None;
    for(const auto& Pair:B.Tracks){
        const auto& T=Pair.second;
        if(Pair.first<B.FirstId||T.First<M.First||T.First>M.Through||T.Birth>T.First||
           T.Points.empty()||T.Points.size()>size_t(M.Through-T.First+1))return false;
        Stays.clear();
        for(int Tick=T.First;Tick<=T.Last();++Tick){
            const FPoint P=T.At(Tick);
            if(!Finite(P))return false;
            const int Index=Inside(M,P,Tick);
            if(Index<0)continue;
            ++Presence[Index][Tick-M.First];
            if(Tick<=M.Sites[Index].Enrol)continue;
            if(Stays.empty()||Stays.back().Site!=Index||Stays.back().Last!=Tick-1)
                Stays.push_back({Index,Tick,Tick});
            else Stays.back().Last=Tick;
        }
        const auto It=Receipts.find(Pair.first);
        Follow(M,Pair.first,T,Stays,It==Receipts.end()?None:It->second);
    }
    for(int I=0;I<M.SiteCount;++I){
        auto& S=M.Sites[I];
        S.Occupants=Presence[I].back();
        for(int Tick=std::max(S.Enrol,M.First);Tick<=M.Through;++Tick){
            if(Presence[I][Tick-M.First]){S.LastOccupied=Tick;continue;}
            if(S.LastOccupied<0)continue; // no inferred vacancy at the left edge
            const int Length=Tick-S.LastOccupied;
            if(Length==961)++S.Vacancies;
            if(Length>S.EmptyTicks){S.EmptyTicks=Length;S.EmptyFirst=S.LastOccupied+1;}
        }
    }
    M.Complete=M.ClippedSites==0;
    M.Ready=true;
    return true;
}
}

inline bool FMap::Build(const LumePlaces::FBook& Book,const FArchive* Archive)
{
    FMap Next;
    if(!Detail::Read(Next,Book,Archive)){*this=FMap{};return false;}
    *this=Next;
    return true;
}

inline bool FMap::Sample(const LumePlaces::FBook& Book,int Trip,int Tick,FPoint& Out) const
{
    if(!Ready||!Book.Ready||Trip<0||Trip>=TripCount||Book.Seed!=Seed||Book.Epoch!=Epoch||
       Book.Start!=First||Book.Through!=Through||Book.SeenThrough!=Through)return false;
    const auto& J=Trips[Trip];
    if(Tick<J.First||Tick>J.Last)return false;
    const auto It=Book.Tracks.find(J.Id);
    if(It==Book.Tracks.end())return false;
    const auto& T=It->second;
    if(T.Birth!=J.Birth||T.Generation!=J.Generation||Tick<T.First||Tick>T.Last())return false;
    Out=T.At(Tick);
    return true;
}
}

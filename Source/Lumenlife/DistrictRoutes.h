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
}

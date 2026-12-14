#pragma once

#include "Observation.h"
#include "PlaceRoutes.h"

namespace LumeObservation
{
inline bool SelectVisit(const FRecord& Record,const LumePlaces::FBook& Book,LumePlaces::FSelection& Selection)
{
    const auto& Link = Record.Placement;
    if (!Book.Ready || Book.Seed != Record.Seed || Book.Epoch != Record.Era || Book.Through != Record.Tick
        || !Link.Visit || !Link.Visitor || Link.Visit <= Link.Placed || Link.Visit > Record.Tick) return false;
    constexpr int32 Shelter = int32(LumePlaces::EKind::Shelter);
    const auto& Sites = Book.Pages[Shelter];
    for (int32 Row=0; Row<int32(Sites.size()); ++Row)
    {
        const auto& Site = Book.Sites[Sites[Row]];
        const bool Same = std::any_of(Site.Pieces.begin(),Site.Pieces.end(),[&](const auto& Piece){
            return Piece.Number == Link.Frond.Piece && Piece.Born == Link.Frond.Born && Piece.Revision == Link.Revision;
        });
        if (!Same) continue;
        for (int32 Index=0; Index<int32(Site.Uses.size()); ++Index)
        {
            const auto& Use = Site.Uses[Index];
            if (Use.Tick == Link.Visit && Use.Id == Link.Visitor && Use.Piece == Link.Frond.Piece && Use.Maker == Link.Maker)
            {
                Selection.Select(Book,Shelter,Row,Index);
                return true;
            }
        }
    }
    return false;
}
}

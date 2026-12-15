#pragma once

#include "Observation.h"
#include "InputCoreTypes.h"

namespace LumeObservation
{
// The source panel must offer the same date that its link will open.
inline int32 SourceTick(const FRecord& Record)
{
    if (Record.Beat.Kind) return Record.Beat.Tick;
    const FPlacement& Piece = Record.Placement;
    if (Piece.Holder) return Piece.HeldSince;
    if (Piece.Visitor) return Piece.Visit;
    return Piece.Placed;
}

inline FSubject EvidenceSubject(const FLumeClock& Clock, const FRecord& Record, FKey Action)
{
    const FPlacement& Piece = Record.Placement;
    if (Action == EKeys::F) return Piece.Frond;
    if (Action == EKeys::U) return Animal(Clock, Piece.Holder);
    if (Action == EKeys::M) return Animal(Clock, Piece.Maker);
    return Animal(Clock, Record.Subject.Piece ? Piece.Visitor : Record.OtherLife());
}
}

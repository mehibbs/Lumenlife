#pragma once

#include "FieldGuide.h"

namespace LumeGuide
{
// A viewport delivery must belong to this request, even if a same-seed
// replacement happens to reproduce exactly the same frame.
struct FCapture
{
    FTicket Ticket;
    FView Pinned;
    FLens Lens;
    std::uint64_t Frame = 0;
    int Width = 0;
    int Height = 0;
    bool Presented = false;

    bool Pending() const { return Ticket.Request != FId{}; }

    bool Matches(const FView& View, const FLens& Camera, std::uint64_t RenderFrame, int W, int H) const
    {
        return Pending() && Frame == RenderFrame && W == Width && H == Height
            && Ticket.Run == View.Run && Pinned.Run == View.Run && Pinned.World.Lineage == View.World.Lineage
            && Pinned.World.Seed == View.World.Seed && Pinned.World.Rules == View.World.Rules
            && Pinned.World.Schema == View.World.Schema && Pinned.World.Era == View.World.Era
            && Pinned.World.Origin == View.World.Origin && Pinned.Present == View.Present
            && Pinned.Tick == View.Tick && Pinned.Cursor == View.Cursor && Pinned.Method == View.Method
            && Pinned.Cutoff == View.Cutoff && Pinned.Checkpoint == View.Checkpoint
            && Lens.Position == Camera.Position && Lens.Rotation == Camera.Rotation
            && Lens.Fov == Camera.Fov && Lens.FocalDistance == Camera.FocalDistance
            && Lens.Aperture == Camera.Aperture && Lens.ExposureBias == Camera.ExposureBias
            && Lens.Gain == Camera.Gain;
    }
};
}

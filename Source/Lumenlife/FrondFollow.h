#pragma once

#include "LumeFrame.h"
#include "WatchView.h"
#include <vector>

namespace LumeFrond
{
inline const FLumeFrond* Find(const FLumeFrame& Frame, LumeWatch::FRun Run, LumeWatch::FMaterial Key)
{
    if (Run != Key.Run || Key.Id < 1 || Key.Id > Frame.Fronds.Num() || Key.Born > Frame.Tick)
        return nullptr;
    const auto& Piece = Frame.Fronds[Key.Id - 1];
    return Piece.Id == Key.Id && Piece.Born == Key.Born ? &Piece : nullptr;
}

inline LumeWatch::FFrond Sample(const FLumeFrame& Frame, LumeWatch::FRun Run, LumeWatch::FMaterial Key)
{
    const auto* Piece = Find(Frame, Run, Key);
    if (!Piece)
        return {};
    const auto& Centre = Piece->Position;
    return {Key, {Centre.X, Centre.Y, Centre.Z}, Piece->Half};
}

inline bool Loose(const FLumeFrond& Piece)
{
    return !Piece.Owner && !Piece.Links[0] && !Piece.Links[1] && !Piece.Links[2];
}

// Sample the renderer's spine, including the actual arch, sag and growth.
// A gap behind the camera must not become a segment across the viewport.
struct FPixel
{
    double X = 0., Y = 0.;
    bool Visible = false;
};

struct FRibHit
{
    double Pixels = 1.e30;
    float Along = 0.f;
};

template<class ProjectPoint>
FRibHit NearestRib(double X, double Y, ProjectPoint Project)
{
    constexpr int Segments = 16;
    FRibHit Best;
    FPixel A = Project(0.f);
    for (int I = 1; I <= Segments; ++I)
    {
        const FPixel B = Project(float(I) / Segments);
        if (A.Visible && B.Visible)
        {
            const double DX = B.X - A.X;
            const double DY = B.Y - A.Y;
            const double LengthSquared = DX * DX + DY * DY;
            const double Along = LengthSquared > 0.
                ? std::clamp(((X - A.X) * DX + (Y - A.Y) * DY) / LengthSquared, 0., 1.) : 0.;
            const double Distance = std::hypot(X - A.X - Along * DX, Y - A.Y - Along * DY);
            if (Distance < Best.Pixels)
                Best = {Distance, float((I - 1 + Along) / Segments)};
        }
        A = B;
    }
    return Best;
}

struct FChoice
{
    int Life = 0;
    LumeWatch::FMaterial Material;
    double Distance = 0.;
};

struct FChoices
{
    enum class EFilter { All, Held, Loose, Joined, Count };
    static constexpr int Rows = 5;
    EFilter Filter = EFilter::All;
    std::vector<FChoice> Items;
    int Index = 0;
    bool Overlap = false;

    int Count() const { return int(Items.size()); }
    int Top() const { return Index / Rows * Rows; }
    void Order()
    {
        std::stable_sort(Items.begin(), Items.end(), [](const FChoice& A, const FChoice& B)
        {
            return A.Distance < B.Distance;
        });
    }
    void Move(int Step)
    {
        if (Count())
            Index = (Index + Step % Count() + Count()) % Count();
    }
    void List(const FLumeFrame& Frame, LumeWatch::FRun Run, LumeWatch::FPoint Aim)
    {
        Items.clear();
        Index = 0;
        for (const auto& Piece : Frame.Fronds)
        {
            if ((Filter == EFilter::Held && !Piece.Owner) || (Filter == EFilter::Loose && !Loose(Piece))
                || (Filter == EFilter::Joined && (Piece.Owner || Loose(Piece))))
                continue;
            const bool Held = Frame.Focus > 0 && Frame.Focus == Piece.Owner;
            const double Range = std::hypot(Piece.Position.X - Aim.X, Piece.Position.Y - Aim.Y);
            Items.push_back({0, {Run, Piece.Id, Piece.Born}, Held ? -1. : Range});
        }
        Order();
    }
    void ChangeFilter(int Direction)
    {
        constexpr int CountFilters = int(EFilter::Count);
        Filter = EFilter((int(Filter) + Direction + CountFilters) % CountFilters);
    }
};
}

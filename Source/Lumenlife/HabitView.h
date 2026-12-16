#pragma once

#include "CoreMinimal.h"
#include "LumeNames.h"
#include <cmath>

namespace LumeHabit
{
// A complete retrospective example. No live key, clock, resource or save.
struct FSource
{
    unsigned Seed, Rules;
    int Era, Id, Birth, Entry, Parent, Root, Death, Through;
    unsigned WorldHash, TideHash;
};

struct FApproach
{
    int Tick, Decision, Lessons;
    int LightSlot, LightBirth, Allocation;
    // Sensor bearing in degrees, range in world units, actual heading
    // change in radians before translation. Positive is the animal's right.
    float Bearing, Distance, Vision, HeadingChange, Exploration;
    // Final native command and single-decision tests with the same draws.
    float Command, Birth, Before, WithoutLight, Mirrored;

    constexpr int Score() const
    {
        if (Command == 0.f) return 0;
        return (Command > 0.f) == (Bearing > 0.f) ? 1 : -1;
    }
};

struct FPanel
{
    int Delay, Starts;
    int Before, After, Frozen, Shifted, NoTeaching, Omitted;
    int Right, OmittedRight, NoiseFreeToward;
};

#include "HabitRecord.inl"

inline constexpr int Count = sizeof(Turns) / sizeof(Turns[0]);

struct FTally
{
    int Total = 0;
    int Toward = 0;
};

constexpr FTally BySide(bool Right)
{
    FTally Result;
    for (const auto& Turn : Turns)
    {
        if ((Turn.Bearing > 0.f) != Right) continue;
        ++Result.Total;
        if (Turn.Score() == 1) ++Result.Toward;
    }
    return Result;
}

enum class EPage { Recording, Weights, Cue, Delay };

// The host owns navigation and return. These lines stay separate so it can
// reflow them for larger type. The observed action stays visible on copies.
struct FCard
{
    FString Origin, Summary, Sides, Moment, Light, Action;
    FString Heading, Evidence, Control, Limit;
};

class FView
{
public:
    int Index() const { return Selected; }
    const FApproach& Current() const { return Turns[Selected]; }
    EPage Page() const { return Showing; }

    bool Select(int NewIndex)
    {
        if (NewIndex < 0 || NewIndex >= Count) return false;
        Selected = NewIndex;
        return true;
    }

    void Show(EPage NewPage) { Showing = NewPage; }

    FCard Read() const
    {
        constexpr FTally Left = BySide(false);
        constexpr FTally Right = BySide(true);
        constexpr float Degrees = 57.2957795f;
        const FApproach& Turn = Current();
        FCard Card;
        Card.Origin = FString::Printf(TEXT("Wild recording   /   World %u   /   %s #%d"),
            Source.Seed, *LumeName(Source.Id, Source.Seed), Source.Id);
        Card.Summary = FString::Printf(TEXT("Turned towards the light on %d of %d approaches"),
            Left.Toward + Right.Toward, Count);
        Card.Sides = FString::Printf(TEXT("Light on left   %d of %d      On right   %d of %d      Ticks %d to %d"),
            Left.Toward, Left.Total, Right.Toward, Right.Total, Turns[0].Tick, Turns[Count - 1].Tick);
        Card.Moment = FString::Printf(TEXT("Approach %d of %d   /   Tick %d   /   Decision %d"),
            Selected + 1, Count, Turn.Tick, Turn.Decision);
        Card.Light = FString::Printf(TEXT("Light #%d   /   %.1f° to the %s at %.1f%% of sight range"),
            Turn.LightSlot, std::abs(Turn.Bearing), Side(Turn.Bearing), 100.f * Turn.Distance / Turn.Vision);
        Card.Action = Turn.Score() == 0 ? FString(TEXT("No turn")) :
            FString::Printf(TEXT("Turned %.3f° %s, %s the light"), std::abs(Turn.HeadingChange) * Degrees,
                Side(Turn.Command), Turn.Score() > 0 ? TEXT("towards") : TEXT("away from"));
        switch (Showing)
        {
        case EPage::Recording:
            Card.Heading = TEXT("Five turns away, then two towards the light. Did Nico learn?");
            Card.Evidence = TEXT("We counted the first clear chance with a new light or after six seconds without its signal.");
            Card.Control = TEXT("Nico turned away from light #82 at tick 1222 and towards it at tick 1870.");
            Card.Limit = TEXT("On copies, removing the signal reversed the turn at 1222. Each of the last two kept its direction.");
            break;
        case EPage::Weights:
            Card.Heading = TEXT("Test on copies   /   Same scene, memory and random draw");
            Card.Evidence = FString::Printf(TEXT("Steering with birth weights   %s      Before tick %d   %s"),
                *Steering(Turn.Birth), Turns[0].Tick, *Steering(Turn.Before));
            Card.Control = FString::Printf(TEXT("With weights at tick %d   %s      Matches the recorded turn"),
                Turn.Tick, *Steering(Turn.Command));
            Card.Limit = Turn.Birth * Turn.Command < 0.f ?
                TEXT("The birth weights gave the opposite turn in this scene.") :
                TEXT("Even the birth weights gave a turn in this direction.");
            break;
        case EPage::Cue:
            Card.Heading = TEXT("Test on copies   /   Same weights, memory and random draw");
            Card.Evidence = FString::Printf(TEXT("Steering as recorded   %s      Light signal removed   %s"),
                *Steering(Turn.Command), *Steering(Turn.WithoutLight));
            Card.Control = FString::Printf(TEXT("Light signal moved to the %s   %s"),
                Side(-Turn.Bearing), *Steering(Turn.Mirrored));
            Card.Limit = Turn.WithoutLight * Turn.Command < 0.f ?
                TEXT("Removing this signal reversed this turn. The reason for the response is uncertain.") :
                TEXT("Removing this signal changed the size of the turn but kept its direction.");
            break;
        case EPage::Delay:
            Card.Heading = FString::Printf(TEXT("Test on copies   /   After %d decisions without a light"), Delayed.Delay);
            Card.Evidence = FString::Printf(TEXT("Turns towards the light in %d tests   /   Before the first four approaches   %d   /   After   %d"),
                Delayed.Starts, Delayed.Before, Delayed.After);
            Card.Control = TEXT("With one fixed random draw, every turn went left even without the signal.");
            Card.Limit = TEXT("A learned response to the light remains uncertain.");
            break;
        }
        return Card;
    }

private:
    static const TCHAR* Side(float Value) { return Value < 0.f ? TEXT("left") : TEXT("right"); }
    static FString Steering(float Value)
    {
        if (Value == 0.f) return TEXT("none");
        return FString::Printf(TEXT("%.4f %s"), std::abs(Value), Side(Value));
    }

    int Selected = 0;
    EPage Showing = EPage::Recording;
};
}

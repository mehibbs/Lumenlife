// Headless read of exactly the card the host can use. No game or tape.
#include <cassert>
#include <cmath>
#include <cstdio>
#include <cwchar>
#include <string>
#include <algorithm>
#include <vector>
#include <memory>

using TCHAR = wchar_t;
using int32 = int;
using uint32 = unsigned;
#define TEXT(Value) L##Value
#define UE_ARRAY_COUNT(Array) (sizeof(Array) / sizeof(Array[0]))

struct FString
{
    std::wstring Text;
    FString() = default;
    FString(const TCHAR* Value) : Text(Value) {}
    const TCHAR* operator*() const { return Text.c_str(); }
    bool IsEmpty() const { return Text.empty(); }
    void Reset() { Text.clear(); }
    friend FString operator+(const FString& A, const FString& B) { return (A.Text + B.Text).c_str(); }

    template<class... T>
    static FString Printf(const TCHAR* Format, T... Values)
    {
        TCHAR Line[256];
        int Result = swprintf_s(Line, Format, Values...);
        assert(Result > 0);
        return Line;
    }
};

struct FMath
{
    static float Abs(float Value) { return std::abs(Value); }
    static float Sin(float Value) { return std::sin(Value); }
    static float Cos(float Value) { return std::cos(Value); }
    static float Max(float A, float B) { return std::max(A, B); }
    static float Min(float A, float B) { return std::min(A, B); }
    static int Min(int A, int B) { return std::min(A, B); }
};

enum class EKeys
{
    F1, F2, F3, F4, F5, F6, F7, Escape, BackSpace, Home, Left, Right,
    MouseScrollUp, MouseScrollDown, R, W, C, D, Tab, AnyKey, S, N, Eight,
    Invalid, A, Zero, F8, Enter, B, P, E, J, T, Up, Down, V, G, H, U, K, F,
    One, Two, Three, Four, Five
};
struct FKey
{
    EKeys Code;
    FKey(EKeys In = EKeys::Invalid) : Code(In) {}
    bool IsValid() const { return Code != EKeys::Invalid; }
    bool operator==(const FKey&) const = default;
    FKey GetFName() const { return *this; }
    FString ToString(const TCHAR* = nullptr) const { return TEXT("Key"); }
};
#include "HabitControls.h"

namespace HabitPanelTest
{
using namespace LumeHabit;
static_assert(Count == 7 && sizeof(Turns) < 1024);
static_assert(Source.Seed == 71001 && Source.Rules == 3 && Source.Era == 1);
static_assert(Source.Id == 8 && Source.Birth == -142 && Source.Entry == 0 && !Source.Parent && Source.Root == 8);
static_assert(Source.Through == 9600 && Source.WorldHash == 3797127772u && Source.TideHash == 3926396246u);
static_assert(BySide(false).Toward == 1 && BySide(false).Total == 4);
static_assert(BySide(true).Toward == 1 && BySide(true).Total == 3);
static_assert(Delayed.Delay == 16 && Delayed.Starts == 32 && Delayed.Before == Delayed.After);
static_assert(Delayed.After == 16 && Delayed.Frozen == 16 && Delayed.Shifted == 16);
static_assert(Delayed.NoTeaching == 16 && Delayed.Omitted == 16 && Delayed.NoiseFreeToward == 16);
static_assert(Delayed.Right == 0 && Delayed.OmittedRight == 0);

static bool Has(const FString& Line, const TCHAR* Needle)
{
    return Line.Text.find(Needle) != std::wstring::npos;
}

#include "Panel.inl"
}
#include "Worlds.inl"

int main()
{
    using namespace LumeHabit;
    using HabitPanelTest::Has;
    HabitPanelTest::CheckPanel();
    CheckWorlds();
    FILE* Cards = nullptr;
    assert(!fopen_s(&Cards, "Cards.txt", "wt, ccs=UTF-8"));
    FView View;
    assert(View.Page() == EPage::Recording && View.Index() == 0);
    assert(!View.Select(-1) && !View.Select(Count) && View.Index() == 0);
    int Changes = 0;
    int Last = 0;
    const FApproach* Earlier = nullptr;
    for (int Index = 0; Index < Count; ++Index)
    {
        assert(View.Select(Index));
        const auto& Turn = View.Current();
        assert(Turn.Tick > Last && Turn.Tick < Source.Death);
        Last = Turn.Tick;
        assert(Turn.LightBirth <= Turn.Tick && Turn.LightSlot > 0 && Turn.Allocation > 0);
        if (Turn.Tick == 1222) Earlier = &Turn;
        if (Turn.Tick == 1870)
        {
            assert(Earlier && Earlier->LightSlot == 82 && Turn.LightSlot == Earlier->LightSlot);
            assert(Turn.LightBirth == Earlier->LightBirth && Turn.Allocation == Earlier->Allocation);
            assert(Turn.Score() == 1 && Earlier->Score() == -1);
        }
        assert(std::abs(Turn.Bearing) >= 25.f && std::abs(Turn.Bearing) <= 75.f);
        assert(Turn.Distance >= .25f * Turn.Vision && Turn.Distance <= .75f * Turn.Vision);
        assert(std::abs(Turn.HeadingChange - .085f * Turn.Command) < 1.e-6f);
        assert(Turn.Score() == (Index < Count - 2 ? -1 : 1));
        if (Index >= Count - 2) assert(Turn.Command * Turn.WithoutLight > 0 && Turn.Command * Turn.Birth > 0);
        assert(Turn.Command != Turn.Mirrored && Turn.Command != Turn.WithoutLight);
        if (Turn.Command * Turn.Birth < 0) ++Changes;
        for (EPage Page : {EPage::Recording, EPage::Weights, EPage::Cue, EPage::Delay})
        {
            View.Show(Page);
            const auto Card = View.Read();
            assert(View.Index() == Index && View.Page() == Page);
            assert(Has(Card.Origin, TEXT("Wild recording")) && Has(Card.Origin, TEXT("Nico #8")));
            assert(Has(Card.Summary, TEXT("2 of 7")) && Has(Card.Sides, TEXT("1060 to 1870")));
            assert(Has(Card.Action, Turn.Score() > 0 ? TEXT("towards") : TEXT("away from")));
            assert(Has(Card.Moment, TEXT("Decision")) && Has(Card.Light, TEXT("sight range")));
            assert(!Card.Evidence.Text.empty() && !Card.Control.Text.empty() && !Card.Limit.Text.empty());
            for (const auto* Line : {&Card.Origin, &Card.Summary, &Card.Sides, &Card.Moment, &Card.Light,
                &Card.Action, &Card.Heading, &Card.Evidence, &Card.Control, &Card.Limit})
            {
                assert(std::fwprintf(Cards, L"%ls\n", **Line) > 0);
            }
            assert(std::fputwc(L'\n', Cards) != WEOF);
            if (Page != EPage::Recording) assert(Has(Card.Heading, TEXT("Test on copies")));
            else assert(Has(Card.Limit, TEXT("reversed the turn at 1222")));
            if (Turn.Tick == 1222)
            {
                assert(Has(Card.Action, TEXT("0.024")) && Has(Card.Action, TEXT("left")));
                if (Page == EPage::Weights) assert(Has(Card.Evidence, TEXT("0.0381 left")));
                if (Page == EPage::Cue) assert(Has(Card.Evidence, TEXT("0.0017 right")) && Has(Card.Limit, TEXT("reversed")));
                if (Page == EPage::Delay) assert(Has(Card.Limit, TEXT("uncertain")));
            }
        }
    }
    assert(Changes == 1 && View.Current().Score() == 1);
    assert(!fclose(Cards));
    auto Flat = View.Current();
    Flat.Command = 0;
    assert(Flat.Score() == 0);
    std::puts("PASS seven approaches, both sides, 28 card states, opposing and flat turns, bounded selection");
}

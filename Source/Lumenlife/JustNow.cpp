#include "JustNow.h"
#include "Landfall.h"
#include "JustNowSession.h"
#include "Framework/Application/SlateApplication.h"
#include "UnrealClient.h"

// Keyboard focus and hit testing share the same ordered set of actions.
FJustNowSession::FActions FJustNowSession::Actions(bool CanSelect) const
{
    FActions Items;
    if (Clip.Replay)
    {
        Items.Add({EKeys::SpaceBar, Clip.Playing ? TEXT("Pause") : TEXT("Play")});
        Items.Add({EKeys::Left, TEXT("Previous tick")});
        Items.Add({EKeys::Right, TEXT("Next tick")});
        Items.Add({EKeys::R, TEXT("Again")});
        if (Clip.Marker.Kind)
            Items.Add({EKeys::J, TEXT("Marked event")});
        Items.Add({EKeys::Escape, TEXT("Back")});
    }
    else
    {
        if (Clip.Last > Clip.First)
            Items.Add({EKeys::J, TEXT("Just now")});
        if (CanSelect)
        {
            Items.Add({EKeys::Left, TEXT("Previous Lume")});
            Items.Add({EKeys::Right, TEXT("Next Lume")});
        }
        if (Clip.HasEarlier)
            Items.Add({EKeys::PageUp, TEXT("Earlier in history")});
        if (Clip.FromPast)
            Items.Add({EKeys::End, TEXT("Go live")});
    }
    Items.Add({EKeys::BackSpace, TEXT("Return to my view")});
    return Items;
}

void ALumeStage::OpenJustNow()
{
    auto Session = MakeShared<FJustNowSession>();
    Session->View = PlayerView.Capture();
    if (!Session->View.HasLens || !Session->Clip.Open(Simulation))
    {
        Note(TEXT("Recent history is unavailable here."));
        return;
    }
    Session->KeyboardFocus = FSlateApplication::Get().GetKeyboardFocusedWidget();
    Session->Paused = bFreeze;
    Session->Hidden = bHiddenUI;
    Session->Speed = Rate;
    Session->Gain = DisplayGain;
    JustNow = Session;
    bFreeze = true;
    bHiddenUI = false;
    bOrbiting = false;
    DisplayGain = 1.f;
    Hits.Reset();
    Sound();
}

bool ALumeStage::LeaveJustNow()
{
    const auto Session = MoveTemp(JustNow);
    Hits.Reset();
    bRefreshSea = true;
    // A replacement world owns its own clock, lens and input. Never restore
    // the previous sea's view into it, even if the seed is identical.
    if (!Session->Clip.Back(Simulation) || !PlayerView.Restore(Session->View))
    {
        Note(TEXT("The original view is no longer available."));
        return false;
    }
    bFreeze = Session->Paused;
    Rate = Session->Speed;
    bHiddenUI = Session->Hidden;
    DisplayGain = Session->Gain;
    if (const auto Widget = Session->KeyboardFocus.Pin())
    {
        auto& Slate = FSlateApplication::Get();
        if (Slate.GetKeyboardFocusedWidget() != Widget)
            Slate.SetKeyboardFocus(Widget, EFocusCause::Navigation);
    }
    ClearContacts(Simulation.Frame.Tick);
    Sound();
    bCut = true;
    return true;
}

void ALumeStage::JustNowInput(FKey Button)
{
    auto& Session = *JustNow;
    auto& Clip = Session.Clip;
    const auto Pressed = [&](FKey Key)
    {
        return Button.IsValid() ? Button == Key : Observer->WasInputKeyJustPressed(Key);
    };
    if (Pressed(EKeys::H))
    {
        bHiddenUI = !bHiddenUI;
        return;
    }
    const auto Actions = Session.Actions(Simulation.Frame.Bodies.Num() > 1);
    if (Pressed(EKeys::Tab))
    {
        const bool Reverse = Observer->IsInputKeyDown(EKeys::LeftShift) || Observer->IsInputKeyDown(EKeys::RightShift);
        Session.Focused = (Session.Focused + Actions.Num() + (Reverse ? -1 : 1)) % Actions.Num();
        bHiddenUI = false;
        return;
    }
    FKey Action;
    if (Pressed(EKeys::Enter))
        Action = Actions[Session.Focused].Key;
    else if (Pressed(EKeys::Escape))
        Action = EKeys::Escape;
    else
    {
        for (const auto& Item : Actions)
        {
            if (Pressed(Item.Key))
            {
                Action = Item.Key;
                break;
            }
        }
    }
    if (!Action.IsValid())
        return;
    if (Action == EKeys::BackSpace || (Action == EKeys::Escape && !Clip.Replay))
    {
        LeaveJustNow();
        return;
    }
    if (Action == EKeys::PageUp || Action == EKeys::End)
    {
        // These are explicit exits to the ordinary timeline. Return itself
        // never commits another cursor, changes the pause or goes live.
        if (!LeaveJustNow())
            return;
        const bool Live = Action == EKeys::End;
        bHiddenUI = false;
        bFreeze = !Live;
        const double Earlier = Simulation.Cursor() - 10 * FJustNow::TicksPerSecond;
        SeekForViewer(Live ? double(Simulation.Present()) : Earlier, Live);
        if (!Live)
            Sound();
        return;
    }

    Session.HoldFrame = true;
    const double Before = Clip.Position;
    bool Ready = true;
    if (Action == EKeys::Escape)
    {
        Ready = Clip.Back(Simulation);
        Session.Focused = 0;
        bHiddenUI = false;
    }
    else if (!Clip.Replay && (Action == EKeys::Left || Action == EKeys::Right))
    {
        const auto& Bodies = Simulation.Frame.Bodies;
        const int32 Step = Action == EKeys::Left ? -1 : 1;
        int32 Index = Step < 0 ? 0 : -1;
        for (int32 I = 0; I < Bodies.Num(); ++I)
        {
            if (Bodies[I].Id == Clip.Selected)
            {
                Index = I;
                break;
            }
        }
        Clip.Select(Simulation, Bodies[(Index + Step + Bodies.Num()) % Bodies.Num()].Id);
    }
    else if (!Clip.Replay || Action == EKeys::R || (Action == EKeys::SpaceBar && Clip.Position >= Clip.Last))
    {
        Ready = Clip.Start(Simulation);
        Session.Focused = 0;
    }
    else if (Action == EKeys::SpaceBar)
        Clip.Playing = !Clip.Playing;
    else if (Action == EKeys::J)
        Ready = Clip.PauseAt(Simulation, Clip.Marker.Tick);
    else if (Action == EKeys::Left)
        Ready = Clip.PauseAt(Simulation, std::ceil(Clip.Position) - 1.);
    else
        Ready = Clip.PauseAt(Simulation, std::floor(Clip.Position) + 1.);
    if (!Ready)
    {
        LeaveJustNow();
        return;
    }
    if (!Clip.Replay)
        Simulation.Frame.Focus = Clip.Selected;
    if (std::abs(Before - Clip.Position) > 1.)
    {
        bCut = true;
        FinishCamera();
    }
    Hits.Reset();
}

void ALumeStage::UpdateJustNow(float DeltaSeconds)
{
    // An action, including a photograph, presents the requested frame first.
    // Keep the lens fixed even when the selection is absent in the clip.
    const bool Hold = JustNow->HoldFrame || bPhoto || FScreenshotRequest::IsScreenshotRequested();
    JustNow->HoldFrame = false;
    if (!JustNow->Clip.Advance(Simulation, Hold ? 0. : DeltaSeconds))
        LeaveJustNow();
}

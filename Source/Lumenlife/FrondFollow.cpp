#include "FrondFollow.h"
#include "Landfall.h"
#include "FrondSession.h"
#include "LumeNames.h"
#include "Camera/CameraComponent.h"

LumeWatch::FRun ALumeStage::FrondRun() const
{
    const auto Run = Simulation.Ledger.RunId();
    return {Run.A, Run.B, Run.C, Run.D};
}

const FLumeFrond* ALumeStage::SelectedFrond() const
{
    return LumeFrond::Find(Simulation.Frame, FrondRun(), PlayerView.State().Material);
}

FString ALumeStage::FrondStatus(const FLumeFrond& Piece) const
{
    if (Piece.Owner)
        return TEXT("Held by ") + LumeName(Piece.Owner, Simulation.Frame.Seed);
    return LumeFrond::Loose(Piece) ? TEXT("Loose") : TEXT("Joined to cover");
}

void ALumeStage::SelectFrond(LumeWatch::FMaterial Key)
{
    if (!LumeFrond::Find(Simulation.Frame, FrondRun(), Key))
        return;
    const auto Prior = PlayerView.Capture();
    if (!PlayerView.InspectFrond(Key))
        return;
    if (!Prior.Material.Id)
    {
        BeforeFrond = MakeShared<FFrondReturn>();
        BeforeFrond->Camera = Prior;
        BeforeFrond->Close = CloseView;
        BeforeFrond->Cursor = Simulation.Cursor();
        BeforeFrond->Rate = Rate;
        BeforeFrond->Paused = bFreeze;
        BeforeFrond->LiveFocus = LiveFocus;
        BeforeFrond->Hidden = bHiddenUI;
        BeforeFrond->Panel = bPanel;
        BeforeFrond->Works = bWorks;
        BeforeFrond->Journal = bJournal;
        BeforeFrond->Family = bFamily;
    }
    // Frame.Focus is a life ID in the inspector, audio, saves and fast travel.
    // A frond slot must never be interpreted as a similarly numbered life.
    Simulation.Frame.Focus = 0;
    LiveFocus = 0;
    bPanel = false;
    bWorks = false;
    bJournal = false;
    bFamily = false;
    bFrameChoice = false;
    bOrbiting = false;
    DiscoveryLeft = 0.f;
    Idle = 0.f;
}

void ALumeStage::ReturnFromFrond()
{
    if (!BeforeFrond || !FrondSelected() || BeforeFrond->Camera.Run != FrondRun())
        return;
    const auto Prior = MoveTemp(BeforeFrond);
    if (!PlayerView.Restore(Prior->Camera))
        return;
    const auto& Key = Prior->Camera.Selected;
    const auto Body = WatchSubject(Key.Id);
    const bool SameLife = Key.Id && Key.Same(Body.Life);
    Simulation.Frame.Focus = SameLife ? Key.Id : 0;
    CloseView = Prior->Close;
    Shot = int32(Prior->Camera.View.Shot);
    bFrameChoice = false;
    bOrbiting = false;
    bPanel = Prior->Panel && SameLife;
    bWorks = Prior->Works;
    bJournal = Prior->Journal;
    bFamily = Prior->Family;
    bHiddenUI = Prior->Hidden;
    if (Simulation.Cursor() == Prior->Cursor)
    {
        bFreeze = Prior->Paused;
        Rate = Prior->Rate;
        LiveFocus = Prior->LiveFocus;
    }
    else
    {
        // Live time belongs to the player. Restore the old composition
        // without chasing the old swimmer to its new location.
        PlayerView.Release();
        LiveFocus = 0;
        if (!SameLife)
            PlayerView.Inspect({});
    }
    Hits.Reset();
    bRefreshSea = true;
    bCut = true;
    Sound();
}

void ALumeStage::FollowFrond()
{
    const auto Sample = LumeFrond::Sample(Simulation.Frame, FrondRun(), PlayerView.State().Material);
    int32 Width = 0;
    int32 Height = 0;
    Observer->GetViewportSize(Width, Height);
    const double Aspect = Height > 0 ? double(Width) / Height : 16. / 9.;
    if (!PlayerView.FollowFrond(Sample, Aspect))
    {
        Note(TEXT("This frond is absent here. Choose another frond or return."));
        return;
    }
    Shot = int32(PlayerView.Requested().Shot);
    bOrbiting = false;
    bFrameChoice = false;
    bCut = true;
}

void ALumeStage::UpdateFrond()
{
    const auto Sample = LumeFrond::Sample(Simulation.Frame, FrondRun(), PlayerView.State().Material);
    PlayerView.TrackFrond(Sample);
    if (PlayerView.State().Lost)
        Note(TEXT("This frond is no longer here. The camera will stay in place."));
}

void ALumeStage::BrowseFronds()
{
    auto Picker = MakeShared<FFrondPicker>();
    Picker->Choices.List(Simulation.Frame, FrondRun(), PlayerView.State().View.Aim);
    if (Picker->Choices.Items.empty())
    {
        Note(TEXT("There are no fronds at this point in the sea."));
        return;
    }
    ShowFrondPicker(Picker);
}

void ALumeStage::ShowFrondPicker(const TSharedPtr<FFrondPicker>& Picker)
{
    Picker->Run = FrondRun();
    Picker->Cursor = Simulation.Cursor();
    Picker->Gain = DisplayGain;
    Picker->Paused = bFreeze;
    Picker->Hidden = bHiddenUI;
    FrondPicker = Picker;
    bFreeze = true;
    bHiddenUI = false;
    DisplayGain = 1.f;
    Hits.Reset();
    Sound();
}

void ALumeStage::FrondInput(FKey Button)
{
    const auto Pressed = [&](FKey Key)
    {
        return Button.IsValid() ? Button == Key : Observer->WasInputKeyJustPressed(Key);
    };
    auto& Choices = FrondPicker->Choices;
    const bool Cancel = Pressed(EKeys::Escape) || Pressed(EKeys::Nine);
    bool ChooseRow = Pressed(EKeys::Enter) && Choices.Count() > 0;
    for (int32 Row = 0; Row < LumeFrond::FChoices::Rows; ++Row)
    {
        const int32 Index = Choices.Top() + Row;
        if (Index < Choices.Count() && Pressed(FWildlife::RowKey(Row)))
        {
            Choices.Index = Index;
            ChooseRow = true;
            break;
        }
    }
    if (Cancel || ChooseRow)
    {
        const auto Picker = MoveTemp(FrondPicker);
        Hits.Reset();
        bRefreshSea = true;
        if (Picker->Run != FrondRun())
            return;
        bHiddenUI = Picker->Hidden;
        bFreeze = Picker->Paused;
        DisplayGain = Picker->Gain;
        Sound();
        if (Cancel || Simulation.Cursor() != Picker->Cursor)
            return;
        const auto& Pick = Choices.Items[Choices.Index];
        if (Pick.Life)
        {
            InspectLife(Pick.Life);
            bPanel = !bHiddenUI;
            bWorks = false;
            bJournal = false;
            bFamily = false;
        }
        else
            SelectFrond(Pick.Material);
        return;
    }
    if (!Choices.Overlap && (Pressed(EKeys::Right) || Pressed(EKeys::Left)))
    {
        Choices.ChangeFilter(Pressed(EKeys::Right) ? 1 : -1);
        Choices.List(Simulation.Frame, FrondRun(), PlayerView.State().View.Aim);
    }
    else if (Pressed(EKeys::Up) || Pressed(EKeys::MouseScrollUp))
        Choices.Move(-1);
    else if (Pressed(EKeys::Down) || Pressed(EKeys::MouseScrollDown) || Pressed(EKeys::Tab))
        Choices.Move(1);
    else if (Pressed(EKeys::PageUp))
        Choices.Move(-LumeFrond::FChoices::Rows);
    else if (Pressed(EKeys::PageDown))
        Choices.Move(LumeFrond::FChoices::Rows);
}

void ALumeStage::PickSubject(float X, float Y)
{
    const auto& Frame = Simulation.Frame;
    auto Picker = MakeShared<FFrondPicker>();
    auto& Choices = Picker->Choices;
    const FVector Right = Lens->GetRightVector();
    for (const auto& Body : Frame.Bodies)
    {
        FVector2D Screen, Edge;
        const FVector Centre = Body.Position + FVector::UpVector * Body.Radius * (.37f + .63f * Body.Ground);
        if (!Observer->ProjectWorldLocationToScreen(Centre, Screen)
            || !Observer->ProjectWorldLocationToScreen(Centre + Right * Body.Radius, Edge))
            continue;
        const double Dist = FVector2D::Distance(Screen, FVector2D(X, Y));
        if (Dist < FMath::Max(18., FVector2D::Distance(Screen, Edge) * 1.45))
            Choices.Items.push_back({Body.Id, {}, Dist});
    }

    const auto Run = FrondRun();
    const FVector Eye = Lens->GetComponentLocation();
    for (const auto& Piece : Frame.Fronds)
    {
        const auto Project = [&](float Along)
        {
            FVector2D Pixel(0., 0.);
            const FVector Point = FLumeWorks::SpinePoint(Frame, Piece, Along);
            const bool Visible = Observer->ProjectWorldLocationToScreen(Point, Pixel);
            return LumeFrond::FPixel{Pixel.X, Pixel.Y, Visible};
        };
        const auto Hit = LumeFrond::NearestRib(X, Y, Project);
        if (Hit.Pixels > 12.)
            continue;
        const FVector Point = FLumeWorks::SpinePoint(Frame, Piece, Hit.Along);
        bool Blocked = false;
        for (int32 Step = 1; Step < 36; ++Step)
        {
            const FVector P = FMath::Lerp(Eye, Point, Step / 36.);
            if (P.Z + 4. < Frame.Surface(P.X, P.Y))
            {
                Blocked = true;
                break;
            }
        }
        if (!Blocked)
            Choices.Items.push_back({0, {Run, Piece.Id, Piece.Born}, Hit.Pixels});
    }
    if (Choices.Count() == 0)
        return;
    if (Choices.Count() > 1)
    {
        Choices.Order();
        Choices.Overlap = true;
        ShowFrondPicker(Picker);
        return;
    }
    const auto& Pick = Choices.Items.front();
    if (!Pick.Life)
        SelectFrond(Pick.Material);
    else
    {
        InspectLife(Pick.Life);
        bPanel = !bHiddenUI;
        bWorks = false;
        bJournal = false;
        bFamily = false;
    }
}

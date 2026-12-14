#include "GuideCapture.h"
#include "Landfall.h"
#include "GuideHost.h"
#include "Camera/CameraComponent.h"
#include "Camera/PlayerCameraManager.h"
#include "Engine/GameViewportClient.h"
#include "Engine/World.h"
#include "HAL/IConsoleManager.h"
#include "Misc/Paths.h"
#include "UnrealClient.h"

LumeGuide::FLens FGuideHost::ReadLens(const UCameraComponent& Camera, const LumeWatch::FView& Orbit, float Gain)
{
    const FVector P = Camera.GetComponentLocation();
    const FQuat Q = Camera.GetComponentQuat();
    LumeGuide::FLens Out;
    Out.Orbit = Orbit;
    Out.Position = {P.X, P.Y, P.Z};
    Out.Rotation = {Q.X, Q.Y, Q.Z, Q.W};
    Out.Fov = Camera.FieldOfView;
    Out.FocalDistance = Camera.PostProcessSettings.DepthOfFieldFocalDistance;
    Out.Aperture = Camera.PostProcessSettings.DepthOfFieldFstop;
    Out.ExposureBias = Camera.PostProcessSettings.AutoExposureBias;
    Out.Gain = Gain;
    return Out;
}

void ALumeStage::BeginGuideCapture()
{
    auto& Host = *Guide;
    auto& PhotoRequest = Host.Capture;
    const auto& Shelf = Host.Shelf;
    const auto* Entry = Shelf.Entry();
    const auto* Viewport = GetWorld()->GetGameViewport();
    const auto* Enabled = IConsoleManager::Get().FindConsoleVariable(TEXT("r.ScreenshotDelegate"));
    auto& Delegate = UGameViewportClient::OnScreenshotCaptured();
    // The engine delegate suppresses normal screenshot output. Own it only
    // for our requested frame. Never consume another capture or a gallery F8.
    if (!Entry || !Shelf.CurrentFrame(*Entry) || !Viewport || !Viewport->Viewport
        || Viewport->bDisableWorldRendering || !Enabled || !Enabled->GetInt()
        || Delegate.IsBound() || FScreenshotRequest::IsScreenshotRequested())
    {
        Host.Status = TEXT("Capture unavailable. Return to the same view and try again.");
        return;
    }
    const FIntPoint Size = Viewport->Viewport->GetSizeXY();
    if (Size.X <= 0 || Size.Y <= 0 || int64(Size.X) * Size.Y > 3840 * 2160)
    {
        Host.Status = TEXT("Picture too large. Use a viewport up to 3840 × 2160.");
        return;
    }
    PhotoRequest.Lens = FGuideHost::ReadLens(*Lens, PlayerView.State().View, DisplayGain);
    PhotoRequest.Pinned = Host.Book.View(Simulation, Shelf.Here.Tick, Shelf.Here.Tick);
    if (!Host.Check(Host.Book.Pin(Shelf.Page.Id, Entry->Id, PhotoRequest.Pinned, PhotoRequest.Lens, PhotoRequest.Ticket)))
        return;
    PhotoRequest.Width = Size.X;
    PhotoRequest.Height = Size.Y;
    PhotoRequest.Frame = GFrameCounter;
    Host.CaptureHandle = Delegate.AddUObject(this, &ALumeStage::ReceiveGuideCapture);
    const auto Name = FPaths::Combine(FPaths::ProjectSavedDir(), TEXT("GuideRequests"), FGuid::NewGuid().ToString() + TEXT(".png"));
    FScreenshotRequest::RequestScreenshot(Name, false, false, false, FIntRect(), true);
    Host.RequestName = FScreenshotRequest::GetFilename();
    bPhoto = true;
}

void ALumeStage::GuidePresented(int32 Width, int32 Height)
{
    auto& Host = *Guide;
    auto& PhotoRequest = Host.Capture;
    if (!PhotoRequest.Pending() || !bPhoto || FScreenshotRequest::GetFilename() != Host.RequestName)
        return;
    const auto* Camera = Observer->PlayerCameraManager.Get();
    if (!Camera || !Camera->GetCameraLocation().Equals(Lens->GetComponentLocation(), .01)
        || !Camera->GetCameraRotation().Equals(Lens->GetComponentRotation(), .01)
        || !FMath::IsNearlyEqual(Camera->GetFOVAngle(), Lens->FieldOfView, .01f))
        return;
    const int32 Tick = Simulation.Frame.Tick;
    PhotoRequest.Presented = PhotoRequest.Matches(Host.Book.View(Simulation, Tick, Tick),
        FGuideHost::ReadLens(*Lens, PlayerView.State().View, DisplayGain), GFrameCounter, Width, Height);
}

void ALumeStage::ReceiveGuideCapture(int32 Width, int32 Height, const TArray<FColor>& Colors)
{
    if (!GuideOpen() || !Guide->Capture.Pending())
        return;
    auto& Host = *Guide;
    const auto PhotoRequest = Host.Capture;
    const int32 Tick = Simulation.Frame.Tick;
    const auto Delivered = Host.Book.View(Simulation, Tick, Tick);
    const auto Camera = FGuideHost::ReadLens(*Lens, PlayerView.State().View, DisplayGain);
    const bool Same = PhotoRequest.Presented && bPhoto && FScreenshotRequest::GetFilename() == Host.RequestName
        && PhotoRequest.Matches(Delivered, Camera, GFrameCounter, Width, Height);
    Host.RequestName.Reset(); // The viewport now owns the request's final reset.
    const auto Result = Same ? Host.Book.Finish(PhotoRequest.Ticket, Delivered, Camera, Width, Height,
        Colors.GetData(), size_t(Colors.Num()) * sizeof(FColor)) : LumeGuide::EResult::Stale;
    CancelGuideCapture();
    if (!Same)
        Host.Status = TEXT("Frame changed. No picture attached. Try Add photo again.");
    else if (Host.Check(Result) && Host.OpenPage(PhotoRequest.Ticket.Page, PhotoRequest.Ticket.Entry))
    {
        Host.Status = TEXT("Picture kept with this observation.");
        ShowGuidePage();
    }
}

void ALumeStage::CancelGuideCapture()
{
    if (!Guide || !Guide->Capture.Pending())
        return;
    auto& Host = *Guide;
    UGameViewportClient::OnScreenshotCaptured().Remove(Host.CaptureHandle);
    Host.CaptureHandle.Reset();
    if (!Host.RequestName.IsEmpty() && FScreenshotRequest::GetFilename() == Host.RequestName)
    {
        FScreenshotRequest::Reset();
        GAreScreenMessagesEnabled = GScreenMessagesRestoreState;
    }
    Host.Book.Cancel();
    Host.Capture = {};
    Host.RequestName.Reset();
}

void ALumeStage::RevisitGuide(bool Enter)
{
    auto& Host = *Guide;
    auto& Shelf = Host.Shelf;
    const auto* Entry = Shelf.Entry();
    if (Host.Run != Simulation.Ledger.RunId() || !Entry)
        return;
    if (Enter && !Shelf.CanVisit(*Entry, Simulation.Oldest()))
    {
        Host.Status = TEXT("Outside this rewind window. The record stays available.");
        return;
    }
    // Seek only inside the parked history. A different checkpoint never
    // gets a frame on screen, even for a fresh run with the same seed.
    if (Enter)
    {
        Simulation.Seek(Entry->Cursor);
        Simulation.Render();
        const auto Verified = Host.Book.View(Simulation, Entry->Frame, Entry->Frame);
        if (Verified.Cursor != Entry->Cursor || Verified.Checkpoint != Entry->Checkpoint
            || !Verified.World.Same(Shelf.Page.World))
        {
            Host.Status = TEXT("This moment could not be verified.");
            Enter = false;
        }
    }
    if (!Enter)
    {
        Simulation.Seek(Shelf.Here.Cursor);
        Simulation.Render();
    }
    const auto& Saved = Enter ? Entry->Lens : Shelf.Lens;
    const auto& Q = Saved.Rotation;
    const auto& P = Saved.Position;
    Lens->SetWorldTransform(FTransform(FQuat(Q[0], Q[1], Q[2], Q[3]), FVector(P[0], P[1], P[2])));
    Lens->SetFieldOfView(Saved.Fov);
    Lens->PostProcessSettings.DepthOfFieldFocalDistance = Saved.FocalDistance;
    Lens->PostProcessSettings.DepthOfFieldFstop = Saved.Aperture;
    Lens->PostProcessSettings.AutoExposureBias = Saved.ExposureBias;
    DisplayGain = Saved.Gain;
    Simulation.Frame.Focus = Enter ? Entry->Actor.Id : Host.Focus;
    Shelf.Pane = Enter ? LumeGuide::EPane::Visit : LumeGuide::EPane::Detail;
    bCut = true;
    FinishCamera();
    ClearContacts(Simulation.Frame.Tick);
}

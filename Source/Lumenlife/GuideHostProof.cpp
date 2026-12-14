#include "Landfall.h"
#include "GuideHost.h"
#include "GuideFilmProof.h"
#include "ObservationSession.h"
#include "Camera/CameraComponent.h"
#include "Engine/Texture2D.h"
#include "HAL/FileManager.h"
#include "Misc/CommandLine.h"
#include "Misc/FileHelper.h"
#include "Misc/Parse.h"
#include "Misc/Paths.h"
#include "UnrealClient.h"
#include "Widgets/Input/SMultiLineEditableTextBox.h"

struct FGuideProof
{
    enum class EStep
    {
        Open, Keep, Capture, Picture, Gallery, Title, EnterTitle, Note, EnterNote, Question, EnterQuestion,
        Details, Tools, Save, List, Filter, Close, Worlds, Library, All, OpenPage, Options, Match,
        Load, Restored, ExitPage, ExitList, Closer, FromCard, Return, Done
    };
    EStep Step = EStep::Open;
    FString Folder;
    FGuid Run;
    LumeGuide::FId Page{};
    LumeGuide::FId Entry{};
    LumeGuide::FHash Image{};
    FTransform Lens;
    TSharedPtr<FGuideFilmProof> FilmProof;
    double Cursor = 0.;
    int32 Focus = 0;
};

void ALumeStage::BeginGuideProof(uint32 Seed)
{
    const TCHAR* Args = FCommandLine::Get();
    const FString Saved = FPaths::ConvertRelativePathToFull(FPaths::ProjectSavedDir());
    const FString Folder = FPaths::Combine(Saved, TEXT("GuideProof"));
    FString User;
    auto& Files = IFileManager::Get();
    const bool FilmRequested = FParse::Param(Args, TEXT("LumeFilmProof"));
    if (!FParse::Param(Args, TEXT("LumeProof")) || !FParse::Param(Args, TEXT("RenderOffscreen"))
        || (FilmRequested && (!FParse::Param(Args, TEXT("NoSound"))
            || Files.DirectoryExists(*FPaths::Combine(Saved, TEXT("ProofFilms1")))))
        || !FParse::Value(Args, TEXT("UserDir="), User) || User.IsEmpty() || Seed != 709u
        || !FPaths::IsUnderDirectory(Saved, FPaths::ConvertRelativePathToFull(User))
        || Files.DirectoryExists(*Folder) || Files.DirectoryExists(*FPaths::Combine(Saved, TEXT("ProofFieldGuide1")))
        || !Files.MakeDirectory(*Folder, true) || !Simulation.Library().IsEmpty())
    {
        UE_LOG(LogTemp, Error, TEXT("LUMEN_GUIDE_FAILED use a fresh isolated proof profile and Sea 709"));
        SetActorTickEnabled(false);
        FPlatformMisc::RequestExitWithStatus(false, 9);
        return;
    }
    GuideProof = MakeShared<FGuideProof>();
    GuideProof->Folder = Folder;
    if (FilmRequested)
        GuideProof->FilmProof = MakeShared<FGuideFilmProof>();
    BeginTide(true, Seed);
    Act(EKeys::Enter);
    bFreeze = true;
    Sound();
}

void ALumeStage::GuideTest()
{
    using EStep = FGuideProof::EStep;
    using LumeGuide::EPane;
    auto& Proof = *GuideProof;
    const auto Fail = [&](const TCHAR* Reason)
    {
        UE_LOG(LogTemp, Error, TEXT("LUMEN_GUIDE_FAILED step=%d %s"), int32(Proof.Step), Reason);
        FFileHelper::SaveStringToFile(Reason, *FPaths::Combine(Proof.Folder, TEXT("Failure.txt")));
        SetActorTickEnabled(false);
        FPlatformMisc::RequestExitWithStatus(false, 9);
    };
    if (Draws > (Proof.FilmProof ? 7200 : 1800))
        return Fail(TEXT("proof did not complete"));
    if (Draws < 45 || FScreenshotRequest::IsScreenshotRequested())
        return;
    const auto Click = [&](FKey Code)
    {
        for (const auto& Hit : Hits)
        {
            if (Hit.Key != Code)
                continue;
            const auto Centre = Hit.Area.GetCenter();
            if (PickAction(float(Centre.X), float(Centre.Y)) != Code)
                return false;
            Act(Code);
            return true;
        }
        return false;
    };
    const auto ShotOf = [&](const TCHAR* Name)
    {
        FScreenshotRequest::RequestScreenshot(FPaths::Combine(Proof.Folder, Name), false, false);
    };
    const auto Pane = [&](EPane Page) { return GuideOpen() && Guide->Shelf.Pane == Page; };
    const auto Type = [&](const TCHAR* Text)
    {
        if (!GuideOpen() || !Guide->TextBox)
            return false;
        Guide->TextBox->SetText(FText::FromString(Text));
        if (Guide->Shelf.Draft != TCHAR_TO_UTF8(Text))
            return false;
        Guide->Submit = true;
        return true;
    };
    const auto Original = [&]()
    {
        // First Light ends on a fractional presentation. A canonical
        // manual restore reopens its completed tick on pause.
        const double Cursor = Proof.Run == Simulation.Ledger.RunId() ? Proof.Cursor : 277.;
        return Simulation.Frame.Seed == 709u && Simulation.Frame.Tick == 277 && Simulation.Cursor() == Cursor
            && Simulation.Present() == 277 && Simulation.StateHash() == 15181611u && Simulation.TideHash() == 2013595611u;
    };
    if (Proof.FilmProof && Proof.Step == EStep::Details)
    {
        Proof.FilmProof->Step(*this, *Lens, Proof.Folder, Click, Fail, [this]() { Advance(1.f); });
        return;
    }
    switch (Proof.Step)
    {
    case EStep::Open:
        Proof.Run = Simulation.Ledger.RunId();
        Proof.Cursor = Simulation.Cursor();
        Proof.Lens = Lens->GetComponentTransform();
        if (!Original() || !Click(EKeys::Zero))
            return Fail(TEXT("ordinary entry"));
        break;
    case EStep::Keep:
        if (!Pane(EPane::List) || !Click(EKeys::N) || !Pane(EPane::Detail) || !Guide->Shelf.Entry())
            return Fail(TEXT("keep moment"));
        Proof.Page = Guide->Shelf.Page.Id;
        Proof.Entry = Guide->Shelf.Entry()->Id;
        break;
    case EStep::Capture:
        if (!Click(EKeys::P) || !Guide->Capture.Pending() || !bPhoto)
            return Fail(TEXT("picture was not pinned"));
        break;
    case EStep::Picture:
        if (!GuidePhoto || Guide->Capture.Pending() || !Original() || !Guide->Shelf.Entry()
            || Guide->Shelf.Entry()->Id != Proof.Entry || Guide->Shelf.Entry()->Picture.Pending)
            return Fail(TEXT("picture was not delivered at the requested frame"));
        Proof.Image = Guide->Shelf.Entry()->Picture.Digest;
        if (Proof.Image == LumeGuide::FHash{})
            return Fail(TEXT("no verified image"));
        Act(EKeys::F8);
        if (!bPhoto || !FScreenshotRequest::IsScreenshotRequested())
            return Fail(TEXT("gallery action unavailable"));
        break;
    case EStep::Gallery:
        if (!Original() || Guide->Shelf.Entry()->Picture.Digest != Proof.Image)
            return Fail(TEXT("F8 changed guide or time"));
        break;
    case EStep::Title:
        if (!Click(EKeys::T))
            return Fail(TEXT("title button"));
        break;
    case EStep::EnterTitle:
        if (!Type(TEXT("Brin at first light")))
            return Fail(TEXT("title editor"));
        break;
    case EStep::Note:
        if (!Click(EKeys::N))
            return Fail(TEXT("note button"));
        break;
    case EStep::EnterNote:
        if (!Type(TEXT("Near the waterline")))
            return Fail(TEXT("note editor"));
        break;
    case EStep::Question:
        if (!Click(EKeys::Q))
            return Fail(TEXT("question button"));
        break;
    case EStep::EnterQuestion:
        if (!Type(TEXT("What happened to this life?")))
            return Fail(TEXT("question editor"));
        break;
    case EStep::Details:
        if (Guide->Editor || Guide->Shelf.Page.Text.Note != "Near the waterline")
            return Fail(TEXT("editing failed"));
        ShotOf(TEXT("Page.png"));
        break;
    case EStep::Tools:
        if (!Click(EKeys::M))
            return Fail(TEXT("tools"));
        break;
    case EStep::Save:
        if (!Click(EKeys::S) || LastKeep != 277)
            return Fail(TEXT("manual save"));
        Act(EKeys::Escape);
        break;
    case EStep::List:
        Act(EKeys::Escape);
        break;
    case EStep::Filter:
        if (!Pane(EPane::List) || !Click(EKeys::Q) || Guide->Shelf.Size() != 1 || !Guide->Shelf.Query.Questions)
            return Fail(TEXT("open question filter"));
        ShotOf(TEXT("Shelf.png"));
        break;
    case EStep::Close:
        if (!Click(EKeys::Escape) || GuideOpen() || !bFreeze || !Original()
            || !Proof.Lens.Equals(Lens->GetComponentTransform(), 1.e-6))
            return Fail(TEXT("exact return"));
        break;
    case EStep::Worlds:
        Act(EKeys::Home);
        break;
    case EStep::Library:
        if (!bLibrary || !Click(EKeys::Zero) || !Pane(EPane::List))
            return Fail(TEXT("Worlds route"));
        break;
    case EStep::All:
        if (!Click(EKeys::A) || !Guide->Shelf.All || Guide->Shelf.Size() != 1)
            return Fail(TEXT("explicit library"));
        break;
    case EStep::OpenPage:
        if (!Click(EKeys::One) || Guide->Shelf.Page.Id != Proof.Page)
            return Fail(TEXT("page row"));
        break;
    case EStep::Options:
        Act(EKeys::M);
        break;
    case EStep::Match:
        if (!Click(EKeys::L) || !Pane(EPane::Load) || Guide->MatchedTick != 277)
            return Fail(TEXT("matching manual save"));
        break;
    case EStep::Load:
        if (!Click(EKeys::Enter))
            return Fail(TEXT("open matching save"));
        break;
    case EStep::Restored:
        if (Guide->Reopen != LumeGuide::FId{})
            return;
        if (!Original() || Proof.Run == Simulation.Ledger.RunId() || !Pane(EPane::Detail)
            || Guide->Shelf.Page.Id != Proof.Page || Guide->Shelf.Page.Text.Title != "Brin at first light"
            || !Guide->Shelf.Entry() || Guide->Shelf.Entry()->Picture.Digest != Proof.Image || !GuidePhoto)
            return Fail(TEXT("manual restore or page mismatch"));
        ShotOf(TEXT("Restored.png"));
        break;
    case EStep::ExitPage:
    case EStep::ExitList:
        Act(EKeys::Escape);
        break;
    case EStep::Closer:
        Proof.Focus = Simulation.Frame.Focus;
        Proof.Lens = Lens->GetComponentTransform();
        Act(EKeys::Enter);
        break;
    case EStep::FromCard:
        if (!Investigation || !JustNow || !Click(EKeys::K) || !Pane(EPane::List)
            || Guide->CanLoad || Guide->Shelf.Life != Proof.Focus || !Original())
            return Fail(TEXT("Look closer route"));
        break;
    case EStep::Return:
        Act(EKeys::Escape);
        if (GuideOpen() || !JustNow || !Investigation || !JustNow->Clip.Current(Simulation)
            || Investigation->Route.Page.Panel != LumeObservation::EPanel::Card
            || Simulation.Frame.Focus != Proof.Focus || !Proof.Lens.Equals(Lens->GetComponentTransform(), 1.e-6))
            return Fail(TEXT("return to card"));
        Act(EKeys::Escape);
        break;
    case EStep::Done:
    {
        if (!Original() || JustNow || GuideOpen() || !bFreeze)
            return Fail(TEXT("final clock"));
        const FString Result = TEXT("LUMEN_GUIDE_DONE seed=709 tick=277 pages=1 photos=1");
        if (!FFileHelper::SaveStringToFile(Result, *FPaths::Combine(Proof.Folder, TEXT("Verified.txt"))))
            return Fail(TEXT("write receipt"));
        UE_LOG(LogTemp, Display, TEXT("%s"), *Result);
        SetActorTickEnabled(false);
        FPlatformMisc::RequestExit(false);
        return;
    }
    }
    Proof.Step = EStep(int32(Proof.Step) + 1);
}

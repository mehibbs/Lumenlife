#include "GuideHost.h"
#include "GuideObservation.h"
#include "ObservationSession.h"
#include "Landfall.h"
#include "LumeNames.h"
#include "Camera/CameraComponent.h"
#include "Engine/Texture2D.h"
#include "Framework/Application/SlateApplication.h"
#include "Misc/CommandLine.h"
#include "Misc/Parse.h"
#include "Misc/Paths.h"
#include "UnrealClient.h"

namespace
{
using namespace LumeGuide;
constexpr unsigned GuideSchema = 129001;

std::string GuideName(int Serial, unsigned Seed)
{
    const FString Name = LumeName(Serial, Seed);
    return TCHAR_TO_UTF8(*Name);
}
}

FGuideHost::FGuideHost(bool Proof)
    : Book(*FPaths::ConvertRelativePathToFull(FPaths::ProjectSavedDir()), Proof, GuideSchema), ProofProfile(Proof)
{
}

bool FGuideHost::Check(LumeGuide::EResult Result)
{
    using LumeGuide::EResult;
    switch (Result)
    {
    case EResult::Ok: return true;
    case EResult::Missing: Status = TEXT("Record unavailable. Your world is unchanged."); break;
    case EResult::Full: Status = TEXT("Unsaved. Start another page or free space for pictures."); break;
    case EResult::Stale: Status = TEXT("Unsaved. Return to the live date or open All pages from Worlds."); break;
    case EResult::Incompatible: Status = TEXT("This record belongs to another version or source."); break;
    case EResult::Corrupt: Status = TEXT("This record could not be verified."); break;
    case EResult::Cancelled: Status = TEXT("Cancelled. No picture attached."); break;
    default: Status = TEXT("Unsaved. Check storage and try again."); break;
    }
    return false;
}

void FGuideHost::List(LumeGuide::FId Prefer)
{
    Check(Shelf.List(Book, Prefer));
}

bool FGuideHost::OpenPage(LumeGuide::FId Page, LumeGuide::FId Entry)
{
    if (!Check(Shelf.Read(Book, Page, Entry)))
        return false;
    if (!Shelf.All)
        Preferred = Page;
    return true;
}

void ALumeStage::EnsureGuide()
{
    if (!Guide)
    {
        const bool Proof = bProof || bAudioProof || bWalkthrough || bBench || bGallery;
        Guide = MakeShared<FGuideHost>(Proof);
        OnEndPlay.AddDynamic(this, &ALumeStage::EndGuide);
    }
    if (Guide->Run != Simulation.Ledger.RunId())
    {
        Guide->Book.Begin(Simulation);
        Guide->Run = Simulation.Ledger.RunId();
        Guide->Preferred = {};
    }
}

bool ALumeStage::BindGuideSave(const FString& File)
{
    if (File.IsEmpty() || !Simulation.CanResume() || Simulation.Review)
        return false;
    EnsureGuide();
    const FString Leaf = FPaths::GetCleanFilename(File);
    return Guide->Book.Prepare() == LumeGuide::EResult::Ok
        && Guide->Book.Bind(Simulation, TCHAR_TO_UTF8(*Leaf)) == LumeGuide::EResult::Ok;
}

void ALumeStage::RestoreGuideSave(const FSeaSave& Item)
{
    EnsureGuide();
    const bool Linked = !Item.bAuto
        && Guide->Book.Restored(Simulation, TCHAR_TO_UTF8(*Item.Leaf)) == LumeGuide::EResult::Ok;
    if (Guide->AwaitingWorlds)
    {
        Guide->AwaitingWorlds = false;
        if (Linked && Item.Leaf == Guide->MatchedLeaf)
            Guide->Reopen = Guide->Shelf.Page.Id;
        else
            Note(TEXT("World restored. The guide link is unavailable."));
    }
    Guide->Shelf = {};
}

bool ALumeStage::GuideOpen() const
{
    return Guide && Guide->Active;
}

bool ALumeStage::CanOpenGuide() const
{
    return !DeskVisit && (!bProof || GuideProof.IsValid() || bObservationProof || bDirectorProof || bHabitProof)
        && !Habit && !bAudioProof && !bBench && !bWalkthrough && !bGallery
        && !GuideOpen() && !FastTravel.Active() && !FrondPicker && !Revisit && (!Investigation || JustNow)
        && !ReplaceAction.IsValid() && !bRefreshSea
        && !PrimeLeft && Genesis < 0. && Film < 0. && AgeFilm < 0. && !bHelp && !bMixOpen
        && !Simulation.Review && !Wild.Open && !Wild.Playback && !bExplorerClip && !Exploring()
        && !SettingsMenu && !Learning() && !Mapping() && !Reach && !Flow && !Passage && !Renewal
        && !District && !Blueprint && !Tips && !Meals && !bAutoCamera && PlayerView.State().HasLens;
}

void ALumeStage::OpenGuide()
{
    using namespace LumeGuide;
    if (Investigation && JustNow)
    {
        const auto& Route = Investigation->Route;
        FObservationTargets Targets;
        if (!Targets.Read(Simulation, JustNow->Clip, Route, JustNow->View.View))
        {
            Investigation->Notice = Route.Page.Panel == LumeObservation::EPanel::Kept
                ? TEXT("Open this tick before keeping it in the field guide.")
                : TEXT("No matching record at this tick. Open More tools to keep the location.");
            return;
        }
        OpenGuideFor(Targets.Selected);
        if (GuideOpen())
            Targets.Apply(Guide->Shelf);
        return;
    }
    const auto* Life = Simulation.Frame.Get(Simulation.Frame.Focus);
    if (!JustNow && WatchMode() == LumeWatch::EMode::StayHere)
        OpenGuideFor(GuidePlace(PlayerView.State().View));
    else if (Life)
        OpenGuideFor({ESubject::Life, Life->Id});
    else if (FrondSelected())
    {
        const auto* Piece = SelectedFrond();
        OpenGuideFor({ESubject::Piece, Piece ? Piece->Id : 0});
    }
    else
        OpenGuideFor(GuidePlace(PlayerView.State().View));
}

void ALumeStage::OpenGuideFor(const LumeGuide::FSubject& Subject)
{
    if (!CanOpenGuide())
        return;
    StopDirector();
    EnsureGuide();
    auto& Host = *Guide;
    Host.Active = true;
    Host.WasPaused = bFreeze;
    Host.WasHidden = bHiddenUI;
    Host.OldIdle = Idle;
    Host.FromWorlds = bLibrary;
    Host.CanLoad = !JustNow && (!Simulation.InPast() || bLibrary);
    Host.Focus = Simulation.Frame.Focus;
    Host.PriorFocus = FSlateApplication::Get().GetKeyboardFocusedWidget();
    Host.Shelf = {};
    Host.Status.Reset();
    Host.Shelf.Subject = Subject;
    const auto* Life = Simulation.Frame.Get(Host.Focus);
    const auto* Piece = SelectedFrond();
    Host.Shelf.Life = Life ? Life->Id : 0;
    Host.Shelf.Piece = Piece ? Piece->Id : Life ? Life->Holding : 0;
    Host.Shelf.Lens = FGuideHost::ReadLens(*Lens, PlayerView.State().View, DisplayGain);
    const int32 Tick = Simulation.Frame.Tick;
    Host.Shelf.Here = Host.Book.View(Simulation, Tick, Tick);
    Host.Shelf.Query.Name = &GuideName;
    if (Host.Check(Host.Book.Prepare()))
        Host.List(Host.Preferred);
    if (!Host.Shelf.HasSubject())
        Host.Status = TEXT("This frond is absent. Choose Use place to keep the location.");
    bFreeze = true;
    bHiddenUI = false;
    Hits.Reset();
    Sound();
}

void ALumeStage::CloseGuide()
{
    auto& Host = *Guide;
    CancelGuideCapture();
    EndGuideEdit();
    GuidePhoto = nullptr;
    Host.Active = false;
    Hits.Reset();
    if (Host.Run != Simulation.Ledger.RunId())
        return;
    bFreeze = Host.WasPaused;
    bHiddenUI = Host.WasHidden;
    Idle = Host.OldIdle;
    if (const auto Widget = Host.PriorFocus.Pin())
        FSlateApplication::Get().SetKeyboardFocus(Widget, EFocusCause::Navigation);
    Sound();
}

void ALumeStage::EndGuide(AActor*, EEndPlayReason::Type)
{
    CancelGuideCapture();
    EndGuideEdit();
    GuidePhoto = nullptr;
    Guide.Reset();
}

void ALumeStage::ShowGuidePage()
{
    GuidePhoto = nullptr;
    auto& Host = *Guide;
    const auto* Entry = Host.Shelf.Entry();
    if (!Entry || !Entry->Picture.Width)
        return;
    LumeGuide::FBytes Bytes;
    if (Host.Book.Pixels(Host.Shelf.Page.Id, Entry->Id, Host.Shelf.Scope(), Bytes) == LumeGuide::EResult::Ok
        && Bytes.size() == size_t(Entry->Picture.Width) * Entry->Picture.Height * 4 && Bytes.size() <= (32u << 20))
    {
        GuidePhoto = UTexture2D::CreateTransient(Entry->Picture.Width, Entry->Picture.Height, PF_B8G8R8A8,
            NAME_None, TConstArrayView64<uint8>(Bytes.data(), int64(Bytes.size())));
        if (GuidePhoto)
            GuidePhoto->UpdateResource();
    }
    if (!GuidePhoto)
        Host.Status = TEXT("Picture unavailable. The dated observation is still here.");
}

void ALumeStage::FindGuideSave()
{
    auto& Host = *Guide;
    const auto& Page = Host.Shelf.Page;
    Host.MatchedLeaf.Reset();
    const auto* Entry = Host.Shelf.Entry();
    for (const auto& Item : Simulation.Library())
    {
        if (Item.bAuto || Item.Seed != Page.World.Seed || Item.Rules != Page.World.Rules
            || (Entry && Item.Tick < Entry->Known) || (!Host.Shelf.All && Item.Tick > Host.Shelf.Here.Cutoff))
            continue;
        LumeGuide::FSave Link;
        if (Host.Book.Lookup(TCHAR_TO_UTF8(*Item.Leaf), Link) != LumeGuide::EResult::Ok
            || !Link.World.Same(Page.World) || Item.Tick != Link.Tick)
            continue;
        Host.MatchedLeaf = Item.Leaf;
        Host.MatchedTick = Item.Tick;
        Host.Shelf.Pane = LumeGuide::EPane::Load;
        return;
    }
    Host.Status = TEXT("World unavailable. No verified manual save covers this observation.");
}

void ALumeStage::LoadGuideSave()
{
    auto& Host = *Guide;
    const auto Available = Simulation.Library();
    const int32 Index = Available.IndexOfByPredicate([&](const FSeaSave& Item)
    {
        return !Item.bAuto && Item.Leaf == Host.MatchedLeaf && Item.Tick == Host.MatchedTick;
    });
    LumeGuide::FSave Link;
    if (Index == INDEX_NONE || Host.Book.Lookup(TCHAR_TO_UTF8(*Host.MatchedLeaf), Link) != LumeGuide::EResult::Ok
        || !Link.World.Same(Host.Shelf.Page.World))
    {
        Host.Status = TEXT("World unavailable. The link has changed.");
        Host.Shelf.Pane = LumeGuide::EPane::Tools;
        return;
    }
    CloseGuide();
    Host.AwaitingWorlds = true;
    if (!bLibrary)
        LibraryInput(EKeys::Home);
    Seas = Available;
    SeaIndex = Index;
    SaveError.Reset();
    LibraryInput(EKeys::Enter);
}

void ALumeStage::UpdateGuide()
{
    auto& Host = *Guide;
    if (Host.AwaitingWorlds && !ReplaceAction.IsValid())
    {
        Host.AwaitingWorlds = false;
        Host.Active = true;
        bLibrary = Host.FromWorlds;
        bFreeze = true;
        bHiddenUI = false;
        Host.Shelf.Pane = LumeGuide::EPane::Detail;
        Host.Status = SaveError.IsEmpty() ? TEXT("Load cancelled.") : SaveError;
        ShowGuidePage();
    }
    if (Host.Reopen != LumeGuide::FId{} && !PlayerView.NeedsPlacement() && CanOpenGuide())
    {
        const auto Id = Host.Reopen;
        Host.Reopen = {};
        OpenGuide();
        if (Host.OpenPage(Id))
            ShowGuidePage();
    }
    if (!Host.Active)
        return;
    if (Host.Run != Simulation.Ledger.RunId())
    {
        CloseGuide();
        return;
    }
    if (Host.Capture.Pending() && Host.Capture.Frame != GFrameCounter)
    {
        CancelGuideCapture();
        Host.Status = TEXT("Picture not received. Try Add photo again.");
    }
    if (Host.Discard)
        EndGuideEdit();
    else if (Host.Submit)
    {
        Host.Submit = false;
        if (!Host.Check(Host.Shelf.Apply(Host.Book)))
            return;
        const auto Field = Host.Shelf.Field;
        EndGuideEdit();
        if (Field == LumeGuide::EField::Ask)
        {
            Host.Preferred = Host.Shelf.Page.Id;
            Host.Status = TEXT("Question saved. Add an observation to enable checks.");
        }
        else
            Host.Status = Field == LumeGuide::EField::Search ? TEXT("Search updated.") : TEXT("Saved on this device.");
    }
}

void ALumeStage::CheckGuideQuestion()
{
    using namespace LumeGuide;
    auto& Host = *Guide;
    auto& Shelf = Host.Shelf;
    const auto Tick = Simulation.Frame.Tick;
    const auto Here = Host.Book.View(Simulation, Tick, Tick);
    if (Shelf.All || Here.Run != Shelf.Here.Run || Here.Cursor != Shelf.Here.Cursor
        || Here.Checkpoint != Shelf.Here.Checkpoint || Here.Tick != Here.Present)
    {
        Host.Status = TEXT("The view changed. Reopen the page at the live date.");
        return;
    }
    const auto Camera = FGuideHost::ReadLens(*Lens, PlayerView.State().View, DisplayGain);
    FId Answer{};
    const auto Result = Host.Book.CheckNow(Simulation, Here, Camera, Shelf.Page.Id, Answer);
    Shelf.RefreshWatch(Host.Book);
    if (Result == EResult::Incompatible)
        Host.Status = TEXT("Subject changed or missing. Watch stopped. No observation added.");
    else if (Result == EResult::Full)
        Host.Status = TEXT("Page full. Watch stopped. Keep this moment on a new page.");
    else if (Host.Check(Result) && Host.OpenPage(Shelf.Page.Id, Answer))
    {
        Shelf.Pane = EPane::Checks;
        Host.Status = TEXT("Checked this tick only. The dated result is on the page.");
        ShowGuidePage();
    }
}

void ALumeStage::GuideInput(FKey Button)
{
    using namespace LumeGuide;
    auto& Host = *Guide;
    if (Host.Editor || Host.Run != Simulation.Ledger.RunId())
        return;
    const auto Key = [&](FKey Code)
    {
        return Button.IsValid() ? Code == Button : Observer->WasInputKeyJustPressed(Code);
    };
    if (Host.Capture.Pending())
    {
        if (Key(EKeys::Escape))
            CancelGuideCapture();
        return;
    }
    if (Key(EKeys::F8))
    {
        Photograph();
        return;
    }
    if (Host.Shelf.Pane == EPane::List)
    {
        const FKey Keys[] = {EKeys::One, EKeys::Two, EKeys::Three, EKeys::Four};
        for (int32 Index = 0; Index < FShelf::RowsPerView; ++Index)
        {
            const int32 At = Host.Shelf.FirstRow() + Index;
            if (At < Host.Shelf.Size() && Key(Keys[Index]))
            {
                Host.Shelf.Row = At;
                GuideAction(EKeys::Enter);
                return;
            }
        }
    }
    for (const auto& Choice : Choices(Host.Shelf, Host.CanLoad, GuidePhoto != nullptr))
    {
        if (Choice.Enabled && Key(Choice.Key))
        {
            GuideAction(Choice.Key);
            return;
        }
    }
}

void ALumeStage::GuideAction(FKey Key)
{
    using namespace LumeGuide;
    auto& Host = *Guide;
    auto& Shelf = Host.Shelf;
    auto& Page = Shelf.Page;
    auto& Book = Host.Book;
    const auto* Entry = Shelf.Entry();
    const FId Focus = Entry ? Entry->Id : FId{};
    Host.Status.Reset();
    Hits.Reset();
    if (Key == EKeys::Escape)
    {
        if (Shelf.Pane == EPane::List)
            CloseGuide();
        else if (Shelf.Pane == EPane::Visit)
            RevisitGuide(false);
        else if (Shelf.Pane == EPane::Detail)
        {
            GuidePhoto = nullptr;
            Host.List(Page.Id);
        }
        else
            Shelf.Pane = EPane::Detail;
        return;
    }
    if (Shelf.Pane == EPane::Tools && Key == EKeys::I)
    {
        if (Entry && Observer && !Host.Editor && !Host.Capture.Pending())
            Host.StartFilm(*this, *Observer);
        return;
    }
    if ((Shelf.Pane == EPane::List && Key == EKeys::N) || (Shelf.Pane == EPane::Detail && Key == EKeys::K))
    {
        FId PageId{}, EntryId{};
        if (!Host.Check(Shelf.Keep(Book, Simulation, Shelf.Pane == EPane::List, PageId, EntryId)))
            return;
        Host.Preferred = PageId;
        if (Shelf.Here.Present > Shelf.Here.Cutoff)
        {
            Host.Status = TEXT("Kept. Return to live to see this later addition.");
            return;
        }
        if (Host.OpenPage(PageId, EntryId))
        {
            Host.Status = TEXT("Observation kept. Add a photo to keep this exact view.");
            ShowGuidePage();
        }
        return;
    }
    if (Shelf.Pane == EPane::List)
    {
        if (Key == EKeys::Up || Key == EKeys::Down)
            Host.Check(Shelf.Step(Book, Key == EKeys::Up ? -1 : 1));
        else if (Key == EKeys::Enter && Shelf.Size() && Host.OpenPage(Shelf.Rows[Shelf.Row].Id))
            ShowGuidePage();
        else if (Key == EKeys::F || Key == EKeys::T)
        {
            Shelf.BeginEdit(Key == EKeys::F ? EField::Search : EField::Ask);
            StartGuideEdit();
        }
        else if (Key == EKeys::B)
            Shelf.Subject = Shelf.NextSubject();
        else if (Key == EKeys::Q || Key == EKeys::A || Key == EKeys::R)
        {
            if (Key == EKeys::A)
            {
                Shelf.All = !Shelf.All;
                Shelf.Query.Search.clear();
            }
            if (Key == EKeys::Q)
                Shelf.Query.Questions = !Shelf.Query.Questions;
            if (Key == EKeys::R)
                Shelf.Query.IncludeArchived = !Shelf.Query.IncludeArchived;
            Shelf.Query.Offset = 0;
            Host.List(Shelf.All ? FId{} : Host.Preferred);
        }
        return;
    }
    if (Shelf.Pane == EPane::Detail)
    {
        if (Key == EKeys::Left || Key == EKeys::Right)
        {
            Shelf.Index += Key == EKeys::Left ? -1 : 1;
            ShowGuidePage();
        }
        else if (Key == EKeys::M)
            Shelf.Pane = EPane::Tools;
        else if (Key == EKeys::Enter && GuidePhoto)
            Shelf.Pane = EPane::Photo;
        else if (Key == EKeys::P)
            BeginGuideCapture();
        else if (Key == EKeys::Q && !Page.Text.Question.empty())
            Shelf.Pane = EPane::Checks;
        else if (Key == EKeys::T || Key == EKeys::N || Key == EKeys::Q)
        {
            Shelf.BeginEdit(Key == EKeys::T ? EField::Title : Key == EKeys::N ? EField::Note : EField::Question);
            StartGuideEdit();
        }
        return;
    }
    if (Shelf.Pane == EPane::Checks && Key == EKeys::Q)
    {
        Shelf.BeginEdit(EField::Question);
        return StartGuideEdit();
    }
    if (Shelf.Pane == EPane::Checks && Key == EKeys::W)
    {
        const auto Result = Shelf.ToggleWatch(Book);
        if (Result == EResult::Full)
            Host.Status = TEXT("Three watches are active. Stop one before starting another.");
        else if (Host.Check(Result))
            Host.Status = Shelf.Watched == FId{} ? TEXT("Watch stopped.") : TEXT("Watching. Return later and choose Check now.");
        return;
    }
    if (Shelf.Pane == EPane::Checks && Key == EKeys::C)
        return CheckGuideQuestion();
    if (Shelf.Pane == EPane::Load)
        return LoadGuideSave();
    if (Shelf.Pane == EPane::Remove)
    {
        if (Shelf.All && Host.Check(Book.Remove(Page.Id, true)))
        {
            GuidePhoto = nullptr;
            Host.List();
        }
        return;
    }
    if (Shelf.Pane == EPane::Detach)
    {
        if (Host.Check(Book.Detach(Page.Id, Shelf.Scope(), Focus)) && Host.OpenPage(Page.Id))
            ShowGuidePage();
        return;
    }
    if (Key == EKeys::S)
    {
        Simulation.Render();
        const FString File = Simulation.Export();
        if (File.IsEmpty())
            Host.Status = TEXT("Unsaved. Your current world is still open.");
        else
        {
            LastKeep = Simulation.Frame.Tick;
            Host.Status = BindGuideSave(File) ? TEXT("Manual save linked to this world.") : TEXT("World saved. Link unavailable.");
            if (bLibrary)
            {
                Seas = Simulation.Library();
                SeaIndex = 0;
            }
        }
    }
    else if (Key == EKeys::L)
        FindGuideSave();
    else if (Key == EKeys::V)
        RevisitGuide(true);
    else if (Key == EKeys::Delete && Shelf.All)
        Shelf.Pane = EPane::Remove;
    else if (Key == EKeys::X)
        Shelf.Pane = EPane::Detach;
    else if (Key == EKeys::Up || Key == EKeys::Down)
    {
        const int32 To = Shelf.Index + (Key == EKeys::Up ? -1 : 1);
        if (Host.Check(Book.Move(Page.Id, Shelf.Scope(), Focus, To)) && Host.OpenPage(Page.Id, Focus))
            ShowGuidePage();
    }
    else
    {
        auto Draft = Page.Text;
        if (Key == EKeys::F)
            Draft.Starred = !Draft.Starred;
        if (Key == EKeys::A)
            Draft.Archived = !Draft.Archived;
        if (Key == EKeys::O)
            Draft.Closed = !Draft.Closed;
        if (Host.Check(Book.Edit(Page.Id, Shelf.Scope(), Draft)))
        {
            Page.Text = std::move(Draft);
            Shelf.RefreshWatch(Book);
            Host.Status = TEXT("Saved on this device.");
        }
    }
}

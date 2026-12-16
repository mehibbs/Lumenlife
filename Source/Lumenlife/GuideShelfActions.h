#pragma once

#include "GuideShelf.h"
#include "InputCoreTypes.h"

namespace LumeGuide
{
struct FChoice
{
    FKey Key;
    const TCHAR* Hint;
    const TCHAR* Label;
    bool Enabled;
};

// Pointer and keyboard invoke exactly the same enabled actions.
inline TArray<FChoice> Choices(const FShelf& Shelf, bool CanLoad, bool HasPhoto)
{
    TArray<FChoice> Items;
    const auto Add = [&](FKey Key, const TCHAR* Hint, const TCHAR* Text, bool Enabled = true)
    {
        Items.Add({Key, Hint, Text, Enabled});
    };
    const bool Here = !Shelf.All && Shelf.Here.Tick >= 0;
    const bool Live = Here && Shelf.Here.Tick == Shelf.Here.Present;
    const auto* Entry = Shelf.Entry();
    const auto& Text = Shelf.Page.Text;
    switch (Shelf.Pane)
    {
    case EPane::List:
        Add(EKeys::Up, TEXT("Up"), TEXT("Previous"), Shelf.Row > 0 || Shelf.Query.Offset > 0);
        Add(EKeys::Down, TEXT("Down"), TEXT("Next"), Shelf.Row + 1 < Shelf.Size() || Shelf.Rows.size() == ShelfLimit);
        Add(EKeys::F, TEXT("F"), TEXT("Search"));
        Add(EKeys::Q, TEXT("Q"), Shelf.Query.Questions ? TEXT("Any topic") : TEXT("Questions"));
        Add(EKeys::R, TEXT("R"), Shelf.Query.IncludeArchived ? TEXT("Hide archive") : TEXT("Show archive"));
        Add(EKeys::A, TEXT("A"), Shelf.All ? TEXT("This world") : TEXT("All pages"), CanLoad);
        Add(EKeys::B, TEXT("B"), Shelf.NextSubject().Kind == ESubject::Piece ? TEXT("Use frond")
            : Shelf.NextSubject().Kind == ESubject::Event ? TEXT("Use event")
            : Shelf.NextSubject().Kind == ESubject::Life ? TEXT("Use life") : TEXT("Use place"),
            Here && Shelf.NextSubject().Kind != Shelf.Subject.Kind);
        Add(EKeys::N, TEXT("N"), Shelf.Subject.Kind == ESubject::Piece ? TEXT("Keep frond")
            : Shelf.Subject.Kind == ESubject::Place ? TEXT("Keep place")
            : Shelf.Subject.Kind == ESubject::Life ? TEXT("Keep life") : TEXT("Keep event"), Here && Shelf.HasSubject());
        Add(EKeys::Enter, TEXT("Enter"), TEXT("Open"), Shelf.Size() > 0);
        Add(EKeys::T, TEXT("T"), TEXT("Ask"), Live);
        break;
    case EPane::Detail:
        Add(EKeys::Left, TEXT("Left"), TEXT("Previous"), Shelf.Index > 0);
        Add(EKeys::Right, TEXT("Right"), TEXT("Next"), Shelf.Index + 1 < Shelf.Entries());
        Add(EKeys::K, TEXT("K"), TEXT("Add here"), Here && Shelf.HasSubject());
        Add(EKeys::P, TEXT("P"), TEXT("Add photo"), Live && Entry && Shelf.CurrentFrame(*Entry) && !HasPhoto);
        Add(EKeys::Enter, TEXT("Enter"), TEXT("Photo"), HasPhoto);
        Add(EKeys::T, TEXT("T"), TEXT("Title"), Live || Shelf.All);
        Add(EKeys::N, TEXT("N"), TEXT("Note"), Live || Shelf.All);
        Add(EKeys::Q, TEXT("Q"), Text.Question.empty() ? TEXT("Question") : TEXT("Checks"),
            Live || Shelf.All || !Text.Question.empty());
        Add(EKeys::M, TEXT("M"), TEXT("More"));
        break;
    case EPane::Checks:
    {
        const bool Watching = Shelf.Watched != FId{};
        const auto* Last = Shelf.QuestionEntry();
        const bool Eligible = Live && Last && !Text.Closed && !Text.Archived && !Text.Question.empty()
            && Last->Subject.Kind != ESubject::Event
            && (Last->Subject.Kind != ESubject::Life || !Last->Actor.Death);
        Add(EKeys::Q, TEXT("Q"), TEXT("Edit"), Live || Shelf.All);
        Add(EKeys::W, TEXT("W"), Watching ? TEXT("Stop watch") : TEXT("Watch this"), Watching || Eligible);
        Add(EKeys::C, TEXT("C"), TEXT("Check now"), Watching && Last && Last->Tick < Shelf.Here.Tick);
        Add(EKeys::O, TEXT("O"), Text.Closed ? TEXT("Reopen") : TEXT("Answered"), Live || Shelf.All);
        break;
    }
    case EPane::Tools:
        Add(EKeys::S, TEXT("S"), TEXT("Save world"), Live);
        Add(EKeys::L, TEXT("L"), TEXT("Find save"), CanLoad);
        Add(EKeys::V, TEXT("V"), TEXT("Revisit"), Here && Entry);
        Add(EKeys::F, TEXT("F"), Text.Starred ? TEXT("Unstar") : TEXT("Star"), Live || Shelf.All);
        Add(EKeys::A, TEXT("A"), Text.Archived ? TEXT("Unarchive") : TEXT("Archive"), Live || Shelf.All);
        Add(EKeys::O, TEXT("O"), Text.Closed ? TEXT("Reopen") : TEXT("Answered"),
            !Text.Question.empty() && (Live || Shelf.All));
        Add(EKeys::Up, TEXT("Up"), TEXT("Earlier"), (Live || Shelf.All) && Shelf.Index > 0);
        Add(EKeys::Down, TEXT("Down"), TEXT("Later"), (Live || Shelf.All) && Shelf.Index + 1 < Shelf.Entries());
        Add(EKeys::X, TEXT("X"), TEXT("Detach"), Entry && (Live || Shelf.All));
        Add(EKeys::Delete, TEXT("Del"), TEXT("Delete page"), Shelf.All);
        Add(EKeys::I, TEXT("I"), TEXT("Make a film"), Entry != nullptr);
        break;
    case EPane::Load:
        Add(EKeys::Enter, TEXT("Enter"), TEXT("Open save"));
        break;
    case EPane::Remove:
    case EPane::Detach:
        Add(EKeys::Enter, TEXT("Enter"), Shelf.Pane == EPane::Remove ? TEXT("Delete page") : TEXT("Detach"));
        break;
    default:
        break;
    }
    Add(EKeys::Escape, TEXT("Esc"), Shelf.Pane == EPane::List ? TEXT("Return") : TEXT("Back"));
    return Items;
}
}

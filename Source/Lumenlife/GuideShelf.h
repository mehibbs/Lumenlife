#pragma once

#include "FieldGuide.h"
#include <algorithm>

namespace LumeGuide
{
enum class EPane { List, Detail, Tools, Photo, Visit, Remove, Detach, Load, Checks };
enum class EField { None, Search, Title, Note, Question, Ask };

inline FSubject GuidePlace(const LumeWatch::FView& View)
{
    return {ESubject::Place, 0, View.Aim.X / 10., View.Aim.Y / 10.};
}

// Draw a single-line preview. Leave the original UTF-8 text intact for
// the editor and never cut a multibyte character in half.
inline std::string Preview(const std::string& Text, unsigned Limit)
{
    std::string Result;
    unsigned Count = 0;
    for (unsigned char Byte : Text)
    {
        if ((Byte & 0xc0) != 0x80 && Count++ == Limit)
            return Result + "…";
        Result.push_back(Byte < 32 ? ' ' : char(Byte));
    }
    return Result;
}

// A shelf is a single visible projection. No previous source's text,
// pictures or search results survive a change of scope.
struct FShelf
{
    static constexpr int RowsPerView = 4;
    EPane Pane = EPane::List;
    FView Here;
    FSubject Subject;
    int Life = 0;
    int Piece = 0;
    int Event = -1;
    FId Watched{};
    FLens Lens;
    FQuery Query;
    bool All = false;
    std::vector<FSummary> Rows;
    int Row = 0;
    FPage Page;
    int Index = 0;
    EField Field = EField::None;
    std::string Draft;

    const FView* Scope() const { return All ? nullptr : &Here; }
    int FirstRow() const { return Row / RowsPerView * RowsPerView; }
    int Size() const { return int(Rows.size()); }
    int Entries() const { return int(Page.Entries.size()); }
    const FEntry* Entry() const
    {
        return Index >= 0 && Index < Entries() ? &Page.Entries[Index] : nullptr;
    }

    const FEntry* QuestionEntry() const
    {
        return Watched == FId{} ? Entry() : Page.Find(Watched);
    }

    bool HasSubject() const
    {
        return (Subject.Kind != ESubject::Piece && Subject.Kind != ESubject::Life) || Subject.Key > 0;
    }

    // Only offer identities verified in the parked view. A missing frond
    // never silently becomes a life with the same serial or a new placement.
    FSubject NextSubject() const
    {
        if (Subject.Kind == ESubject::Life && Event >= 0)
            return {ESubject::Event, Event};
        if ((Subject.Kind == ESubject::Life || Subject.Kind == ESubject::Event) && Piece)
            return {ESubject::Piece, Piece};
        if (Subject.Kind == ESubject::Place && Life)
            return {ESubject::Life, Life};
        if (Subject.Kind == ESubject::Place && Piece)
            return {ESubject::Piece, Piece};
        return GuidePlace(Lens.Orbit);
    }

    template<class TBook>
    void RefreshWatch(const TBook& Book)
    {
        Watched = All ? FId{} : Book.Watching(Page.Id, Here);
    }

    template<class TBook>
    EResult ToggleWatch(TBook& Book)
    {
        if (All || !Entry())
            return EResult::Invalid;
        if (Watched != FId{})
        {
            Book.Stop(Page.Id);
            Watched = {};
            return EResult::Ok;
        }
        const auto Result = Book.Watch(Page.Id, Entry()->Id, Here);
        RefreshWatch(Book);
        return Result;
    }

    bool CurrentFrame(const FEntry& Item) const
    {
        return !All && Item.Frame == Here.Tick && Item.Cursor == Here.Cursor
            && Item.Checkpoint == Here.Checkpoint && Item.Checkpoint != FHash{};
    }

    bool CanVisit(const FEntry& Item, int Oldest) const
    {
        return !All && Item.Frame >= Oldest && Item.Frame <= Here.Cutoff
            && Item.Cursor <= Here.Cursor && Item.Known <= Here.Cutoff;
    }

    template<class TBook>
    EResult List(TBook& Book, FId Prefer = {})
    {
        Pane = EPane::List;
        Page = {};
        Watched = {};
        Index = 0;
        Rows.clear();
        Row = 0;
        auto Result = Book.Shelf(Scope(), Query, Rows);
        if (Result != EResult::Ok)
            return Result;
        for (int I = 0; I < Size(); ++I)
            if (Rows[I].Id == Prefer)
                Row = I;
        return EResult::Ok;
    }

    template<class TBook>
    EResult Step(TBook& Book, int Direction)
    {
        if (Row + Direction >= Size() && Rows.size() == ShelfLimit)
        {
            Query.Offset += ShelfLimit;
            const auto Result = List(Book);
            if (Result == EResult::Ok && !Rows.empty())
                return Result;
            Query.Offset -= ShelfLimit;
            List(Book);
            Row = std::max(0, Size() - 1);
            return Result;
        }
        if (Row + Direction < 0 && Query.Offset >= ShelfLimit)
        {
            Query.Offset -= ShelfLimit;
            const auto Result = List(Book);
            Row = std::max(0, Size() - 1);
            return Result;
        }
        Row = std::clamp(Row + Direction, 0, std::max(0, Size() - 1));
        return EResult::Ok;
    }

    template<class TBook>
    EResult Read(TBook& Book, FId Id, FId Focus = {})
    {
        FPage Next;
        const auto Result = Book.Read(Id, Scope(), Next);
        if (Result != EResult::Ok)
            return Result;
        Page = std::move(Next);
        RefreshWatch(Book);
        Pane = EPane::Detail;
        Index = std::max(0, Entries() - 1);
        for (int I = 0; I < Entries(); ++I)
            if (Page.Entries[I].Id == Focus)
                Index = I;
        return EResult::Ok;
    }

    template<class TBook, class TClock>
    EResult Keep(TBook& Book, const TClock& Clock, bool NewPage, FId& Id, FId& Kept)
    {
        if (All || !HasSubject() || Here.Tick < 0 || Here.Cutoff != Here.Tick || (!NewPage && Page.Id == FId{}))
            return EResult::Stale;
        Id = NewPage ? FId{} : Page.Id;
        Kept = {};
        // The repository recognises repeated requests by frame, lens and subject.
        return Book.Keep(Clock, Here, Subject, Lens, Id, Kept);
    }

    void BeginEdit(EField Kind)
    {
        Field = Kind;
        if (Kind == EField::Ask)
            Draft.clear();
        else if (Kind == EField::Search)
            Draft = Query.Search;
        else if (Kind == EField::Title)
            Draft = Page.Text.Title;
        else if (Kind == EField::Question)
            Draft = Page.Text.Question;
        else
            Draft = Page.Text.Note;
    }

    template<class TBook>
    EResult Apply(TBook& Book)
    {
        if (Field == EField::None)
            return EResult::Invalid;
        if (Field == EField::Ask)
        {
            if (All || Here.Tick != Here.Present || Draft.empty())
                return EResult::Invalid;
            FEdit Question;
            Question.Question = Draft;
            FId Id{};
            const auto Result = Book.Create(Here, Question, Id);
            return Result == EResult::Ok ? Read(Book, Id) : Result;
        }
        if (Field == EField::Search)
        {
            Query.Search = Draft;
            Query.Offset = 0;
            return List(Book);
        }
        auto Text = Page.Text;
        if (Field == EField::Title)
            Text.Title = Draft;
        else if (Field == EField::Note)
            Text.Note = Draft;
        else
        {
            Text.Question = Draft;
            Text.Closed = false;
        }
        const auto Result = Book.Edit(Page.Id, Scope(), Text);
        if (Result == EResult::Ok)
        {
            Page.Text = std::move(Text);
            RefreshWatch(Book);
        }
        return Result;
    }
};
}

#include "FieldGuideStorage.h"
#include <cassert>
#include <cstdio>
#include <limits>

using namespace LumeGuide;
using namespace LumeGuide::Storage;
namespace fs = std::filesystem;

// Portable C++17 test. Link only FieldGuide, FieldGuideStorage,
// FieldGuideFormat and FieldGuideMedia. No game, renderer or SDK required.
int main()
{
    FPage Original;
    Original.Id = NewId();
    Original.World = {NewId(), 120001, 3, 709, 1, EOrigin::Sea};
    Original.Saved = 1;
    Original.Revision = 1;
    Original.Text.Question = "Are there any visitors?";
    assert(Hex(Digest("abc", 3)) == "ba7816bf8f01cfea414140de5dae2223b00361a396177a9cb410ff61f20015ad");
    const auto Multi = "abcdbcdecdefdefgefghfghighijhijkijkljklmklmnlmnomnopnopq";
    assert(Hex(Digest(Multi, 56)) == "248d6a61d20638b8e5c026930c3e6039a33ce45964ff2167f6ecedd419db06c1");
    assert(!ValidText("\xc0\x80", 32) && !ValidText("\xed\xa0\x80", 32));
    assert(!ValidText("\xf4\x90\x80\x80", 32) && !ValidText("\xe1\x80", 32));
    const auto Saved = fs::absolute("Storage-" + Hex(Original.Id));
    FGuide Book(Saved, false, Original.World.Schema);
    assert(Book.Prepare() == EResult::Ok);
    const auto Root = Saved / "FieldGuide1";
    const auto File = Root / (Hex(Original.Id) + ".page");
    const auto Prior = Root / (Hex(Original.Id) + ".prior");
    auto Page = Original;
    Page.Revision = 1;
    const auto Bytes = EncodePage(Page);
    assert(Commit(File, Bytes) == EResult::Ok);
    const auto Alias = Root / "alias";
    std::error_code Error;
    fs::create_hard_link(File, Alias, Error);
    if (!Error)
    {
        FBytes Rejected;
        assert(ReadFileBytes(Alias, MaxManifest, Rejected) == EResult::Corrupt && Rejected.empty());
        fs::remove(Alias);
    }
    FPage Read;
    assert(Book.Read(Page.Id, nullptr, Read) == EResult::Ok && Read.Revision == 1);
    Page.Text.Title = "Long ago 🌊";
    Page.Text.Note = std::string(4096, 'a');
    assert(Book.Edit(Page.Id, nullptr, Page.Text) == EResult::Ok);
    assert(Book.Read(Page.Id, nullptr, Read) == EResult::Ok && Read.Text.Note == Page.Text.Note);
    assert(Read.Text.Title == Page.Text.Title && Read.Revision == 2);
    Page.Text.Note += 'b';
    assert(Book.Edit(Page.Id, nullptr, Page.Text) == EResult::Invalid);
    assert(Book.Read(Page.Id, nullptr, Read) == EResult::Ok && Read.Revision == 2);
    FBytes Second;
    assert(ReadFileBytes(Prior, MaxManifest, Second) == EResult::Ok);
    for (std::size_t At = 0; At < Second.size(); ++At)
    {
        FBytes Partial(Second.begin(), Second.begin() + At);
        assert(DecodePage(Partial, Read) != EResult::Ok);
    }
    // A blocked temporary path cannot erase either good slot.
    auto Part = File;
    Part += ".part";
    fs::create_directory(Part);
    assert(Book.Edit(Page.Id, nullptr, {}) == EResult::Unsaved);
    assert(Book.Read(Page.Id, nullptr, Read) == EResult::Ok && Read.Revision == 2);
    fs::remove(Part);
    assert(Commit(Part, Bytes) == EResult::Ok);
    assert(Book.Read(Page.Id, nullptr, Read) == EResult::Ok && Read.Revision == 2);
    Second.back() ^= 1;
    assert(Commit(Prior, Second, true) == EResult::Ok);
    assert(Book.Read(Page.Id, nullptr, Read) == EResult::Ok && Read.Revision == 1);
    assert(Book.Edit(Page.Id, nullptr, {}) == EResult::Ok);
    Second[4] = 2;
    assert(Commit(Prior, Second, true) == EResult::Ok);
    assert(Book.Read(Page.Id, nullptr, Read) == EResult::Incompatible);
    assert(Book.Edit(Page.Id, nullptr, {}) == EResult::Incompatible);
    for (unsigned Index = 0; Index <= ShelfLimit; ++Index)
    {
        FPage Next = Original;
        Next.Id = NewId();
        Next.Saved += Index;
        assert(Commit(Root / (Hex(Next.Id) + ".page"), EncodePage(Next)) == EResult::Ok);
    }
    std::vector<FSummary> Shelf;
    FQuery Query;
    assert(Book.Shelf(nullptr, Query, Shelf) == EResult::Ok && Shelf.size() == ShelfLimit);
    assert(Shelf.front().Saved == ShelfLimit + 1);
    Query.Offset = ShelfLimit;
    assert(Book.Shelf(nullptr, Query, Shelf) == EResult::Ok && Shelf.size() == 1 && Shelf.front().Saved == 1);
    FLens Invalid;
    Invalid.Position[0] = std::numeric_limits<double>::quiet_NaN();
    assert(!ValidLens(Invalid));
    auto Bad = Original;
    Bad.Text.Question = std::string("a\0b", 3);
    assert(!ValidPage(Bad));
    assert(!ValidImage(INT32_MAX, 100) && !ValidImage(3841, 2160));
    assert(ValidImage(3840, 2160));
    std::puts("PASS SHA-256 vectors, text bounds, invalid lens, truncation, blocked writes, recovery and downgrade");
}

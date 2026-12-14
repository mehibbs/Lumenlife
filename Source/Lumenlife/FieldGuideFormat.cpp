#include "FieldGuideStorage.h"
#include <cstring>
#include <type_traits>

namespace LumeGuide::Storage
{
namespace
{
// Version 1 uses the game's little-endian 32-bit integers and IEEE floats.
// Only named fields enter the file. Never persist padding or native structs.
static_assert(sizeof(int) == 4 && sizeof(double) == 8 && sizeof(float) == 4);
constexpr unsigned PageMagic = 0x45474150;
constexpr unsigned LinkMagic = 0x4b4e494c;
constexpr unsigned Format = 1;

struct FCodec
{
    FBytes& Bytes;
    bool Reading;
    std::size_t At = 0;
    bool Good = true;

    void Copy(void* Data, std::size_t Size)
    {
        auto* Start = static_cast<std::uint8_t*>(Data);
        if (!Reading)
            Bytes.insert(Bytes.end(), Start, Start + Size);
        else if (Good && Size <= Bytes.size() - At)
            std::memcpy(Start, Bytes.data() + At, Size);
        else
            Good = false;
        if (Good)
            At += Size;
    }

    template<class T> void Field(T& Item)
    {
        if constexpr (std::is_enum_v<T> || std::is_same_v<T, bool>)
        {
            int Value = int(Item);
            Copy(&Value, sizeof Value);
            if constexpr (std::is_same_v<T, bool>)
                Good = Good && (Value == 0 || Value == 1);
            if (Reading)
                Item = static_cast<T>(Value);
        }
        else
        {
            static_assert(std::is_arithmetic_v<T>);
            Copy(&Item, sizeof Item);
        }
    }

    template<class T, std::size_t N> void Field(std::array<T, N>& Items)
    {
        static_assert(std::is_arithmetic_v<T>);
        Copy(Items.data(), N * sizeof(T));
    }

    void Field(std::string& String)
    {
        unsigned Size = unsigned(String.size());
        Field(Size);
        if (!Good || Size > 4096)
        {
            Good = false;
            return;
        }
        if (Reading)
            String.resize(Size);
        Copy(String.data(), Size);
    }

    template<class... T> void operator()(T&... Values)
    {
        (Field(Values), ...);
    }

    void Life(FLife& Row)
    {
        (*this)(Row.Id, Row.Birth, Row.Entered, Row.Parent, Row.Root, Row.Death);
    }

    void Lens(FLens& Camera)
    {
        auto& Orbit = Camera.Orbit;
        (*this)(Orbit.Aim.X, Orbit.Aim.Y, Orbit.Aim.Z, Orbit.Distance, Orbit.Heading, Orbit.Altitude,
                Orbit.Fov, Orbit.Shift, Orbit.Radius, Orbit.Shot, Camera.Position, Camera.Rotation,
                Camera.Fov, Camera.FocalDistance, Camera.Aperture, Camera.ExposureBias, Camera.Gain);
    }

    void World(FWorld& Origin)
    {
        (*this)(Origin.Lineage, Origin.Schema, Origin.Rules, Origin.Seed, Origin.Era, Origin.Origin);
    }

    void Record(FPage& Page)
    {
        auto& Text = Page.Text;
        World(Page.World);
        (*this)(Page.Id, Page.Revision, Page.Saved, Page.Edited, Text.Title, Text.Question, Text.Note,
                Text.Starred, Text.Archived, Text.Closed);
        unsigned Count = unsigned(Page.Entries.size());
        Field(Count);
        if (!Good || Count > PageLimit)
        {
            Good = false;
            return;
        }
        if (Reading)
            Page.Entries.resize(Count);
        for (auto& Entry : Page.Entries)
        {
            auto& Target = Entry.Subject;
            (*this)(Entry.Id, Target.Kind, Target.Key, Target.X, Target.Y, Target.Place,
                    Entry.Tick, Entry.Frame, Entry.Known, Entry.CheckedAfter, Entry.Saved, Entry.Cursor,
                    Entry.Method, Entry.Checkpoint);
            Lens(Entry.Lens);
            Life(Entry.Actor);
            Life(Entry.Other);
            Life(Entry.Mover);
            auto& Image = Entry.Picture;
            (*this)(Entry.Born, Entry.Revision, Entry.Placed, Entry.HeldSince, Entry.Pair,
                    Entry.Beat, Entry.Value, Entry.Occupants, Image.Digest, Image.Width, Image.Height,
                    Image.Known, Image.Pending);
        }
    }

    void Record(FSave& Save)
    {
        World(Save.World);
        (*this)(Save.Tick, Save.Checkpoint, Save.Digest, Save.Leaf);
    }
};

template<class T> FBytes Encode(unsigned Magic, T& Item)
{
    FBytes Bytes;
    FCodec Writer{Bytes, false};
    unsigned Version = Format;
    Writer(Magic, Version);
    Writer.Record(Item);
    if (!Writer.Good || Bytes.size() + sizeof(FHash) > MaxManifest)
        return {};
    auto Hash = Digest(Bytes.data(), Bytes.size());
    Writer.Field(Hash);
    return Bytes;
}

template<class T> EResult Decode(FBytes& Bytes, unsigned Expected, T& Out)
{
    if (Bytes.size() < 8 + sizeof(FHash) || Bytes.size() > MaxManifest)
        return EResult::Corrupt;
    FCodec Reader{Bytes, true};
    unsigned Magic = 0;
    unsigned Version = 0;
    Reader(Magic, Version);
    if (Magic != Expected)
        return EResult::Corrupt;
    if (Version != Format)
        return EResult::Incompatible;
    auto Hash = Digest(Bytes.data(), Bytes.size() - sizeof(FHash));
    if (!std::equal(Hash.begin(), Hash.end(), Bytes.end() - Hash.size()))
        return EResult::Corrupt;
    Reader.Record(Out);
    return Reader.Good && Reader.At + Hash.size() == Bytes.size() ? EResult::Ok : EResult::Corrupt;
}

bool ValidLife(const FLife& Life, int At)
{
    if (Life.Id == 0)
        return !Life.Birth && !Life.Entered && !Life.Root && !Life.Parent && !Life.Death;
    return Life.Id > 0 && Life.Entered >= 0 && Life.Entered <= At && Life.Birth <= Life.Entered
        && Life.Parent >= 0 && Life.Parent < Life.Id && Life.Root > 0
        && (Life.Parent ? Life.Root <= Life.Parent : Life.Root == Life.Id)
        && (!Life.Death || (Life.Death > Life.Entered && Life.Death <= At));
}

bool ValidEntry(const FEntry& E)
{
    const auto& S = E.Subject;
    const auto& Photo = E.Picture;
    if (E.Id == FId{} || !E.Saved || E.Tick < 0 || E.Frame < E.Tick || E.Known < E.Frame
        || E.CheckedAfter < -1 || E.CheckedAfter >= E.Tick
        || !(E.Cursor >= E.Frame && E.Cursor < double(E.Frame) + 1)
        || E.Checkpoint == FHash{} || !ValidLens(E.Lens)
        || (E.Method != EMethod::Live && E.Method != EMethod::Replay)
        || !ValidLife(E.Actor, E.Tick) || !ValidLife(E.Other, E.Tick) || !ValidLife(E.Mover, E.Placed))
        return false;
    if (Photo.Digest == FHash{})
    {
        if (Photo.Width || Photo.Height || (Photo.Pending ? Photo.Known < E.Known : Photo.Known != 0))
            return false;
    }
    else if (Photo.Pending || Photo.Known < E.Known || !ValidImage(Photo.Width, Photo.Height))
        return false;
    if (S.Kind != ESubject::Piece && (E.Born || E.Revision || E.Placed || E.HeldSince || E.Pair || E.Mover.Id))
        return false;
    if (S.Kind != ESubject::Event && (E.Beat || E.Value != 0 || E.Frame != E.Tick))
        return false;
    if (S.Kind != ESubject::Place && (E.Occupants || S.Place != FId{} || S.X != 0 || S.Y != 0))
        return false;
    switch (S.Kind)
    {
    case ESubject::Life:
        return S.Key > 0 && S.Key == E.Actor.Id && !E.Other.Id;
    case ESubject::Event:
        return S.Key >= 0 && S.Key < 512 && E.Beat >= 1 && E.Beat <= 8 && E.Actor.Id && std::isfinite(E.Value);
    case ESubject::Piece:
        return S.Key >= 1 && S.Key <= 192 && E.Born >= 0 && E.Born <= E.Tick && E.Revision >= 0
            && (E.Revision ? E.Placed >= E.Born && E.Placed <= E.Tick && E.Mover.Id : !E.Placed && !E.Mover.Id)
            && (E.Actor.Id ? E.HeldSince >= E.Born && E.HeldSince <= E.Tick && !E.Actor.Death : !E.HeldSince && !E.Pair)
            && E.Pair >= 0 && E.Pair <= 4;
    case ESubject::Place:
        return !S.Key && S.Place != FId{} && S.X >= 0 && S.X <= 1800 && S.Y >= 0 && S.Y <= 1170
            && !E.Actor.Id && !E.Other.Id && E.Occupants >= 0 && E.Occupants <= 256;
    }
    return false;
}

bool ValidWorld(const FWorld& World)
{
    return World.Lineage != FId{} && World.Schema && World.Rules && World.Era > 0
        && (World.Origin == EOrigin::Sea || World.Origin == EOrigin::Example);
}
}

bool ValidText(const std::string& Text, std::size_t Limit)
{
    if (Text.size() > Limit)
        return false;
    unsigned Remaining = 0;
    unsigned Lower = 0x80;
    unsigned Upper = 0xbf;
    for (unsigned char Byte : Text)
    {
        if (Remaining)
        {
            if (Byte < Lower || Byte > Upper)
                return false;
            --Remaining;
            Lower = 0x80;
            Upper = 0xbf;
        }
        else if (Byte < 0x80)
        {
            if ((Byte < 32 && Byte != '\n' && Byte != '\r' && Byte != '\t') || Byte == 127)
                return false;
        }
        else
        {
            if (Byte < 0xc2 || Byte > 0xf4)
                return false;
            Remaining = Byte < 0xe0 ? 1 : Byte < 0xf0 ? 2 : 3;
            // Reject overlong forms, surrogates and values above U+10FFFF.
            Lower = Byte == 0xe0 ? 0xa0 : Byte == 0xf0 ? 0x90 : 0x80;
            Upper = Byte == 0xed ? 0x9f : Byte == 0xf4 ? 0x8f : 0xbf;
        }
    }
    return !Remaining;
}

bool ValidLens(const FLens& Lens)
{
    double Norm = 0;
    for (double Component : Lens.Rotation)
        Norm += Component * Component;
    for (double Coordinate : Lens.Position)
        if (!(std::abs(Coordinate) <= 1e8))
            return false;
    return std::abs(Norm - 1) < 1e-4 && Lens.Orbit.Valid()
        && Lens.Orbit.Shot >= LumeWatch::EShot::Close && Lens.Orbit.Shot <= LumeWatch::EShot::Shore
        && Lens.Fov > 0 && Lens.Fov < 180 && Lens.FocalDistance >= 0 && Lens.FocalDistance <= 1e8
        && Lens.Aperture > 0 && Lens.Aperture <= 128 && std::abs(Lens.ExposureBias) <= 64
        && Lens.Gain >= 0 && Lens.Gain <= 100;
}

bool SameLens(const FLens& A, const FLens& B)
{
    FBytes Left;
    FBytes Right;
    auto First = A;
    auto Second = B;
    FCodec{Left, false}.Lens(First);
    FCodec{Right, false}.Lens(Second);
    return Left == Right;
}

bool SameFrame(const FView& A, const FView& B)
{
    return A.World.Same(B.World) && A.Run == B.Run && A.Present == B.Present
        && A.Tick == B.Tick && A.Cutoff == B.Cutoff && A.Cursor == B.Cursor
        && A.Method == B.Method && A.Checkpoint == B.Checkpoint;
}

bool ValidImage(int Width, int Height)
{
    return Width > 0 && Height > 0 && Width <= 8192 && Height <= 8192 && Width * Height <= int(MaxImage / 4);
}

bool ValidPage(const FPage& Page)
{
    if (!ValidWorld(Page.World) || Page.Id == FId{} || !Page.Revision || !Page.Saved || Page.Edited < 0
        || Page.Entries.size() > PageLimit || !ValidText(Page.Text.Title, 256)
        || !ValidText(Page.Text.Question, 512) || !ValidText(Page.Text.Note, 4096))
        return false;
    for (const auto& Entry : Page.Entries)
        if (!ValidEntry(Entry) || Page.Find(Entry.Id) != &Entry)
            return false;
    return true;
}

FBytes EncodePage(FPage& Page)
{
    return Encode(PageMagic, Page);
}

EResult DecodePage(FBytes& Bytes, FPage& Out)
{
    auto Result = Decode(Bytes, PageMagic, Out);
    return Result == EResult::Ok && !ValidPage(Out) ? EResult::Corrupt : Result;
}

FBytes EncodeSave(FSave& Save)
{
    return Encode(LinkMagic, Save);
}

EResult DecodeSave(FBytes& Bytes, FSave& Out)
{
    const auto Result = Decode(Bytes, LinkMagic, Out);
    if (Result != EResult::Ok)
        return Result;
    return ValidWorld(Out.World) && Out.World.Origin == EOrigin::Sea && Out.Tick >= 0
        && Out.Checkpoint != FHash{} && Out.Digest != FHash{} ? EResult::Ok : EResult::Corrupt;
}
}

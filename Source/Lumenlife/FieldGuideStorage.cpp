#include "FieldGuideStorage.h"
#include <cstdio>
#include <cstring>
#include <fstream>
#include <random>
#if defined(_WIN32)
#include <io.h>
#else
#include <unistd.h>
#endif

namespace LumeGuide::Storage
{
namespace fs = std::filesystem;

FId NewId()
{
    std::random_device Random;
    return {Random(), Random(), Random(), Random()};
}

namespace
{
using Word = std::uint32_t;

Word Rotate(Word Value, unsigned Shift)
{
    return (Value >> Shift) | (Value << (32 - Shift));
}

// SHA-256, FIPS 180-4. Work on one block at a time, including the padding,
// so verifying a photo doesn't allocate a second full-size copy.
void Compress(Word (&State)[8], const std::uint8_t* Block)
{
    static constexpr Word Constants[] = {
        0x428a2f98,0x71374491,0xb5c0fbcf,0xe9b5dba5,0x3956c25b,0x59f111f1,0x923f82a4,0xab1c5ed5,
        0xd807aa98,0x12835b01,0x243185be,0x550c7dc3,0x72be5d74,0x80deb1fe,0x9bdc06a7,0xc19bf174,
        0xe49b69c1,0xefbe4786,0x0fc19dc6,0x240ca1cc,0x2de92c6f,0x4a7484aa,0x5cb0a9dc,0x76f988da,
        0x983e5152,0xa831c66d,0xb00327c8,0xbf597fc7,0xc6e00bf3,0xd5a79147,0x06ca6351,0x14292967,
        0x27b70a85,0x2e1b2138,0x4d2c6dfc,0x53380d13,0x650a7354,0x766a0abb,0x81c2c92e,0x92722c85,
        0xa2bfe8a1,0xa81a664b,0xc24b8b70,0xc76c51a3,0xd192e819,0xd6990624,0xf40e3585,0x106aa070,
        0x19a4c116,0x1e376c08,0x2748774c,0x34b0bcb5,0x391c0cb3,0x4ed8aa4a,0x5b9cca4f,0x682e6ff3,
        0x748f82ee,0x78a5636f,0x84c87814,0x8cc70208,0x90befffa,0xa4506ceb,0xbef9a3f7,0xc67178f2
    };
    Word Schedule[64]{};
    for (int i = 0; i < 64; ++i)
        Schedule[i / 4] |= Word(Block[i]) << (24 - 8 * (i % 4));
    for (int i = 16; i < 64; ++i)
    {
        const Word x = Schedule[i - 15];
        const Word y = Schedule[i - 2];
        const Word s0 = Rotate(x, 7) ^ Rotate(x, 18) ^ (x >> 3);
        const Word s1 = Rotate(y, 17) ^ Rotate(y, 19) ^ (y >> 10);
        Schedule[i] = Schedule[i - 16] + s0 + Schedule[i - 7] + s1;
    }
    auto [a, b, c, d, e, f, g, h] = State;
    for (int i = 0; i < 64; ++i)
    {
        const Word Sum1 = Rotate(e, 6) ^ Rotate(e, 11) ^ Rotate(e, 25);
        const Word Sum0 = Rotate(a, 2) ^ Rotate(a, 13) ^ Rotate(a, 22);
        const Word t1 = h + Sum1 + ((e & f) ^ (~e & g)) + Constants[i] + Schedule[i];
        const Word t2 = Sum0 + ((a & b) ^ (a & c) ^ (b & c));
        h = g;
        g = f;
        f = e;
        e = d + t1;
        d = c;
        c = b;
        b = a;
        a = t1 + t2;
    }
    const Word Final[] = {a, b, c, d, e, f, g, h};
    for (int i = 0; i < 8; ++i)
        State[i] += Final[i];
}

std::string ToHex(const std::uint8_t* Bytes, std::size_t Count)
{
    constexpr char Alphabet[] = "0123456789abcdef";
    std::string Text;
    for (std::size_t i = 0; i < Count; ++i)
    {
        Text += Alphabet[Bytes[i] >> 4];
        Text += Alphabet[Bytes[i] & 15];
    }
    return Text;
}

bool ExactCopy(const FPath& File, const FBytes& Bytes)
{
    std::ifstream Stream(File, std::ios::binary);
    char Buffer[8192];
    for (std::size_t At = 0; At < Bytes.size(); At += sizeof Buffer)
    {
        const auto Count = std::min(sizeof Buffer, Bytes.size() - At);
        if (!Stream.read(Buffer, Count) || std::memcmp(Buffer, Bytes.data() + At, Count))
            return false;
    }
    return Stream.peek() == EOF && !Stream.bad();
}

bool Flush(const FPath& Temp, const FBytes& Bytes)
{
#if defined(_WIN32)
    std::FILE* Handle = nullptr;
    if (_wfopen_s(&Handle, Temp.c_str(), L"wbx") != 0)
        return false;
#else
    std::FILE* Handle = std::fopen(Temp.c_str(), "wbx");
    if (!Handle)
        return false;
#endif
    const bool Written = std::fwrite(Bytes.data(), 1, Bytes.size(), Handle) == Bytes.size()
        && std::fflush(Handle) == 0;
#if defined(_WIN32)
    const bool Durable = Written && _commit(_fileno(Handle)) == 0;
#else
    const bool Durable = Written && fsync(fileno(Handle)) == 0;
#endif
    return std::fclose(Handle) == 0 && Durable;
}
}

FHash Digest(const void* Data, std::size_t Size)
{
    Word State[] = {0x6a09e667,0xbb67ae85,0x3c6ef372,0xa54ff53a,0x510e527f,0x9b05688c,0x1f83d9ab,0x5be0cd19};
    const auto* Bytes = static_cast<const std::uint8_t*>(Data);
    const std::uint64_t Bits = std::uint64_t(Size) * 8;
    while (Size >= 64)
    {
        Compress(State, Bytes);
        Size -= 64;
        Bytes += 64;
    }
    std::uint8_t Tail[128]{};
    if (Size)
        std::memcpy(Tail, Bytes, Size);
    Tail[Size] = 0x80;
    const int Padded = Size < 56 ? 64 : 128;
    for (int i = 0; i < 8; ++i)
        Tail[Padded - 1 - i] = std::uint8_t(Bits >> (8 * i));
    Compress(State, Tail);
    if (Padded == 128)
        Compress(State, Tail + 64);
    FHash Hash{};
    for (int i = 0; i < 32; ++i)
        Hash[i] = std::uint8_t(State[i / 4] >> (24 - 8 * (i % 4)));
    return Hash;
}

std::string Hex(const FHash& Hash)
{
    return ToHex(Hash.data(), Hash.size());
}

std::string Hex(const FId& Id)
{
    return ToHex(reinterpret_cast<const std::uint8_t*>(Id.data()), sizeof Id);
}

bool ParseId(const FPath& File, FId& Id)
{
    const auto Text = File.stem().native();
    if (Text.size() != 2 * sizeof Id)
        return false;
    Id = {};
    auto* Bytes = reinterpret_cast<std::uint8_t*>(Id.data());
    for (std::size_t i = 0; i < Text.size(); ++i)
    {
        const auto Digit = Text[i];
        if (Digit >= '0' && Digit <= '9')
            Bytes[i / 2] = std::uint8_t(Bytes[i / 2] * 16 + Digit - '0');
        else if (Digit >= 'a' && Digit <= 'f')
            Bytes[i / 2] = std::uint8_t(Bytes[i / 2] * 16 + Digit - 'a' + 10);
        else
            return false;
    }
    return Id != FId{};
}

bool Directory(const FPath& Path)
{
    std::error_code Error;
    if (!fs::is_directory(fs::symlink_status(Path, Error)) || Error)
        return false;
    const auto Parent = fs::canonical(Path.parent_path(), Error);
    return !Error && fs::canonical(Path, Error) == Parent / Path.filename() && !Error;
}

EResult ReadFileBytes(const FPath& File, std::size_t Limit, FBytes& Out)
{
    Out.clear();
    if (!Directory(File.parent_path()))
        return EResult::Missing;
    std::error_code Error;
    const auto Status = fs::symlink_status(File, Error);
    if (Status.type() == fs::file_type::not_found)
        return EResult::Missing;
    if (Error || !fs::is_regular_file(Status) || fs::hard_link_count(File, Error) != 1 || Error)
        return EResult::Corrupt;
    const auto Size = fs::file_size(File, Error);
    if (Error || !Size || Size > Limit)
        return EResult::Corrupt;
    std::ifstream Stream(File, std::ios::binary);
    Out.resize(std::size_t(Size));
    if (Stream.read(reinterpret_cast<char*>(Out.data()), Size) && Stream.peek() == EOF && !Stream.bad())
        return EResult::Ok;
    Out.clear();
    return EResult::Corrupt;
}

EResult Commit(const FPath& File, const FBytes& Bytes, bool Replace)
{
    if (!Directory(File.parent_path()) || Bytes.empty())
        return EResult::Unsaved;
    std::error_code Error;
    const auto Type = File.extension();
    if (!Replace && (Type == ".page" || Type == ".link"))
    {
        unsigned Count = 0;
        for (fs::directory_iterator It(File.parent_path(), Error), End; !Error && It != End; It.increment(Error))
            if (It->path().extension() == Type && ++Count >= MaxRecords)
                return EResult::Full;
        if (Error)
            return EResult::Unsaved;
    }
    auto Temp = File;
    // One pending capture or export at a time, even across restarts.
    // An interrupted large write must not leak a new orphan on each retry.
    if (Type == ".bmp" || Type == ".html")
        Temp = File.parent_path() / (Type == ".bmp" ? "Capture" : "Export");
    Temp += ".part";
    // Never open a pre-existing scratch path for writing. A crash can
    // leave one ordinary temporary sibling per slot.
    if (fs::is_regular_file(fs::symlink_status(Temp, Error)))
        fs::remove(Temp, Error);
    if (Error && Error != std::errc::no_such_file_or_directory)
        return EResult::Unsaved;
    if (Flush(Temp, Bytes) && ExactCopy(Temp, Bytes))
    {
        const auto Destination = fs::symlink_status(File, Error);
        if (Destination.type() == fs::file_type::not_found || (Replace && fs::is_regular_file(Destination)))
        {
            fs::rename(Temp, File, Error);
            if (!Error)
                return EResult::Ok;
        }
    }
    if (fs::is_regular_file(fs::symlink_status(Temp, Error)))
        fs::remove(Temp, Error);
    return EResult::Unsaved;
}
}

// Compile once against the pinned release and once against the working tree.
#include "Standalone.h"
#include "LumeClock.cpp"
#include "LifeLedger.cpp"
#include "LessonMemory.cpp"
#include "SiteMemory.cpp"
#include <cstdlib>

struct FDistrictSession
{
    static const auto& Image(const FLumeClock& Clock)
    {
        return Clock.Source();
    }
};

namespace
{
    constexpr int RewindTicks = 159;
    constexpr int ContinueTicks = 480;

    void Require(bool Condition, const char* Message)
    {
        if (!Condition)
        {
            std::fprintf(stderr, "%s\n", Message);
            std::exit(1);
        }
    }

    void CheckPosition(const FLumeClock& Clock, int Tick, int Present, int Lives)
    {
        const auto& Image = FDistrictSession::Image(Clock);
        Require(Image.size() == ll_size() && ll_tick(Image.GetData()) == Tick, "Native tick or size mismatch");
        Require(Clock.Cursor() == Tick && Clock.Frame.Tick == Tick && Clock.Record().tick == Tick,
                "Cursor, frame or history mismatch");
        Require(Clock.Present() == Present && Clock.InPast() == (Tick < Present), "Live clock moved");
        Require(Clock.Ledger.Complete() && Clock.Ledger.Num() == Lives, "Incomplete life ledger");
    }

#ifdef WRITE_REFERENCE
    // The old clock only advances. No rewind or restore supplies an expected byte.
    void Capture(FLumeClock& Clock, int Tick, const char* File)
    {
        Clock.Seek(Tick);
        Clock.Render();
        CheckPosition(Clock, Tick, Tick, Clock.Record().serial);
        const auto& Image = FDistrictSession::Image(Clock);
        std::ofstream Out(File, std::ios::binary);
        Out.write(reinterpret_cast<const char*>(Image.GetData()), Image.Num());
        Out.write(reinterpret_cast<const char*>(&Clock.Record()), sizeof(LLHistory));
        Out.close();
        Require(bool(Out), "Cannot write reference snapshot");
    }

    void Generate(uint32 Seed, uint32 Rules, int Tick, int Focus)
    {
        FLumeClock Direct;
        Require(Direct.ResetRules(Seed, Rules), "Cannot start 12.9 clock");
        Capture(Direct, Tick - RewindTicks, "Past.bin");
        Capture(Direct, Tick, "Saved.bin");
        if (!Focus && !Direct.Frame.Bodies.IsEmpty())
            Focus = Direct.Frame.Bodies[0].Id;
        Direct.Frame.Focus = Focus;
        Require(!Direct.Export().IsEmpty(), "Cannot export manual save");
        const auto Saves = Direct.Library();
        Require(Saves.Num() == 1 && !Saves[0].bAuto && Saves[0].Seed == Seed && Saves[0].Rules == Rules &&
                Saves[0].Tick == Tick && Saves[0].Focus == Focus, "Unexpected manual save metadata");
        Capture(Direct, Tick + ContinueTicks, "Future.bin");
        std::printf("%u,%u,%d,%d\n", Seed, Rules, Tick, Focus);
    }
#else
    // The standalone file helper reads unmodified bytes, including embedded zeros.
    FString Read(const char* Path)
    {
        FString Data;
        Require(FFileHelper::LoadFileToString(Data, Path) && !Data.IsEmpty(), "Missing or empty file");
        return Data;
    }

    void Match(const char* Region, int Tick, const void* Actual, const char* Expected, size_t Size)
    {
        const auto* Bytes = static_cast<const char*>(Actual);
        const auto Difference = std::mismatch(Bytes, Bytes + Size, Expected);
        if (Difference.first != Bytes + Size)
        {
            std::fprintf(stderr, "tick=%d %s byte=%td\n", Tick, Region, Difference.first - Bytes);
            std::exit(2);
        }
    }

    void Compare(const FLumeClock& Clock, const FSeaSave& Save, int Tick, int Lives,
                 const char* Reference, bool Damage = false)
    {
        CheckPosition(Clock, Tick, std::max(Tick, Save.Tick), Lives);
        Require(Clock.Frame.Seed == Save.Seed && Clock.Frame.Rules == Save.Rules, "Wrong sea or rules");
        auto Expected = Read(Reference);
        Require(Expected.size() == ll_size() + sizeof(LLHistory), "Wrong reference size");
        if (Damage)
            Expected[ll_size()] ^= 1;
        Match("context", Tick, FDistrictSession::Image(Clock).GetData(), Expected.data(), ll_size());
        Match("history", Tick, &Clock.Record(), Expected.data() + ll_size(), sizeof(LLHistory));
    }

    void RejectChangedOrigin(FLumeClock& Clock, FSeaSave Bad, FString Bytes)
    {
        // Change a base64 digit and recompute the filename CRC so restore must check the payload.
        const FString Marker = "\"origin\":\"";
        const auto Start = Bytes.find(Marker);
        Require(Start != FString::npos && Start + Marker.size() < Bytes.size(), "Missing save origin");
        char& Digit = Bytes[Start + Marker.size()];
        Digit = Digit == 'A' ? 'B' : 'A';
        const auto Nonce = FGuid::NewGuid().ToString().Left(8);
        Bad.Leaf = SaveLeaf(SaveFormat(Bad.Rules)->Manual, Bad.Seed, Bad.Tick, Bad.Focus, Nonce, Bytes);
        const auto File = FPaths::Combine(SaveFolder(), Bad.Leaf);
        Require(!FS::exists(*File) && FFileHelper::SaveStringToFile(
                    Bytes, *File, FFileHelper::EEncodingOptions::ForceUTF8WithoutBOM), "Cannot stage changed origin");
        const auto Run = Clock.Ledger.RunId();
        Require(Clock.Library().Num() == 2 && !Clock.Restore(Bad) && Clock.Ledger.RunId() == Run,
                "Changed origin accepted or clock replaced");
    }

    void Verify(const char* Original, bool Damage)
    {
        // Resolve today's proof folder through the clock, independently of the writer's version.
        const FS::path Folder(*SaveFolder());
        Require(FS::create_directories(Folder), "Expected a fresh profile");
        const auto Input = Folder / FS::path(Original).filename();
        Require(FS::copy_file(Original, Input), "Cannot stage manual save");
        FLumeClock Cold;
        const auto Saves = Cold.Library();
        Require(Saves.Num() == 1 && !Saves[0].bAuto, "Expected one manual save");
        const auto& Save = Saves[0];
        Require(Cold.Restore(Save) && Cold.Frame.Focus == Save.Focus, "Restore or focus mismatch");
        const int Lives = Cold.Record().serial;
        const FString Bytes = Read(Original);
        if (Damage)
            RejectChangedOrigin(Cold, Save, Bytes);
        Compare(Cold, Save, Save.Tick, Lives, "../Reference/Saved.bin");
        if (Damage)
            Compare(Cold, Save, Save.Tick, Lives, "../Reference/Saved.bin", true);

        // The adapter starts its deterministic GUID counter afresh in each process.
        FGuid::NewGuid();
        const FString Exported = Cold.Export();
        Require(!Exported.IsEmpty() && Cold.Library().Num() == 2, "Missing distinct re-export");
        Require(Read(Input.string().c_str()) == Bytes && Read(*Exported) == Bytes, "Manual save bytes changed");

        Cold.Seek(Save.Tick - RewindTicks);
        Cold.Render();
        Compare(Cold, Save, Save.Tick - RewindTicks, Lives, "../Reference/Past.bin");
        Cold.Seek(Save.Tick);
        Cold.Render();
        Compare(Cold, Save, Save.Tick, Lives, "../Reference/Saved.bin");
        Cold.Seek(Save.Tick + ContinueTicks);
        Cold.Render();
        Compare(Cold, Save, Save.Tick + ContinueTicks, Cold.Record().serial, "../Reference/Future.bin");
    }
#endif
}

int main(int Argc, char** Argv)
{
    FCommandLine::Flags = "-LumeProof";
    Require(!FS::exists(*FPaths::ProjectSavedDir()), "Refusing an existing profile");
#ifdef WRITE_REFERENCE
    uint32 Seed = 0;
    uint32 Rules = 0;
    int Tick = 0;
    int Focus = 0;
    Require(Argc == 5 && LexTryParseString(Seed, Argv[1]) && LexTryParseString(Rules, Argv[2]) &&
            LexTryParseString(Tick, Argv[3]) && LexTryParseString(Focus, Argv[4]), "Expected seed rule tick focus");
    Generate(Seed, Rules, Tick, Focus);
#else
    const bool Damage = Argc == 3 && std::strcmp(Argv[2], "negative") == 0;
    Require(Argc == 2 || Damage, "Expected a save path and optional negative flag");
    Verify(Argv[1], Damage);
#endif
    return 0;
}

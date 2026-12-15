#include "Landfall.h"
#include "DeepTime.h"
#include "Windows/WindowsHWrapper.h"

// Only the dashboard owns the durable world. A visit borrows an immutable
// starting state and returns the live endpoint for independent verification.
struct FDeepVisit
{
    DeepTime::Packet* Packet = nullptr;
    FGuid Run;
    int32 ProofFrames = 0;
    bool Test = false;

    ~FDeepVisit()
    {
        if (Packet) ::UnmapViewOfFile(Packet);
    }

    bool Connect(const FString& Ticket)
    {
        FGuid Id;
        if (!FGuid::ParseExact(Ticket, EGuidFormats::Digits, Id)) return false;
        const FString Name = TEXT("Local\\Lume140-") + Ticket;
        HANDLE Mapping = ::OpenFileMappingW(FILE_MAP_WRITE, false, *Name);
        if (!Mapping) return false;
        Packet = static_cast<DeepTime::Packet*>(::MapViewOfFile(Mapping, FILE_MAP_WRITE, 0, 0, DeepTime::MapBytes));
        ::CloseHandle(Mapping);
        return Packet && FPlatformAtomics::InterlockedCompareExchange(&Packet->Status,
            DeepTime::Opening, DeepTime::Offered) == DeepTime::Offered;
    }

    bool Restore(FLumeClock& Clock)
    {
        auto& P = *Packet;
        const LLHistory& H = P.History;
        if (P.Schema != DeepTime::Version || P.ContextBytes != ll_size() || P.ContextBytes > 3000000 ||
            P.Seed != Clock.Frame.Seed || P.Start < 0 || P.Start > DeepTime::MaxTicks ||
            H.tick != P.Start || H.count < 0 || H.count > LL_LIVES_SLOTS ||
            H.serial < H.count || H.serial > DeepTime::MaxLives || H.deaths != H.serial - H.count ||
            P.Watch.count != H.count || P.Watch.serial != H.serial) return false;
        FMemory::Memcpy(Clock.Active.GetData(), P.Context(), P.ContextBytes);
        if (Clock.Present() != P.Start || ll_rules(Clock.Active.GetData()) != LL_RULE_WILD ||
            !ll_valid(Clock.Active.GetData())) return false;
        auto& Ledger = Clock.Ledger;
        Ledger.Rows.Empty();
        for (int32 Index = 0; Index < H.serial; ++Index)
        {
            const auto& Life = P.Lives()[Index];
            if (Life.Parent < 0 || Life.Parent > Index || Life.Root < 1 || Life.Root > Index + 1 ||
                Life.Entered < 0 || Life.Entered > P.Start || Life.Death > P.Start) return false;
            FLifeRow Row;
            Row.Id = Index + 1;
            Row.Parent = Life.Parent;
            Row.Root = Life.Root;
            Row.Era = Life.Era;
            Row.Gen = Life.Gen;
            Row.Entered = Life.Entered;
            Row.Birth = Life.Birth;
            Row.Death = Life.Death;
            Row.Clan = Life.Clan;
            Row.Pairs = Life.Pairs;
            Row.Hue = Life.Hue;
            FMemory::Memcpy(Row.Gene, Life.Gene, sizeof Row.Gene);
            FMemory::Memcpy(Row.Wild, Life.Wild, sizeof Row.Wild);
            Row.bHasBody = Life.Reach >= .03f && Life.Reach <= .97f &&
                           Life.Power >= .03f && Life.Power <= .97f;
            if (Row.bHasBody)
            {
                Row.Reach = Life.Reach;
                Row.Power = Life.Power;
            }
            Ledger.Rows.AddElement(Row);
        }
        Ledger.Watch = P.Watch;
        *Clock.LiveNotes = H;
        Clock.At = P.Start;
        Clock.LastTick = INDEX_NONE;
        Clock.Rewind.Reset();
        Clock.Store();
        Clock.Render();
        if (Clock.Now->seed != P.Seed || Clock.Now->count != H.count) return false;
        for (int32 Index = 0; Index < H.count; ++Index)
        {
            const int32 Id = Clock.Now->actors[Index].id;
            if (Id != H.people[Index].id || Id != P.Watch.ids[Index] || Id < 1 ||
                Id > H.serial || Ledger.Rows[Id-1].Death) return false;
        }
        Clock.Frame.Focus = Clock.Frame.Get(P.Focus) ? P.Focus : H.count ? H.people[0].id : 0;
        Run = Ledger.RunId();
        FPlatformAtomics::InterlockedExchange(&P.Status, DeepTime::Exploring);
        return true;
    }

    void Finish(const FLumeClock& Clock)
    {
        if (Clock.Ledger.RunId() != Run || !Clock.Ledger.Complete() ||
            Clock.Present() < Packet->Start || Clock.Present() > DeepTime::MaxTicks ||
            Clock.Ledger.Num() > DeepTime::MaxLives || Clock.LiveNotes->tick != Clock.Present())
        {
            FPlatformAtomics::InterlockedExchange(&Packet->Status, DeepTime::Rejected);
            return;
        }
        Packet->History = *Clock.LiveNotes;
        Packet->Watch = Clock.Ledger.Watch;
        FMemory::Memcpy(Packet->Context(), Clock.Active.GetData(), ll_size());
        FPlatformAtomics::InterlockedExchange(&Packet->Status, DeepTime::Returned);
    }
};

bool ALumeStage::EnterDesk(const FString& Ticket)
{
    auto VisitState = MakeShared<FDeepVisit>();
    if (!VisitState->Connect(Ticket)) return false;
    BeginWild(VisitState->Packet->Seed);
    if (!VisitState->Restore(Simulation)) return false;
    VisitState->Test = FParse::Param(FCommandLine::Get(), TEXT("LumeDeskCheck")) &&
        FParse::Param(FCommandLine::Get(), TEXT("RenderOffscreen"));
    DeskVisit = MoveTemp(VisitState);
    Restored();
    Note(TEXT("Your sea is paused    /    Space   Play    /    F11   Return to Simulate"));
    return true;
}

void ALumeStage::ReturnToDesk()
{
    if (!DeskVisit) return;
    DeskVisit->Finish(Simulation);
    DeskVisit.Reset();
}

bool ALumeStage::DeskInput()
{
    if (DeskVisit->Test)
    {
        if (++DeskVisit->ProofFrames < 20) return false;
        if (bFreeze && Simulation.Present() == DeskVisit->Packet->Start &&
            Simulation.Frame.Tick == Simulation.Present())
        {
            Simulation.Seek(Simulation.Present() + 159);
            Simulation.Render();
        }
    }
    else if (!Observer->WasInputKeyJustPressed(EKeys::F11))
    {
        // Keep the final present available for inspection at the spike ceiling.
        if (Simulation.Present() >= DeepTime::MaxTicks || Simulation.Ledger.Num() >= DeepTime::MaxLives-16384)
            bFreeze = true;
        return false;
    }
    ReturnToDesk();
    FPlatformMisc::RequestExit(false);
    return true;
}

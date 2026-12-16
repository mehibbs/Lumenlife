#pragma once

#include "EngineObservation.h"
#include "Windows/WindowsHWrapper.h"
#include <string>

namespace LumeExplore
{
enum class ECommand : int32 { Observe = 1, Pace = 2, Save = 3, Step = 4, ViewStatus = 5, Focus = 6, Ready = 7 };

struct FRequest
{
    uint32 Magic = 0x31454C4C;
    char Session[32];
    ECommand Command;
    int32 Number;
};
static_assert(sizeof(FRequest) == 44);

struct FReply
{
    int32 Speed = 0;
    int64 Tick = 0;
    char Error[1025]{};
    FString Warning;
    TUniquePtr<FEngineObservation> Observation;
};

// One byte-mode connection per request. Retry opening a busy pipe, never a
// command after writing it. Bound a stalled read even during view shutdown.
class FConnection
{
    HANDLE Pipe = INVALID_HANDLE_VALUE;
    HANDLE Event = nullptr;

    bool Transfer(void* Buffer, DWORD Bytes, bool Write)
    {
        auto* Cursor = static_cast<uint8*>(Buffer);
        while (Bytes)
        {
            OVERLAPPED Operation{};
            Operation.hEvent = Event;
            DWORD Done = 0;
            const bool Complete = Write
                ? ::WriteFile(Pipe, Cursor, Bytes, &Done, &Operation) != 0
                : ::ReadFile(Pipe, Cursor, Bytes, &Done, &Operation) != 0;
            if (!Complete)
            {
                if (::GetLastError() != ERROR_IO_PENDING) return false;
                if (::WaitForSingleObject(Event, 10000) != WAIT_OBJECT_0)
                {
                    ::CancelIoEx(Pipe, &Operation);
                    ::GetOverlappedResult(Pipe, &Operation, &Done, true);
                    return false;
                }
                if (!::GetOverlappedResult(Pipe, &Operation, &Done, false)) return false;
            }
            if (!Done || Done > Bytes) return false;
            Cursor += Done;
            Bytes -= Done;
        }
        return true;
    }

public:
    explicit FConnection(const wchar_t* Path)
    {
        // The server can briefly have no listener between consecutive calls.
        const auto Deadline = ::GetTickCount64() + 2000;
        do
        {
            Pipe = ::CreateFileW(Path, GENERIC_READ | GENERIC_WRITE, 0, nullptr, OPEN_EXISTING,
                FILE_FLAG_OVERLAPPED | SECURITY_SQOS_PRESENT | SECURITY_IDENTIFICATION, nullptr);
            if (Pipe != INVALID_HANDLE_VALUE)
            {
                Event = ::CreateEventW(nullptr, true, false, nullptr);
                return;
            }
            const DWORD Error = ::GetLastError();
            if (Error != ERROR_PIPE_BUSY && Error != ERROR_FILE_NOT_FOUND) return;
            if (Error == ERROR_FILE_NOT_FOUND || !::WaitNamedPipeW(Path, 100)) ::Sleep(1);
        } while (::GetTickCount64() < Deadline);
    }

    FConnection(const FConnection&) = delete;
    FConnection& operator=(const FConnection&) = delete;

    ~FConnection()
    {
        if (Event) ::CloseHandle(Event);
        if (Pipe != INVALID_HANDLE_VALUE) ::CloseHandle(Pipe);
    }

    bool Send(FRequest& Request) { return Event && Transfer(&Request, sizeof(Request), true); }
    bool Read(void* Buffer, DWORD Bytes) { return Transfer(Buffer, Bytes, false); }
};

struct FChannel
{
    std::wstring Path;
    FRequest Session{};
    uint32 ContextSize = 0;

    TUniquePtr<FReply> Call(ECommand Command, int32 Number = 0) const
    {
        FConnection Connection(Path.c_str());
        FRequest Request = Session;
        Request.Command = Command;
        Request.Number = Number;
        int32 Response[3];
        if (!Connection.Send(Request) || !Connection.Read(Response, sizeof Response)) return nullptr;

        auto Reply = MakeUnique<FReply>();
        Reply->Speed = Response[1];
        const int32 Bytes = Response[2];
        if (Response[0] == 0)
        {
            // Drain the full response, keeping a bounded UTF-8 message.
            if (Bytes <= 0) return nullptr;
            const int32 Keep = FMath::Min(Bytes, int32(sizeof Reply->Error - 1));
            if (!Connection.Read(Reply->Error, Keep) || !Reply->Error[0]) return nullptr;
            uint8 Discard[4096];
            for (int32 Left = Bytes - Keep; Left > 0; )
            {
                const int32 Part = FMath::Min(Left, int32(sizeof Discard));
                if (!Connection.Read(Discard, Part)) return nullptr;
                Left -= Part;
            }
            return Reply;
        }
        if (Response[0] == 2)
        {
            int32 Length = 0;
            char Text[2049]{};
            if (!Connection.Read(&Length, sizeof Length) || Length < 1 || Length >= int32(sizeof Text) ||
                !Connection.Read(Text, Length)) return nullptr;
            Reply->Warning = UTF8_TO_TCHAR(Text);
        }
        else if (Response[0] != 1) return nullptr;
        if (Bytes < 0) return nullptr;
        if (Command == ECommand::Observe)
        {
            Reply->Observation = MakeUnique<FEngineObservation>();
            auto& Frame = *Reply->Observation;
            Frame.From = Number;
            if (Bytes < int32(sizeof Frame.Header) || !Connection.Read(&Frame.Header, sizeof Frame.Header) ||
                !Frame.MatchesLayout(Bytes, ContextSize))
                return nullptr;
            Frame.Context.SetNumUninitialized(int32(ContextSize));
            if (!Connection.Read(Frame.Context.GetData(), ContextSize)) return nullptr;
            Frame.Lives.SetNumUninitialized(Frame.Header.History.serial - Number);
            if (!Connection.Read(Frame.Lives.GetData(), DWORD(Frame.Lives.Num() * sizeof(DeepTime::Life))))
                return nullptr;
        }
        else if (Command == ECommand::ViewStatus)
        {
            if (Bytes != int32(sizeof(Reply->Tick)) || !Connection.Read(&Reply->Tick, Bytes)) return nullptr;
        }
        else if (Bytes != 0) return nullptr;
        return Reply;
    }
};
}

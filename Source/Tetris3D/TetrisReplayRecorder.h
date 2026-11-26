#pragma once
#include "TetrisReplay.h"

namespace TetrisReplay
{
    enum class ERecorderStatus : uint8 { NotStarted, Recording, Invalid };

    // Pure in-memory recorder. Failed sessions cannot expose a truncated recording for saving.
    class FRecorder
    {
    public:
        void Begin(ETetrisMode Mode, int32 Seed)
        {
            Recording = FRecording{};
            Recording.Mode = Mode;
            Recording.Seed = Seed;
            TotalSeconds = 0.0;
            Status = Validate(Recording) ? ERecorderStatus::Recording : ERecorderStatus::Invalid;
        }

        bool Record(const FCommand& Command)
        {
            if (Status != ERecorderStatus::Recording) return false;
            if (static_cast<uint8>(Command.Action) > static_cast<uint8>(EAction::Hold) ||
                !FMath::IsFinite(Command.Seconds) || Command.Seconds < 0.f || Command.Seconds > 1.f ||
                (Command.Action != EAction::Advance && Command.Seconds != 0.f) ||
                Recording.Commands.Num() >= 100000 || TotalSeconds + Command.Seconds > 3600.0)
            {
                // Do not split/clamp large deltas: Core has a per-call event budget.
                // The live caller still applies the original command exactly once.
                Invalidate();
                return false;
            }
            Recording.Commands.Add(Command);
            TotalSeconds += Command.Seconds;
            return true;
        }

        void Invalidate()
        {
            Status = ERecorderStatus::Invalid;
            Recording.Commands.Reset();
            TotalSeconds = 0.0;
        }

        ERecorderStatus GetStatus() const { return Status; }
        // Explicit opt-in export only; no disk I/O. On failure Out is untouched.
        bool CopyRecording(FRecording& Out) const
        {
            if (Status != ERecorderStatus::Recording) return false;
            Out = Recording;
            return true;
        }

    private:
        FRecording Recording;
        double TotalSeconds = 0.0;
        ERecorderStatus Status = ERecorderStatus::NotStarted;
    };
}

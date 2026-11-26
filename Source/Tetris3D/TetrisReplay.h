#pragma once
#include "TetrisCore.h"

// Resolved simulation commands, not raw keys. No disk/UI integration yet.
namespace TetrisReplay
{
    enum class EAction : uint8 { Advance, Left, Right, SoftDrop, CW, CCW, HalfTurn, HardDrop, Hold };
    struct FCommand { EAction Action = EAction::Advance; float Seconds = 0.f; };
    struct FRecording
    {
        int32 Version = 1;
        ETetrisMode Mode = ETetrisMode::Sprint20;
        int32 Seed = 0;
        TArray<FCommand> Commands;
    };

    inline bool Apply(FTetrisBoardState& S, const FCommand& C)
    {
        if (S.bGameOver) return true;
        switch (C.Action)
        {
        case EAction::Advance: FTetrisCore::Tick(S, C.Seconds); break;
        case EAction::Left: FTetrisCore::TryMove(S,-1,0); break;
        case EAction::Right: FTetrisCore::TryMove(S,1,0); break;
        case EAction::SoftDrop: if (FTetrisCore::TryMove(S,0,1)) ++S.Score; break;
        case EAction::CW: FTetrisCore::TryRotate(S,1); break;
        case EAction::CCW: FTetrisCore::TryRotate(S,-1); break;
        case EAction::HalfTurn: FTetrisCore::TryRotate(S,2); break;
        case EAction::HardDrop: S.Score += FTetrisCore::HardDrop(S)*2; FTetrisCore::Lock(S); break;
        case EAction::Hold: FTetrisCore::DoHold(S); break;
        default: return false;
        }
        return true;
    }

    inline bool Validate(const FRecording& R)
    {
        // Validate the whole recording before touching output; bounded work per recording.
        if (R.Version != 1 || static_cast<int32>(R.Mode) < 0 || static_cast<int32>(R.Mode) >= static_cast<int32>(ETetrisMode::Count) || R.Commands.Num() > 100000) return false;
        double Total = 0.0;
        for (const auto& C : R.Commands)
        {
            if (static_cast<uint8>(C.Action) > static_cast<uint8>(EAction::Hold) ||
                !FMath::IsFinite(C.Seconds) || C.Seconds < 0.f || C.Seconds > 1.f) return false;
            if (C.Action != EAction::Advance && C.Seconds != 0.f) return false;
            Total += C.Seconds;
            if (Total > 3600.0) return false;
        }
        return true;
    }

    inline bool PlayUntil(const FRecording& R, int32 InclusiveCommandCount, FTetrisBoardState& Out)
    {
        if (!Validate(R) || InclusiveCommandCount < 0 || InclusiveCommandCount > R.Commands.Num()) return false;
        FTetrisBoardState Result; FTetrisCore::NewGame(Result, R.Mode, R.Seed);
        for (int32 I=0; I<InclusiveCommandCount; ++I) Apply(Result, R.Commands[I]);
        Out = MoveTemp(Result); return true;
    }

    inline bool Play(const FRecording& R, FTetrisBoardState& Out)
    {
        if (!Validate(R)) return false;
        FTetrisBoardState Result;
        FTetrisCore::NewGame(Result,R.Mode,R.Seed);
        for (const auto& C : R.Commands) Apply(Result,C);
        Out = MoveTemp(Result);
        return true;
    }
}

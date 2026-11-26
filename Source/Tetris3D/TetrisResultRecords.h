#pragma once
#include "TetrisModeRules.h"

namespace TetrisResultRecords
{
    inline bool Update(ETetrisMode Mode, int32 Score, int32 Lines, float Seconds,
        bool Cleared, bool GameOver, int32& BestScore, int32& BestLines, float& BestSeconds)
    {
        if (static_cast<int32>(Mode) >= static_cast<int32>(ETetrisMode::Count) ||
            Score < 0 || Lines < 0 || !FMath::IsFinite(Seconds) || Seconds < 0.f)
            return false;
        BestScore = FMath::Max(BestScore, Score);
        BestLines = FMath::Max(BestLines, Lines);
        // Timed race records require a real successful line objective, not a top-out.
        // Blitz and Endless are score modes; they do not establish fastest-clear records.
        if (!GameOver && Cleared && TetrisModeRules::LineGoalReached(Mode, Lines) && Seconds > 0.f &&
            (BestSeconds <= 0.f || Seconds < BestSeconds)) BestSeconds = Seconds;
        return true;
    }
}

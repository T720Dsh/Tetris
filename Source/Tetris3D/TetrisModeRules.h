#pragma once
#include "TetrisTypes.h"

// Explicit goals: enum ordinal arithmetic incorrectly made Sprint100 end at 60.
namespace TetrisModeRules
{
    inline int32 LineGoal(ETetrisMode Mode)
    {
        switch (Mode)
        {
        case ETetrisMode::Sprint20: return 20;
        case ETetrisMode::Sprint40: return 40;
        case ETetrisMode::Sprint100: return 100;
        case ETetrisMode::Marathon1500: return 1500;
        case ETetrisMode::Cheese40: return 40;
        default: return 0;
        }
    }
    inline bool LineGoalReached(ETetrisMode Mode, int32 Lines)
    {
        const int32 Goal = LineGoal(Mode);
        return Goal > 0 && Lines >= Goal;
    }
    inline bool TimeLimitReached(ETetrisMode Mode, float Seconds)
    {
        return Mode == ETetrisMode::Blitz120 && Seconds >= 120.f;
    }
}

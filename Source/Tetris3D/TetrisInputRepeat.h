// Pure, frame-rate independent DAS/ARR repeat state.
#pragma once
#include "CoreMinimal.h"

struct FTetrisInputRepeatState
{
    bool bLeftHeld = false; bool bRightHeld = false; int32 LastDirection = 0;
    double DasElapsedMs = 0.0; double ArrElapsedMs = 0.0; bool bRepeating = false;
    void Clear() { bLeftHeld=false; bRightHeld=false; LastDirection=0; DasElapsedMs=0.0; ArrElapsedMs=0.0; bRepeating=false; }
    bool Press(int32 D) { if (D<0) { if (bLeftHeld) return false; bLeftHeld=true; } else if (D>0) { if (bRightHeld) return false; bRightHeld=true; } else return false; LastDirection=D<0?-1:1; DasElapsedMs=0.0; ArrElapsedMs=0.0; bRepeating=false; return true; }
    void Release(int32 D) { if (D<0) bLeftHeld=false; else if (D>0) bRightHeld=false; if (LastDirection==D) { LastDirection=bLeftHeld?-1:(bRightHeld?1:0); DasElapsedMs=0.0; ArrElapsedMs=0.0; bRepeating=false; } }
    int32 ActiveDirection() const { if (LastDirection<0&&bLeftHeld) return -1; if (LastDirection>0&&bRightHeld) return 1; return bLeftHeld?-1:(bRightHeld?1:0); }
    template <typename MoveFn> int32 Advance(double DeltaMs,double DasMs,double ArrMs,int32 BoardWidth,MoveFn&& Move)
    {
        if (!FMath::IsFinite(DeltaMs)||DeltaMs<0.0||BoardWidth<=0) return 0;
        const int32 D=ActiveDirection(); if (!D) return 0;
        if (!FMath::IsFinite(DasMs)||DasMs<0.0||DasMs>1000.0) DasMs=130.0;
        if (!FMath::IsFinite(ArrMs)||ArrMs<0.0||ArrMs>1000.0) ArrMs=30.0;
        DeltaMs = FMath::Min(DeltaMs, 3600000.0);
        DasElapsedMs += DeltaMs; int32 N=0;
        if (!bRepeating) { if (DasElapsedMs<DasMs) return 0; bRepeating=true; ArrElapsedMs=DasElapsedMs-DasMs; Move(D); ++N; }
        else ArrElapsedMs += DeltaMs;
        DasElapsedMs=DasMs;
        if (ArrMs==0.0) { for (;N<BoardWidth&&N<256;++N) Move(D); ArrElapsedMs=0.0; return N; }
        while (ArrElapsedMs + 1.e-7 >= ArrMs&&N<256) { ArrElapsedMs=FMath::Max(0.0, ArrElapsedMs-ArrMs); Move(D); ++N; }
        return N;
    }
};

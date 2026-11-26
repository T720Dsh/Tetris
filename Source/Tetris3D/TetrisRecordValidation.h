#pragma once
#include "CoreMinimal.h"
#include "TetrisSettingsValidation.h"
#include "String/LexFromString.h"

namespace TetrisRecordValidation
{
    struct FRecord { int32 Score = 0; int32 Lines = 0; float Seconds = 0.f; };
    inline bool Parse(const FString& Text, FRecord& Out)
    {
        TArray<FString> Parts;
        Text.ParseIntoArray(Parts, TEXT(","), false);
        if (Parts.Num() != 3) return false;
        const int32 Score = TetrisSettingsValidation::Integer(Parts[0], -1, MIN_int32, MAX_int32);
        const int32 Lines = TetrisSettingsValidation::Integer(Parts[1], -1, MIN_int32, MAX_int32);
        const FString Time = Parts[2].TrimStartAndEnd();
        bool HasDigit = false, HasDot = false;
        for (TCHAR C : Time)
        {
            if (C >= TEXT('0') && C <= TEXT('9')) HasDigit = true;
            else if (C == TEXT('.') && !HasDot) HasDot = true;
            else return false;
        }
        float Seconds = 0.f;
        if (Score < 0 || Lines < 0 || !HasDigit || !LexTryParseString(Seconds, *Time) ||
            !FMath::IsFinite(Seconds) || Seconds < 0.f || Seconds > 31536000.f) return false;
        Out = {Score, Lines, Seconds};
        return true;
    }
}

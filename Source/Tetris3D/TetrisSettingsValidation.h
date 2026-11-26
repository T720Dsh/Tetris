#pragma once
#include "CoreMinimal.h"

namespace TetrisSettingsValidation
{
    // Strict integer parser: validate digits and magnitude before arithmetic/casts.
    inline int32 Integer(const FString& Text, int32 Default, int32 Minimum, int32 Maximum)
    {
        const FString Value = Text.TrimStartAndEnd();
        const bool Negative = Value.StartsWith(TEXT("-"));
        int32 Start = Negative || Value.StartsWith(TEXT("+")) ? 1 : 0;
        if (Start == Value.Len()) return Default;
        const int64 Limit = Negative ? 2147483648LL : 2147483647LL;
        int64 Magnitude = 0;
        for (int32 I = Start; I < Value.Len(); ++I)
        {
            if (Value[I] < TEXT('0') || Value[I] > TEXT('9')) return Default;
            const int32 Digit = Value[I] - TEXT('0');
            if (Magnitude > (Limit - Digit) / 10) return Default;
            Magnitude = Magnitude * 10 + Digit;
        }
        const int32 Parsed = static_cast<int32>(Negative ? -Magnitude : Magnitude);
        return FMath::Clamp(Parsed, Minimum, Maximum);
    }

    inline int32 EnumIndex(const FString& Text, int32 Default, int32 Count)
    {
        const int32 Value = Integer(Text, Default, MIN_int32, MAX_int32);
        return Value >= 0 && Value < Count ? Value : Default;
    }
}

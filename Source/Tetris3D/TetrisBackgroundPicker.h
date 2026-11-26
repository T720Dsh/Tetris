#pragma once
#include "CoreMinimal.h"

namespace TetrisBackgroundPicker
{
    // Returns false on cancel/failure; never mutates OutPath unless a supported file was selected.
    bool SelectImage(FString& OutPath);
    bool IsSupportedImage(const FString& Path);
}

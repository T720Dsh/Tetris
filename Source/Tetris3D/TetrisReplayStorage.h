#pragma once
#include "TetrisReplay.h"

namespace TetrisReplayStorage
{
    // Publishes a new immutable recording under ProjectSavedDir/Replays.
    // Existing files are never replaced. OutPath changes only on success.
    bool SaveNew(const TetrisReplay::FRecording& Recording, FString& OutPath);
    // Reads only a named recording from that directory; no arbitrary path input.
    bool Load(const FString& FileName, TetrisReplay::FRecording& Out);
}

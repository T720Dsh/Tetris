#pragma once
#include "TetrisReplay.h"

namespace TetrisReplayStorage
{
    // Publishes a new immutable recording under ProjectSavedDir/Replays.
    // Existing files are never replaced. OutPath changes only on success.
    bool SaveNew(const TetrisReplay::FRecording& Recording, FString& OutPath);
    // Reads only a named recording from that directory; no arbitrary path input.
    bool Load(const FString& FileName, TetrisReplay::FRecording& Out);
    // Returns sorted, bounded immutable filenames only; no file mutation.
    int32 List(TArray<FString>& OutFileNames, int32 MaxEntries = 32);
    struct FMetadata { FString FileName; int32 Bytes = 0; ETetrisMode Mode = ETetrisMode::Sprint20; float Duration = 0.f; int32 Commands = 0; };
    int32 ListMetadata(TArray<FMetadata>& Out, int32 MaxEntries = 32);
    // Moves no files: stale .pending diagnostics only, bounded and opt-in.
    int32 CountPending(int32 MaxEntries = 128);
}

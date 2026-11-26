#include "TetrisReplayStorage.h"
#include "TetrisReplayCodec.h"
#include "Misc/Paths.h"
#include "Misc/Guid.h"
#include "HAL/PlatformFileManager.h"
#include "HAL/FileManager.h"

namespace TetrisReplayStorage
{
    static FString Directory()
    {
        return FPaths::ConvertRelativePathToFull(FPaths::ProjectSavedDir() / TEXT("Replays"));
    }

    bool SaveNew(const TetrisReplay::FRecording& Recording, FString& OutPath)
    {
        TArray<uint8> Bytes;
        if (!TetrisReplayCodec::Encode(Recording, Bytes)) return false;
        IPlatformFile& Files = FPlatformFileManager::Get().GetPlatformFile();
        const FString Root = Directory();
        if (!Files.CreateDirectoryTree(*Root)) return false;
        const FString Destination = Root / (FGuid::NewGuid().ToString(EGuidFormats::Digits) + TEXT(".tpr"));
        const FString Temporary = Destination + TEXT(".pending");
        if (Files.FileExists(*Destination) || Files.FileExists(*Temporary)) return false;
        {
            TUniquePtr<IFileHandle> Handle(Files.OpenWrite(*Temporary, false, false));
            if (!Handle || !Handle->Write(Bytes.GetData(), Bytes.Num()) || !Handle->Flush(true)) return false;
        }
        // Same-directory rename after close; never replace an existing destination.
        // Failed writes/renames retain .pending for diagnosis, not destructive cleanup.
        if (!IFileManager::Get().Move(*Destination, *Temporary, false, false, false, true)) return false;
        OutPath = Destination;
        return true;
    }

    int32 List(TArray<FString>& OutFileNames, int32 MaxEntries)
    {
        OutFileNames.Reset();
        MaxEntries = FMath::Clamp(MaxEntries, 0, 128);
        TArray<FString> Files;
        IFileManager::Get().FindFiles(Files, *(Directory() / TEXT("*.tpr")), true, false);
        Files.Sort();
        for (const FString& Name : Files)
        {
            if (OutFileNames.Num() >= MaxEntries) break;
            TetrisReplay::FRecording Probe;
            if (Load(Name, Probe)) OutFileNames.Add(Name);
        }
        return OutFileNames.Num();
    }

    int32 ListMetadata(TArray<FMetadata>& Out, int32 MaxEntries)
    {
        Out.Reset();
        TArray<FString> Names;
        List(Names, MaxEntries);
        for (const FString& Name : Names)
        {
            TetrisReplay::FRecording Recording;
            if (!Load(Name, Recording)) continue;
            FMetadata& Meta = Out.AddDefaulted_GetRef();
            Meta.FileName = Name; Meta.Mode = Recording.Mode;
            for (const TetrisReplay::FCommand& Command : Recording.Commands) Meta.Duration += Command.Seconds;
            Meta.Commands = Recording.Commands.Num();
            Meta.Bytes = static_cast<int32>(IFileManager::Get().FileSize(*(Directory() / Name)));
        }
        return Out.Num();
    }

    int32 CountPending(int32 MaxEntries)
    {
        TArray<FString> Pending;
        IFileManager::Get().FindFiles(Pending, *(Directory() / TEXT("*.tpr.pending")), true, false);
        return FMath::Min(Pending.Num(), FMath::Clamp(MaxEntries, 0, 128));
    }

    bool Load(const FString& FileName, TetrisReplay::FRecording& Out)
    {
        // Only GUID.tpr names produced by SaveNew are accepted. No separators/dots traversal.
        if (FileName.Len() != 36 || !FileName.EndsWith(TEXT(".tpr"))) return false;
        for (int32 I=0; I<32; ++I)
            if (!FChar::IsHexDigit(FileName[I])) return false;
        IPlatformFile& Files = FPlatformFileManager::Get().GetPlatformFile();
        TUniquePtr<IFileHandle> Handle(Files.OpenRead(*(Directory() / FileName)));
        if (!Handle) return false;
        const int64 Size = Handle->Size();
        if (Size < 24 || Size > TetrisReplayCodec::MaxBytes) return false;
        TArray<uint8> Bytes;
        Bytes.SetNumUninitialized(static_cast<int32>(Size));
        if (!Handle->Read(Bytes.GetData(), Size)) return false;
        return TetrisReplayCodec::Decode(Bytes, Out);
    }
}

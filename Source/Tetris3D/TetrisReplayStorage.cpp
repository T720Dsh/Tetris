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

    static bool LoadSnapshot(const FString& FileName, TetrisReplay::FRecording& Out, int32& OutBytes);

    int32 List(TArray<FString>& OutFileNames, int32 MaxEntries)
    {
        OutFileNames.Reset();
        MaxEntries = FMath::Clamp(MaxEntries, 0, 128);
        if (MaxEntries == 0) return 0;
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
        MaxEntries = FMath::Clamp(MaxEntries, 0, 128);
        if (MaxEntries == 0) return 0;
        TArray<FString> Names;
        IFileManager::Get().FindFiles(Names, *(Directory() / TEXT("*.tpr")), true, false);
        Names.Sort();
        for (const FString& Name : Names)
        {
            if (Out.Num() >= MaxEntries) break;
            TetrisReplay::FRecording Recording;
            int32 SnapshotBytes = 0;
            if (!LoadSnapshot(Name, Recording, SnapshotBytes)) continue;
            FMetadata& Meta = Out.AddDefaulted_GetRef();
            Meta.FileName = Name; Meta.Mode = Recording.Mode;
            double Duration = 0.0;
            for (const TetrisReplay::FCommand& Command : Recording.Commands) Duration += Command.Seconds;
            Meta.Duration = static_cast<float>(Duration);
            Meta.Commands = Recording.Commands.Num();
            Meta.Bytes = SnapshotBytes;
        }
        return Out.Num();
    }

    int32 CountPending(int32 MaxEntries)
    {
        MaxEntries = FMath::Clamp(MaxEntries, 0, 128);
        if (MaxEntries == 0) return 0;
        int32 Count = 0;
        FPlatformFileManager::Get().GetPlatformFile().IterateDirectory(*Directory(),
            [&](const TCHAR* Path, bool bIsDirectory)
            {
                if (!bIsDirectory && FString(Path).EndsWith(TEXT(".tpr.pending"), ESearchCase::IgnoreCase)) ++Count;
                return Count < MaxEntries;
            });
        return Count;
    }

    static bool LoadSnapshot(const FString& FileName, TetrisReplay::FRecording& Out, int32& OutBytes)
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
        if (!TetrisReplayCodec::Decode(Bytes, Out)) return false;
        OutBytes = static_cast<int32>(Size);
        return true;
    }

    bool Load(const FString& FileName, TetrisReplay::FRecording& Out)
    {
        int32 Bytes = 0;
        return LoadSnapshot(FileName, Out, Bytes);
    }
}

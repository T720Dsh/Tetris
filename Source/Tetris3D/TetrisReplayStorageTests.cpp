#if WITH_DEV_AUTOMATION_TESTS
#include "Misc/AutomationTest.h"
#include "TetrisReplayStorage.h"
#include "Misc/Paths.h"
#include "HAL/FileManager.h"

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FTetrisReplayStorageRoundTrip,"Tetris3D.Tests.Replay.ImmutableStorage",EAutomationTestFlags::EditorContext|EAutomationTestFlags::EngineFilter)
bool FTetrisReplayStorageRoundTrip::RunTest(const FString&)
{
    TetrisReplay::FRecording Recording;
    Recording.Seed = -456;
    Recording.Commands = {{TetrisReplay::EAction::Advance,.02f},{TetrisReplay::EAction::Hold,0.f}};
    FString First, Second;
    if (!TestTrue(TEXT("Publish first recording"),TetrisReplayStorage::SaveNew(Recording,First))) return false;
    Recording.Seed = 123;
    if (!TestTrue(TEXT("Publish second recording"),TetrisReplayStorage::SaveNew(Recording,Second))) return false;
    TestNotEqual(TEXT("Never reuse a destination"),First,Second);
    TArray<FString> Listed; TestTrue(TEXT("List sees valid recordings"), TetrisReplayStorage::List(Listed, 128) >= 2);
    TestTrue(TEXT("List returns valid names"), Listed.Num() >= 2);
    TArray<TetrisReplayStorage::FMetadata> Metadata; TestTrue(TEXT("Metadata sees valid recordings"), TetrisReplayStorage::ListMetadata(Metadata, 128) >= 2);
    TestTrue(TEXT("List respects requested capacity"), Listed.Num() <= 128);
    for (int32 Index = 0; Index < Listed.Num(); ++Index)
    {
        TetrisReplay::FRecording Probe;
        TestTrue(TEXT("Every listed recording loads"), TetrisReplayStorage::Load(Listed[Index], Probe));
        if (Index > 0) TestTrue(TEXT("Filenames sorted strictly"), Listed[Index - 1] < Listed[Index]);
    }
    TestEqual(TEXT("Metadata count matches list"), Metadata.Num(), Listed.Num());
    for (const auto& Meta : Metadata)
    {
        TetrisReplay::FRecording Probe;
        if (!TestTrue(TEXT("Metadata recording loads"), TetrisReplayStorage::Load(Meta.FileName, Probe))) continue;
        TestTrue(TEXT("Metadata belongs to listed file"), Listed.Contains(Meta.FileName));
        TestTrue(TEXT("Metadata mode matches disk"), Meta.Mode == Probe.Mode);
        TestEqual(TEXT("Metadata command count matches disk"), Meta.Commands, Probe.Commands.Num());
        double Duration = 0.0;
        for (const auto& Command : Probe.Commands) Duration += Command.Seconds;
        TestTrue(TEXT("Metadata duration matches disk within float precision"),
            FMath::Abs(static_cast<double>(Meta.Duration) - Duration) <= FMath::Max(0.001, Duration * 0.001));
        const int64 ActualBytes = IFileManager::Get().FileSize(*(FPaths::ProjectSavedDir() / TEXT("Replays") / Meta.FileName));
        TestEqual(TEXT("Metadata byte size matches disk"), static_cast<int64>(Meta.Bytes), ActualBytes);
    }
    TetrisReplay::FRecording Loaded;
    TestTrue(TEXT("First recording loads"),TetrisReplayStorage::Load(FPaths::GetCleanFilename(First),Loaded));
    TestEqual(TEXT("Original recording not overwritten"),Loaded.Seed,-456);
    TestEqual(TEXT("Commands preserved"),Loaded.Commands.Num(),2);
    TestTrue(TEXT("Second recording loads"),TetrisReplayStorage::Load(FPaths::GetCleanFilename(Second),Loaded));
    TestEqual(TEXT("Second seed"),Loaded.Seed,123);
    TestFalse(TEXT("No pending file after successful publish"),IFileManager::Get().FileExists(*(First+TEXT(".pending"))));
    FString Unchanged = TEXT("sentinel"); Recording.Version = 9;
    TestFalse(TEXT("Invalid recording not written"),TetrisReplayStorage::SaveNew(Recording,Unchanged));
    TestEqual(TEXT("Failure preserves output path"),Unchanged,FString(TEXT("sentinel")));
    Loaded.Seed = 999;
    for (const TCHAR* Path : {TEXT("../settings.ini"),TEXT("C:/settings.ini"),TEXT("00000000000000000000000000000000.pending"),TEXT("")})
        TestFalse(TEXT("Invalid filename rejected"),TetrisReplayStorage::Load(Path,Loaded));
    TestEqual(TEXT("Rejected load preserves output"),Loaded.Seed,999);
    AddInfo(TEXT("Two uniquely named synthetic .tpr files retained under Saved/Replays; existing files untouched."));
    return true;
}
#endif

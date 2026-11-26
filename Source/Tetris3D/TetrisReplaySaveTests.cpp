#if WITH_DEV_AUTOMATION_TESTS
#include "Misc/AutomationTest.h"
#include "TetrisGameMode.h"
#include "TetrisBoardActor.h"
#include "Components/InputComponent.h"
#include "TetrisReplayStorage.h"
#include "Misc/Paths.h"
#include "Engine/World.h"
#include "Misc/FileHelper.h"

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FTetrisExplicitReplaySave,
    "Tetris3D.Tests.Replay.ExplicitProductionSnapshotSave",
    EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
bool FTetrisExplicitReplaySave::RunTest(const FString&)
{
    UWorld* World = UWorld::CreateWorld(EWorldType::Game, false);
    if (!TestNotNull(TEXT("Save test world"), World)) return false;
    ATetrisGameMode* GM = World->SpawnActor<ATetrisGameMode>();
    if (!TestNotNull(TEXT("Save GameMode"), GM)) { World->DestroyWorld(false); return false; }
    FString Path = TEXT("unchanged");
    TestFalse(TEXT("No recording cannot save"), GM->SaveCurrentReplay(Path));
    TestEqual(TEXT("Failure preserves path"), Path, FString(TEXT("unchanged")));
    GM->StartGame(ETetrisMode::Endless);
    TestFalse(TEXT("Empty recording cannot save"), GM->SaveCurrentReplay(Path));
    GM->ExecuteSimulationCommand({TetrisReplay::EAction::Left, 0.f});
    GM->State = ETetrisState::Paused;
    const auto Before = GM->Board;
    const bool Saved = GM->SaveCurrentReplay(Path);
    TestTrue(TEXT("Paused snapshot explicitly saved"), Saved);
    FString SaveStatus;
    TestTrue(TEXT("Save status available"), GM->ConsumeReplayStatus(SaveStatus));
    TestTrue(TEXT("Save status names file"), SaveStatus.EndsWith(FPaths::GetCleanFilename(Path)));
    if (Saved)
    {
        const FString First = Path;
        TestTrue(TEXT("Unchanged snapshot reuses success"), GM->SaveCurrentReplay(Path));
        TestEqual(TEXT("No duplicate snapshot file"), Path, First);
        TetrisReplay::FRecording Loaded;
        TestTrue(TEXT("Published snapshot loads"), TetrisReplayStorage::Load(FPaths::GetCleanFilename(Path), Loaded));
        TestEqual(TEXT("Correct command count"), Loaded.Commands.Num(), 1);
        TestTrue(TEXT("Save leaves pause intact"), GM->State == ETetrisState::Paused);
        TestTrue(TEXT("Save leaves live grid intact"), GM->Board.Grid == Before.Grid);
        TestEqual(TEXT("Save leaves clock intact"), GM->Board.Elapsed, Before.Elapsed);
        TestEqual(TEXT("Save leaves random state intact"), GM->Board.Random.GetCurrentSeed(), Before.Random.GetCurrentSeed());
        // Mutate only this test-created file to simulate external corruption.
        const TArray<uint8> CorruptBytes = {1, 2, 3};
        TestTrue(TEXT("Synthetic corruption fixture written"), FFileHelper::SaveArrayToFile(CorruptBytes, *First));
        TestTrue(TEXT("Corrupted cache republished safely"), GM->SaveCurrentReplay(Path));
        TestNotEqual(TEXT("Corrupt file never overwritten"), Path, First);
        TArray<uint8> StillCorrupt;
        FFileHelper::LoadFileToArray(StillCorrupt, *First);
        TestTrue(TEXT("Original synthetic corrupt bytes preserved"), StillCorrupt == CorruptBytes);
        TestTrue(TEXT("Replacement is valid"), TetrisReplayStorage::Load(FPaths::GetCleanFilename(Path), Loaded));
        TestEqual(TEXT("Replacement retains command count"), Loaded.Commands.Num(), 1);
        GM->State = ETetrisState::Playing;
        GM->ExecuteSimulationCommand({TetrisReplay::EAction::Right, 0.f});
        TestTrue(TEXT("Changed snapshot publishes"), GM->SaveCurrentReplay(Path));
        TestNotEqual(TEXT("Changed snapshot has new immutable file"), Path, First);
        GM->ReplayRecorder.Invalidate();
        const FString Previous = Path;
        TestFalse(TEXT("Invalid recording cannot save stale snapshot"), GM->SaveCurrentReplay(Path));
        TestEqual(TEXT("Invalid save preserves output"), Path, Previous);
        GM->StartGame(ETetrisMode::Sprint20);
        TestFalse(TEXT("New game cannot reuse previous snapshot"), GM->SaveCurrentReplay(Path));
    }
    World->DestroyWorld(false);
    return true;
}
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FTetrisReplaySaveBinding,
    "Tetris3D.Tests.Replay.ProductionSaveKeyBinding",
    EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
bool FTetrisReplaySaveBinding::RunTest(const FString&)
{
    UWorld* World = UWorld::CreateWorld(EWorldType::Game, false);
    if (!TestNotNull(TEXT("Binding test world"), World)) return false;
    ATetrisBoardActor* Board = World->SpawnActor<ATetrisBoardActor>();
    if (!TestNotNull(TEXT("Production board actor"), Board))
    { World->DestroyWorld(false); return false; }
    UInputComponent* Bindings = NewObject<UInputComponent>(Board);
    Board->SetupPlayerInputComponent(Bindings);
    int32 SaveCount = 0;
    for (auto& Binding : Bindings->KeyBindings)
    {
        if (Binding.Chord.Key == EKeys::F6 && Binding.KeyEvent == IE_Pressed)
        {
            ++SaveCount;
            TestTrue(TEXT("Save available during engine pause"), Binding.bExecuteWhenPaused);
            TestTrue(TEXT("Production delegate bound"), Binding.KeyDelegate.IsBound());
            // Exercise the actual bound handler without GameMode: safe no-save failure.
            Binding.KeyDelegate.Execute(Binding.Chord.Key);
        }
    }
    TestEqual(TEXT("Exactly one default save shortcut"), SaveCount, 1);
    TestFalse(TEXT("No authoritative GameMode cannot save"), Board->SaveReplaySnapshot());
    World->DestroyWorld(false);
    return true;
}
#endif
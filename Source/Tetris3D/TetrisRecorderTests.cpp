#if WITH_DEV_AUTOMATION_TESTS
#include "Misc/AutomationTest.h"
#include "TetrisReplayRecorder.h"
#include "TetrisGameMode.h"
#include "TetrisReplayStorage.h"
#include "Misc/Paths.h"
#include "Engine/World.h"
#include <limits>

namespace TetrisRecorderTests
{
    // Deliberately independent of Replay::Apply and the production dispatcher.
    void Reference(FTetrisBoardState& S, const TetrisReplay::FCommand& C)
    {
        using namespace TetrisReplay;
        if (S.bGameOver) return;
        switch (C.Action)
        {
        case EAction::Advance: FTetrisCore::Tick(S, C.Seconds); break;
        case EAction::Left: FTetrisCore::TryMove(S, -1, 0); break;
        case EAction::Right: FTetrisCore::TryMove(S, 1, 0); break;
        case EAction::SoftDrop: if (FTetrisCore::TryMove(S, 0, 1)) ++S.Score; break;
        case EAction::CW: FTetrisCore::TryRotate(S, 1); break;
        case EAction::CCW: FTetrisCore::TryRotate(S, -1); break;
        case EAction::HalfTurn: FTetrisCore::TryRotate(S, 2); break;
        case EAction::HardDrop:
        {
            const int32 Distance = FTetrisCore::HardDrop(S);
            if (Distance > 0) S.Score += Distance * 2;
            FTetrisCore::Lock(S);
            break;
        }
        case EAction::Hold: FTetrisCore::DoHold(S); break;
        default: break;
        }
    }

    void Equal(FAutomationTestBase& T, const FTetrisBoardState& A, const FTetrisBoardState& B)
    {
#define CHECK_FIELD(F) T.TestEqual(TEXT(#F), A.F, B.F)
        CHECK_FIELD(InitialSeed); CHECK_FIELD(BagIdx); CHECK_FIELD(Score); CHECK_FIELD(Lines);
        CHECK_FIELD(Level); CHECK_FIELD(Combo); CHECK_FIELD(B2B); CHECK_FIELD(Pieces);
        CHECK_FIELD(Elapsed); CHECK_FIELD(MaxCombo); CHECK_FIELD(bGameOver); CHECK_FIELD(bCleared);
        CHECK_FIELD(bHeldUsed); CHECK_FIELD(HoldCount); CHECK_FIELD(bLastSuccessfulRotation);
        CHECK_FIELD(LastRotationKick); CHECK_FIELD(bLastRotationWas180); CHECK_FIELD(LastClear);
        CHECK_FIELD(bLastTSpin); CHECK_FIELD(LastCombo); CHECK_FIELD(bLastB2B); CHECK_FIELD(LastPPS);
        CHECK_FIELD(LastFall); CHECK_FIELD(LockTimer); CHECK_FIELD(LockResets); CHECK_FIELD(PendingTickTime);
#undef CHECK_FIELD
        T.TestEqual(TEXT("Mode"), static_cast<uint8>(A.Mode), static_cast<uint8>(B.Mode));
        T.TestEqual(TEXT("TSpin"), static_cast<uint8>(A.LastTSpinKind), static_cast<uint8>(B.LastTSpinKind));
        T.TestTrue(TEXT("Bag"), A.Bag == B.Bag);
        T.TestTrue(TEXT("Grid"), A.Grid == B.Grid);
        T.TestEqual(TEXT("Random state"), A.Random.GetCurrentSeed(), B.Random.GetCurrentSeed());
        const FActivePiece* AP[] = {&A.Cur, &A.Next, &A.Held};
        const FActivePiece* BP[] = {&B.Cur, &B.Next, &B.Held};
        for (int32 I = 0; I < 3; ++I)
        {
            T.TestEqual(TEXT("Piece type"), AP[I]->Type, BP[I]->Type);
            T.TestEqual(TEXT("Piece rotation"), AP[I]->Rot, BP[I]->Rot);
            T.TestEqual(TEXT("Piece X"), AP[I]->X, BP[I]->X);
            T.TestEqual(TEXT("Piece Y"), AP[I]->Y, BP[I]->Y);
            T.TestEqual(TEXT("Piece I"), AP[I]->IsI, BP[I]->IsI);
        }
    }
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FTetrisRecorderBounds, "Tetris3D.Tests.Replay.RecorderBounds", EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
bool FTetrisRecorderBounds::RunTest(const FString&)
{
    using namespace TetrisReplay;
    FRecorder Recorder;
    FRecording Out; Out.Seed = 999;
    TestFalse(TEXT("Not begun cannot export"), Recorder.CopyRecording(Out));
    TestFalse(TEXT("Not begun cannot record"), Recorder.Record({EAction::Left, 0.f}));
    Recorder.Begin(ETetrisMode::Endless, 31);
    bool bAll = true;
    for (int32 I = 0; I < 100000; ++I) bAll &= Recorder.Record({EAction::Left, 0.f});
    TestTrue(TEXT("100000 commands accepted"), bAll);
    TestTrue(TEXT("Exact count exports"), Recorder.CopyRecording(Out));
    TestEqual(TEXT("Exact count"), Out.Commands.Num(), 100000);
    TestFalse(TEXT("Overflow invalidates"), Recorder.Record({EAction::Right, 0.f}));
    Out.Seed = 999;
    TestFalse(TEXT("No truncated export"), Recorder.CopyRecording(Out));
    TestEqual(TEXT("Failed export untouched"), Out.Seed, 999);
    TestFalse(TEXT("Invalid remains invalid"), Recorder.Record({EAction::Left, 0.f}));
    Recorder.Begin(ETetrisMode::Endless, -12);
    bAll = true;
    for (int32 I = 0; I < 3600; ++I) bAll &= Recorder.Record({EAction::Advance, 1.f});
    TestTrue(TEXT("3600 seconds accepted"), bAll);
    TestTrue(TEXT("Exact time exports"), Recorder.CopyRecording(Out));
    TestTrue(TEXT("Export validates"), Validate(Out));
    TestFalse(TEXT("Time overflow invalidates"), Recorder.Record({EAction::Advance, .001f}));
    TestFalse(TEXT("No time-truncated export"), Recorder.CopyRecording(Out));
    Recorder.Begin(ETetrisMode::Sprint20, 7);
    TestTrue(TEXT("New session recovers"), Recorder.CopyRecording(Out));
    TestEqual(TEXT("New session cleared"), Out.Commands.Num(), 0);
    TestEqual(TEXT("New seed"), Out.Seed, 7);
    return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FTetrisRecorderInvalid, "Tetris3D.Tests.Replay.RecorderInvalid", EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
bool FTetrisRecorderInvalid::RunTest(const FString&)
{
    using namespace TetrisReplay;
    FRecorder Recorder;
    const FCommand Invalid[] = {{EAction::Advance, -1.f}, {EAction::Advance, 1.01f},
        {EAction::Advance, std::numeric_limits<float>::quiet_NaN()},
        {EAction::Advance, std::numeric_limits<float>::infinity()},
        {EAction::Left, .1f}, {static_cast<EAction>(255), 0.f}};
    for (const FCommand& C : Invalid)
    {
        Recorder.Begin(ETetrisMode::Endless, 1);
        Recorder.Record({EAction::Right, 0.f});
        TestFalse(TEXT("Invalid command rejected"), Recorder.Record(C));
        TestTrue(TEXT("Explicit invalid status"), Recorder.GetStatus() == ERecorderStatus::Invalid);
        FRecording Out;
        TestFalse(TEXT("Prefix cannot export"), Recorder.CopyRecording(Out));
    }
    Recorder.Begin(ETetrisMode::Count, 1);
    FRecording Out;
    TestFalse(TEXT("Invalid mode cannot export"), Recorder.CopyRecording(Out));
    return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FTetrisRecorderProduction, "Tetris3D.Tests.Replay.ProductionAgainstIndependentCore", EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
bool FTetrisRecorderProduction::RunTest(const FString&)
{
    using namespace TetrisReplay;
    UWorld* World = UWorld::CreateWorld(EWorldType::Game, false);
    if (!TestNotNull(TEXT("Test world"), World)) return false;
    ATetrisGameMode* GM = World->SpawnActor<ATetrisGameMode>();
    if (!TestNotNull(TEXT("Production GameMode"), GM)) { World->DestroyWorld(false); return false; }
    GM->StartGame(ETetrisMode::Endless);
    FRecording Initial;
    TestTrue(TEXT("StartGame begins recording"), GM->ReplayRecorder.CopyRecording(Initial));
    TestEqual(TEXT("Actual seed recorded"), Initial.Seed, GM->Board.InitialSeed);
    FTetrisBoardState Expected;
    FTetrisCore::NewGame(Expected, Initial.Mode, Initial.Seed);
    TArray<FCommand> Commands;
    for (int32 I = 0; I < 14; ++I) Commands.Add({EAction::Left, 0.f}); // includes blocked attempts
    Commands.Add({EAction::Hold, 0.f}); Commands.Add({EAction::Hold, 0.f}); // rejected second hold
    for (int32 I = 0; I < 6; ++I)
    {
        Commands.Add({EAction::Advance, .016f}); Commands.Add({EAction::Right, 0.f});
        Commands.Add({EAction::CW, 0.f}); Commands.Add({EAction::CCW, 0.f});
        Commands.Add({EAction::HalfTurn, 0.f}); Commands.Add({EAction::SoftDrop, 0.f});
        Commands.Add({EAction::SoftDrop, 0.f}); Commands.Add({EAction::HardDrop, 0.f});
    }
    for (const FCommand& C : Commands)
    {
        GM->ExecuteSimulationCommand(C);
        TetrisRecorderTests::Reference(Expected, C);
        TetrisRecorderTests::Equal(*this, GM->Board, Expected);
    }
    FRecording Recording;
    TestTrue(TEXT("Production exports"), GM->ReplayRecorder.CopyRecording(Recording));
    TestEqual(TEXT("All attempts recorded"), Recording.Commands.Num(), Commands.Num());
    for (int32 I = 0; I < Commands.Num(); ++I)
    {
        TestEqual(TEXT("Dispatch order"), static_cast<uint8>(Recording.Commands[I].Action), static_cast<uint8>(Commands[I].Action));
        TestEqual(TEXT("Unchanged delta"), Recording.Commands[I].Seconds, Commands[I].Seconds);
    }
    FTetrisBoardState Played;
    TestTrue(TEXT("Production recording replays"), Play(Recording, Played));
    TetrisRecorderTests::Equal(*this, Played, Expected);
    GM->State = ETetrisState::Paused;
    TestFalse(TEXT("Pause dispatch ignored"), GM->ExecuteSimulationCommand({EAction::Left, 0.f}));
    TestTrue(TEXT("Paused recording available"), GM->ReplayRecorder.CopyRecording(Recording));
    TestEqual(TEXT("Pause not recorded"), Recording.Commands.Num(), Commands.Num());
    GM->State = ETetrisState::Playing;
    // A large delta must be applied once unchanged, not split into replay-sized chunks.
    GM->ExecuteSimulationCommand({EAction::Advance, 10000.f});
    FTetrisCore::Tick(Expected, 10000.f);
    TetrisRecorderTests::Equal(*this, GM->Board, Expected);
    TestFalse(TEXT("Large delta invalidates entire export"), GM->ReplayRecorder.CopyRecording(Recording));
    GM->ExecuteSimulationCommand({EAction::Advance, 0.f});
    FTetrisCore::Tick(Expected, 0.f);
    TetrisRecorderTests::Equal(*this, GM->Board, Expected);
    World->DestroyWorld(false);
    return true;
}
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FTetrisRecorderDiskRoundTrip,
    "Tetris3D.Tests.Replay.SevenModeProductionDiskRoundTrip",
    EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
bool FTetrisRecorderDiskRoundTrip::RunTest(const FString&)
{
    using namespace TetrisReplay;
    UWorld* World = UWorld::CreateWorld(EWorldType::Game, false);
    if (!TestNotNull(TEXT("Round-trip world"), World)) return false;
    ATetrisGameMode* GM = World->SpawnActor<ATetrisGameMode>();
    if (!TestNotNull(TEXT("Round-trip GameMode"), GM))
    {
        World->DestroyWorld(false);
        return false;
    }
    TSet<FString> SavedPaths;
    for (int32 Mode = 0; Mode < static_cast<int32>(ETetrisMode::Count); ++Mode)
    {
        GM->StartGame(static_cast<ETetrisMode>(Mode));
        const FCommand Commands[] = {
            {EAction::Advance, .016f}, {EAction::Left, 0.f},
            {EAction::CW, 0.f}, {EAction::SoftDrop, 0.f},
            {EAction::Hold, 0.f}, {EAction::Hold, 0.f},
            {EAction::Advance, .025f}, {EAction::Right, 0.f},
            {EAction::CCW, 0.f}, {EAction::HardDrop, 0.f},
            {EAction::Advance, .05f}, {EAction::HalfTurn, 0.f},
            {EAction::HardDrop, 0.f}
        };
        for (const auto& Command : Commands) GM->ExecuteSimulationCommand(Command);
        FRecording Recorded;
        if (!TestTrue(TEXT("Production recording exports"), GM->ReplayRecorder.CopyRecording(Recorded))) continue;
        FString Path;
        if (!TestTrue(TEXT("Production recording publishes"), TetrisReplayStorage::SaveNew(Recorded, Path))) continue;
        TestFalse(TEXT("Each mode publishes a distinct file"), SavedPaths.Contains(Path));
        SavedPaths.Add(Path);
        FRecording Loaded;
        if (!TestTrue(TEXT("Published recording reloads"), TetrisReplayStorage::Load(FPaths::GetCleanFilename(Path), Loaded))) continue;
        TestEqual(TEXT("Loaded seed matches live seed"), Loaded.Seed, GM->Board.InitialSeed);
        TestEqual(TEXT("Loaded command count"), Loaded.Commands.Num(), static_cast<int32>(UE_ARRAY_COUNT(Commands)));
        FTetrisBoardState Played;
        if (!TestTrue(TEXT("Reloaded recording plays"), Play(Loaded, Played))) continue;
        TetrisRecorderTests::Equal(*this, Played, GM->Board);
    }
    TestEqual(TEXT("Seven immutable recordings published"), SavedPaths.Num(), 7);
    AddInfo(TEXT("Seven synthetic mode recordings retained in Saved/Replays; no existing files replaced."));
    World->DestroyWorld(false);
    return true;
}
#endif

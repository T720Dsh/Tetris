// Deterministic, bounded pure-core lock timing contracts. No world or latent waits.
#if WITH_DEV_AUTOMATION_TESTS
#include "Misc/AutomationTest.h"
#include "TetrisCore.h"
#include <limits>

namespace
{
    FTetrisBoardState LockFixture(int32 Type = 2, int32 Y = 19)
    {
        FTetrisBoardState S;
        FTetrisCore::Init(S);
        S.Cur.Type = Type; S.Cur.X = 3; S.Cur.Y = Y;
        S.Next.Type = 2; // valid preview as in production NewGame
        S.Bag.Init(2, 100); // avoid randomness across automatic spawn boundaries
        return S;
    }

    bool SameGrid(const FTetrisBoardState& A, const FTetrisBoardState& B)
    {
        for (int32 X = 0; X < TetrisConst::BoardW; ++X)
            for (int32 Y = 0; Y < TetrisConst::BoardH; ++Y)
                if (A.Grid[X][Y] != B.Grid[X][Y]) return false;
        return true;
    }
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FTetrisGroundedLock, "Tetris3D.Tests.Lock.GroundedDelay",
    EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
bool FTetrisGroundedLock::RunTest(const FString& Parameters)
{
    auto S = LockFixture();
    FTetrisCore::Tick(S, .49f);
    TestEqual(TEXT("Grounded piece waits for half second"), S.Pieces, 0);
    FTetrisCore::Tick(S, .02f);
    TestEqual(TEXT("Grounded piece locks automatically"), S.Pieces, 1);
    TestEqual(TEXT("Automatic lock resets lock timer"), S.LockTimer, 0.f);
    TestEqual(TEXT("Automatic lock resets allowance"), S.LockResets, 0);
    TestTrue(TEXT("Remaining frame time reaches next piece"), FMath::IsNearlyEqual(S.LastFall, .01f));
    TestTrue(TEXT("Elapsed counted once across spawn"), FMath::IsNearlyEqual(S.Elapsed, .51f));

    S = LockFixture(2, 18); S.Level = 20;
    const float Interval = 1.f / FTetrisCore::GravitySpeed(S.Level);
    FTetrisCore::Tick(S, Interval + .25f);
    TestEqual(TEXT("Falls to floor"), S.Cur.Y, 19);
    TestEqual(TEXT("Does not lock on landing"), S.Pieces, 0);
    TestTrue(TEXT("Only post-landing time counts"), FMath::IsNearlyEqual(S.LockTimer, .25f));
    FTetrisCore::Tick(S, .24f);
    TestEqual(TEXT("Air time was not counted toward lock"), S.Pieces, 0);
    FTetrisCore::Tick(S, .02f);
    TestEqual(TEXT("Post-landing half second locks"), S.Pieces, 1);
    return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FTetrisLockFramePartition, "Tetris3D.Tests.Lock.FramePartition",
    EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
bool FTetrisLockFramePartition::RunTest(const FString& Parameters)
{
    for (int32 Level : {1, 20})
    {
        auto Large = LockFixture(2, 1); Large.Level = Level;
        auto Small = Large;
        const float Interval = 1.f / FTetrisCore::GravitySpeed(Level);
        const float Duration = Interval * 3.25f;
        FTetrisCore::Tick(Large, Duration);
        for (int32 I = 0; I < 65; ++I) FTetrisCore::Tick(Small, Duration / 65.f);
        TestEqual(TEXT("Low/high gravity large frame preserves all three falls"), Large.Cur.Y, 4);
        TestEqual(TEXT("Partition preserves row"), Large.Cur.Y, Small.Cur.Y);
        TestTrue(TEXT("Partition preserves remainder"), FMath::IsNearlyEqual(Large.LastFall, Small.LastFall, .001f));
        TestTrue(TEXT("Partition preserves elapsed"), FMath::IsNearlyEqual(Large.Elapsed, Small.Elapsed, .001f));
    }
    auto Large = LockFixture(2, 18); Large.Level = 20;
    auto Small = Large;
    FTetrisCore::Tick(Large, .8f);
    for (int32 I = 0; I < 80; ++I) FTetrisCore::Tick(Small, .01f);
    TestEqual(TEXT("Partition across lock preserves piece count"), Large.Pieces, Small.Pieces);
    TestEqual(TEXT("Partition across spawn preserves row"), Large.Cur.Y, Small.Cur.Y);
    TestTrue(TEXT("Partition across lock preserves grid"), SameGrid(Large, Small));
    TestTrue(TEXT("Partition across lock preserves remainder"), FMath::IsNearlyEqual(Large.LastFall, Small.LastFall, .0001f));
    return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FTetrisLockResetBudget, "Tetris3D.Tests.Lock.ActionResetBudget",
    EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
bool FTetrisLockResetBudget::RunTest(const FString& Parameters)
{
    auto S = LockFixture();
    for (int32 I = 0; I < 15; ++I)
    {
        FTetrisCore::Tick(S, .1f);
        TestTrue(TEXT("Grounded lateral move succeeds"), FTetrisCore::TryMove(S, I % 2 == 0 ? 1 : -1, 0));
        TestEqual(TEXT("Allowed move resets timer"), S.LockTimer, 0.f);
        TestEqual(TEXT("Reset count grows only to fifteen"), S.LockResets, I + 1);
    }
    FTetrisCore::Tick(S, .3f);
    TestTrue(TEXT("Movement still works at budget cap"), FTetrisCore::TryMove(S, -1, 0));
    TestTrue(TEXT("Sixteenth move cannot extend lock"), FMath::IsNearlyEqual(S.LockTimer, .3f));
    TestEqual(TEXT("Budget remains capped"), S.LockResets, 15);
    FTetrisCore::Tick(S, .21f);
    TestEqual(TEXT("Movement cannot prevent eventual lock"), S.Pieces, 1);

    S = LockFixture(); FTetrisCore::Tick(S, .2f);
    TestFalse(TEXT("Blocked move rejected"), FTetrisCore::TryMove(S, 20, 0));
    TestFalse(TEXT("Blocked downward move rejected"), FTetrisCore::TryMove(S, 0, 1));
    TestTrue(TEXT("Zero move accepted without extending lock"), FTetrisCore::TryMove(S, 0, 0));
    TestTrue(TEXT("O rotation remains accepted"), FTetrisCore::TryRotate(S, 1));
    TestFalse(TEXT("Invalid rotation rejected"), FTetrisCore::TryRotate(S, 0));
    TestTrue(TEXT("Failures and invariant inputs preserve timer"), FMath::IsNearlyEqual(S.LockTimer, .2f));
    TestEqual(TEXT("Failures and invariant inputs consume no budget"), S.LockResets, 0);

    S = LockFixture(3); FTetrisCore::Tick(S, .2f);
    TestTrue(TEXT("Grounded actual rotation succeeds"), FTetrisCore::TryRotate(S, -1));
    TestEqual(TEXT("Actual rotation resets timer"), S.LockTimer, 0.f);
    TestEqual(TEXT("Actual rotation uses one reset"), S.LockResets, 1);
    // Enclose a valid T with garbage, making every alternate orientation/kick fail.
    S = LockFixture(3, 6);
    TArray<TPair<int32,int32>> Cells;
    FTetrisCore::FillCells(S, S.Cur, Cells, true);
    for (auto& Column : S.Grid) for (int32& Cell : Column) Cell = 7;
    for (const auto& Cell : Cells) S.Grid[Cell.Key][Cell.Value] = 0;
    S.LockTimer = .2f;
    TestFalse(TEXT("Blocked rotation rejected"), FTetrisCore::TryRotate(S, 1));
    TestEqual(TEXT("Blocked rotation preserves timer"), S.LockTimer, .2f);
    TestEqual(TEXT("Blocked rotation consumes no reset"), S.LockResets, 0);
    return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FTetrisLockLedge, "Tetris3D.Tests.Lock.AirborneBudget",
    EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
bool FTetrisLockLedge::RunTest(const FString& Parameters)
{
    auto S = LockFixture(2, 8);
    S.Grid[4][11] = 7; // O supported only under its left cell
    FTetrisCore::Tick(S, .3f);
    TestTrue(TEXT("Move off ledge succeeds"), FTetrisCore::TryMove(S, 1, 0));
    TestEqual(TEXT("Leaving ground uses a reset"), S.LockResets, 1);
    S.LockTimer = .2f; S.LockResets = 15;
    FTetrisCore::Tick(S, .3f); // level 1 is too slow to fall during this interval
    TestEqual(TEXT("Air time pauses prior lock timer"), S.LockTimer, .2f);
    TestEqual(TEXT("Air time never replenishes budget"), S.LockResets, 15);
    TestTrue(TEXT("Return to ledge succeeds"), FTetrisCore::TryMove(S, -1, 0));
    TestEqual(TEXT("Airborne move cannot clear capped timer"), S.LockTimer, .2f);
    FTetrisCore::Tick(S, .31f);
    TestEqual(TEXT("Re-grounding at cap still locks"), S.Pieces, 1);
    return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FTetrisLockLifecycle, "Tetris3D.Tests.Lock.LifecycleAndDelta",
    EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
bool FTetrisLockLifecycle::RunTest(const FString& Parameters)
{
    for (int32 Action = 0; Action < 4; ++Action)
    {
        auto S = LockFixture();
        S.LastFall = .12f; S.LockTimer = .3f; S.LockResets = 7;
        if (Action == 0) TestTrue(TEXT("Explicit spawn succeeds"), FTetrisCore::TrySpawn(S, S.Cur));
        if (Action == 1) TestTrue(TEXT("Empty hold succeeds"), FTetrisCore::DoHold(S));
        if (Action == 2) { S.Held.Type = 3; TestTrue(TEXT("Swap hold succeeds"), FTetrisCore::DoHold(S)); }
        if (Action == 3) FTetrisCore::Lock(S);
        TestEqual(TEXT("Lifecycle clears gravity remainder"), S.LastFall, 0.f);
        TestEqual(TEXT("Lifecycle clears lock timer"), S.LockTimer, 0.f);
        TestEqual(TEXT("Lifecycle clears reset budget"), S.LockResets, 0);
    }
    auto S = LockFixture();
    S.LastFall = .12f; S.LockTimer = .3f; S.LockResets = 7; S.PendingTickTime = .1;
    for (float Delta : {-1.f, std::numeric_limits<float>::infinity(), -std::numeric_limits<float>::infinity(), std::numeric_limits<float>::quiet_NaN()})
        FTetrisCore::Tick(S, Delta);
    TestEqual(TEXT("Invalid deltas do not advance elapsed"), S.Elapsed, 0.f);
    TestEqual(TEXT("Invalid deltas preserve gravity remainder"), S.LastFall, .12f);
    TestEqual(TEXT("Invalid deltas preserve lock timer"), S.LockTimer, .3f);
    TestEqual(TEXT("Invalid deltas preserve reset count"), S.LockResets, 7);
    TestEqual(TEXT("Invalid deltas do not drain queued time"), S.PendingTickTime, .1);
    S.PendingTickTime = 0.0;
    FTetrisCore::Tick(S, 0.f);
    TestEqual(TEXT("Zero delta without backlog does not advance"), S.LockTimer, .3f);
    // A maximal finite delta must return after bounded events or safe top-out.
    S = LockFixture(2, 1); S.Level = 20;
    FTetrisCore::Tick(S, std::numeric_limits<float>::max());
    TestTrue(TEXT("Extreme delta remains bounded"), S.Pieces <= 512);
    TestTrue(TEXT("Extreme delta cannot poison elapsed"), FMath::IsFinite(S.Elapsed));
    TestTrue(TEXT("Extreme delta either tops out or retains time"), S.bGameOver || S.PendingTickTime > 0.0);
    return true;
}
#endif

#if WITH_DEV_AUTOMATION_TESTS
#include "Misc/AutomationTest.h"
#include "TetrisInputRepeat.h"
#include <limits>

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FTetrisInputRepeatContracts, "Tetris3D.Tests.InputRepeat.Contracts",
    EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
bool FTetrisInputRepeatContracts::RunTest(const FString&)
{
    FTetrisInputRepeatState S;
    int32 N = 0;
    auto Move = [&](int32) { ++N; };
    TestTrue(TEXT("First press accepted"), S.Press(1));
    TestFalse(TEXT("Duplicate pressed ignored"), S.Press(1));
    S.Advance(129, 130, 30, 10, Move);
    TestEqual(TEXT("Below DAS"), N, 0);
    S.Advance(1, 130, 30, 10, Move);
    TestEqual(TEXT("DAS threshold immediate"), N, 1);
    S.Advance(90, 130, 30, 10, Move);
    TestEqual(TEXT("ARR compensation"), N, 4);
    S.Press(-1);
    S.Release(-1);
    TestEqual(TEXT("Release restores right"), S.ActiveDirection(), 1);
    N = 0;
    S.Advance(129, 130, 30, 10, Move);
    TestEqual(TEXT("Restored direction restarts DAS"), N, 0);
    S.Advance(1, 130, 30, 10, Move);
    TestEqual(TEXT("Restored direction repeats at DAS"), N, 1);
    S.Clear();
    TestEqual(TEXT("Clear removes held directions"), S.ActiveDirection(), 0);
    return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FTetrisInputPartitions, "Tetris3D.Tests.InputRepeat.FramePartitions",
    EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
bool FTetrisInputPartitions::RunTest(const FString&)
{
    for (int32 Frames : {1, 10, 30, 60, 144})
    {
        FTetrisInputRepeatState S;
        S.Press(1);
        int32 Count = 0;
        for (int32 I = 0; I < Frames; ++I)
            S.Advance(1000.0 / Frames, 130, 30, 10, [&](int32) { ++Count; });
        // 130, 160, ..., 1000ms inclusive: thirty repeats, excluding initial Press.
        TestEqual(FString::Printf(TEXT("Repeat count over 1 second / %d frames"), Frames), Count, 30);
    }
    return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FTetrisInputBounds, "Tetris3D.Tests.InputRepeat.BoundsAndZeroARR",
    EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
bool FTetrisInputBounds::RunTest(const FString&)
{
    FTetrisInputRepeatState S;
    S.Press(1);
    int32 X = 3;
    S.Advance(130, 130, 0, 10, [&](int32 D) { X = FMath::Clamp(X + D, 0, 9); });
    TestEqual(TEXT("Zero ARR reaches wall"), X, 9);
    S.Advance(0, 130, 0, 10, [&](int32 D) { X = FMath::Clamp(X + D, 0, 9); });
    TestEqual(TEXT("Zero ARR cannot leave wall"), X, 9);
    S.Clear(); S.Press(1);
    int32 Count = 0;
    auto Move = [&](int32) { ++Count; };
    for (double Delta : {-1.0, std::numeric_limits<double>::infinity(),
                         std::numeric_limits<double>::quiet_NaN()})
        S.Advance(Delta, 130, 30, 10, Move);
    TestEqual(TEXT("Invalid delta ignored"), Count, 0);
    TestEqual(TEXT("Invalid delta preserves DAS"), S.DasElapsedMs, 0.0);
    S.Advance(130, 1001, -1, 10, Move);
    TestEqual(TEXT("Invalid settings use defaults"), Count, 1);
    Count = 0;
    S.Advance(std::numeric_limits<double>::max(), 130, 30, 10, Move);
    TestTrue(TEXT("Extreme delta bounded per call"), Count <= 256);
    TestTrue(TEXT("Extreme input cannot poison accumulator"), FMath::IsFinite(S.ArrElapsedMs));
    return true;
}
#endif

// Bounded baseline tests: never invoke HardDrop or a game world before floor safety is fixed.
#if WITH_DEV_AUTOMATION_TESTS
#include "Misc/AutomationTest.h"
#include "TetrisCore.h"
#include "TetrisModeRules.h"

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FTetrisBaseline, "Tetris3D.Tests.Baseline",
    EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
bool FTetrisBaseline::RunTest(const FString& Parameters)
{
    FTetrisBoardState S;
    FTetrisCore::NewGame(S, ETetrisMode::Sprint20);
    TestEqual(TEXT("Columns"), S.Grid.Num(), 10);
    TestEqual(TEXT("Rows"), S.Grid[0].Num(), 22);
    TestEqual(TEXT("Initial score"), S.Score, 0);
    TSet<int32> Types;
    for (int32 Type : S.Bag) Types.Add(Type);
    TestEqual(TEXT("Seven unique bag pieces"), Types.Num(), 7);
    for (int32 Type = 1; Type <= 7; ++Type)
    {
        TestTrue(TEXT("Bag contains each type"), Types.Contains(Type));
        int32 Cells = 0;
        for (int32 R = 0; R < 4; ++R)
            for (int32 C = 0; C < 4; ++C)
                Cells += FTetrisCore::GetShapeVal(Type, R, C) != 0;
        TestEqual(TEXT("Tetromino has four cells"), Cells, 4);
    }
    TestTrue(TEXT("Initial piece fits"), FTetrisCore::CanPlace(S, S.Cur));
    const int32 Before = S.Cur.Type;
    TestTrue(TEXT("First hold accepted"), FTetrisCore::DoHold(S));
    TestEqual(TEXT("Held identity"), S.Held.Type, Before);
    TestFalse(TEXT("Repeated hold rejected"), FTetrisCore::DoHold(S));
    return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FTetrisFloorContract, "Tetris3D.Tests.Contracts.FloorBoundary",
    EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
bool FTetrisFloorContract::RunTest(const FString& Parameters)
{
    FTetrisBoardState S;
    FTetrisCore::Init(S);
    FActivePiece P;
    P.Type = 2; P.X = 3; P.Y = TetrisConst::BoardH;
    TestFalse(TEXT("Piece wholly below floor must be rejected (prevents infinite hard-drop/ghost loops)"),
        FTetrisCore::CanPlace(S, P));
    return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FTetrisZeroScoreContract, "Tetris3D.Tests.Contracts.ZeroLineScore",
    EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
bool FTetrisZeroScoreContract::RunTest(const FString& Parameters)
{
    FTetrisBoardState S;
    FTetrisCore::Init(S);
    int32 Combo = -1; bool B2B = false;
    TestEqual(TEXT("No line clear earns no clear points"), FTetrisCore::ScoreForClear(S, 0, false, Combo, B2B), 0);
    return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FTetrisRotationContract, "Tetris3D.Tests.Contracts.RotationGeometry",
    EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
bool FTetrisRotationContract::RunTest(const FString& Parameters)
{
    FTetrisBoardState S;
    FTetrisCore::Init(S);
    S.Cur.Type = 1; S.Cur.IsI = true; S.Cur.X = 3; S.Cur.Y = 4;
    TestTrue(TEXT("Rotate in empty board"), FTetrisCore::TryRotate(S, 1));
    TArray<TPair<int32,int32>> Cells;
    FTetrisCore::FillCells(S, S.Cur, Cells, true);
    TSet<int32> Rows;
    for (const auto& Cell : Cells) Rows.Add(Cell.Value);
    TestEqual(TEXT("Rotated I spans four rows"), Rows.Num(), 4);
    return true;
}
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FTetrisDropSafety, "Tetris3D.Tests.Safety.BoundedDrop",
    EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
bool FTetrisDropSafety::RunTest(const FString& Parameters)
{
    for (int32 Type = 1; Type <= 7; ++Type)
    {
        FTetrisBoardState S;
        FTetrisCore::Init(S);
        S.Cur.Type = Type; S.Cur.X = 3; S.Cur.Y = 1;
        const int32 Distance = FTetrisCore::HardDrop(S);
        TestTrue(TEXT("Drop distance bounded"), Distance > 0 && Distance <= TetrisConst::BoardH);
        TestTrue(TEXT("Landed piece valid"), FTetrisCore::CanPlace(S, S.Cur));
        TestFalse(TEXT("Cannot fall below landed position"), FTetrisCore::TryMove(S, 0, 1));
        TestEqual(TEXT("Repeat drop is stationary"), FTetrisCore::HardDrop(S), 0);
    }
    FTetrisBoardState Invalid;
    FTetrisCore::Init(Invalid);
    TestFalse(TEXT("No piece cannot be placed"), FTetrisCore::CanPlace(Invalid, Invalid.Cur));
    TestEqual(TEXT("No piece cannot drop"), FTetrisCore::HardDrop(Invalid), 0);
    return true;
}
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FTetrisGeometryAgreement, "Tetris3D.Tests.Geometry.RenderingCollisionLockAgree",
    EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
bool FTetrisGeometryAgreement::RunTest(const FString& Parameters)
{
    for (int32 Type = 1; Type <= 7; ++Type)
    for (int32 Rotation = 0; Rotation < 4; ++Rotation)
    {
        FTetrisBoardState S;
        FTetrisCore::Init(S);
        S.Cur.Type = Type; S.Cur.Rot = Rotation; S.Cur.X = 3; S.Cur.Y = 5;
        TArray<TPair<int32,int32>> Cells;
        FTetrisCore::FillCells(S, S.Cur, Cells, true);
        if (!TestEqual(TEXT("Every orientation has four cells"), Cells.Num(), 4)) continue;
        TestTrue(TEXT("Empty board placement fits"), FTetrisCore::CanPlace(S, S.Cur));
        S.Grid[Cells[0].Key][Cells[0].Value] = 7;
        TestFalse(TEXT("Rendered cell blocks collision"), FTetrisCore::CanPlace(S, S.Cur));
        S.Grid[Cells[0].Key][Cells[0].Value] = 0;
        FTetrisCore::Lock(S);
        for (const auto& Cell : Cells)
            TestEqual(TEXT("Lock writes rendered occupied cell"), S.Grid[Cell.Key][Cell.Value], Type);
        TestEqual(TEXT("No line score from empty-board lock"), S.Score, 0);
    }
    FTetrisBoardState Invalid;
    FTetrisCore::Init(Invalid);
    Invalid.Cur.Type = 1; Invalid.Cur.X = -20;
    FTetrisCore::Lock(Invalid);
    TestTrue(TEXT("Invalid lock fails safely"), Invalid.bGameOver);
    TestEqual(TEXT("Invalid lock does not count a piece"), Invalid.Pieces, 0);
    return true;
}
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FTetrisMultiClear, "Tetris3D.Tests.Lines.AdjacentAndSeparated",
    EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
bool FTetrisMultiClear::RunTest(const FString& Parameters)
{
    for (int32 Gap : {0, 2})
    {
        FTetrisBoardState S;
        FTetrisCore::Init(S);
        const int32 Lower = TetrisConst::BoardH - 1;
        const int32 Upper = Lower - 1 - Gap;
        for (int32 C = 0; C < TetrisConst::BoardW; ++C)
        { S.Grid[C][Lower] = 6; S.Grid[C][Upper] = 7; }
        S.Grid[0][Upper - 1] = 5; // survivor must move down exactly two rows
        S.Cur.Type = 2; S.Cur.X = 3; S.Cur.Y = 3;
        FTetrisCore::Lock(S);
        TestEqual(TEXT("Two rows reported"), S.LastClear, 2);
        TestEqual(TEXT("Survivor compacted by two"), S.Grid[0][Upper + 1], 5);
        int32 Occupied = 0;
        for (const auto& Column : S.Grid) for (int32 Cell : Column) Occupied += Cell != 0;
        TestEqual(TEXT("Only survivor and locked O remain"), Occupied, 5);
    }
    return true;
}
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FTetrisModeGoals, "Tetris3D.Tests.Modes.SevenModeBoundaries",
    EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
bool FTetrisModeGoals::RunTest(const FString& Parameters)
{
    const int32 Goals[] = {20, 40, 100, 1500, 0, 40, 0};
    for (int32 I = 0; I < 7; ++I)
    {
        const auto Mode = static_cast<ETetrisMode>(I);
        TestEqual(TEXT("Explicit mode goal"), TetrisModeRules::LineGoal(Mode), Goals[I]);
        if (Goals[I] > 0)
        {
            TestFalse(TEXT("One line short"), TetrisModeRules::LineGoalReached(Mode, Goals[I]-1));
            TestTrue(TEXT("Exact goal"), TetrisModeRules::LineGoalReached(Mode, Goals[I]));
        }
        else TestFalse(TEXT("No line goal"), TetrisModeRules::LineGoalReached(Mode, 100000));
        TestFalse(TEXT("Below time limit"), TetrisModeRules::TimeLimitReached(Mode, 119.99f));
        TestEqual(TEXT("Only Blitz ends at 120 seconds"), TetrisModeRules::TimeLimitReached(Mode, 120.f), Mode == ETetrisMode::Blitz120);
    }
    TestFalse(TEXT("Sprint100 must not end at sixty"), TetrisModeRules::LineGoalReached(ETetrisMode::Sprint100, 60));
    return true;
}
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FTetrisSRSDirectedTransitions, "Tetris3D.Tests.Rotation.SRSDirectedTransitions",
    EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
bool FTetrisSRSDirectedTransitions::RunTest(const FString& Parameters)
{
    // All eight directed transitions for I and EACH member of JLSTZ.
    for (int32 Type : {1, 3, 4, 5, 6, 7})
    for (int32 From = 0; From < 4; ++From)
    for (int32 Dir : {-1, 1})
    {
        FTetrisBoardState S;
        FTetrisCore::Init(S);
        S.Cur.Type = Type; S.Cur.IsI = Type == 1;
        S.Cur.Rot = From; S.Cur.X = 3; S.Cur.Y = 6;
        const FString Label = FString::Printf(TEXT("Type %d from %d dir %d"), Type, From, Dir);
        TestTrue(Label + TEXT(" starts valid"), FTetrisCore::CanPlace(S, S.Cur));
        for (int32 Step = 1; Step <= 4; ++Step)
        {
            TestTrue(Label + TEXT(" rotates"), FTetrisCore::TryRotate(S, Dir));
            TestEqual(Label + TEXT(" target state"), S.Cur.Rot, (From + Step * Dir + 4) % 4);
            TestTrue(Label + TEXT(" fits"), FTetrisCore::CanPlace(S, S.Cur));
            TestEqual(Label + TEXT(" no horizontal kick needed"), S.Cur.X, 3);
            TestEqual(Label + TEXT(" no vertical kick needed"), S.Cur.Y, 6);
        }
        TestEqual(Label + TEXT(" four turns restore rotation"), S.Cur.Rot, From);
    }
    return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FTetrisSRSBoundaryKicks, "Tetris3D.Tests.Rotation.SRSBoundaryKicks",
    EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
bool FTetrisSRSBoundaryKicks::RunTest(const FString& Parameters)
{
    struct FCase { int32 Type, From, Dir, X, Y, ExpectedX, ExpectedY; };
    // Explicit expected offsets, not derived from the production kick tables.
    const FCase Cases[] = {
        {3, 1, -1, -1, 6, 0, 6},  // T left wall: R -> 0, +1
        {3, 3, -1, 8, 6, 7, 6},   // T right wall with 3x3 pivot: L -> 2, -1
        {1, 1, -1, -2, 6, 0, 6},  // I left wall: R -> 0, +2 (CW reuse fails)
        {1, 3, -1, 8, 6, 6, 6},   // I right wall: L -> 2, -2
        {1, 1, 1, -2, 6, 0, 6},   // I left wall: R -> 2, +2
        {1, 3, 1, 8, 6, 6, 6},    // I right wall: L -> 0, -2
        {3, 0, -1, 3, 19, 4, 18}  // T floor: 0 -> L, SRS (+1,+1) means row -1
    };
    for (const FCase& C : Cases)
    {
        FTetrisBoardState S;
        FTetrisCore::Init(S);
        S.Cur.Type = C.Type; S.Cur.IsI = C.Type == 1;
        S.Cur.Rot = C.From; S.Cur.X = C.X; S.Cur.Y = C.Y;
        const FString Label = FString::Printf(TEXT("Type %d from %d dir %d at (%d,%d)"), C.Type, C.From, C.Dir, C.X, C.Y);
        TestTrue(Label + TEXT(" starts valid"), FTetrisCore::CanPlace(S, S.Cur));
        FActivePiece Unkicked = S.Cur;
        Unkicked.Rot = (C.From + C.Dir + 4) % 4;
        TestFalse(Label + TEXT(" requires kick"), FTetrisCore::CanPlace(S, Unkicked));
        TestTrue(Label + TEXT(" rotates"), FTetrisCore::TryRotate(S, C.Dir));
        TestEqual(Label + TEXT(" rotation"), S.Cur.Rot, Unkicked.Rot);
        TestEqual(Label + TEXT(" kick X"), S.Cur.X, C.ExpectedX);
        TestEqual(Label + TEXT(" kick Y"), S.Cur.Y, C.ExpectedY);
        TestTrue(Label + TEXT(" result fits"), FTetrisCore::CanPlace(S, S.Cur));
    }
    return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FTetrisRotationInputContract, "Tetris3D.Tests.Rotation.InputAndOInvariant",
    EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
bool FTetrisRotationInputContract::RunTest(const FString& Parameters)
{
    for (int32 Type = 1; Type <= 7; ++Type)
    {
        FTetrisBoardState S;
        FTetrisCore::Init(S);
        S.Cur.Type = Type; S.Cur.Rot = 1; S.Cur.X = 3; S.Cur.Y = 6;
        for (int32 Dir : {0, -2, 3, 4, -5, MAX_int32, MIN_int32})
        {
            TestFalse(TEXT("Unsupported direction rejected including O"), FTetrisCore::TryRotate(S, Dir));
            TestEqual(TEXT("Rejected input preserves rotation"), S.Cur.Rot, 1);
            TestEqual(TEXT("Rejected input preserves X"), S.Cur.X, 3);
            TestEqual(TEXT("Rejected input preserves Y"), S.Cur.Y, 6);
        }
        TestTrue(TEXT("180 remains supported"), FTetrisCore::TryRotate(S, 2));
        TestEqual(TEXT("180 target or invariant O"), S.Cur.Rot, Type == 2 ? 1 : 3);
        TestTrue(TEXT("180 result fits"), FTetrisCore::CanPlace(S, S.Cur));
        if (Type == 2)
        {
            for (int32 Dir : {-1, 1, 2})
            {
                TestTrue(TEXT("O accepts supported input"), FTetrisCore::TryRotate(S, Dir));
                TestEqual(TEXT("O rotation unchanged"), S.Cur.Rot, 1);
                TestEqual(TEXT("O X unchanged"), S.Cur.X, 3);
                TestEqual(TEXT("O Y unchanged"), S.Cur.Y, 6);
            }
        }
    }
    return true;
}
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FTetrisGravityClock, "Tetris3D.Tests.Timing.SingleGravityClock",
    EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
bool FTetrisGravityClock::RunTest(const FString& Parameters)
{
    FTetrisBoardState S;
    FTetrisCore::Init(S);
    S.Cur.Type = 2; S.Cur.X = 3; S.Cur.Y = 1; S.Level = 20;
    const float Interval = 1.f / FTetrisCore::GravitySpeed(S.Level);
    FTetrisCore::Tick(S, Interval * .6f);
    TestEqual(TEXT("Partial interval does not move"), S.Cur.Y, 1);
    FTetrisCore::Tick(S, Interval * .6f);
    TestEqual(TEXT("One interval moves exactly one row"), S.Cur.Y, 2);
    TestTrue(TEXT("Elapsed counted once"), FMath::IsNearlyEqual(S.Elapsed, Interval * 1.2f));
    TestTrue(TEXT("Fall remainder retained"), FMath::IsNearlyEqual(S.LastFall, Interval * .2f));
    const float Before = S.Elapsed;
    S.bGameOver = true;
    FTetrisCore::Tick(S, 1.f);
    TestEqual(TEXT("Game over freezes clock"), S.Elapsed, Before);
    return true;
}
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FTetrisTPivot, "Tetris3D.Tests.Rotation.TPivotCoordinates",
    EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
bool FTetrisTPivot::RunTest(const FString&)
{
    FTetrisBoardState S;
    FTetrisCore::Init(S);
    S.Cur.Type = 3; S.Cur.X = 3; S.Cur.Y = 5;
    const TArray<TPair<int32,int32>> Expected[] = {
        {{4,6},{3,7},{4,7},{5,7}},
        {{4,6},{4,7},{5,7},{4,8}},
        {{3,7},{4,7},{5,7},{4,8}},
        {{4,6},{3,7},{4,7},{4,8}}
    };
    for (int32 Rotation = 0; Rotation < 4; ++Rotation)
    {
        S.Cur.Rot = Rotation;
        TArray<TPair<int32,int32>> Cells;
        FTetrisCore::FillCells(S, S.Cur, Cells, true);
        TestEqual(TEXT("Four occupied cells"), Cells.Num(), 4);
        for (const auto& Cell : Expected[Rotation])
            TestTrue(FString::Printf(TEXT("Rotation %d includes (%d,%d)"), Rotation, Cell.Key, Cell.Value), Cells.Contains(Cell));
    }
    return true;
}
#endif

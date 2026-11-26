#if WITH_DEV_AUTOMATION_TESTS
#include "Misc/AutomationTest.h"
#include "TetrisInputRepeat.h"
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FTetrisInputRepeatContracts,"Tetris3D.Tests.InputRepeat.Contracts",EAutomationTestFlags::EditorContext|EAutomationTestFlags::EngineFilter)
bool FTetrisInputRepeatContracts::RunTest(const FString&) { FTetrisInputRepeatState S; int32 N=0; S.Press(1); S.Advance(129,130,30,10,[&](int32){++N;}); TestEqual(TEXT("below DAS"),N,0); S.Advance(1,130,30,10,[&](int32){++N;}); TestEqual(TEXT("DAS threshold immediate"),N,1); S.Advance(90,130,30,10,[&](int32){++N;}); TestEqual(TEXT("ARR compensation"),N,4); S.Press(-1); S.Release(-1); TestEqual(TEXT("release restores right"),S.ActiveDirection(),1); S.Clear(); S.Press(1); N=0; S.Advance(130,130,0,10,[&](int32){++N;}); TestEqual(TEXT("zero ARR bounded"),N,10); S.Clear(); S.Press(1); N=0; S.Advance(-1,130,30,10,[&](int32){++N;}); TestEqual(TEXT("invalid delta ignored"),N,0); return true; }
#endif

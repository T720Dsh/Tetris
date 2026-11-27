#if WITH_DEV_AUTOMATION_TESTS
#include "Misc/AutomationTest.h"
#include "TetrisReplay.h"
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FTetrisBlitzDeadline,"Tetris3D.Tests.Results.BlitzExactDeadline",EAutomationTestFlags::EditorContext|EAutomationTestFlags::EngineFilter)
bool FTetrisBlitzDeadline::RunTest(const FString&)
{
 FTetrisBoardState S;FTetrisCore::NewGame(S,ETetrisMode::Blitz120,731);
 S.Elapsed=119.875f;S.LastFall=0.f;const auto Before=S;
 FTetrisCore::Tick(S,1.f);
 TestEqual(TEXT("Crossing delta stops exactly at120"),S.Elapsed,120.f);
 TestEqual(TEXT("No gravity after cutoff"),S.Cur.Y,Before.Cur.Y);
 TestEqual(TEXT("No pending overrun"),S.PendingTickTime,0.0);
 TetrisReplay::Apply(S,{TetrisReplay::EAction::HardDrop,0.f});
 TestEqual(TEXT("Hard drop after deadline cannot score"),S.Score,Before.Score);
 TestEqual(TEXT("Hard drop after deadline cannot lock"),S.Pieces,Before.Pieces);
 FTetrisCore::Tick(S,10.f);TestEqual(TEXT("Expired clock stays frozen"),S.Elapsed,120.f);
 FTetrisCore::NewGame(S,ETetrisMode::Blitz120,731);FTetrisCore::HardDrop(S);
 S.Elapsed=119.75f;S.LockTimer=.25f;const int32 Pieces=S.Pieces;
 FTetrisCore::Tick(S,1.f);
 TestEqual(TEXT("Deadline beats tied lock"),S.Pieces,Pieces);TestEqual(TEXT("Tie clock exact"),S.Elapsed,120.f);
 FTetrisCore::NewGame(S,ETetrisMode::Endless,731);S.Elapsed=119.875f;FTetrisCore::Tick(S,.5f);
 TestTrue(TEXT("Endless has no120second cutoff"),S.Elapsed>120.f);
 return true;
}
#endif

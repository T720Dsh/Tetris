#if WITH_DEV_AUTOMATION_TESTS
#include "Misc/AutomationTest.h"
#include "TetrisReplay.h"
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FTetrisReplayPlayback,"Tetris3D.Tests.Replay.ReadOnlyPlaybackCursor",EAutomationTestFlags::EditorContext|EAutomationTestFlags::EngineFilter)
bool FTetrisReplayPlayback::RunTest(const FString&)
{
 TetrisReplay::FRecording R; R.Mode=ETetrisMode::Endless;R.Seed=42;R.Commands={{TetrisReplay::EAction::Advance,.1f},{TetrisReplay::EAction::Left,0.f},{TetrisReplay::EAction::HardDrop,0.f}};
 FTetrisBoardState A,B; TestTrue(TEXT("Prefix playback"),TetrisReplay::PlayUntil(R,2,A)); TestTrue(TEXT("Full playback"),TetrisReplay::Play(R,B)); TestTrue(TEXT("Prefix differs after later command"),A.Grid!=B.Grid || A.Pieces!=B.Pieces);
 const auto Before=A; TestFalse(TEXT("Cursor bounds reject negative"),TetrisReplay::PlayUntil(R,-1,A)); TestTrue(TEXT("Failure preserves output"),A.Grid==Before.Grid); TestFalse(TEXT("Cursor bounds reject past end"),TetrisReplay::PlayUntil(R,4,A));
 TetrisReplay::FRecording NegativeMode=R; NegativeMode.Mode=static_cast<ETetrisMode>(-1); TestFalse(TEXT("Negative mode rejected"),TetrisReplay::PlayUntil(NegativeMode,1,A));
 TetrisReplay::FRecording Invalid=R; Invalid.Commands[1].Seconds=.5f; TestFalse(TEXT("Invalid prefix recording rejected"),TetrisReplay::PlayUntil(Invalid,1,A)); TestTrue(TEXT("Invalid recording preserves output"),A.Grid==Before.Grid);
 return true;
}
#endif

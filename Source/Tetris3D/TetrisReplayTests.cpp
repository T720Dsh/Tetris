#if WITH_DEV_AUTOMATION_TESTS
#include "Misc/AutomationTest.h"
#include "TetrisReplay.h"
#include <limits>
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FTetrisReplayRoundtrip,"Tetris3D.Tests.Replay.ResolvedCommands",EAutomationTestFlags::EditorContext|EAutomationTestFlags::EngineFilter)
bool FTetrisReplayRoundtrip::RunTest(const FString&)
{
 using namespace TetrisReplay;
 FRecording R; R.Seed=732;
 for(int32 I=0; I<8; ++I)
 {
  R.Commands.Add({EAction::Advance,.016f});
  R.Commands.Add({I%2 ? EAction::CW : EAction::CCW,0.f});
  R.Commands.Add({I%2 ? EAction::Left : EAction::Right,0.f});
  R.Commands.Add({EAction::SoftDrop,0.f});
  if(I==2) R.Commands.Add({EAction::Hold,0.f});
  R.Commands.Add({EAction::HardDrop,0.f});
 }
 FTetrisBoardState Live,Playback;
 FTetrisCore::NewGame(Live,R.Mode,R.Seed);
 for(const auto& C:R.Commands) Apply(Live,C);
 TestTrue(TEXT("Recording plays"),Play(R,Playback));
 TestEqual(TEXT("Score includes drops"),Playback.Score,Live.Score);
 TestEqual(TEXT("Pieces"),Playback.Pieces,Live.Pieces);
 TestEqual(TEXT("Current"),Playback.Cur.Type,Live.Cur.Type);
 TestEqual(TEXT("Preview"),Playback.Next.Type,Live.Next.Type);
 TestEqual(TEXT("Hold"),Playback.Held.Type,Live.Held.Type);
 TestEqual(TEXT("Elapsed"),Playback.Elapsed,Live.Elapsed);
 TestEqual(TEXT("RNG state"),Playback.Random.GetCurrentSeed(),Live.Random.GetCurrentSeed());
 for(int32 X=0;X<TetrisConst::BoardW;++X) for(int32 Y=0;Y<TetrisConst::BoardH;++Y)
  TestEqual(TEXT("Grid"),Playback.Grid[X][Y],Live.Grid[X][Y]);
 return true;
}
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FTetrisReplayValidation,"Tetris3D.Tests.Replay.InvalidDoesNotMutate",EAutomationTestFlags::EditorContext|EAutomationTestFlags::EngineFilter)
bool FTetrisReplayValidation::RunTest(const FString&)
{
 using namespace TetrisReplay;
 FTetrisBoardState Out; Out.Score=999;
 FRecording R; R.Version=2;
 TestFalse(TEXT("Unknown version"),Play(R,Out));
 R.Version=1; R.Mode=ETetrisMode::Count;
 TestFalse(TEXT("Unknown mode"),Play(R,Out));
 R.Mode=ETetrisMode::Endless;
 for(float D:{-1.f,2.f,std::numeric_limits<float>::quiet_NaN()})
 { R.Commands={{EAction::Advance,D}}; TestFalse(TEXT("Invalid delta"),Play(R,Out)); }
 R.Commands={{static_cast<EAction>(255),0.f}};
 TestFalse(TEXT("Unknown command"),Play(R,Out));
 R.Commands={{EAction::Left,.1f}};
 TestFalse(TEXT("Unexpected time on input"),Play(R,Out));
 TestEqual(TEXT("Rejected recording preserves output"),Out.Score,999);
 return true;
}
#endif

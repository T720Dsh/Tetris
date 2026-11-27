#if WITH_DEV_AUTOMATION_TESTS
#include "Misc/AutomationTest.h"
#include "TetrisCore.h"
#include "TetrisGameMode.h"
#include "TetrisPieceQueue.h"
#include "TetrisModeRules.h"
#include "Engine/World.h"
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FTetrisFinalClearSpawn,"Tetris3D.Tests.Results.FinalClearBeforeSpawn",EAutomationTestFlags::EditorContext|EAutomationTestFlags::EngineFilter)
bool FTetrisFinalClearSpawn::RunTest(const FString&)
{
 UWorld* W=UWorld::CreateWorld(EWorldType::Game,false);if(!TestNotNull(TEXT("World"),W))return false;
 auto* G=W->SpawnActor<ATetrisGameMode>();if(!TestNotNull(TEXT("GameMode"),G)){W->DestroyWorld(false);return false;}
 G->bStartupSmokeSession=true; // Suppress record writes; do not load or alter user records.
 G->BestScores.Init(0,7);G->BestLines.Init(0,7);G->BestTimes.Init(0.f,7);
 for(auto Mode:{ETetrisMode::Sprint20,ETetrisMode::Sprint40,ETetrisMode::Sprint100,ETetrisMode::Marathon1500,ETetrisMode::Cheese40,ETetrisMode::Endless})
 {
  G->StartGame(Mode);auto& S=G->Board;
  for(auto& Column:S.Grid)for(int32& Cell:Column)Cell=0;
  const int32 Goal=TetrisModeRules::LineGoal(Mode);S.Lines=Goal>0?Goal-1:19;S.Elapsed=42.f;
  S.Cur=TetrisPieceQueue::SpawnPiece(1);S.Cur.X=3;S.Cur.Y=TetrisConst::BoardH-2;
  S.Next=TetrisPieceQueue::SpawnPiece(2);
  for(int32 X=0;X<10;++X)if(X<3||X>6)S.Grid[X][21]=7;
  // Row1 descends to row2 after the final bottom clear, blocking the next O spawn.
  S.Grid[4][1]=7;const int32 BagBefore=S.BagIdx;
  TestTrue(TEXT("Final active piece legal"),FTetrisCore::CanPlace(S,S.Cur));
  FTetrisCore::Lock(S);
  TestEqual(TEXT("Single cleared"),S.LastClear,1);
  if(Goal>0)
  {
   TestTrue(TEXT("Goal is terminal success"),S.bCleared&&!S.bGameOver);
   TestEqual(TEXT("No extra queue consumption"),S.BagIdx,BagBefore);
   TestFalse(TEXT("Would-be next spawn blocked"),FTetrisCore::CanPlace(S,S.Next));
   G->UpdateState();TestTrue(TEXT("Production enters Result"),G->State==ETetrisState::Result);
   TestEqual(TEXT("Fastest successful time retained"),G->BestTimes[static_cast<int32>(Mode)],42.f);
   FTetrisCore::Tick(S,1.f);TestEqual(TEXT("Terminal clock frozen"),S.Elapsed,42.f);
   const auto Finished=S;
   FTetrisCore::Lock(S);
   TestTrue(TEXT("Repeated Lock cannot turn success into failure"),S.bCleared&&!S.bGameOver);
   TestEqual(TEXT("Repeated Lock preserves score"),S.Score,Finished.Score);
   TestEqual(TEXT("Repeated Lock preserves piece count"),S.Pieces,Finished.Pieces);
   TestFalse(TEXT("Hold after terminal success rejected"),FTetrisCore::DoHold(S));
  }
  else TestTrue(TEXT("Endless still loses on blocked spawn"),S.bGameOver&&!S.bCleared);
 }
 G->StartGame(ETetrisMode::Blitz120);G->Board.Elapsed=120.f;
 const auto Expired=G->Board;TetrisReplay::FRecording BeforeCommands,AfterCommands;
 G->ReplayRecorder.CopyRecording(BeforeCommands);int32 Distance=999;
 TestFalse(TEXT("Expired production harddrop rejected"),G->ExecuteSimulationCommand({TetrisReplay::EAction::HardDrop,0.f},&Distance));
 TestEqual(TEXT("Expired presentation distance zero"),Distance,0);
 TestEqual(TEXT("Expired score unchanged"),G->Board.Score,Expired.Score);
 TestEqual(TEXT("Expired piece count unchanged"),G->Board.Pieces,Expired.Pieces);
 G->ReplayRecorder.CopyRecording(AfterCommands);
 TestEqual(TEXT("Rejected expired input not recorded"),AfterCommands.Commands.Num(),BeforeCommands.Commands.Num());
 G->UpdateState();TestTrue(TEXT("Blitz expiry enters Result"),G->State==ETetrisState::Result);
 W->DestroyWorld(false);return true;
}
#endif

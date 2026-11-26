#if WITH_DEV_AUTOMATION_TESTS
#include "Misc/AutomationTest.h"
#include "TetrisCore.h"
#include "TetrisPieceQueue.h"

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FTetrisBoardRandomIsolation, "Tetris3D.Tests.Random.SeedIsolationAndCopy",
 EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
bool FTetrisBoardRandomIsolation::RunTest(const FString&)
{
 for (int32 Mode=0; Mode<static_cast<int32>(ETetrisMode::Count); ++Mode)
 {
  FTetrisBoardState A,B;
  FTetrisCore::NewGame(A,static_cast<ETetrisMode>(Mode),42);
  FTetrisCore::NewGame(B,static_cast<ETetrisMode>(Mode),42);
  TestEqual(TEXT("Seed recorded"),A.InitialSeed,42);
  TestEqual(TEXT("Opening current deterministic"),A.Cur.Type,B.Cur.Type);
  TestEqual(TEXT("Opening preview deterministic"),A.Next.Type,B.Next.Type);
  for(int32 X=0; X<TetrisConst::BoardW; ++X)
   for(int32 Y=0; Y<TetrisConst::BoardH; ++Y)
    TestEqual(TEXT("Initial garbage deterministic"),A.Grid[X][Y],B.Grid[X][Y]);
  for(int32 I=0; I<140; ++I)
  {
   // A different gameplay/visual consumer must not advance either board stream.
   FRandomStream Unrelated(I); Unrelated.RandRange(0,100);
   TestEqual(TEXT("Twenty bag sequence deterministic"),TetrisPieceQueue::Draw(A).Type,TetrisPieceQueue::Draw(B).Type);
  }
  auto Copy=A;
  for(int32 I=0; I<21; ++I)
   TestEqual(TEXT("Copied board keeps random state"),TetrisPieceQueue::Draw(A).Type,TetrisPieceQueue::Draw(Copy).Type);
 }
 return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FTetrisSeedActionRepeat, "Tetris3D.Tests.Random.RepeatedActionSequence",
 EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
bool FTetrisSeedActionRepeat::RunTest(const FString&)
{
 FTetrisBoardState A,B;
 FTetrisCore::NewGame(A,ETetrisMode::Endless,1234);
 FTetrisCore::NewGame(B,ETetrisMode::Endless,1234);
 for(int32 I=0; I<8; ++I)
 {
  for(auto* S : {&A,&B})
  {
   FTetrisCore::TryRotate(*S,I%2 ? 1 : -1);
   FTetrisCore::TryMove(*S,I%2 ? 1 : -1,0);
   FTetrisCore::Tick(*S,.1f);
   FTetrisCore::HardDrop(*S);
   FTetrisCore::Lock(*S);
  }
  TestEqual(TEXT("Current after actions"),A.Cur.Type,B.Cur.Type);
  TestEqual(TEXT("Preview after actions"),A.Next.Type,B.Next.Type);
  TestEqual(TEXT("Score after actions"),A.Score,B.Score);
  TestEqual(TEXT("Piece count after actions"),A.Pieces,B.Pieces);
  TestEqual(TEXT("Top out after actions"),A.bGameOver,B.bGameOver);
  for(int32 X=0; X<TetrisConst::BoardW; ++X)
   for(int32 Y=0; Y<TetrisConst::BoardH; ++Y)
    TestEqual(TEXT("Grid after actions"),A.Grid[X][Y],B.Grid[X][Y]);
  if(A.bGameOver) break;
 }
 return true;
}
#endif

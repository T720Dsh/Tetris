#if WITH_DEV_AUTOMATION_TESTS
#include "Misc/AutomationTest.h"
#include "TetrisCore.h"
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FTetrisQueuePreview, "Tetris3D.Tests.Queue.PreviewAndHold",
 EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
bool FTetrisQueuePreview::RunTest(const FString&)
{
 FTetrisBoardState S; FTetrisCore::NewGame(S, ETetrisMode::Sprint20);
 TestEqual(TEXT("First current bag item"), S.Cur.Type, S.Bag[0]);
 TestEqual(TEXT("Second item preview"), S.Next.Type, S.Bag[1]);
 for(int32 I=0; I<20; ++I)
 {
  int32 Preview=S.Next.Type;
  FTetrisCore::HardDrop(S); FTetrisCore::Lock(S);
  TestEqual(TEXT("Preview becomes next current across bag boundary"),S.Cur.Type,Preview);
  for(auto& Column:S.Grid) for(int32& Cell:Column) Cell=0;
  S.bGameOver=false;
 }
 FTetrisCore::NewGame(S,ETetrisMode::Sprint20);
 int32 Original=S.Cur.Type, Preview=S.Next.Type;
 TestTrue(TEXT("Empty hold"),FTetrisCore::DoHold(S));
 TestEqual(TEXT("Hold stores old current"),S.Held.Type,Original);
 TestEqual(TEXT("Hold consumes preview"),S.Cur.Type,Preview);
 S.bHeldUsed=false; int32 Index=S.BagIdx; Preview=S.Next.Type;
 FTetrisCore::DoHold(S);
 TestEqual(TEXT("Swap hold does not consume queue"),S.BagIdx,Index);
 TestEqual(TEXT("Swap hold preserves preview"),S.Next.Type,Preview);
 return true;
}
#endif

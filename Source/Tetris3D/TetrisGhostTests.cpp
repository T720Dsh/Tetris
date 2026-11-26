#if WITH_DEV_AUTOMATION_TESTS
#include "Misc/AutomationTest.h"
#include "TetrisCore.h"
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FTetrisGhostQuery,"Tetris3D.Tests.Geometry.ReadOnlyBoundedGhost",EAutomationTestFlags::EditorContext|EAutomationTestFlags::EngineFilter)
bool FTetrisGhostQuery::RunTest(const FString&)
{
 for (int32 Type=1;Type<=7;++Type) for(int32 Rot=0;Rot<4;++Rot)
 {
  FTetrisBoardState S;FTetrisCore::NewGame(S,ETetrisMode::Endless,192);
  S.Cur.Type=Type;S.Cur.IsI=Type==1;S.Cur.Rot=Rot;S.Cur.X=3;S.Cur.Y=2;
  S.bLastSuccessfulRotation=true;S.LastRotationKick=4;
  const auto Before=S;
  FActivePiece Ghost;
  TestTrue(TEXT("Valid query succeeds"),FTetrisCore::GhostPiece(S,Ghost));
  auto Dropped=S;FTetrisCore::HardDrop(Dropped);
  TestEqual(TEXT("Ghost agrees with production harddrop"),Ghost.Y,Dropped.Cur.Y);
  TestEqual(TEXT("Rotation unchanged"),Ghost.Rot,S.Cur.Rot);
  TestTrue(TEXT("Grid preserved"),S.Grid==Before.Grid);
  TestEqual(TEXT("Live piece not moved"),S.Cur.Y,Before.Cur.Y);
  TestEqual(TEXT("Random not advanced"),S.Random.GetCurrentSeed(),Before.Random.GetCurrentSeed());
  TestTrue(TEXT("Spin qualification retained"),S.bLastSuccessfulRotation);
  TestEqual(TEXT("Kick retained"),S.LastRotationKick,4);
  auto Below=Ghost;++Below.Y;
  TestFalse(TEXT("Ghost is grounded"),FTetrisCore::CanPlace(S,Below));
 }
 FTetrisBoardState S;FTetrisCore::NewGame(S,ETetrisMode::Endless,17);
 FActivePiece Output;Output.Y=777;
 for(int32 InvalidY:{-1000000,TetrisConst::BoardH})
 {S.Cur.Y=InvalidY;TestFalse(TEXT("Invalid height rejected bounded"),FTetrisCore::GhostPiece(S,Output));TestEqual(TEXT("Failure keeps output"),Output.Y,777);}
 S.Cur.Y=-1;S.Cur.Type=99;
 TestFalse(TEXT("Invalid type rejected"),FTetrisCore::GhostPiece(S,Output));
 S.Cur.Type=3;S.bGameOver=true;
 TestFalse(TEXT("Game over has no ghost"),FTetrisCore::GhostPiece(S,Output));
 return true;
}
#endif

#if WITH_DEV_AUTOMATION_TESTS
#include "Misc/AutomationTest.h"
#include "TetrisCore.h"

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FTetrisSpinClass, "Tetris3D.Tests.Scoring.SpinClassification",
 EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
bool FTetrisSpinClass::RunTest(const FString&)
{
 FTetrisBoardState S; FTetrisCore::Init(S);
 S.Cur.Type=3; S.Cur.X=3; S.Cur.Y=5;
 S.Grid[3][6]=7; S.Grid[5][6]=7; S.Grid[3][8]=7;
 TestTrue(TEXT("Corners alone are not spin"), FTetrisCore::ClassifyTSpin(S,S.Cur)==ETetrisTSpinKind::None);
 S.bLastSuccessfulRotation=true; S.LastRotationKick=0;
 TestTrue(TEXT("Front pair full"), FTetrisCore::ClassifyTSpin(S,S.Cur)==ETetrisTSpinKind::Full);
 S.Grid[5][6]=0; S.Grid[5][8]=7;
 TestTrue(TEXT("One front corner mini"), FTetrisCore::ClassifyTSpin(S,S.Cur)==ETetrisTSpinKind::Mini);
 S.LastRotationKick=4;
 TestTrue(TEXT("Fifth kick upgrades"), FTetrisCore::ClassifyTSpin(S,S.Cur)==ETetrisTSpinKind::Full);
 S.bLastRotationWas180=true;
 TestTrue(TEXT("Custom 180 no fifth upgrade"), FTetrisCore::ClassifyTSpin(S,S.Cur)==ETetrisTSpinKind::Mini);
 FTetrisCore::Lock(S);
 TestTrue(TEXT("Lock preserves mini classification"), S.LastTSpinKind==ETetrisTSpinKind::Mini);
 TestEqual(TEXT("Zero line mini award"), S.Score,100);
 TestFalse(TEXT("New piece loses spin qualification"),S.bLastSuccessfulRotation);
 return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FTetrisScoreChains, "Tetris3D.Tests.Scoring.Chains",
 EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
bool FTetrisScoreChains::RunTest(const FString&)
{
 FTetrisBoardState S; FTetrisCore::Init(S); int32 Combo=-1; bool B=false;
 TestEqual(TEXT("First four clear"),FTetrisCore::ScoreForClear(S,4,false,Combo,B),800);
 TestFalse(TEXT("First not B2B bonus"),B);
 TestEqual(TEXT("Spin continues B2B with combo"),FTetrisCore::ScoreForClear(S,1,ETetrisTSpinKind::Full,Combo,B),1250);
 TestTrue(TEXT("Spin B2B"),B);
 TestEqual(TEXT("No clear zero"),FTetrisCore::ScoreForClear(S,0,false,Combo,B),0);
 TestEqual(TEXT("No clear retains chain"),S.B2B,2);
 TestEqual(TEXT("No clear resets combo"),S.Combo,-1);
 TestEqual(TEXT("Ordinary single"),FTetrisCore::ScoreForClear(S,1,false,Combo,B),100);
 TestEqual(TEXT("Ordinary single breaks chain"),S.B2B,0);
 TestEqual(TEXT("Full zero line"),FTetrisCore::ScoreForClear(S,0,ETetrisTSpinKind::Full,Combo,B),400);
 return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FTetrisSpinActions, "Tetris3D.Tests.Scoring.ActionQualification",
 EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
bool FTetrisSpinActions::RunTest(const FString&)
{
 FTetrisBoardState S; FTetrisCore::Init(S); S.Cur.Type=3; S.Cur.X=3; S.Cur.Y=5;
 TestTrue(TEXT("Rotate succeeds"),FTetrisCore::TryRotate(S,1));
 TestTrue(TEXT("Rotation qualifies"),S.bLastSuccessfulRotation);
 TestFalse(TEXT("Blocked move fails"),FTetrisCore::TryMove(S,100,0));
 TestTrue(TEXT("Failure preserves qualification"),S.bLastSuccessfulRotation);
 FTetrisCore::TryMove(S,1,0);
 TestFalse(TEXT("Translation cancels spin"),S.bLastSuccessfulRotation);
 FTetrisCore::TryRotate(S,-1);
 TestTrue(TEXT("Drop travels"),FTetrisCore::HardDrop(S)>0);
 TestFalse(TEXT("Travel cancels spin"),S.bLastSuccessfulRotation);
 FTetrisCore::DoHold(S);
 TestFalse(TEXT("Hold clears spin"),S.bLastSuccessfulRotation);
 return true;
}
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FTetrisSpinOrientations,
 "Tetris3D.Tests.Scoring.FourOrientationCorners",EAutomationTestFlags::EditorContext|EAutomationTestFlags::EngineFilter)
bool FTetrisSpinOrientations::RunTest(const FString&)
{
 const FIntPoint Corners[]={{0,1},{2,1},{2,3},{0,3}};
 for(int32 Rot=0;Rot<4;++Rot)
 {
  FTetrisBoardState S;FTetrisCore::Init(S);
  S.Cur.Type=3;S.Cur.X=3;S.Cur.Y=5;S.Cur.Rot=Rot;
  S.bLastSuccessfulRotation=true;S.LastRotationKick=0;
  for(int32 Offset:{0,1,2})
  { const auto C=Corners[(Rot+Offset)%4];S.Grid[3+C.X][5+C.Y]=7; }
  TestTrue(TEXT("Each orientation full front pair"),FTetrisCore::ClassifyTSpin(S,S.Cur)==ETetrisTSpinKind::Full);
  const auto Front=Corners[(Rot+1)%4],Back=Corners[(Rot+3)%4];
  S.Grid[3+Front.X][5+Front.Y]=0;S.Grid[3+Back.X][5+Back.Y]=7;
  TestTrue(TEXT("Each orientation one front is mini"),FTetrisCore::ClassifyTSpin(S,S.Cur)==ETetrisTSpinKind::Mini);
  S.bLastSuccessfulRotation=false;
  TestTrue(TEXT("Every orientation requires actual rotation"),FTetrisCore::ClassifyTSpin(S,S.Cur)==ETetrisTSpinKind::None);
 }
 return true;
}
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FTetrisSpinLockSingle,
 "Tetris3D.Tests.Scoring.RealQuarterTurnSingle",EAutomationTestFlags::EditorContext|EAutomationTestFlags::EngineFilter)
bool FTetrisSpinLockSingle::RunTest(const FString&)
{
 FTetrisBoardState S;FTetrisCore::NewGame(S,ETetrisMode::Endless,731);
 for(int32 Round=0;Round<2;++Round)
 {
  for(auto& Column:S.Grid)for(int32& Cell:Column)Cell=0;
  S.Cur.Type=3;S.Cur.X=3;S.Cur.Y=5;S.Cur.Rot=3;S.Cur.IsI=false;
  S.bLastSuccessfulRotation=false;S.LastRotationKick=-1;
  S.Grid[3][6]=7;S.Grid[5][6]=7;S.Grid[5][8]=7;
  for(int32 X=0;X<TetrisConst::BoardW;++X)if(X<3||X>5)S.Grid[X][7]=7;
  TestTrue(TEXT("Pre-turn piece valid"),FTetrisCore::CanPlace(S,S.Cur));
  TestTrue(TEXT("Production quarter turn succeeds"),FTetrisCore::TryRotate(S,1));
  TestEqual(TEXT("No forged kick needed"),S.LastRotationKick,0);
  TestEqual(TEXT("Zero-distance hard drop preserves rotation"),FTetrisCore::HardDrop(S),0);
  const int32 Before=S.Score;
  FTetrisCore::Lock(S);
  TestEqual(TEXT("Real Lock clears a line"),S.LastClear,1);
  TestTrue(TEXT("Lock records full spin"),S.LastTSpinKind==ETetrisTSpinKind::Full);
  TestEqual(TEXT("Full single scoring with B2B and combo"),S.Score-Before,Round==0?800:1250);
  TestEqual(TEXT("Spin chain increments"),S.B2B,Round+1);
 }
 return true;
}
#endif

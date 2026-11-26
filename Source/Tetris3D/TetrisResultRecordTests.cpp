#if WITH_DEV_AUTOMATION_TESTS
#include "Misc/AutomationTest.h"
#include "TetrisResultRecords.h"
#include <limits>
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FTetrisResultRecordPolicy,"Tetris3D.Tests.Results.RecordEligibility",EAutomationTestFlags::EditorContext|EAutomationTestFlags::EngineFilter)
bool FTetrisResultRecordPolicy::RunTest(const FString&)
{
 for(int32 I=0;I<static_cast<int32>(ETetrisMode::Count);++I)
 {
  auto Mode=static_cast<ETetrisMode>(I);
  int32 Score=0,Lines=0;float Time=60.f;
  TestTrue(TEXT("Failed round score eligible"),TetrisResultRecords::Update(Mode,500,10,2.f,false,true,Score,Lines,Time));
  TestEqual(TEXT("Top out never sets fastest clear"),Time,60.f);
  TestEqual(TEXT("Score updated"),Score,500);TestEqual(TEXT("Lines updated"),Lines,10);
  const int32 Goal=TetrisModeRules::LineGoal(Mode);
  TetrisResultRecords::Update(Mode,1000,FMath::Max(Goal,20),40.f,true,false,Score,Lines,Time);
  TestEqual(TEXT("Only completed line goals set time"),Time,Goal>0?40.f:60.f);
  TetrisResultRecords::Update(Mode,800,FMath::Max(Goal,20),50.f,true,false,Score,Lines,Time);
  TestEqual(TEXT("Slower round cannot worsen time"),Time,Goal>0?40.f:60.f);
 }
 int32 Score=12,Lines=3;float Time=20.f;
 TestFalse(TEXT("NaN result rejected"),TetrisResultRecords::Update(ETetrisMode::Sprint20,100,20,std::numeric_limits<float>::quiet_NaN(),true,false,Score,Lines,Time));
 TestEqual(TEXT("Bad result preserves score"),Score,12);
 TetrisResultRecords::Update(ETetrisMode::Sprint20,100,19,1.f,true,false,Score,Lines,Time);
 TestEqual(TEXT("Cleared flag alone insufficient"),Time,20.f);
 return true;
}
#endif

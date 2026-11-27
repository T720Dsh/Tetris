#if WITH_DEV_AUTOMATION_TESTS
#include "Misc/AutomationTest.h"
#include "TetrisBoardActor.h"
#include "TetrisGameMode.h"
#include "Engine/World.h"
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FTetrisSoftDropFrameRate,"Tetris3D.Tests.InputRepeat.ProductionSoftDropFrameRate",EAutomationTestFlags::EditorContext|EAutomationTestFlags::EngineFilter)
bool FTetrisSoftDropFrameRate::RunTest(const FString&)
{
 UWorld* W=UWorld::CreateWorld(EWorldType::Game,false);auto* G=W->SpawnActor<ATetrisGameMode>();auto* A=W->SpawnActor<ATetrisBoardActor>();
 if(!TestNotNull(TEXT("GameMode"),G)||!TestNotNull(TEXT("Board"),A)){W->DestroyWorld(false);return false;}
 G->BoardActor=A;A->GM=G;G->StartGame(ETetrisMode::Endless);A->bDownHeld=true;A->DownTimer=0.f;
 const int32 StartY=G->Board.Cur.Y;
 // Simulate the production tick path at 30Hz with half-second total input.
 for(int32 I=0;I<15;++I)A->Tick(.0333333f);
 TestTrue(TEXT("Held soft drop advances at low frame rate"),G->Board.Cur.Y>StartY||G->Board.Pieces>0);
 TestTrue(TEXT("Timer remains bounded"),A->DownTimer>=0.f&&A->DownTimer<=.05f);
 G->RestartGame();TestFalse(TEXT("Restart clears soft drop"),A->bDownHeld);
 W->DestroyWorld(false);return true;
}
#endif

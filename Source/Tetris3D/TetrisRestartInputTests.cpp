#if WITH_DEV_AUTOMATION_TESTS
#include "Misc/AutomationTest.h"
#include "TetrisGameMode.h"
#include "TetrisBoardActor.h"
#include "Engine/World.h"
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FTetrisRestartHeldInput,"Tetris3D.Tests.InputRepeat.RestartClearsProductionHeldInput",EAutomationTestFlags::EditorContext|EAutomationTestFlags::EngineFilter)
bool FTetrisRestartHeldInput::RunTest(const FString&)
{
 UWorld* World=UWorld::CreateWorld(EWorldType::Game,false);
 if(!TestNotNull(TEXT("World"),World))return false;
 auto* GM=World->SpawnActor<ATetrisGameMode>();auto* Actor=World->SpawnActor<ATetrisBoardActor>();
 if(!TestNotNull(TEXT("GameMode"),GM)||!TestNotNull(TEXT("Board actor"),Actor)){World->DestroyWorld(false);return false;}
 GM->BoardActor=Actor;GM->StartGame(ETetrisMode::Endless);
 Actor->HorizontalRepeat.Press(-1);Actor->HorizontalRepeat.Press(1);
 Actor->HorizontalRepeat.Advance(500.0,130.0,30.0,10,[](int32){});
 Actor->bDownHeld=true;Actor->DownTimer=.04f;
 GM->RestartGame();
 TestTrue(TEXT("Restart stays Playing"),GM->State==ETetrisState::Playing);
 TestEqual(TEXT("No inherited horizontal direction"),Actor->HorizontalRepeat.ActiveDirection(),0);
 TestFalse(TEXT("No inherited soft drop"),Actor->bDownHeld);
 TestEqual(TEXT("Soft drop timer reset"),Actor->DownTimer,0.f);
 TestEqual(TEXT("No repeat after restart without fresh key"),Actor->HorizontalRepeat.Advance(500.0,130.0,30.0,10,[](int32){}),0);
 TestTrue(TEXT("Fresh press allowed"),Actor->HorizontalRepeat.Press(-1));
 World->DestroyWorld(false);return true;
}
#endif

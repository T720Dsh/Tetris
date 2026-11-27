#if WITH_DEV_AUTOMATION_TESTS
#include "Misc/AutomationTest.h"
#include "TetrisGameMode.h"
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FTetrisReplayStatus,"Tetris3D.Tests.Replay.StatusLifecycle",EAutomationTestFlags::EditorContext|EAutomationTestFlags::EngineFilter)
bool FTetrisReplayStatus::RunTest(const FString&)
{
 UWorld* World=UWorld::CreateWorld(EWorldType::Game,false); if(!TestNotNull(TEXT("World"),World))return false;
 ATetrisGameMode* GM=World->SpawnActor<ATetrisGameMode>(); if(!TestNotNull(TEXT("GameMode"),GM)){World->DestroyWorld(false);return false;}
 FString Status; TestFalse(TEXT("No stale status before game"),GM->ConsumeReplayStatus(Status));
 GM->StartGame(ETetrisMode::Endless); GM->ExecuteSimulationCommand({TetrisReplay::EAction::Left,0.f});
 FString Path; TestTrue(TEXT("Save succeeds"),GM->SaveCurrentReplay(Path));
 TestTrue(TEXT("Success status consumed"),GM->ConsumeReplayStatus(Status)); TestTrue(TEXT("Success includes filename"),Status.EndsWith(FPaths::GetCleanFilename(Path)));
 TestFalse(TEXT("Status consumed once"),GM->ConsumeReplayStatus(Status));
 TestTrue(TEXT("Repeated save succeeds"),GM->SaveCurrentReplay(Path)); TestTrue(TEXT("Repeated status available"),GM->ConsumeReplayStatus(Status));
 GM->ReplayRecorder.Invalidate(); TestFalse(TEXT("Invalid recording fails"),GM->SaveCurrentReplay(Path)); TestTrue(TEXT("Failure status available"),GM->ConsumeReplayStatus(Status));
 GM->LastReplayStatus = TEXT("previous game status");
 GM->StartGame(ETetrisMode::Sprint20);
 TestFalse(TEXT("New game clears unconsumed status"), GM->ConsumeReplayStatus(Status));
 GM->LastReplayStatus = TEXT("previous game status");
 GM->BackToMenu();
 TestFalse(TEXT("Menu clears unconsumed status"), GM->ConsumeReplayStatus(Status));
 World->DestroyWorld(false);return true;
}
#endif

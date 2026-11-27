#if WITH_DEV_AUTOMATION_TESTS
#include "Misc/AutomationTest.h"
#include "TetrisHUD.h"
#include "TetrisGameMode.h"
#include "Engine/World.h"
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FTetrisMenuKeyboard,"Tetris3D.Tests.UI.ProductionMenuKeyboard",EAutomationTestFlags::EditorContext|EAutomationTestFlags::EngineFilter)
bool FTetrisMenuKeyboard::RunTest(const FString&)
{
 UWorld* W=UWorld::CreateWorld(EWorldType::Game,false); if(!TestNotNull(TEXT("World"),W))return false;
 auto* G=W->SpawnActor<ATetrisGameMode>();auto* H=W->SpawnActor<ATetrisHUD>();
 if(!TestNotNull(TEXT("GameMode"),G)||!TestNotNull(TEXT("HUD"),H)){W->DestroyWorld(false);return false;}
 H->GM=G;
 H->PollMenuKeys([](FKey K){return K==EKeys::Three;});
 TestTrue(TEXT("Three starts Sprint100"),G->State==ETetrisState::Playing&&G->Mode==ETetrisMode::Sprint100);
 G->BackToMenu();G->SelectedModeIdx=5;
 H->PollMenuKeys([](FKey K){return K==EKeys::Enter;});
 TestTrue(TEXT("Enter starts selected Cheese40"),G->State==ETetrisState::Playing&&G->Mode==ETetrisMode::Cheese40);
 G->BackToMenu();H->bInSettings=true;H->SettingCursor=0;int32 Polled=0;
 H->PollMenuKeys([&](FKey){++Polled;return true;});
 TestEqual(TEXT("Settings never polled for menu shortcuts"),Polled,0);
 TestTrue(TEXT("Settings does not start match"),G->State==ETetrisState::Menu);
 H->bInSettings=false;H->PollMenuKeys([](FKey){return false;});
 TestTrue(TEXT("No key remains menu"),G->State==ETetrisState::Menu);
 W->DestroyWorld(false);return true;
}
#endif

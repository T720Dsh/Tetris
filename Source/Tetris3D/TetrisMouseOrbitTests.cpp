#if WITH_DEV_AUTOMATION_TESTS
#include "Misc/AutomationTest.h"
#include "TetrisBoardActor.h"
#include "Engine/World.h"
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FTetrisMouseOrbitAxes,"Tetris3D.Tests.UI.MouseOrbitAxes",EAutomationTestFlags::EditorContext|EAutomationTestFlags::EngineFilter)
bool FTetrisMouseOrbitAxes::RunTest(const FString&)
{
 UWorld* W=UWorld::CreateWorld(EWorldType::Game,false);if(!TestNotNull(TEXT("World"),W))return false;
 auto* A=W->SpawnActor<ATetrisBoardActor>();if(!TestNotNull(TEXT("Board"),A)){W->DestroyWorld(false);return false;}
 A->ResetCamera();float P=A->Pitch,Y=A->Yaw;
 A->ApplyMouseOrbit(10.f,0.f);TestTrue(TEXT("Horizontal affects yaw"),A->Yaw!=Y);TestEqual(TEXT("Horizontal preserves pitch"),A->Pitch,P);
 Y=A->Yaw;A->ApplyMouseOrbit(0.f,10.f);TestEqual(TEXT("Vertical preserves yaw"),A->Yaw,Y);TestTrue(TEXT("Vertical affects pitch"),A->Pitch!=P);
 A->ApplyMouseOrbit(0.f,100000.f);TestTrue(TEXT("Pitch clamped"),A->Pitch>=-1.2f&&A->Pitch<=1.2f);
 W->DestroyWorld(false);return true;
}
#endif

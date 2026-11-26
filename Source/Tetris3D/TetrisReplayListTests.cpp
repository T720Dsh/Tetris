#if WITH_DEV_AUTOMATION_TESTS
#include "Misc/AutomationTest.h"
#include "TetrisReplayStorage.h"
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FTetrisReplayList,"Tetris3D.Tests.Replay.SafeList",EAutomationTestFlags::EditorContext|EAutomationTestFlags::EngineFilter)
bool FTetrisReplayList::RunTest(const FString&)
{
 TArray<FString> Names; TestEqual(TEXT("Empty or bounded list is safe"),TetrisReplayStorage::List(Names,0),0); TestTrue(TEXT("List output empty"),Names.IsEmpty());
 TestEqual(TEXT("Negative bound clamps empty"),TetrisReplayStorage::List(Names,-1),0);
 TArray<TetrisReplayStorage::FMetadata> Metadata;
 TestEqual(TEXT("Metadata bounded list safe"),TetrisReplayStorage::ListMetadata(Metadata,0),0);
 TestTrue(TEXT("Metadata output empty"),Metadata.IsEmpty());
 TestTrue(TEXT("Pending diagnostic bounded"),TetrisReplayStorage::CountPending(128)>=0);
 TestEqual(TEXT("Negative pending bound clamps"),TetrisReplayStorage::CountPending(-1),0);
 return true;
}
#endif

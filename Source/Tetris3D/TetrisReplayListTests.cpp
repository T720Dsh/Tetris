#if WITH_DEV_AUTOMATION_TESTS
#include "Misc/AutomationTest.h"
#include "TetrisReplayStorage.h"
#include "Misc/Paths.h"
#include "Misc/Guid.h"
#include "Misc/FileHelper.h"
#include "HAL/FileManager.h"
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FTetrisReplayList,"Tetris3D.Tests.Replay.SafeList",EAutomationTestFlags::EditorContext|EAutomationTestFlags::EngineFilter)
bool FTetrisReplayList::RunTest(const FString&)
{
 TArray<FString> Names; TestEqual(TEXT("Empty or bounded list is safe"),TetrisReplayStorage::List(Names,0),0); TestTrue(TEXT("List output empty"),Names.IsEmpty());
 TestEqual(TEXT("Negative bound clamps empty"),TetrisReplayStorage::List(Names,-1),0);
 TArray<TetrisReplayStorage::FMetadata> Metadata;
 TestEqual(TEXT("Metadata bounded list safe"),TetrisReplayStorage::ListMetadata(Metadata,0),0);
 TestTrue(TEXT("Metadata output empty"),Metadata.IsEmpty());
 const FString Root = FPaths::ProjectSavedDir() / TEXT("Replays");
 IFileManager::Get().MakeDirectory(*Root, true);
 const FString Pending = Root / (FGuid::NewGuid().ToString(EGuidFormats::Digits) + TEXT(".tpr.pending"));
 if (!TestTrue(TEXT("Create unique synthetic pending fixture"), FFileHelper::SaveStringToFile(TEXT("incomplete"), *Pending))) return false;
 TestEqual(TEXT("Pending scan stops at requested count"), TetrisReplayStorage::CountPending(1), 1);
 const int32 Count = TetrisReplayStorage::CountPending(128);
 TestTrue(TEXT("Pending diagnostic bounded"), Count >= 1 && Count <= 128);
 FString Content;
 TestTrue(TEXT("Pending fixture retained"), FFileHelper::LoadFileToString(Content, *Pending));
 TestEqual(TEXT("Pending fixture untouched"), Content, FString(TEXT("incomplete")));
 TestEqual(TEXT("Negative pending bound clamps"),TetrisReplayStorage::CountPending(-1),0);
 return true;
}
#endif

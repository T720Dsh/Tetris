#if WITH_DEV_AUTOMATION_TESTS
#include "Misc/AutomationTest.h"
#include "TetrisBackgroundPicker.h"
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FTetrisImageFilter, "Tetris3D.Tests.Background.SupportedExtensions", EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
bool FTetrisImageFilter::RunTest(const FString&)
{
    for (const TCHAR* Path : {TEXT("D:/image.PNG"), TEXT("folder/image.jpg"), TEXT("image.jpeg"), TEXT("image.bmp")})
        TestTrue(TEXT("Supported image"), TetrisBackgroundPicker::IsSupportedImage(Path));
    for (const TCHAR* Path : {TEXT("image.png.exe"), TEXT("image.txt"), TEXT("image"), TEXT("")})
        TestFalse(TEXT("Unsupported file"), TetrisBackgroundPicker::IsSupportedImage(Path));
    return true;
}
#endif

#if WITH_DEV_AUTOMATION_TESTS
#include "Misc/AutomationTest.h"
#include "TetrisSettingsValidation.h"
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FTetrisSettingsBounds, "Tetris3D.Tests.Settings.MalformedAndBounds",
    EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
bool FTetrisSettingsBounds::RunTest(const FString&)
{
    using namespace TetrisSettingsValidation;
    TestEqual(TEXT("Whitespace trimmed"), Integer(TEXT(" 130\r "), 99, 0, 1000), 130);
    TestEqual(TEXT("Zero ARR valid"), Integer(TEXT("0"), 30, 0, 1000), 0);
    TestEqual(TEXT("Negative timing clamped"), Integer(TEXT("-12"), 30, 0, 1000), 0);
    TestEqual(TEXT("Large timing clamped"), Integer(TEXT("2000"), 30, 0, 1000), 1000);
    for (const TCHAR* Text : {TEXT(""), TEXT("hello"), TEXT("1oops"), TEXT("1.5"), TEXT("+"), TEXT("2147483648"), TEXT("99999999999999999999999999999")})
        TestEqual(TEXT("Malformed defaults preserved"), Integer(Text, 130, 0, 1000), 130);
    TestEqual(TEXT("Negative skin defaults"), EnumIndex(TEXT("-1"), 0, 6), 0);
    TestEqual(TEXT("Skin Count rejected"), EnumIndex(TEXT("6"), 0, 6), 0);
    TestEqual(TEXT("Last valid skin accepted"), EnumIndex(TEXT("5"), 0, 6), 5);
    return true;
}
#endif

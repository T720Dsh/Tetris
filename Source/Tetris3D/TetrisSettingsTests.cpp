#if WITH_DEV_AUTOMATION_TESTS
#include "Misc/AutomationTest.h"
#include "TetrisSettingsValidation.h"
#include "TetrisRecordValidation.h"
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
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FTetrisRecordBounds, "Tetris3D.Tests.Settings.RecordCorruption",
    EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
bool FTetrisRecordBounds::RunTest(const FString&)
{
    TetrisRecordValidation::FRecord Record;
    TestTrue(TEXT("Existing decimal record"), TetrisRecordValidation::Parse(TEXT("1234,40,62.75"), Record));
    TestEqual(TEXT("Score retained"), Record.Score, 1234);
    TestEqual(TEXT("Time retained"), Record.Seconds, 62.75f);
    for (const TCHAR* Bad : {TEXT("-1,40,3"),TEXT("1,-40,3"),TEXT("1,40,nan"),TEXT("1,40,inf"),
        TEXT("1,40,-1"),TEXT("1,40,1oops"),TEXT("1,,2"),TEXT("1,40,2,3"),TEXT("2147483648,40,2"),TEXT("1,40,99999999999999999999999999999999999999999")})
    {
        Record.Score = 999;
        TestFalse(TEXT("Corrupt row rejected"), TetrisRecordValidation::Parse(Bad, Record));
        TestEqual(TEXT("Rejected row preserves output"), Record.Score, 999);
    }
    TestTrue(TEXT("Zero record valid"), TetrisRecordValidation::Parse(TEXT("0,0,0.00"), Record));
    return true;
}
#endif

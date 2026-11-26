#if WITH_DEV_AUTOMATION_TESTS
#include "Misc/AutomationTest.h"
#include "TetrisReplayCodec.h"

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FTetrisReplayWire,"Tetris3D.Tests.Replay.WireRoundTripAndCorruption",EAutomationTestFlags::EditorContext|EAutomationTestFlags::EngineFilter)
bool FTetrisReplayWire::RunTest(const FString&)
{
 using namespace TetrisReplay;
 FRecording R; R.Seed=MIN_int32; R.Mode=ETetrisMode::Cheese40;
 R.Commands={{EAction::Advance,.016666667f},{EAction::Left,0.f},{EAction::HardDrop,0.f}};
 TArray<uint8> Bytes;
 if(!TestTrue(TEXT("Encode"),TetrisReplayCodec::Encode(R,Bytes))) return false;
 TestEqual(TEXT("Exact wire length"),Bytes.Num(),39);
 FRecording Decoded;
 if(!TestTrue(TEXT("Decode"),TetrisReplayCodec::Decode(Bytes,Decoded))) return false;
 TestEqual(TEXT("Signed seed preserved"),Decoded.Seed,R.Seed);
 TestEqual(TEXT("Float bits preserved"),Decoded.Commands[0].Seconds,R.Commands[0].Seconds);
 TArray<uint8> Again; TetrisReplayCodec::Encode(Decoded,Again);
 TestTrue(TEXT("Stable byte roundtrip"),Bytes==Again);
 FTetrisBoardState A,B;
 Play(R,A); Play(Decoded,B);
 TestEqual(TEXT("Decoded score"),A.Score,B.Score);
 for(int32 X=0;X<TetrisConst::BoardW;++X) for(int32 Y=0;Y<TetrisConst::BoardH;++Y)
  TestEqual(TEXT("Decoded grid"),A.Grid[X][Y],B.Grid[X][Y]);
 for(int32 Cut=0;Cut<Bytes.Num();++Cut)
 {
  TArray<uint8> Truncated=Bytes; Truncated.SetNum(Cut);
  Decoded.Seed=123;
  TestFalse(TEXT("Every truncation rejected"),TetrisReplayCodec::Decode(Truncated,Decoded));
  TestEqual(TEXT("Reject preserves output"),Decoded.Seed,123);
 }
 for(int32 I=0;I<Bytes.Num();++I)
 {
  auto Mutated=Bytes; Mutated[I]^=1;
  TestFalse(TEXT("Single-byte corruption rejected"),TetrisReplayCodec::Decode(Mutated,Decoded));
 }
 auto Trailing=Bytes; Trailing.Add(0);
 TestFalse(TEXT("Trailing data rejected"),TetrisReplayCodec::Decode(Trailing,Decoded));
 // Valid CRC must not bypass semantic input validation.
 auto Invalid=Bytes; Invalid[20]=255;
 const uint32 Crc=FCrc::MemCrc32(Invalid.GetData(),Invalid.Num()-4);
 Invalid.SetNum(Invalid.Num()-4); TetrisReplayCodec::Put32(Invalid,Crc);
 TestFalse(TEXT("Unknown action with correct CRC rejected"),TetrisReplayCodec::Decode(Invalid,Decoded));
 return true;
}
#endif

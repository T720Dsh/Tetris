#pragma once
#include "TetrisReplay.h"
#include "Misc/Crc.h"

// Version-1 little-endian wire format, maximum 500024 bytes. CRC is corruption
// detection, not authenticity. No filesystem calls; caller owns atomic file IO.
namespace TetrisReplayCodec
{
    constexpr int32 MaxBytes = 24 + 5 * 100000;
    inline void Put32(TArray<uint8>& Bytes, uint32 Value)
    {
        for (int32 I=0; I<4; ++I) Bytes.Add(static_cast<uint8>(Value >> (I*8)));
    }
    inline uint32 Get32(const TArray<uint8>& Bytes, int32 Offset)
    {
        uint32 Value=0;
        for (int32 I=0; I<4; ++I) Value |= static_cast<uint32>(Bytes[Offset+I]) << (I*8);
        return Value;
    }
    inline bool Encode(const TetrisReplay::FRecording& R, TArray<uint8>& Out)
    {
        if (!TetrisReplay::Validate(R)) return false;
        TArray<uint8> Bytes;
        Bytes.Reserve(24+R.Commands.Num()*5);
        Put32(Bytes,0x31525054); // TPR1
        Put32(Bytes,1);
        Put32(Bytes,static_cast<uint32>(R.Mode));
        uint32 SeedBits=0; FMemory::Memcpy(&SeedBits,&R.Seed,4); Put32(Bytes,SeedBits);
        Put32(Bytes,static_cast<uint32>(R.Commands.Num()));
        for (const auto& C:R.Commands)
        {
            Bytes.Add(static_cast<uint8>(C.Action));
            uint32 Bits=0; FMemory::Memcpy(&Bits,&C.Seconds,4); Put32(Bytes,Bits);
        }
        Put32(Bytes,FCrc::MemCrc32(Bytes.GetData(),Bytes.Num()));
        Out=MoveTemp(Bytes);
        return true;
    }
    inline bool Decode(const TArray<uint8>& Bytes,TetrisReplay::FRecording& Out)
    {
        if (Bytes.Num()<24 || Bytes.Num()>MaxBytes) return false;
        if (Get32(Bytes,0)!=0x31525054 || Get32(Bytes,4)!=1) return false;
        const uint32 Count=Get32(Bytes,16), Mode=Get32(Bytes,8);
        if (Count>100000 || Mode>=static_cast<uint32>(ETetrisMode::Count) ||
            Bytes.Num()!=24+static_cast<int32>(Count)*5) return false;
        if (Get32(Bytes,Bytes.Num()-4)!=FCrc::MemCrc32(Bytes.GetData(),Bytes.Num()-4)) return false;
        TetrisReplay::FRecording R;
        R.Mode=static_cast<ETetrisMode>(Mode);
        const uint32 SeedBits=Get32(Bytes,12); FMemory::Memcpy(&R.Seed,&SeedBits,4);
        R.Commands.Reserve(Count);
        for (uint32 I=0; I<Count; ++I)
        {
            const int32 Offset=20+static_cast<int32>(I)*5;
            TetrisReplay::FCommand C;
            C.Action=static_cast<TetrisReplay::EAction>(Bytes[Offset]);
            const uint32 Bits=Get32(Bytes,Offset+1); FMemory::Memcpy(&C.Seconds,&Bits,4);
            R.Commands.Add(C);
        }
        if (!TetrisReplay::Validate(R)) return false;
        Out=MoveTemp(R);
        return true;
    }
}

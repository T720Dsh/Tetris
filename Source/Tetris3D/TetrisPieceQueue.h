#pragma once
#include "TetrisCore.h"

// Shared queue ownership for NewGame, Lock and empty Hold.
namespace TetrisPieceQueue
{
    inline FActivePiece SpawnPiece(int32 Type)
    {
        FActivePiece P;
        P.Type = Type;
        P.Rot = 0;
        P.X = Type == 1 ? TetrisConst::SPAWN_X_I : TetrisConst::SPAWN_X_OTHER;
        P.Y = TetrisConst::SPAWN_Y;
        P.IsI = Type == 1;
        return P;
    }

    inline FActivePiece Draw(FTetrisBoardState& S)
    {
        if (S.BagIdx < 0 || S.BagIdx >= S.Bag.Num())
        {
            S.Bag.Reset();
            for (int32 Type = 1; Type <= 7; ++Type) S.Bag.Add(Type);
            for (int32 I = S.Bag.Num() - 1; I > 0; --I)
                S.Bag.Swap(I, S.Random.RandRange(0, I));
            S.BagIdx = 0;
        }
        return SpawnPiece(S.Bag[S.BagIdx++]);
    }

    inline FActivePiece ConsumePreview(FTetrisBoardState& S)
    {
        const FActivePiece Current = S.Next.Type >= 1 && S.Next.Type <= 7
            ? SpawnPiece(S.Next.Type) : Draw(S);
        S.Next = Draw(S);
        return Current;
    }
}

// TETRIS 3D RUSH - core logic implementation (ported from Godot 1.3 remake)
#include "TetrisCore.h"

namespace
{
    constexpr float LockDelay = 0.5f;
    constexpr int32 MaxLockResets = 15;
    constexpr int32 MaxTickEvents = 512;

    bool IsGrounded(const FTetrisBoardState& S)
    {
        if (!FTetrisCore::CanPlace(S, S.Cur)) return false;
        FActivePiece Below = S.Cur;
        ++Below.Y;
        return !FTetrisCore::CanPlace(S, Below);
    }

    void ResetRotation(FTetrisBoardState& S)
    {
        S.bLastSuccessfulRotation = false;
        S.LastRotationKick = -1;
        S.bLastRotationWas180 = false;
    }

    void ResetPieceTiming(FTetrisBoardState& S)
    {
        S.LastFall = 0.f;
        S.LockTimer = 0.f;
        S.LockResets = 0;
    }

    void ResetGroundedAction(FTetrisBoardState& S, bool bWasGrounded)
    {
        if (bWasGrounded && S.LockResets < MaxLockResets)
        {
            S.LockTimer = 0.f;
            ++S.LockResets;
        }
        // Leaving the floor pauses the timer, but never replenishes the per-piece budget.
    }
}

static const int32* ShapePtr(int32 Type)
{
    switch (Type)
    {
    case 1: return &TetrisConst::PIECE_I[0][0];
    case 2: return &TetrisConst::PIECE_O[0][0];
    case 3: return &TetrisConst::PIECE_T[0][0];
    case 4: return &TetrisConst::PIECE_S[0][0];
    case 5: return &TetrisConst::PIECE_Z[0][0];
    case 6: return &TetrisConst::PIECE_J[0][0];
    case 7: return &TetrisConst::PIECE_L[0][0];
    }
    return &TetrisConst::PIECE_O[0][0];
}

int32 FTetrisCore::GetShapeVal(int32 Type, int32 Row, int32 Col)
{
    const int32* M = ShapePtr(Type);
    // 4x4
    return M[Row * 4 + Col];
}

// One geometry lookup for collision, rendering and locking. O remains invariant.
// I rotates about (1.5,1.5); JLSTZ uses its 3x3 region at rows 1..3,
// pivot (1,2). Preserve existing spawn offsets; O does not rotate.
static int32 RotatedCell(const FActivePiece& P, int32 Row, int32 Col)
{
    if (P.Type < 1 || P.Type > 7) return 0;
    const int32 Turns = P.Type == 2 ? 0 : ((P.Rot % 4) + 4) % 4;
    for (int32 I = 0; I < Turns; ++I)
    {
        const int32 OldRow = Row;
        Row = 3 - Col;
        Col = P.Type == 1 ? OldRow : OldRow - 1;
    }
    if (Row < 0 || Row >= 4 || Col < 0 || Col >= 4) return 0;
    return FTetrisCore::GetShapeVal(P.Type, Row, Col);
}

void FTetrisCore::Init(FTetrisBoardState& S)
{
    S.Grid.SetNum(TetrisConst::BoardW);
    for (int32 c = 0; c < TetrisConst::BoardW; ++c)
    {
        S.Grid[c].SetNum(TetrisConst::BoardH);
        for (int32 r = 0; r < TetrisConst::BoardH; ++r) S.Grid[c][r] = 0;
    }
    S.Bag.Reset();
    S.BagIdx = 0;
    S.Lines = 0; S.Score = 0; S.Level = 1; S.Combo = -1; S.B2B = 0;
    S.Pieces = 0; S.Elapsed = 0.f; S.MaxCombo = 0;
    S.bGameOver = false; S.bCleared = false; S.bHeldUsed = false;
    S.Held.Type = 0; S.HoldCount = 0;
    S.Cur.Type = 0; S.Next.Type = 0;
    S.LastClear = 0; S.bLastTSpin = false; S.LastCombo = -1; S.bLastB2B = false;
    S.LastPPS = 0;
    S.LastTSpinKind = ETetrisTSpinKind::None;
    ResetRotation(S);
    ResetPieceTiming(S);
    S.PendingTickTime = 0.0;
}

void FTetrisCore::NewGame(FTetrisBoardState& S, ETetrisMode Mode)
{
    Init(S);
    S.Mode = Mode;
    if (Mode == ETetrisMode::Cheese40) { SetupCheese(S); }
    // refill bag, spawn first two pieces
    S.Bag.Reset();
    for (int32 i = 1; i <= 7; ++i) S.Bag.Add(i);
    // shuffle
    for (int32 i = S.Bag.Num() - 1; i > 0; --i)
    {
        int32 j = FMath::RandRange(0, i);
        S.Bag.Swap(i, j);
    }
    S.BagIdx = 0;
    // Current is first queue item; Next is the preview item.
    FActivePiece P;
    if (S.BagIdx < S.Bag.Num()) { P.Type = S.Bag[S.BagIdx++]; P.Rot = 0; P.X = (P.Type == 1) ? TetrisConst::SPAWN_X_I : TetrisConst::SPAWN_X_OTHER; P.Y = TetrisConst::SPAWN_Y; P.IsI = (P.Type == 1); S.Cur = P; }
    if (S.BagIdx < S.Bag.Num()) { P.Type = S.Bag[S.BagIdx++]; P.Rot = 0; P.X = (P.Type == 1) ? TetrisConst::SPAWN_X_I : TetrisConst::SPAWN_X_OTHER; P.Y = TetrisConst::SPAWN_Y; P.IsI = (P.Type == 1); S.Next = P; }
    S.LastFall = 0.f;
}

bool FTetrisCore::CanPlace(const FTetrisBoardState& S, const FActivePiece& P)
{
    if (P.Type < 1 || P.Type > 7) return false;
    for (int32 r = 0; r < 4; ++r)
    {
        for (int32 c = 0; c < 4; ++c)
        {
            if (RotatedCell(P, r, c) == 0) continue;
            int32 gx = P.X + c;
            int32 gy = P.Y + r;
            if (gx < 0 || gx >= TetrisConst::BoardW) return false;
            if (gy < 0 || gy >= TetrisConst::BoardH) return false;
            if (S.Grid[gx][gy] != 0) return false;
        }
    }
    return true;
}

bool FTetrisCore::TrySpawn(FTetrisBoardState& S, const FActivePiece& P)
{
    ResetRotation(S);
    FActivePiece Q = P;
    Q.X = (Q.Type == 1) ? TetrisConst::SPAWN_X_I : TetrisConst::SPAWN_X_OTHER;
    Q.Y = TetrisConst::SPAWN_Y;
    Q.Rot = 0;
    Q.IsI = (Q.Type == 1);
    if (CanPlace(S, Q))
    {
        S.Cur = Q;
        ResetPieceTiming(S);
        return true;
    }
    return false;
}

bool FTetrisCore::TryMove(FTetrisBoardState& S, int32 Dx, int32 Dy)
{
    FActivePiece Q = S.Cur;
    Q.X += Dx; Q.Y += Dy;
    if (CanPlace(S, Q))
    {
        if (Dx != 0 || Dy != 0) ResetRotation(S);
        const bool bReset = Dx != 0 && Dy == 0 && IsGrounded(S);
        S.Cur = Q;
        ResetGroundedAction(S, bReset);
        return true;
    }
    return false;
}

// rotate 4x4 matrix
static void RotateMatrixCW(const int32* In, int32* Out)
{
    for (int32 r = 0; r < 4; ++r)
        for (int32 c = 0; c < 4; ++c)
            Out[c * 4 + (3 - r)] = In[r * 4 + c];
}

// Standard SRS offsets use positive Y upwards. Rows are indexed by FROM state;
// the existing public tables contain only clockwise transitions.
static const int32 KicksJLSTZCCW[4][5][2] = {
    { {0,0}, {1,0}, {1,1}, {0,-2}, {1,-2} },       // 0 -> L
    { {0,0}, {1,0}, {1,-1}, {0,2}, {1,2} },       // R -> 0
    { {0,0}, {-1,0}, {-1,1}, {0,-2}, {-1,-2} },   // 2 -> R
    { {0,0}, {-1,0}, {-1,-1}, {0,2}, {-1,2} }     // L -> 2
};
static const int32 KicksICCW[4][5][2] = {
    { {0,0}, {-1,0}, {2,0}, {-1,2}, {2,-1} },     // 0 -> L
    { {0,0}, {2,0}, {-1,0}, {2,1}, {-1,-2} },     // R -> 0
    { {0,0}, {1,0}, {-2,0}, {1,-2}, {-2,1} },     // 2 -> R
    { {0,0}, {-2,0}, {1,0}, {-2,-1}, {1,2} }     // L -> 2
};

bool FTetrisCore::TryRotate(FTetrisBoardState& S, int32 Dir)
{
    if (Dir != -1 && Dir != 1 && Dir != 2) return false;
    if (S.Cur.Type == 2) return true; // O piece remains invariant

    const bool bWasGrounded = IsGrounded(S);
    const int32 FromRot = ((S.Cur.Rot % 4) + 4) % 4;
    const int32 NewRot = (FromRot + Dir + 4) % 4;
    const bool bClockwise = NewRot == (FromRot + 1) % 4;
    const int32 (*Kicks)[2] = nullptr;
    if (Dir == 2 || bClockwise)
        Kicks = S.Cur.Type == 1 ? TetrisConst::KICKS_I[FromRot] : TetrisConst::KICKS_JLSTZ[FromRot];
    else
        Kicks = S.Cur.Type == 1 ? KicksICCW[FromRot] : KicksJLSTZCCW[FromRot];

    for (int32 a = 0; a < 5; ++a)
    {
        FActivePiece Q = S.Cur;
        Q.Rot = NewRot;
        Q.X += Kicks[a][0];
        // Board rows grow DOWN, opposite to standard SRS's Y axis.
        // 180 is not defined by SRS: retain the existing legacy offsets below.
        Q.Y += Dir == 2 ? Kicks[a][1] : -Kicks[a][1];
        if (Dir == 2)
        {
            if (a == 1) Q.X += 1;
            else if (a == 2) Q.X -= 1;
            else if (a == 3) Q.Y += 1;
            else if (a == 4) Q.Y -= 1;
        }
        if (CanPlace(S, Q))
        {
            S.Cur = Q;
            S.bLastSuccessfulRotation = true;
            S.LastRotationKick = a;
            S.bLastRotationWas180 = Dir == 2;
            ResetGroundedAction(S, bWasGrounded);
            return true;
        }
    }
    return false;
}

int32 FTetrisCore::HardDrop(FTetrisBoardState& S)
{
    int32 D = 0;
    if (!CanPlace(S, S.Cur)) return 0;
    // Explicit board-size bound also prevents a future collision regression from hanging input.
    while (D < TetrisConst::BoardH && TryMove(S, 0, 1)) ++D;
    return D;
}

ETetrisTSpinKind FTetrisCore::ClassifyTSpin(const FTetrisBoardState& S, const FActivePiece& P)
{
    if (P.Type != 3 || !S.bLastSuccessfulRotation) return ETetrisTSpinKind::None;
    // Pivot (1,2), corners TL/TR/BR/BL. Walls/floor/ceiling count occupied.
    const int32 CX[4] = {0, 2, 2, 0};
    const int32 CY[4] = {1, 1, 3, 3};
    bool Occupied[4];
    int32 Corners = 0;
    for (int32 I = 0; I < 4; ++I)
    {
        const int32 X = P.X + CX[I], Y = P.Y + CY[I];
        Occupied[I] = X < 0 || X >= TetrisConst::BoardW || Y < 0 || Y >= TetrisConst::BoardH;
        if (!Occupied[I]) Occupied[I] = S.Grid[X][Y] != 0;
        if (Occupied[I]) ++Corners;
    }
    if (Corners < 3) return ETetrisTSpinKind::None;
    const int32 Rot = ((P.Rot % 4) + 4) % 4;
    // Front pairs: up TL/TR, right TR/BR, down BR/BL, left BL/TL.
    const bool bFront = Occupied[Rot] && Occupied[(Rot + 1) % 4];
    // 180 uses legacy custom kicks, not SRS; only front corners can make it full.
    const bool bFifthSRS = !S.bLastRotationWas180 && S.LastRotationKick == 4;
    return bFront || bFifthSRS ? ETetrisTSpinKind::Full : ETetrisTSpinKind::Mini;
}

bool FTetrisCore::IsTSpin(const FTetrisBoardState& S, const FActivePiece& P)
{
    return ClassifyTSpin(S, P) != ETetrisTSpinKind::None;
}

void FTetrisCore::Lock(FTetrisBoardState& S)
{
    const ETetrisTSpinKind Spin = ClassifyTSpin(S, S.Cur);
    ResetRotation(S);
    ResetPieceTiming(S);
    // Reject invalid states before any grid write.
    if (!CanPlace(S, S.Cur)) { S.bGameOver = true; return; }
    for (int32 r = 0; r < 4; ++r)
    {
        for (int32 c = 0; c < 4; ++c)
        {
            if (RotatedCell(S.Cur, r, c) == 0) continue;
            int32 gx = S.Cur.X + c;
            int32 gy = S.Cur.Y + r;
            if (gy >= 0 && gy < TetrisConst::BoardH) S.Grid[gx][gy] = S.Cur.Type;
        }
    }
    S.Pieces++;
    S.bHeldUsed = false;

    // line clear
    TArray<int32> FullRows;
    for (int32 r = TetrisConst::BoardH - 1; r >= 0; --r)
    {
        bool Full = true;
        for (int32 c = 0; c < TetrisConst::BoardW; ++c) if (S.Grid[c][r] == 0) { Full = false; break; }
        if (Full) FullRows.Add(r);
    }
    int32 NClear = FullRows.Num();
    const bool bTSpin = Spin != ETetrisTSpinKind::None;
    if (NClear > 0)
    {
        // Compact survivors once. Reusing original row indices after each shift
        // incorrectly leaves a full row behind when several lines clear together.
        int32 WriteRow = TetrisConst::BoardH - 1;
        for (int32 ReadRow = TetrisConst::BoardH - 1; ReadRow >= 0; --ReadRow)
        {
            if (FullRows.Contains(ReadRow)) continue;
            for (int32 c = 0; c < TetrisConst::BoardW; ++c)
                S.Grid[c][WriteRow] = S.Grid[c][ReadRow];
            --WriteRow;
        }
        for (; WriteRow >= 0; --WriteRow)
            for (int32 c = 0; c < TetrisConst::BoardW; ++c) S.Grid[c][WriteRow] = 0;
    }
    int32 Combo = -1;
    bool bB2B = false;
    int32 Gain = ScoreForClear(S, NClear, Spin, Combo, bB2B);
    S.Score += Gain;
    S.Lines += NClear;
    S.LastClear = NClear;
    S.bLastTSpin = bTSpin;
    S.LastTSpinKind = Spin;
    S.LastCombo = Combo;
    S.bLastB2B = bB2B;
    if (Combo > 0 && Combo > S.MaxCombo) S.MaxCombo = Combo;

    // level up (every 10 lines)
    int32 NewLevel = S.Lines / 10 + 1;
    if (NewLevel > S.Level)
    {
        S.Level = NewLevel;
        if (S.Level > 20) S.Level = 20;
    }

    // next piece
    if (S.BagIdx >= S.Bag.Num())
    {
        S.Bag.Reset();
        for (int32 i = 1; i <= 7; ++i) S.Bag.Add(i);
        for (int32 i = S.Bag.Num() - 1; i > 0; --i) { int32 j = FMath::RandRange(0, i); S.Bag.Swap(i, j); }
        S.BagIdx = 0;
    }
    FActivePiece P = S.Next;
    // Init-only callers have no preview yet; draw a valid current item first.
    if (P.Type < 1 || P.Type > 7) P.Type = S.Bag[S.BagIdx++];
    P.Rot = 0; P.X = (P.Type == 1) ? TetrisConst::SPAWN_X_I : TetrisConst::SPAWN_X_OTHER;
    P.Y = TetrisConst::SPAWN_Y; P.IsI = (P.Type == 1);
    S.Cur = P;
    if (S.BagIdx >= S.Bag.Num())
    {
        S.Bag.Reset(); for (int32 i = 1; i <= 7; ++i) S.Bag.Add(i);
        for (int32 i = S.Bag.Num() - 1; i > 0; --i) { int32 j = FMath::RandRange(0, i); S.Bag.Swap(i, j); }
        S.BagIdx = 0;
    }
    P.Type = S.Bag[S.BagIdx++]; P.Rot = 0; P.X = (P.Type == 1) ? TetrisConst::SPAWN_X_I : TetrisConst::SPAWN_X_OTHER;
    P.Y = TetrisConst::SPAWN_Y; P.IsI = (P.Type == 1);
    S.Next = P;

    if (!CanPlace(S, S.Cur)) S.bGameOver = true;
}

int32 FTetrisCore::ScoreForClear(FTetrisBoardState& S, int32 Lines, bool bTSpin, int32& OutCombo, bool& OutB2B)
{
    // Compatibility: the legacy boolean means a full T-spin.
    return ScoreForClear(S, Lines, bTSpin ? ETetrisTSpinKind::Full : ETetrisTSpinKind::None, OutCombo, OutB2B);
}

int32 FTetrisCore::ScoreForClear(FTetrisBoardState& S, int32 Lines, ETetrisTSpinKind Spin, int32& OutCombo, bool& OutB2B)
{
    OutB2B = false;
    if (Lines <= 0)
    {
        OutCombo = S.Combo = -1;
        // Explicit policy: full zero-line 400, mini 100 (times level).
        // No combo bonus or B2B bonus, and no advance/break of the B2B chain.
        if (Lines < 0) return 0;
        return (Spin == ETetrisTSpinKind::Full ? 400 : Spin == ETetrisTSpinKind::Mini ? 100 : 0) * S.Level;
    }
    int32 Base;
    if (Spin == ETetrisTSpinKind::Full)
        Base = Lines == 1 ? 800 : Lines == 2 ? 1200 : 1600;
    else if (Spin == ETetrisTSpinKind::Mini)
        Base = Lines == 1 ? 200 : 400;
    else
        Base = Lines == 1 ? 100 : Lines == 2 ? 300 : Lines == 3 ? 500 : 800;
    const bool bDifficult = Lines >= 4 || Spin != ETetrisTSpinKind::None;
    if (bDifficult) { OutB2B = S.B2B >= 1; ++S.B2B; }
    else S.B2B = 0;
    OutCombo = ++S.Combo;
    int32 Gain = Base * S.Level;
    if (OutB2B) Gain += (Base / 2) * S.Level;
    if (OutCombo > 0) Gain += 50 * OutCombo * S.Level;
    return Gain;
}

bool FTetrisCore::DoHold(FTetrisBoardState& S)
{
    if (S.bHeldUsed || S.Cur.Type == 0) return false;
    S.bHeldUsed = true;
    ResetRotation(S);
    ResetPieceTiming(S);
    S.HoldCount++;
    int32 T = S.Cur.Type;
    if (S.Held.Type == 0)
    {
        S.Held = S.Cur;
        S.Held.Rot = 0;
        S.Held.X = (S.Held.Type == 1) ? TetrisConst::SPAWN_X_I : TetrisConst::SPAWN_X_OTHER;
        S.Held.Y = TetrisConst::SPAWN_Y;
        // Hold consumes the preview item, then advances the preview queue.
        FActivePiece P = S.Next;
        P.Rot = 0; P.X = (P.Type == 1) ? TetrisConst::SPAWN_X_I : TetrisConst::SPAWN_X_OTHER;
        P.Y = TetrisConst::SPAWN_Y; P.IsI = (P.Type == 1);
        S.Cur = P;
        if (S.BagIdx >= S.Bag.Num()) { S.Bag.Reset(); for (int32 i = 1; i <= 7; ++i) S.Bag.Add(i); for (int32 i = 6; i > 0; --i) { int32 j = FMath::RandRange(0, i); S.Bag.Swap(i, j); } S.BagIdx = 0; }
        P.Type = S.Bag[S.BagIdx++]; P.Rot = 0; P.X = (P.Type == 1) ? TetrisConst::SPAWN_X_I : TetrisConst::SPAWN_X_OTHER; P.Y = TetrisConst::SPAWN_Y; P.IsI = (P.Type == 1);
        S.Next = P;
        if (!CanPlace(S, S.Cur)) S.bGameOver = true;
    }
    else
    {
        FActivePiece P = S.Held;
        P.Rot = 0; P.X = (P.Type == 1) ? TetrisConst::SPAWN_X_I : TetrisConst::SPAWN_X_OTHER;
        P.Y = TetrisConst::SPAWN_Y;
        S.Held = S.Cur;
        S.Held.Rot = 0;
        S.Held.X = (S.Held.Type == 1) ? TetrisConst::SPAWN_X_I : TetrisConst::SPAWN_X_OTHER;
        S.Held.Y = TetrisConst::SPAWN_Y;
        if (CanPlace(S, P)) S.Cur = P;
        else S.bGameOver = true;
    }
    return true;
}

void FTetrisCore::Tick(FTetrisBoardState& S, float Delta)
{
    if (S.bGameOver || !FMath::IsFinite(Delta) || Delta < 0.f) return;
    S.PendingTickTime += static_cast<double>(Delta);
    // Event-driven integration: a fall consumes only time up to that fall; only
    // the remainder after landing counts toward lock. At most 512 events per call.
    // Extreme finite deltas remain queued (including across Lock/spawn) and drain
    // on later valid ticks, even Tick(0). Elapsed is simulated, not queued time.
    for (int32 Event = 0; Event < MaxTickEvents && S.PendingTickTime > 0.0; ++Event)
    {
        if (S.bGameOver || !CanPlace(S, S.Cur)) break;
        const bool bGrounded = IsGrounded(S);
        const float Interval = 1.f / GravitySpeed(S.Level);
        const double UntilEvent = bGrounded
            ? FMath::Max(0.0, static_cast<double>(LockDelay) - S.LockTimer)
            : FMath::Max(0.0, static_cast<double>(Interval) - S.LastFall);
        const double Step = FMath::Min(S.PendingTickTime, UntilEvent);
        S.PendingTickTime -= Step;
        S.Elapsed += static_cast<float>(Step);
        if (bGrounded) S.LockTimer += static_cast<float>(Step);
        else S.LastFall += static_cast<float>(Step);
        if (Step < UntilEvent) break;
        if (bGrounded)
        {
            Lock(S);
        }
        else
        {
            S.LastFall = 0.f;
            TryMove(S, 0, 1);
        }
    }
    if (S.bGameOver) S.PendingTickTime = 0.0;
}

float FTetrisCore::GravitySpeed(int32 Level)
{
    if (Level <= 0) return TetrisConst::GRAVITY_SPEEDS[0];
    if (Level > 20) return TetrisConst::GRAVITY_SPEEDS[20];
    return TetrisConst::GRAVITY_SPEEDS[Level];
}

int32 FTetrisCore::Cell(const FTetrisBoardState& S, int32 Col, int32 Row)
{
    if (Col < 0 || Col >= TetrisConst::BoardW || Row < 0 || Row >= TetrisConst::BoardH) return 0;
    return S.Grid[Col][Row];
}

void FTetrisCore::FillCells(const FTetrisBoardState& S, FActivePiece P, TArray<TPair<int32,int32>>& Out, bool bActive)
{
    Out.Reset();
    for (int32 r = 0; r < 4; ++r)
    {
        for (int32 c = 0; c < 4; ++c)
        {
            if (RotatedCell(P, r, c) == 0) continue;
            int32 gx = P.X + c;
            int32 gy = P.Y + r;
            if (bActive && (gx < 0 || gx >= TetrisConst::BoardW || gy < 0 || gy >= TetrisConst::BoardH)) continue;
            Out.Add(TPair<int32,int32>(gx, gy));
        }
    }
}

void FTetrisCore::SetupCheese(FTetrisBoardState& S)
{
    // cheese race: pre-fill 9 rows with holes at random columns
    for (int32 r = TetrisConst::BoardH - 9; r < TetrisConst::BoardH; ++r)
    {
        int32 Hole = FMath::RandRange(0, TetrisConst::BoardW - 1);
        for (int32 c = 0; c < TetrisConst::BoardW; ++c)
        {
            if (c != Hole) S.Grid[c][r] = FMath::RandRange(1, 7);
        }
    }
}

FString FTetrisCore::ModeName(ETetrisMode M)
{
    int32 Idx = (int32)M;
    if (Idx < 0 || Idx >= 7) return TEXT("未知");
    return FString(TetrisConst::MODE_NAMES[Idx]);
}

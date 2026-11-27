// TETRIS 3D RUSH - game mode implementation
#include "TetrisGameMode.h"
#include "TetrisModeRules.h"
#include "TetrisReplayStorage.h"
#include "TetrisReplayCodec.h"
#include "TetrisSettingsValidation.h"
#include "TetrisRecordValidation.h"
#include "TetrisResultRecords.h"
#include "TetrisBoardActor.h"
#include "TetrisHUD.h"
#include "Kismet/GameplayStatics.h"
#include "Misc/FileHelper.h"
#include "Misc/CommandLine.h"
#include "Misc/Paths.h"
#include "HAL/PlatformFileManager.h"
#include "Engine/Engine.h"
#include "UnrealClient.h"
#include "HAL/PlatformTime.h"
#include "HAL/PlatformMisc.h"

ATetrisGameMode::ATetrisGameMode()
{
    PrimaryActorTick.bCanEverTick = true;
    DefaultPawnClass = nullptr; // we spawn board actor as the world root; input via board actor's own InputComponent
    HUDClass = ATetrisHUD::StaticClass();
    PlayerControllerClass = APlayerController::StaticClass();
}

FString ATetrisGameMode::SettingsPath() const
{
    return FPaths::ProjectSavedDir() + TEXT("settings.ini");
}

FString ATetrisGameMode::RecordsPath() const
{
    return FPaths::ProjectSavedDir() + TEXT("records.ini");
}

void ATetrisGameMode::LoadSettings()
{
    // defaults
    Skin = ETetrisSkin::Classic;
    Theme = ETetrisTheme::Space;
    bShowGhost = true;
    bSoundOn = true;
    DasTime = 130; ArrTime = 30;
    CustomBackgroundPath = TEXT("");
    Keybinds.Reset();
    Keybinds.Add(TEXT("move_left"), EKeys::Left);
    Keybinds.Add(TEXT("move_right"), EKeys::Right);
    Keybinds.Add(TEXT("soft_drop"), EKeys::Down);
    Keybinds.Add(TEXT("rotate_cw"), EKeys::Up);
    Keybinds.Add(TEXT("rotate_ccw"), EKeys::Z);
    Keybinds.Add(TEXT("rotate_180"), EKeys::A);
    Keybinds.Add(TEXT("hard_drop"), EKeys::SpaceBar);
    Keybinds.Add(TEXT("hold"), EKeys::C);
    Keybinds.Add(TEXT("pause"), EKeys::Escape);
    Keybinds.Add(TEXT("restart"), EKeys::R);
    Keybinds.Add(TEXT("view_left"), EKeys::Q);
    Keybinds.Add(TEXT("view_right"), EKeys::E);
    Keybinds.Add(TEXT("view_reset"), EKeys::V);
    Keybinds.Add(TEXT("view_front"), EKeys::F);

    FString Cfg;
    if (FFileHelper::LoadFileToString(Cfg, *SettingsPath()))
    {
        TArray<FString> Lines;
        Cfg.ParseIntoArray(Lines, TEXT("\n"), true);
        for (const FString& L : Lines)
        {
            FString K, V;
            if (!L.Split(TEXT("="), &K, &V)) continue;
            K.TrimStartAndEndInline(); V.TrimStartAndEndInline();
            if (K == TEXT("skin")) Skin = static_cast<ETetrisSkin>(TetrisSettingsValidation::EnumIndex(V, 0, static_cast<int32>(ETetrisSkin::Count)));
            else if (K == TEXT("theme")) Theme = static_cast<ETetrisTheme>(TetrisSettingsValidation::EnumIndex(V, 0, static_cast<int32>(ETetrisTheme::Count)));
            else if (K == TEXT("matstyle")) MatStyle = TetrisSettingsValidation::EnumIndex(V, 0, 3);
            else if (K == TEXT("ghost")) bShowGhost = (V == TEXT("1"));
            else if (K == TEXT("sound")) bSoundOn = (V == TEXT("1"));
            else if (K == TEXT("das")) DasTime = TetrisSettingsValidation::Integer(V, 130, 0, 1000);
            else if (K == TEXT("arr")) ArrTime = TetrisSettingsValidation::Integer(V, 30, 0, 1000);
            else if (K == TEXT("custombg")) CustomBackgroundPath = V;
            else if (K.StartsWith(TEXT("kb_")))
            {
                FString Act = K.RightChop(3);
                FKey Key(*V);
                if (Key.IsValid()) Keybinds.Add(Act, Key);
            }
        }
    }

    // records
    BestScores.Init(0, (int32)ETetrisMode::Count);
    BestLines.Init(0, (int32)ETetrisMode::Count);
    BestTimes.Init(0.f, (int32)ETetrisMode::Count);
    FString Rc;
    if (FFileHelper::LoadFileToString(Rc, *RecordsPath()))
    {
        TArray<FString> Lines;
        Rc.ParseIntoArray(Lines, TEXT("\n"), true);
        for (const FString& L : Lines)
        {
            FString K, V;
            if (!L.Split(TEXT("="), &K, &V)) continue;
            const int32 M = TetrisSettingsValidation::Integer(K, -1, MIN_int32, MAX_int32);
            if (M < 0 || M >= (int32)ETetrisMode::Count) continue;
            TetrisRecordValidation::FRecord Record;
            if (TetrisRecordValidation::Parse(V, Record))
            {
                BestScores[M] = Record.Score;
                BestLines[M] = Record.Lines;
                BestTimes[M] = Record.Seconds;
            }
        }
    }
}

void ATetrisGameMode::SaveSettings()
{
#if !UE_BUILD_SHIPPING
    if (bStartupSmokeSession) return;
#endif
    DasTime = FMath::Clamp(DasTime, 0, 1000);
    ArrTime = FMath::Clamp(ArrTime, 0, 1000);
    FString Cfg;
    Cfg += FString::Printf(TEXT("skin=%d\n"), (int32)Skin);
    Cfg += FString::Printf(TEXT("theme=%d\n"), (int32)Theme);
    Cfg += FString::Printf(TEXT("matstyle=%d\n"), MatStyle);
    Cfg += FString::Printf(TEXT("ghost=%d\n"), bShowGhost ? 1 : 0);
    Cfg += FString::Printf(TEXT("sound=%d\n"), bSoundOn ? 1 : 0);
    Cfg += FString::Printf(TEXT("das=%d\n"), DasTime);
    Cfg += FString::Printf(TEXT("arr=%d\n"), ArrTime);
    Cfg += FString::Printf(TEXT("custombg=%s\n"), *CustomBackgroundPath);
    for (const auto& KV : Keybinds)
    {
        Cfg += FString::Printf(TEXT("kb_%s=%s\n"), *KV.Key, *KV.Value.ToString());
    }
    FFileHelper::SaveStringToFile(Cfg, *SettingsPath());
}

void ATetrisGameMode::SaveRecords()
{
#if !UE_BUILD_SHIPPING
    if (bStartupSmokeSession) return;
#endif
    FString Rc;
    for (int32 M = 0; M < (int32)ETetrisMode::Count; ++M)
    {
        Rc += FString::Printf(TEXT("%d=%d,%d,%.2f\n"), M, BestScores[M], BestLines[M], BestTimes[M]);
    }
    FFileHelper::SaveStringToFile(Rc, *RecordsPath());
}

void ATetrisGameMode::BeginPlay()
{
    Super::BeginPlay();
#if !UE_BUILD_SHIPPING
    bStartupSmokeSession = FParse::Param(FCommandLine::Get(), TEXT("StartupSmoke"));
#endif
    LoadSettings();
    State = ETetrisState::Menu;

    // spawn board actor (3D scene root)
    FActorSpawnParameters Params;
    BoardActor = GetWorld()->SpawnActor<ATetrisBoardActor>(ATetrisBoardActor::StaticClass(), FVector::ZeroVector, FRotator::ZeroRotator, Params);
    if (BoardActor)
    {
        BoardActor->ResetCamera();
        // bind player view to board camera so the 3D scene is rendered
        if (APlayerController* PC2 = UGameplayStatics::GetPlayerController(this, 0))
        {
            PC2->SetViewTargetWithBlend(BoardActor, 0.f);
        }
    }

    // mouse cursor visible for canvas UI
    if (APlayerController* PC = UGameplayStatics::GetPlayerController(this, 0))
    {
        PC->bShowMouseCursor = true;
        PC->bEnableClickEvents = true;
        PC->bEnableMouseOverEvents = true;
        // Canvas buttons need the cursor free: never lock or hide it, so menu clicks and
        // right-drag camera rotation both reach the game while the cursor stays visible.
        FInputModeGameAndUI InputMode;
        InputMode.SetLockMouseToViewportBehavior(EMouseLockMode::DoNotLock);
        InputMode.SetHideCursorDuringCapture(false);
        PC->SetInputMode(InputMode);
    }

    // Opt-in Development startup probe, never a seven-mode completion test.
#if !UE_BUILD_SHIPPING
    bStartupSmoke = bStartupSmokeSession;
    if (bStartupSmoke)
    {
        bSoundOn = false;
        StartupSmokeDeadline = FPlatformTime::Seconds() + 6.0;
        StartupSmokeFrames = 0;
    }
#endif
    // auto-play for headless verification: -AutoPlay=<modeIdx> (after board spawn)
    int32 AutoIdx2 = -1;
    if (FParse::Value(FCommandLine::Get(), TEXT("AutoPlay="), AutoIdx2) && AutoIdx2 >= 0 && AutoIdx2 < (int32)ETetrisMode::Count)
    {
        SelectedModeIdx = AutoIdx2;
        StartGame((ETetrisMode)AutoIdx2);
    }
}

void ATetrisGameMode::Tick(float DeltaSeconds)
{
    Super::Tick(DeltaSeconds);
#if !UE_BUILD_SHIPPING
    if (bStartupSmoke)
    {
        ++StartupSmokeFrames;
        if (FPlatformTime::Seconds() >= StartupSmokeDeadline)
        {
            bStartupSmoke = false;
            APlayerController* PC = UGameplayStatics::GetPlayerController(this, 0);
            const FProcMeshSection* Section = BoardActor && BoardActor->BoardMesh
                ? BoardActor->BoardMesh->GetProcMeshSection(0) : nullptr;
            const bool bPass = StartupSmokeFrames >= 10 && BoardActor &&
                Section && Section->ProcVertexBuffer.Num() > 0 &&
                PC && PC->GetViewTarget() == BoardActor && State == ETetrisState::Playing &&
                !Board.bGameOver && FTetrisCore::CanPlace(Board, Board.Cur);
            UE_LOG(LogTemp, Display, TEXT("STARTUP SMOKE: %s mode=%d frames=%d vertices=%d state=%d"),
                bPass ? TEXT("PASS") : TEXT("FAIL"), static_cast<int32>(Mode), StartupSmokeFrames,
                Section ? Section->ProcVertexBuffer.Num() : 0, static_cast<int32>(State));
            FScreenshotRequest::RequestScreenshot(FString::Printf(TEXT("startup_smoke_mode_%d"), static_cast<int32>(Mode)), false, true);
            // Give the asynchronous screenshot two seconds; outer runner remains bounded.
            GetWorldTimerManager().SetTimerForNextTick([this, bPass]()
            {
                FTimerHandle ExitTimer;
                GetWorldTimerManager().SetTimer(ExitTimer, [bPass]()
                { FPlatformMisc::RequestExitWithStatus(false, bPass ? 0 : 1); }, 2.f, false);
            });
        }
    }
#endif
    // Keep the last rendered state stable during the screenshot/exit wait.
#if !UE_BUILD_SHIPPING
    if (bStartupSmokeSession && !bStartupSmoke) return;
#endif
    if (State == ETetrisState::Playing)
    {
        const int32 PiecesBeforeTick = Board.Pieces;
        ExecuteSimulationCommand({TetrisReplay::EAction::Advance, DeltaSeconds});
        if (Board.Pieces != PiecesBeforeTick)
        {
            PlaySfx(TEXT("lock"));
            if (Board.LastClear > 0) PlaySfx(TEXT("clear"));
        }
        UpdateState();
        if (BoardActor) BoardActor->RequestRender();
    }
    else if (bResultPending)
    {
        ResultTimer -= DeltaSeconds;
        if (ResultTimer <= 0.f)
        {
            bResultPending = false;
            State = ETetrisState::Result;
        }
    }
}

bool ATetrisGameMode::ExecuteSimulationCommand(const TetrisReplay::FCommand& Command, int32* HardDropDistance)
{
    using namespace TetrisReplay;
    if (HardDropDistance) *HardDropDistance = 0;
    if (State != ETetrisState::Playing || Board.bGameOver || Board.bCleared ||
        TetrisModeRules::TimeLimitReached(Board.Mode, Board.Elapsed)) return false;

    const FActivePiece Before = Board.Cur;
    const int32 HoldsBefore = Board.HoldCount;
    const bool bWasGameOver = Board.bGameOver;
    int32 Distance = 0;
    if (Command.Action == EAction::HardDrop && !bWasGameOver && FTetrisCore::CanPlace(Board, Before))
    {
        // Presentation-only distance query: never execute HardDrop/score twice.
        FActivePiece Ghost = Before;
        while (Distance < TetrisConst::BoardH)
        {
            ++Ghost.Y;
            if (!FTetrisCore::CanPlace(Board, Ghost)) break;
            ++Distance;
        }
    }

    // Every dispatched attempt is recorded, including blocked moves/hold/rotation.
    // Invalid/oversized delta invalidates recording, but still reaches Core once,
    // unchanged: splitting it would change Core's per-call event-budget semantics.
    ReplayRecorder.Record(Command);
    const bool bApplied = Apply(Board, Command);
    if (HardDropDistance) *HardDropDistance = Distance;
    if (!bApplied || bWasGameOver) return false;
    switch (Command.Action)
    {
    case EAction::Left: case EAction::Right: return Board.Cur.X != Before.X;
    case EAction::SoftDrop: return Board.Cur.Y != Before.Y;
    case EAction::CW: case EAction::CCW: case EAction::HalfTurn:
        return Before.Type == 2 || Board.Cur.Rot != Before.Rot;
    case EAction::Hold: return Board.HoldCount != HoldsBefore;
    default: return true;
    }
}

bool ATetrisGameMode::SaveCurrentReplay(FString& OutPath)
{
    LastReplayStatus.Reset();
#if !UE_BUILD_SHIPPING
    if (bStartupSmokeSession) return false;
#endif
    TetrisReplay::FRecording Recording;
    if (!ReplayRecorder.CopyRecording(Recording) || Recording.Commands.IsEmpty())
    {
        LastReplayStatus = TEXT("No replay recording is available");
        return false;
    }
    if (Recording.Commands.Num() == LastReplaySnapshotCommands && !LastReplaySnapshotPath.IsEmpty())
    {
        // A user may move or alter the saved file between requests. Reuse only
        // a valid on-disk recording with identical content; never overwrite it.
        TetrisReplay::FRecording Cached;
        TArray<uint8> ExpectedBytes, CachedBytes;
        if (TetrisReplayStorage::Load(FPaths::GetCleanFilename(LastReplaySnapshotPath), Cached) &&
            TetrisReplayCodec::Encode(Recording, ExpectedBytes) &&
            TetrisReplayCodec::Encode(Cached, CachedBytes) && ExpectedBytes == CachedBytes)
        {
            OutPath = LastReplaySnapshotPath;
            LastReplayStatus = FString::Printf(TEXT("Replay snapshot saved: %s"), *FPaths::GetCleanFilename(LastReplaySnapshotPath));
            return true;
        }
    }
    FString Published;
    if (!TetrisReplayStorage::SaveNew(Recording, Published))
    {
        LastReplayStatus = TEXT("Replay snapshot could not be saved");
        return false;
    }
    LastReplaySnapshotCommands = Recording.Commands.Num();
    LastReplaySnapshotPath = Published;
    OutPath = Published;
    LastReplayStatus = FString::Printf(TEXT("Replay snapshot saved: %s"), *FPaths::GetCleanFilename(Published));
    return true;
}

bool ATetrisGameMode::ConsumeReplayStatus(FString& OutStatus)
{
    if (LastReplayStatus.IsEmpty()) return false;
    OutStatus = MoveTemp(LastReplayStatus);
    return true;
}

void ATetrisGameMode::StartGame(ETetrisMode M)
{
    LastReplayStatus.Reset();
    Mode = M;
    FTetrisCore::NewGame(Board, M);
    ReplayRecorder.Begin(M, Board.InitialSeed);
    LastReplaySnapshotPath.Reset();
    LastReplaySnapshotCommands = INDEX_NONE;
    State = ETetrisState::Playing;
    if (BoardActor)
    {
        BoardActor->ClearHeldInput();
        BoardActor->RequestRender();
    }
}

void ATetrisGameMode::UpdateResultRecords()
{
    const int32 Index = static_cast<int32>(Mode);
    if (!BestScores.IsValidIndex(Index) || !BestLines.IsValidIndex(Index) || !BestTimes.IsValidIndex(Index)) return;
    TetrisResultRecords::Update(Mode, Board.Score, Board.Lines, Board.Elapsed,
        Board.bCleared, Board.bGameOver, BestScores[Index], BestLines[Index], BestTimes[Index]);
}

void ATetrisGameMode::UpdateState()
{
    if (State != ETetrisState::Playing) return;
    if (Board.bGameOver)
    {
        // record
        UpdateResultRecords();
        SaveRecords();
        State = ETetrisState::Result;
        PlaySfx(TEXT("end"));
        return;
    }
    switch (Mode)
    {
    case ETetrisMode::Sprint20:
    case ETetrisMode::Sprint40:
    case ETetrisMode::Sprint100:
        if (TetrisModeRules::LineGoalReached(Mode, Board.Lines))
        {
            Board.bCleared = true;
            UpdateResultRecords();
            SaveRecords();
            State = ETetrisState::Result;
            PlaySfx(TEXT("clear"));
        }
        break;
    case ETetrisMode::Marathon1500:
        if (TetrisModeRules::LineGoalReached(Mode, Board.Lines))
        {
            Board.bCleared = true;
            UpdateResultRecords();
            SaveRecords();
            State = ETetrisState::Result;
            PlaySfx(TEXT("clear"));
        }
        break;
    case ETetrisMode::Blitz120:
        if (TetrisModeRules::TimeLimitReached(Mode, Board.Elapsed))
        {
            UpdateResultRecords();
            SaveRecords();
            State = ETetrisState::Result;
            PlaySfx(TEXT("end"));
        }
        break;
    case ETetrisMode::Cheese40:
        if (TetrisModeRules::LineGoalReached(Mode, Board.Lines))
        {
            Board.bCleared = true;
            UpdateResultRecords();
            SaveRecords();
            State = ETetrisState::Result;
            PlaySfx(TEXT("clear"));
        }
        break;
    default:
        break;
    }
}

void ATetrisGameMode::TogglePause()
{
    if (State == ETetrisState::Playing) State = ETetrisState::Paused;
    else if (State == ETetrisState::Paused) State = ETetrisState::Playing;
}

void ATetrisGameMode::BackToMenu()
{
    State = ETetrisState::Menu;
    LastReplayStatus.Reset();
    bResultPending = false;
    FTetrisCore::Init(Board);
}

void ATetrisGameMode::RestartGame()
{
    StartGame(Mode);
}

bool ATetrisGameMode::IsCleared() const
{
    return Board.bCleared;
}

bool ATetrisGameMode::IsTimedOut() const
{
    return Board.bGameOver;
}

void ATetrisGameMode::RotateCamera(float YawDelta, float PitchDelta)
{
    if (BoardActor) BoardActor->AddCameraRotation(YawDelta, PitchDelta);
}

void ATetrisGameMode::ZoomCamera(float Delta)
{
    if (BoardActor) BoardActor->ZoomCamera(Delta);
}

void ATetrisGameMode::ResetCamera()
{
    if (BoardActor) BoardActor->ResetCamera();
}

void ATetrisGameMode::FrontCamera()
{
    if (BoardActor) BoardActor->FrontCamera();
}

void ATetrisGameMode::PlaySfx(const FString& Name)
{
    if (!bSoundOn) return;
    // runtime-generated beep via USoundWave - simplified: create tone in BoardActor? skip detailed synth.
    // We synthesize via simple AudioComponent pitch/volume using procedural wave created once.
    if (BoardActor) BoardActor->PlayBeep(Name);
}

#include "HazardSpawner.h"
#include "VoidEnemy.h"
#include "AbyssGameState.h"
#include "AbyssConfig.h"
#include "TimerManager.h"
#include "Engine/World.h"
#include "Engine/Engine.h"

AHazardSpawner::AHazardSpawner()
{
    PrimaryActorTick.bCanEverTick = true;   // moves the scrolling walls
}

void AHazardSpawner::DebugMsg(const FString& Text, const FColor& Color) const
{
    // [DEBUG OFF] Body commented out. The empty function is kept so the declaration in the header still links.
    //UE_LOG(LogTemp, Log, TEXT("HazardSpawner: %s"), *Text);
    //if (bDebugMessages && GEngine)
    //{
    //    GEngine->AddOnScreenDebugMessage(-1, 8.f, Color, FString::Printf(TEXT("HazardSpawner: %s"), *Text));
    //}
}

// ------------------------------------------------------------------ helpers

const AAbyssGameState* AHazardSpawner::GetAbyssState() const
{
    return GetWorld() ? GetWorld()->GetGameState<AAbyssGameState>() : nullptr;
}

const UAbyssConfig* AHazardSpawner::GetConfig() const
{
    const AAbyssGameState* GS = GetAbyssState();
    return GS ? GS->Config.Get() : nullptr;
}

float AHazardSpawner::GetDifficulty() const
{
    const AAbyssGameState* GS = GetAbyssState();
    return GS ? GS->GetDifficulty() : 1.f;
}

float AHazardSpawner::GetSurvivalTime() const
{
    const AAbyssGameState* GS = GetAbyssState();
    return GS ? GS->SurvivalTime : 0.f;
}

bool AHazardSpawner::IsGameOver() const
{
    const AAbyssGameState* GS = GetAbyssState();
    return GS && GS->Phase == EAbyssGamePhase::GameOver;
}

// Interval shrinks with difficulty, never below MinInterval, with a little randomness.
float AHazardSpawner::NextInterval(float BaseInterval, float MinInterval) const
{
    const float Difficulty = FMath::Max(GetDifficulty(), 1.f);
    const float Interval = FMath::Max(BaseInterval / Difficulty, MinInterval);
    return FMath::Max(Interval * FMath::FRandRange(0.85f, 1.15f), 0.1f);
}

// How many may be alive at once: grows with difficulty.
int32 AHazardSpawner::MaxAllowed(int32 AtDifficultyOne, float ExtraPerDifficulty) const
{
    const float Difficulty = FMath::Max(GetDifficulty(), 1.f);
    return AtDifficultyOne + FMath::FloorToInt((Difficulty - 1.f) * ExtraPerDifficulty);
}

// ------------------------------------------------------------------ lifetime

void AHazardSpawner::BeginPlay()
{
    Super::BeginPlay();

    // Report what the spawner sees. Red = something must be fixed in the editor.
    // (GS and bAllOk were only used by this message, so they are commented out with it.)
    //const AAbyssGameState* GS = GetAbyssState();
    //const bool bAllOk = GS && GS->Config && ObstacleClass && ChaserClass && TentacleClass;
    //DebugMsg(FString::Printf(TEXT("started | Obstacle=%s Chaser=%s Tentacle=%s | GameState=%s | Config=%s"),
    //             ObstacleClass ? *ObstacleClass->GetName() : TEXT("NOT SET"),
    //             ChaserClass ? *ChaserClass->GetName() : TEXT("NOT SET"),
    //             TentacleClass ? *TentacleClass->GetName() : TEXT("NOT SET"),
    //             GS ? TEXT("AbyssGameState OK") : TEXT("WRONG (set World Settings > GameMode Override = BP_AbyssGameMode)"),
    //             (GS && GS->Config) ? TEXT("OK") : TEXT("MISSING (set Config in BP_AbyssGameMode)")),
    //         bAllOk ? FColor::Green : FColor::Red);

    // Scrolling walls: build the first segments (below the screen up to above the top), then Tick moves them.
    if (WallClass)
    {
        const UAbyssConfig* Cfg = GetConfig();
        const float StartZ = (Cfg ? Cfg->KillZ : -700.f) - 100.f;
        LeftWallTop = StartZ;
        RightWallTop = StartZ;
        FillWall(true);
        FillWall(false);
        //DebugMsg(FString::Printf(TEXT("scrolling walls ON | left segments=%d right segments=%d | speed=%.0f"),
        //             LeftWalls.Num(), RightWalls.Num(), GetWallSpeed()), FColor::Green);
    }
    //else
    //{
    //    DebugMsg(TEXT("Wall Class is not set: the walls stay STATIC (set it to BP_VoidWall and delete the static walls from the level to scroll them)"),
    //             FColor::Yellow);
    //}

    FTimerManager& TM = GetWorld()->GetTimerManager();
    if (ObstacleClass)
    {
        TM.SetTimer(ObstacleTimer, this, &AHazardSpawner::OnObstacleTimer, FMath::Max(ObstacleStartTime, 0.05f), false);
    }
    if (TentacleClass)
    {
        TM.SetTimer(TentacleTimer, this, &AHazardSpawner::OnTentacleTimer, FMath::Max(TentacleStartTime, 0.05f), false);
    }
    if (ChaserClass)
    {
        TM.SetTimer(ChaserTimer, this, &AHazardSpawner::OnChaserTimer, FMath::Max(ChaserStartTime, 0.05f), false);
    }
}

void AHazardSpawner::Tick(float DeltaSeconds)
{
    Super::Tick(DeltaSeconds);

    if (!WallClass || IsGameOver()) return;
    ScrollWalls(FMath::Min(DeltaSeconds, 0.1f));   // cap so a long frame cannot teleport the walls
}

// ------------------------------------------------------------------ scrolling walls
// Each side is a column of segments stacked in Z. Every frame all segments move down by the same amount
// (the same speed as the obstacles), segments below the kill line are destroyed, and new ones are added above
// the highest edge until the column reaches above the spawn line. From the player's view the Knight swims up.

float AHazardSpawner::GetWallSpeed() const
{
    float Base = WallScrollSpeed;
    float PerDifficulty = WallSpeedPerDifficulty;
    if (bSyncWallSpeedWithObstacles && ObstacleClass)
    {
        if (const AObstacle* Default = ObstacleClass->GetDefaultObject<AObstacle>())
        {
            Base = Default->FallSpeed;
            PerDifficulty = Default->SpeedPerDifficulty;
        }
    }
    const float Difficulty = FMath::Max(GetDifficulty(), 1.f);
    return Base * (1.f + (Difficulty - 1.f) * PerDifficulty);
}

void AHazardSpawner::ScrollWalls(float Dt)
{
    const UAbyssConfig* C = GetConfig();
    const float KillLine = C ? C->KillZ : -700.f;
    const float Dz = GetWallSpeed() * Dt;

    LeftWallTop -= Dz;
    RightWallTop -= Dz;

    auto MoveColumn = [&](TArray<TWeakObjectPtr<AVoidHazard>>& Column)
    {
        for (int32 i = Column.Num() - 1; i >= 0; --i)
        {
            AVoidHazard* Wall = Column[i].Get();
            if (!Wall)
            {
                Column.RemoveAtSwap(i);
                continue;
            }
            Wall->AddActorWorldOffset(FVector(0.f, 0.f, -Dz));
            // Gone below the bottom: destroy it.
            if (Wall->GetComponentsBoundingBox(true).Max.Z < KillLine)
            {
                Wall->Destroy();
                Column.RemoveAtSwap(i);
            }
        }
    };
    MoveColumn(LeftWalls);
    MoveColumn(RightWalls);

    FillWall(true);
    FillWall(false);
}

// Adds segments on top of the column until it reaches above the spawn line.
void AHazardSpawner::FillWall(bool bLeft)
{
    UWorld* World = GetWorld();
    if (!World || !WallClass) return;

    const UAbyssConfig* C = GetConfig();
    const float LineMin = C ? C->ArenaMinY : -1000.f;   // left wall inner face
    const float LineMax = C ? C->ArenaMaxY : 1000.f;    // right wall inner face
    const float FillLine = (C ? C->SpawnTopZ : 700.f) + WallTopMargin;

    float& Top = bLeft ? LeftWallTop : RightWallTop;
    TArray<TWeakObjectPtr<AVoidHazard>>& Column = bLeft ? LeftWalls : RightWalls;

    const float Thickness = FMath::Max(WallThickness, 10.f);

    for (int32 Guard = 0; Guard < 64 && Top < FillLine; ++Guard)
    {
        const float Length = FMath::Max(FMath::FRandRange(WallLengthMin, FMath::Max(WallLengthMin, WallLengthMax)), 50.f);
        const float Gap = FMath::Max(FMath::FRandRange(WallGapMin, FMath::Max(WallGapMin, WallGapMax)), 0.f);
        const float Depth = FMath::Max(FMath::FRandRange(WallDepthMin, FMath::Max(WallDepthMin, WallDepthMax)), 10.f);

        const float Bottom = Top + Gap;
        // The inner face of the wall is on the arena line; the segment extends outward.
        const float CenterY = bLeft ? (LineMin - Thickness * 0.5f) : (LineMax + Thickness * 0.5f);
        const FVector Location(0.f, CenterY, Bottom + Length * 0.5f);
        // The Cube mesh is 100 x 100 x 100, so scale = size / 100.
        const FVector Scale(Depth / 100.f, Thickness / 100.f, Length / 100.f);
        const FTransform Transform(FRotator::ZeroRotator, Location, Scale);

        AVoidHazard* Wall = World->SpawnActorDeferred<AVoidHazard>(
            WallClass, Transform, nullptr, nullptr, ESpawnActorCollisionHandlingMethod::AlwaysSpawn);
        if (!Wall)
        {
            //DebugMsg(TEXT("wall segment spawn FAILED (is BP_VoidWall's parent class VoidHazard?)"), FColor::Red);
            return;
        }
        Wall->FinishSpawning(Transform);
        Column.Add(Wall);

        Top = Bottom + Length;
    }
}

void AHazardSpawner::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
    if (UWorld* World = GetWorld())
    {
        World->GetTimerManager().ClearTimer(ObstacleTimer);
        World->GetTimerManager().ClearTimer(TentacleTimer);
        World->GetTimerManager().ClearTimer(ChaserTimer);
    }
    Super::EndPlay(EndPlayReason);
}

// ------------------------------------------------------------------ timers
// One-shot timers: every spawn schedules the next one with the CURRENT difficulty.
// After game over nothing is scheduled any more.

void AHazardSpawner::OnObstacleTimer()
{
    if (IsGameOver()) return;

    // Too close to the previous obstacle (or too many alive): look again shortly instead of bunching up.
    if (!IsObstacleSpawnClear())
    {
        GetWorldTimerManager().SetTimer(ObstacleTimer, this, &AHazardSpawner::OnObstacleTimer, 0.25f, false);
        return;
    }

    if (bUseWallFormations)
    {
        SpawnObstacleFormation(PickFormation());
    }
    else
    {
        SpawnFreeObstacle();
    }
    GetWorldTimerManager().SetTimer(ObstacleTimer, this, &AHazardSpawner::OnObstacleTimer,
                                    NextInterval(ObstacleBaseInterval, ObstacleMinInterval), false);
}

void AHazardSpawner::OnTentacleTimer()
{
    if (IsGameOver()) return;

    TrySpawnRandomTentacle();
    GetWorldTimerManager().SetTimer(TentacleTimer, this, &AHazardSpawner::OnTentacleTimer,
                                    NextInterval(TentacleBaseInterval, TentacleMinInterval), false);
}

void AHazardSpawner::OnChaserTimer()
{
    if (IsGameOver()) return;

    TrySpawnRandomChaser();
    GetWorldTimerManager().SetTimer(ChaserTimer, this, &AHazardSpawner::OnChaserTimer,
                                    NextInterval(ChaserBaseInterval, ChaserMinInterval), false);
}

// ------------------------------------------------------------------ obstacles

// True when a new obstacle may spawn: not too many alive, and enough empty height below the spawn line.
bool AHazardSpawner::IsObstacleSpawnClear()
{
    AliveObstacles.RemoveAll([](const TWeakObjectPtr<AObstacle>& P) { return !P.IsValid(); });
    if (AliveObstacles.Num() >= MaxObstacles) return false;

    const AObstacle* Last = LastObstacle.Get();
    if (!Last) return true;

    const UAbyssConfig* C = GetConfig();
    const float SpawnLineZ = C ? C->SpawnTopZ : 700.f;   // a new obstacle's bottom edge starts here
    const float LastTopEdge = static_cast<float>(Last->GetWorldBox().Max.Z);
    return LastTopEdge <= SpawnLineZ - ObstacleMinVerticalGap;
}

// One block of random size. With chance WallAttachChance it is attached to a wall, otherwise it is
// at a random place across the whole width.
void AHazardSpawner::SpawnFreeObstacle()
{
    const UAbyssConfig* C = GetConfig();
    const float LineMin = C ? C->ArenaMinY : -1000.f;
    const float LineMax = C ? C->ArenaMaxY : 1000.f;

    const float Width = FMath::FRandRange(FreeWidthMin, FMath::Max(FreeWidthMin, FreeWidthMax));
    const float Height = FMath::FRandRange(FreeHeightMin, FMath::Max(FreeHeightMin, FreeHeightMax));

    // Sometimes the block is attached to a wall (flush with it, reaching Width into the arena).
    if (FMath::FRand() < WallAttachChance)
    {
        if (FMath::RandBool())
        {
            SpawnBlock(EObstacleFormat::Left, LineMin - WallOverlap, LineMin + Width, Height);
        }
        else
        {
            SpawnBlock(EObstacleFormat::Right, LineMax - Width, LineMax + WallOverlap, Height);
        }
        return;
    }

    // Otherwise it can be anywhere: the whole block stays between the walls.
    const float Lo = LineMin + FreeWallMargin + Width * 0.5f;
    const float Hi = LineMax - FreeWallMargin - Width * 0.5f;
    const float CenterY = (Hi > Lo) ? FMath::FRandRange(Lo, Hi) : (LineMin + LineMax) * 0.5f;

    SpawnBlock(EObstacleFormat::Free, CenterY - Width * 0.5f, CenterY + Width * 0.5f, Height);
}

EObstacleFormat AHazardSpawner::PickFormation() const
{
    const float L = FMath::Max(WeightLeft, 0.f);
    const float R = FMath::Max(WeightRight, 0.f);
    const float T = (GetSurvivalTime() >= TopStartTime) ? FMath::Max(WeightTop, 0.f) : 0.f;
    const float Total = L + R + T;
    if (Total <= KINDA_SMALL_NUMBER) return EObstacleFormat::Left;

    const float Roll = FMath::FRand() * Total;
    if (Roll < L) return EObstacleFormat::Left;
    if (Roll < L + R) return EObstacleFormat::Right;
    return EObstacleFormat::Top;
}

// One block covering [MinY, MaxY] in width. It starts just above the top of the screen.
AObstacle* AHazardSpawner::SpawnBlock(EObstacleFormat Format, float MinY, float MaxY, float Height)
{
    UWorld* World = GetWorld();
    if (!World || !ObstacleClass || (MaxY - MinY) < 1.f || Height < 1.f) return nullptr;

    const UAbyssConfig* C = GetConfig();
    const float BottomZ = C ? C->SpawnTopZ : 700.f;   // bottom edge starts above the screen

    const float Width = MaxY - MinY;
    const FVector Location(0.f, (MinY + MaxY) * 0.5f, BottomZ + Height * 0.5f);
    // The Cube mesh is 100 x 100 x 100, so scale = size / 100.
    const FVector Scale(FMath::Max(ObstacleDepth, 10.f) / 100.f, Width / 100.f, Height / 100.f);
    const FTransform Transform(FRotator::ZeroRotator, Location, Scale);

    AObstacle* Obstacle = World->SpawnActorDeferred<AObstacle>(
        ObstacleClass, Transform, nullptr, nullptr, ESpawnActorCollisionHandlingMethod::AlwaysSpawn);
    if (!Obstacle)
    {
        //DebugMsg(TEXT("obstacle spawn FAILED (is BP_Obstacle's parent class Obstacle?)"), FColor::Red);
        return nullptr;
    }

    Obstacle->Format = Format;
    Obstacle->bRandomizeScale = false;   // the size is already set by the formation
    Obstacle->FinishSpawning(Transform);
    AliveObstacles.Add(Obstacle);
    LastObstacle = Obstacle;
    //DebugMsg(FString::Printf(TEXT("obstacle %s  Y=%.0f  width=%.0f  height=%.0f  (falls into view from the top)"),
    //             *UEnum::GetValueAsString(Format), Location.Y, Width, Height), FColor::Cyan);
    return Obstacle;
}

void AHazardSpawner::SpawnObstacleFormation(EObstacleFormat Format)
{
    const UAbyssConfig* C = GetConfig();
    const float LineMin = C ? C->ArenaMinY : -1000.f;   // left wall inner face
    const float LineMax = C ? C->ArenaMaxY : 1000.f;    // right wall inner face

    switch (Format)
    {
    case EObstacleFormat::Free:
    {
        SpawnFreeObstacle();
        break;
    }
    case EObstacleFormat::Left:
    {
        const float Reach = FMath::FRandRange(SideReachMin, FMath::Max(SideReachMin, SideReachMax));
        const float Height = FMath::FRandRange(SideHeightMin, FMath::Max(SideHeightMin, SideHeightMax));
        SpawnBlock(Format, LineMin - WallOverlap, LineMin + Reach, Height);
        break;
    }
    case EObstacleFormat::Right:
    {
        const float Reach = FMath::FRandRange(SideReachMin, FMath::Max(SideReachMin, SideReachMax));
        const float Height = FMath::FRandRange(SideHeightMin, FMath::Max(SideHeightMin, SideHeightMax));
        SpawnBlock(Format, LineMax - Reach, LineMax + WallOverlap, Height);
        break;
    }
    case EObstacleFormat::Top:
    {
        const float Gap = FMath::Max(TopGapWidth, 0.f);
        if (Gap < 1.f)
        {
            // Solid bar: only the up-shriek gets rid of it.
            SpawnBlock(Format, LineMin - WallOverlap, LineMax + WallOverlap, TopBarHeight);
            break;
        }

        const float Half = Gap * 0.5f;
        const float Lo = LineMin + TopGapEdgeMargin + Half;
        const float Hi = LineMax - TopGapEdgeMargin - Half;
        const float GapCenter = (Hi > Lo) ? FMath::FRandRange(Lo, Hi) : (LineMin + LineMax) * 0.5f;

        SpawnBlock(Format, LineMin - WallOverlap, GapCenter - Half, TopBarHeight);   // left piece
        SpawnBlock(Format, GapCenter + Half, LineMax + WallOverlap, TopBarHeight);   // right piece
        break;
    }
    }
}

// ------------------------------------------------------------------ tentacles

AVoidTentacleEnemy* AHazardSpawner::SpawnTentacle(FVector Location, EVoidTentacleSide Side, float Size)
{
    if (!TentacleClass)
    {
        UE_LOG(LogTemp, Warning, TEXT("HazardSpawner::SpawnTentacle: TentacleClass is not set."));
        return nullptr;
    }

    AVoidTentacleEnemy* Tentacle = AVoidTentacleEnemy::SpawnTentacle(this, TentacleClass, Location, Side, Size);
    if (Tentacle)
    {
        AliveTentacles.Add(Tentacle);
        //DebugMsg(FString::Printf(TEXT("tentacle spawned at Y=%.0f Z=%.0f size=%.2f"), Location.Y, Location.Z, Size), FColor::Cyan);
    }
    //else
    //{
    //    DebugMsg(TEXT("tentacle spawn FAILED"), FColor::Red);
    //}
    return Tentacle;
}

void AHazardSpawner::TrySpawnRandomTentacle()
{
    AliveTentacles.RemoveAll([](const TWeakObjectPtr<AVoidTentacleEnemy>& P) { return !P.IsValid(); });
    if (AliveTentacles.Num() >= MaxAllowed(MaxTentacles, ExtraTentaclesPerDifficulty)) return;

    const UAbyssConfig* C = GetConfig();
    const float LineMin = C ? C->ArenaMinY : -1000.f;
    const float LineMax = C ? C->ArenaMaxY : 1000.f;
    const float MinZ = (C ? C->ArenaMinZ : -460.f) + TentacleVerticalMargin;
    const float MaxZ = (C ? C->ArenaMaxZ : 560.f) - TentacleVerticalMargin;
    if (MaxZ <= MinZ) return;

    // A few tries to find a spot that is not too close to another tentacle on the same wall.
    for (int32 Attempt = 0; Attempt < 6; ++Attempt)
    {
        const bool bRight = FMath::RandBool();
        const float Z = FMath::FRandRange(MinZ, MaxZ);

        bool bFree = true;
        for (const TWeakObjectPtr<AVoidTentacleEnemy>& P : AliveTentacles)
        {
            const AVoidTentacleEnemy* Other = P.Get();
            if (!Other) continue;
            const bool bOtherRight = Other->GetActorLocation().Y >= 0.0;
            if (bOtherRight == bRight && FMath::Abs(Other->GetActorLocation().Z - Z) < TentacleSameSideGap)
            {
                bFree = false;
                break;
            }
        }
        if (!bFree) continue;

        const float Y = bRight ? (LineMax - TentacleEdgeInset) : (LineMin + TentacleEdgeInset);
        const float Size = FMath::FRandRange(TentacleSizeMin, FMath::Max(TentacleSizeMin, TentacleSizeMax));
        SpawnTentacle(FVector(0.f, Y, Z), bRight ? EVoidTentacleSide::Right : EVoidTentacleSide::Left, Size);
        return;
    }
}

// ------------------------------------------------------------------ chasers

AVoidEnemy* AHazardSpawner::SpawnChaser(bool bFromLeft, float Z)
{
    UWorld* World = GetWorld();
    if (!World || !ChaserClass) return nullptr;

    const UAbyssConfig* C = GetConfig();
    const float LineMin = C ? C->ArenaMinY : -1000.f;
    const float LineMax = C ? C->ArenaMaxY : 1000.f;
    const float MinZ = (C ? C->ArenaMinZ : -460.f) + ChaserVerticalMargin;
    const float MaxZ = (C ? C->ArenaMaxZ : 560.f) - ChaserVerticalMargin;

    const float SpawnZ = (Z > -9000.f) ? Z : FMath::FRandRange(MinZ, FMath::Max(MinZ, MaxZ));
    // OUTSIDE the wall: past the arena line plus the margin (the wall is about 100 thick).
    const float SpawnY = bFromLeft ? (LineMin - ChaserOutsideMargin) : (LineMax + ChaserOutsideMargin);

    FActorSpawnParameters Params;
    Params.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
    AVoidEnemy* Enemy = World->SpawnActor<AVoidEnemy>(ChaserClass, FVector(0.f, SpawnY, SpawnZ), FRotator::ZeroRotator, Params);
    if (Enemy)
    {
        AliveChasers.Add(Enemy);
        //DebugMsg(FString::Printf(TEXT("chaser spawned outside the %s wall at Y=%.0f Z=%.0f"),
        //             bFromLeft ? TEXT("left") : TEXT("right"), SpawnY, SpawnZ), FColor::Cyan);
    }
    //else
    //{
    //    DebugMsg(TEXT("chaser spawn FAILED"), FColor::Red);
    //}
    return Enemy;
}

void AHazardSpawner::TrySpawnRandomChaser()
{
    AliveChasers.RemoveAll([](const TWeakObjectPtr<AVoidEnemy>& P) { return !P.IsValid(); });
    if (AliveChasers.Num() >= MaxAllowed(MaxChasers, ExtraChasersPerDifficulty)) return;

    // Pressure both companions: use the side that has fewer chasers (random if equal).
    int32 LeftCount = 0;
    int32 RightCount = 0;
    for (const TWeakObjectPtr<AVoidEnemy>& P : AliveChasers)
    {
        if (const AVoidEnemy* E = P.Get())
        {
            (E->GetActorLocation().Y < 0.0 ? LeftCount : RightCount)++;
        }
    }
    const bool bFromLeft = (LeftCount == RightCount) ? FMath::RandBool() : (LeftCount < RightCount);
    SpawnChaser(bFromLeft);
}

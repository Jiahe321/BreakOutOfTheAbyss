#include "HazardSpawner.h"
#include "VoidEnemy.h"
#include "AbyssGameState.h"
#include "AbyssConfig.h"
#include "TimerManager.h"
#include "Engine/World.h"

AHazardSpawner::AHazardSpawner()
{
    PrimaryActorTick.bCanEverTick = false;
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

    SpawnObstacleFormation(PickFormation());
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
    if (!Obstacle) return nullptr;

    Obstacle->Format = Format;
    Obstacle->bRandomizeScale = false;   // the size is already set by the formation
    Obstacle->FinishSpawning(Transform);
    return Obstacle;
}

void AHazardSpawner::SpawnObstacleFormation(EObstacleFormat Format)
{
    const UAbyssConfig* C = GetConfig();
    const float LineMin = C ? C->ArenaMinY : -1000.f;   // left wall inner face
    const float LineMax = C ? C->ArenaMaxY : 1000.f;    // right wall inner face

    switch (Format)
    {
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
    }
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
    }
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

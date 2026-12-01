#include "HazardSpawner.h"
#include "Obstacle.h"
#include "VoidEnemy.h"
#include "VoidTentacleEnemy.h"
#include "AbyssGameState.h"
#include "AbyssConfig.h"
#include "TimerManager.h"
#include "Engine/World.h"

AHazardSpawner::AHazardSpawner()
{
    PrimaryActorTick.bCanEverTick = false;
}

void AHazardSpawner::BeginPlay()
{
    Super::BeginPlay();
    ScheduleObstacle();
    ScheduleEnemy();
}

void AHazardSpawner::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
    if (UWorld* World = GetWorld())
    {
        World->GetTimerManager().ClearTimer(ObstacleTimer);
        World->GetTimerManager().ClearTimer(EnemyTimer);
    }
    Super::EndPlay(EndPlayReason);
}

const AAbyssGameState* AHazardSpawner::GetAbyssState() const
{
    return GetWorld() ? GetWorld()->GetGameState<AAbyssGameState>() : nullptr;
}

bool AHazardSpawner::IsGameOver() const
{
    const AAbyssGameState* GS = GetAbyssState();
    return GS && GS->Phase == EAbyssGamePhase::GameOver;
}

void AHazardSpawner::ScheduleObstacle()
{
    if (!ObstacleClass || IsGameOver()) return;

    const AAbyssGameState* GS = GetAbyssState();
    const float Difficulty = GS ? FMath::Max(GS->GetDifficulty(), 0.1f) : 1.f;
    const float BaseInterval = (GS && GS->Config) ? GS->Config->ObstacleBaseInterval : 1.6f;
    const float Interval = FMath::Max(BaseInterval / Difficulty, 0.05f);

    GetWorldTimerManager().SetTimer(ObstacleTimer, this, &AHazardSpawner::SpawnObstacle, Interval, false);
}

void AHazardSpawner::ScheduleEnemy()
{
    if (!EnemyClass || IsGameOver()) return;

    const AAbyssGameState* GS = GetAbyssState();
    const float Difficulty = GS ? FMath::Max(GS->GetDifficulty(), 0.1f) : 1.f;
    const float BaseInterval = (GS && GS->Config) ? GS->Config->EnemyBaseInterval : 5.f;
    const float Interval = FMath::Max(BaseInterval / Difficulty, 0.05f);

    GetWorldTimerManager().SetTimer(EnemyTimer, this, &AHazardSpawner::SpawnEnemy, Interval, false);
}

void AHazardSpawner::SpawnObstacle()
{
    if (!ObstacleClass || IsGameOver()) return;

    const AAbyssGameState* GS = GetAbyssState();
    const float HalfWidth = (GS && GS->Config) ? GS->Config->ObstacleSpawnHalfWidth : 950.f;
    const float TopZ = (GS && GS->Config) ? GS->Config->SpawnTopZ : 700.f;
    const FVector Location(0.f, FMath::FRandRange(-HalfWidth, HalfWidth), TopZ);
    GetWorld()->SpawnActor<AObstacle>(ObstacleClass, Location, FRotator::ZeroRotator);

    ScheduleObstacle();
}

void AHazardSpawner::SpawnEnemy()
{
    if (!EnemyClass || IsGameOver()) return;

    const AAbyssGameState* GS = GetAbyssState();
    const float SideY = (GS && GS->Config) ? GS->Config->EnemySpawnY : 1000.f;
    // Enemies appear anywhere along the wall, a little away from the floor and ceiling.
    const float MinZ = (GS && GS->Config) ? GS->Config->ArenaMinZ + 100.f : -360.f;
    const float MaxZ = (GS && GS->Config) ? GS->Config->ArenaMaxZ - 100.f : 460.f;
    const float SideSign = FMath::RandBool() ? 1.f : -1.f;
    const FVector Location(0.f, SideSign * SideY, FMath::FRandRange(MinZ, MaxZ));

    if (EnemyClass->IsChildOf(AVoidTentacleEnemy::StaticClass()))
    {
        // Right side of the screen (+Y) -> tentacle comes from the right, and the other way round.
        SpawnTentacle(Location, SideSign > 0.f ? EVoidTentacleSide::Right : EVoidTentacleSide::Left, TentacleSize);
    }
    else
    {
        GetWorld()->SpawnActor<AVoidEnemy>(EnemyClass, Location, FRotator::ZeroRotator);
    }

    ScheduleEnemy();
}

AVoidTentacleEnemy* AHazardSpawner::SpawnTentacle(FVector Location, EVoidTentacleSide Side, float Size)
{
    if (!EnemyClass || !EnemyClass->IsChildOf(AVoidTentacleEnemy::StaticClass()))
    {
        UE_LOG(LogTemp, Warning, TEXT("HazardSpawner::SpawnTentacle: EnemyClass is not a VoidTentacleEnemy Blueprint."));
        return nullptr;
    }

    const TSubclassOf<AVoidTentacleEnemy> TentacleClass(EnemyClass.Get());
    return AVoidTentacleEnemy::SpawnTentacle(this, TentacleClass, Location, Side, Size);
}

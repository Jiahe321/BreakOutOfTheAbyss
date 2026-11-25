#include "HazardSpawner.h"
#include "Obstacle.h"
#include "VoidEnemy.h"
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
    const float HalfWidth = (GS && GS->Config) ? GS->Config->ObstacleSpawnHalfWidth : 650.f;
    const float TopZ = (GS && GS->Config) ? GS->Config->SpawnTopZ : 700.f;
    const FVector Location(0.f, FMath::FRandRange(-HalfWidth, HalfWidth), TopZ);
    GetWorld()->SpawnActor<AObstacle>(ObstacleClass, Location, FRotator::ZeroRotator);

    ScheduleObstacle();
}

void AHazardSpawner::SpawnEnemy()
{
    if (!EnemyClass || IsGameOver()) return;

    const AAbyssGameState* GS = GetAbyssState();
    const float SideY = (GS && GS->Config) ? GS->Config->EnemySpawnY : 780.f;
    const float MinZ = (GS && GS->Config) ? GS->Config->KnightMinZ : -250.f;
    const float MaxZ = (GS && GS->Config) ? GS->Config->KnightMaxZ : 350.f;
    const float Side = FMath::RandBool() ? 1.f : -1.f;
    const FVector Location(0.f, Side * SideY, FMath::FRandRange(MinZ, MaxZ));
    GetWorld()->SpawnActor<AVoidEnemy>(EnemyClass, Location, FRotator::ZeroRotator);

    ScheduleEnemy();
}

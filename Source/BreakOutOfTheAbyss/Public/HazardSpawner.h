#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "HazardSpawner.generated.h"

class AObstacle;
class AVoidEnemy;
class AAbyssGameState;

UCLASS()
class BREAKOUTOFTHEABYSS_API AHazardSpawner : public AActor
{
    GENERATED_BODY()

public:
    AHazardSpawner();

    virtual void BeginPlay() override;
    virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Spawner")
    TSubclassOf<AObstacle> ObstacleClass;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Spawner")
    TSubclassOf<AVoidEnemy> EnemyClass;

protected:
    FTimerHandle ObstacleTimer;
    FTimerHandle EnemyTimer;

    // FIX: one-shot timers. Each spawn re-schedules the next one with the CURRENT difficulty.
    void ScheduleObstacle();
    void ScheduleEnemy();
    void SpawnObstacle();
    void SpawnEnemy();

    const AAbyssGameState* GetAbyssState() const;
    bool IsGameOver() const;
};

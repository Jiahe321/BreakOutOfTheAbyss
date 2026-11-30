#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "VoidTentacleEnemy.h"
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

    // Size used by the timed random spawns when EnemyClass is a tentacle (0.2 .. 1.0).
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Spawner", meta=(ClampMin="0.2", ClampMax="1.0"))
    float TentacleSize = 0.8f;

    // ============ INTERFACE ============
    /**
     * Spawn one tentacle (uses EnemyClass, which must be a tentacle Blueprint).
     * @param Location  World position of the tentacle base (x, y, z)
     * @param Side      Left (comes from the left, points right) or Right (comes from the right, points left)
     * @param Size      0.2 .. 1.0
     */
    UFUNCTION(BlueprintCallable, Category="Spawner")
    AVoidTentacleEnemy* SpawnTentacle(FVector Location, EVoidTentacleSide Side, float Size = 0.8f);

protected:
    FTimerHandle ObstacleTimer;
    FTimerHandle EnemyTimer;

    // One-shot timers. Each spawn re-schedules the next one with the CURRENT difficulty.
    void ScheduleObstacle();
    void ScheduleEnemy();
    void SpawnObstacle();
    void SpawnEnemy();

    const AAbyssGameState* GetAbyssState() const;
    bool IsGameOver() const;
};

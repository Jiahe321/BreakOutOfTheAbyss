#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "Obstacle.h"
#include "VoidTentacleEnemy.h"
#include "HazardSpawner.generated.h"

class AVoidEnemy;
class AAbyssGameState;
class UAbyssConfig;

/**
 * Spawns everything that attacks the player, over time:
 *   - Obstacles  : Left / Right / Top formations, fall slowly (from the start)
 *   - Tentacles  : grow out of the left or right WALL, attack 3 times, then leave
 *   - Chasers    : appear OUTSIDE the walls and slowly chase Hornet (left) or Lace (right)
 * Each type has a start time, an interval that shrinks with difficulty, and a cap on how many can be alive.
 * The arena lines (wall faces, floor, ceiling) come from DA_AbyssConfig. All other numbers are below.
 * Spawning stops when the game is over.
 */
UCLASS()
class BREAKOUTOFTHEABYSS_API AHazardSpawner : public AActor
{
    GENERATED_BODY()

public:
    AHazardSpawner();

    virtual void BeginPlay() override;
    virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;

    // ============ Classes (set these in BP_HazardSpawner) ============
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Spawner|Classes")
    TSubclassOf<AObstacle> ObstacleClass;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Spawner|Classes")
    TSubclassOf<AVoidEnemy> ChaserClass;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Spawner|Classes")
    TSubclassOf<AVoidTentacleEnemy> TentacleClass;

    // ============ Obstacles ============
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Spawner|Obstacles") float ObstacleStartTime = 2.f;
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Spawner|Obstacles") float ObstacleBaseInterval = 3.2f;   // seconds at difficulty 1
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Spawner|Obstacles") float ObstacleMinInterval = 1.4f;    // never faster than this

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Spawner|Obstacles") float WeightLeft = 1.f;
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Spawner|Obstacles") float WeightRight = 1.f;
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Spawner|Obstacles") float WeightTop = 0.7f;
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Spawner|Obstacles") float TopStartTime = 25.f;           // Top bars only appear after this many seconds

    // Left / Right blocks: how far they reach into the arena, and how tall they are.
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Spawner|Obstacles") float SideReachMin = 350.f;
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Spawner|Obstacles") float SideReachMax = 700.f;
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Spawner|Obstacles") float SideHeightMin = 140.f;
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Spawner|Obstacles") float SideHeightMax = 240.f;

    // Top bar: spans the whole width, with one gap the Knight can swim through.
    // TopGapWidth = 0 makes a SOLID bar that can only be destroyed with the up-shriek.
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Spawner|Obstacles") float TopBarHeight = 130.f;
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Spawner|Obstacles") float TopGapWidth = 460.f;
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Spawner|Obstacles") float TopGapEdgeMargin = 100.f;      // gap stays this far from the walls

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Spawner|Obstacles") float ObstacleDepth = 300.f;         // size along X (only for looks)
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Spawner|Obstacles") float WallOverlap = 60.f;            // blocks reach this far into the wall so there is no seam

    // ============ Tentacles ============
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Spawner|Tentacles") float TentacleStartTime = 8.f;
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Spawner|Tentacles") float TentacleBaseInterval = 10.f;
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Spawner|Tentacles") float TentacleMinInterval = 4.f;
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Spawner|Tentacles") int32 MaxTentacles = 2;                  // alive at once at difficulty 1
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Spawner|Tentacles") float ExtraTentaclesPerDifficulty = 1.f; // +1 allowed per difficulty point
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Spawner|Tentacles", meta=(ClampMin="0.2", ClampMax="1.0")) float TentacleSizeMin = 0.5f;
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Spawner|Tentacles", meta=(ClampMin="0.2", ClampMax="1.0")) float TentacleSizeMax = 0.9f;
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Spawner|Tentacles") float TentacleEdgeInset = 0.f;           // 0 = base on the inner wall face
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Spawner|Tentacles") float TentacleVerticalMargin = 150.f;    // keep away from floor and ceiling
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Spawner|Tentacles") float TentacleSameSideGap = 300.f;      // min height difference between two tentacles on one wall

    // ============ Chasers ============
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Spawner|Chasers") float ChaserStartTime = 15.f;
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Spawner|Chasers") float ChaserBaseInterval = 8.f;
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Spawner|Chasers") float ChaserMinInterval = 3.f;
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Spawner|Chasers") int32 MaxChasers = 2;
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Spawner|Chasers") float ExtraChasersPerDifficulty = 1.f;
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Spawner|Chasers") float ChaserOutsideMargin = 180.f;         // distance outside the arena line (the wall is ~100 thick)
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Spawner|Chasers") float ChaserVerticalMargin = 80.f;

    // ============ INTERFACE (also usable from Blueprint, e.g. for testing) ============
    /** Spawn one tentacle. Location = base (x, y, z), Side = Left/Right, Size = 0.2 .. 1.0. Uses TentacleClass. */
    UFUNCTION(BlueprintCallable, Category="Spawner")
    AVoidTentacleEnemy* SpawnTentacle(FVector Location, EVoidTentacleSide Side, float Size = 0.8f);

    /** Spawn one chaser outside the wall. bFromLeft = true -> chases Hornet. Z < -9000 means "random height". */
    UFUNCTION(BlueprintCallable, Category="Spawner")
    AVoidEnemy* SpawnChaser(bool bFromLeft, float Z = -99999.f);

    /** Spawn one obstacle formation (Top makes two blocks around the gap). */
    UFUNCTION(BlueprintCallable, Category="Spawner")
    void SpawnObstacleFormation(EObstacleFormat Format);

protected:
    FTimerHandle ObstacleTimer;
    FTimerHandle TentacleTimer;
    FTimerHandle ChaserTimer;

    TArray<TWeakObjectPtr<AVoidTentacleEnemy>> AliveTentacles;
    TArray<TWeakObjectPtr<AVoidEnemy>> AliveChasers;

    void OnObstacleTimer();
    void OnTentacleTimer();
    void OnChaserTimer();

    void TrySpawnRandomTentacle();
    void TrySpawnRandomChaser();
    EObstacleFormat PickFormation() const;
    AObstacle* SpawnBlock(EObstacleFormat Format, float MinY, float MaxY, float Height);

    const AAbyssGameState* GetAbyssState() const;
    const UAbyssConfig* GetConfig() const;
    float GetDifficulty() const;
    float GetSurvivalTime() const;
    bool IsGameOver() const;
    float NextInterval(float BaseInterval, float MinInterval) const;
    int32 MaxAllowed(int32 AtDifficultyOne, float ExtraPerDifficulty) const;
};

#pragma once

#include "CoreMinimal.h"
#include "VoidHazard.h"
#include "Obstacle.generated.h"

// How an obstacle was placed. Free is the default: a block anywhere across the width.
// Left / Right / Top are the old wall formations (only used when the spawner's bUseWallFormations is on).
UENUM(BlueprintType)
enum class EObstacleFormat : uint8
{
    Left   UMETA(DisplayName="Left (block attached to the left wall)"),
    Right  UMETA(DisplayName="Right (block attached to the right wall)"),
    Top    UMETA(DisplayName="Top (bar across the whole width, with a gap)"),
    Free   UMETA(DisplayName="Free (block anywhere across the width)")
};

/**
 * A terrain block that slowly falls down the screen.
 * Its size comes from its actor SCALE (the Cube mesh is 100 x 100 x 100), which the spawner sets
 * for each formation. The root box (AVoidHazard::Collision) has extent 50, so box and mesh match.
 */
UCLASS()
class BREAKOUTOFTHEABYSS_API AObstacle : public AVoidHazard
{
    GENERATED_BODY()

public:
    AObstacle();

    virtual void BeginPlay() override;
    virtual void Tick(float DeltaSeconds) override;

    // The Knight's up-shriek calls this (or Destroy). Kept as its own function so a break effect can go here later.
    UFUNCTION(BlueprintCallable, Category="Obstacle")
    void Shatter();

    UFUNCTION(BlueprintPure, Category="Obstacle")
    FBox GetWorldBox() const;

    // Units per second at difficulty 1. Slow on purpose.
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Obstacle")
    float FallSpeed = 110.f;

    // Extra speed per difficulty point above 1 (0.5 = +50% each point).
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Obstacle")
    float SpeedPerDifficulty = 0.5f;

    // Only for obstacles placed by hand in the level. The spawner turns this off and sets the scale itself.
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Obstacle")
    bool bRandomizeScale = false;

    // Which formation made this obstacle (set by the spawner, for debugging).
    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Obstacle")
    EObstacleFormat Format = EObstacleFormat::Left;
};

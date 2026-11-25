#pragma once

#include "CoreMinimal.h"
#include "VoidHazard.h"
#include "Obstacle.generated.h"

UCLASS()
class BREAKOUTOFTHEABYSS_API AObstacle : public AVoidHazard
{
    GENERATED_BODY()

public:
    AObstacle();

    virtual void BeginPlay() override;
    virtual void Tick(float DeltaSeconds) override;
};

#pragma once

#include "CoreMinimal.h"
#include "VoidHazard.h"
#include "VoidEnemy.generated.h"

UCLASS()
class BREAKOUTOFTHEABYSS_API AVoidEnemy : public AVoidHazard
{
    GENERATED_BODY()

public:
    AVoidEnemy();

    virtual void Tick(float DeltaSeconds) override;

    UFUNCTION(BlueprintCallable, Category="Enemy")
    void TakeHit();
};

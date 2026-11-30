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

    // Called when the Knight hits this enemy. One hit destroys it (child classes may play a death first).
    UFUNCTION(BlueprintCallable, Category="Enemy")
    virtual void TakeHit();

    // True if this enemy touches the given sphere. Used by the Knight's attacks.
    // Default: a simple sphere around the actor. Child classes with a different shape override it.
    virtual bool IsHitBySphere(const FVector& Center, float Radius) const;
};

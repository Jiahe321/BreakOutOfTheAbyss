#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "VoidHazard.generated.h"

class UBoxComponent;

UCLASS()
class BREAKOUTOFTHEABYSS_API AVoidHazard : public AActor
{
    GENERATED_BODY()

public:
    AVoidHazard();

    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components")
    TObjectPtr<UBoxComponent> Collision;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Hazard")
    int32 Damage = 1;

    // true  = removed after it has actually hurt a companion.
    // false = stays in the world. Base default is false, so plain hazards (walls, the tentacle base)
    // are safe. AVoidEnemy (chasers, tentacles) and AObstacle switch it on in their constructors.
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Hazard")
    bool bDestroyOnHit = false;

    // Called by the companion right after this hazard dealt damage to it.
    UFUNCTION(BlueprintCallable, Category = "Hazard")
    void OnDealtDamage();
};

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

    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Components")
    TObjectPtr<UBoxComponent> Collision;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Hazard")
    int32 Damage = 1;
};

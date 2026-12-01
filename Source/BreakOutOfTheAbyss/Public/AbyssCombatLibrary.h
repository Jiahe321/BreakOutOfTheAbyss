#pragma once

#include "CoreMinimal.h"
#include "Kismet/BlueprintFunctionLibrary.h"
#include "AbyssCombatLibrary.generated.h"

/**
 * Helpers for the Knight's special attacks.
 * Use DestroyHazardsInBox from ShriekUp / ShriekDown (see README_ENEMIES.md for the 6 lines).
 */
UCLASS()
class BREAKOUTOFTHEABYSS_API UAbyssCombatLibrary : public UBlueprintFunctionLibrary
{
    GENERATED_BODY()

public:
    /**
     * Destroys every obstacle and enemy that touches the box. Returns how many were destroyed.
     * @param Center     World position of the box centre.
     * @param HalfExtent Half size of the box (X is the depth, use something large like 500).
     */
    UFUNCTION(BlueprintCallable, Category="Abyss|Combat", meta=(WorldContext="WorldContextObject"))
    static int32 DestroyHazardsInBox(UObject* WorldContextObject, FVector Center, FVector HalfExtent,
                                     bool bHitObstacles = true, bool bHitEnemies = true);
};

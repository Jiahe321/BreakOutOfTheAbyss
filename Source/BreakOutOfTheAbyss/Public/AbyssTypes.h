#pragma once

#include "CoreMinimal.h"
#include "AbyssTypes.generated.h"

UENUM(BlueprintType)
enum class EAbyssGamePhase : uint8
{
    Playing UMETA(DisplayName="Playing"),
    GameOver UMETA(DisplayName="Game Over")
};

UENUM(BlueprintType)
enum class ECompanionState : uint8
{
    Held UMETA(DisplayName="Held"),
    Thrown UMETA(DisplayName="Thrown")
};

UENUM(BlueprintType)
enum class EKnightHandSide : uint8
{
    Left UMETA(DisplayName="Left"),
    Right UMETA(DisplayName="Right")
};

UENUM(BlueprintType)
enum class EKnightHandState : uint8
{
    Holding UMETA(DisplayName="Holding"),
    Charging UMETA(DisplayName="Charging"),
    Empty UMETA(DisplayName="Empty")
};

#pragma once

#include "CoreMinimal.h"
#include "Engine/DataAsset.h"
#include "AbyssConfig.generated.h"

UCLASS(BlueprintType)
class BREAKOUTOFTHEABYSS_API UAbyssConfig : public UDataAsset
{
    GENERATED_BODY()

public:
    // Play area
    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Play Area") float KnightHalfWidth = 580.f;
    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Play Area") float KnightMinZ = -250.f;
    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Play Area") float KnightMaxZ = 350.f;
    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Play Area") float SpawnTopZ = 700.f;
    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Play Area") float KillZ = -700.f;
    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Play Area") float CompanionFloorZ = -430.f;
    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Play Area") float ObstacleSpawnHalfWidth = 650.f;
    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Play Area") float EnemySpawnY = 780.f;

    // Companion
    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Companion") int32 MaxHealth = 5;
    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Companion") float InvulnSeconds = 1.f;
    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Companion") float Gravity = 900.f;
    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Companion") float ThrowSpeedMin = 500.f;
    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Companion") float ThrowSpeedMax = 1000.f;
    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Companion") float ChargeMaxSeconds = 1.f;
    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Companion") float CatchRange = 150.f;

    // Combat
    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Combat") float SideAttackRadius = 130.f;
    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Combat") float SideAttackCooldown = 0.4f;
    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Combat") float ShriekWidth = 500.f;
    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Combat") float ShriekHeight = 800.f;
    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Combat") float ShriekCooldown = 3.f;

    // Difficulty
    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Difficulty") float BaseScrollSpeed = 250.f;
    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Difficulty") float ObstacleBaseInterval = 1.6f;
    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Difficulty") float EnemyBaseInterval = 5.f;
    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Difficulty") float EnemyBaseSpeed = 220.f;
    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Difficulty") float DifficultyPerSecond = 0.01f;
    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Difficulty") float MaxDifficulty = 4.f;
};

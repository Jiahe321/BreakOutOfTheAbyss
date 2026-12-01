#pragma once

#include "CoreMinimal.h"
#include "Engine/DataAsset.h"
#include "AbyssConfig.generated.h"

UCLASS(BlueprintType)
class BREAKOUTOFTHEABYSS_API UAbyssConfig : public UDataAsset
{
    GENERATED_BODY()

public:
    // ---------------- Arena (the box the Knight and his companions must stay inside) ----------------
    // Match these to the level: walls' INNER faces, top of the tentacle layer, and the top of the screen.
    // The Knight stops when ANY part of his body or a companion he holds touches one of these lines.
    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Arena") float ArenaMinY = -1000.f;   // left wall inner face
    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Arena") float ArenaMaxY = 1000.f;    // right wall inner face
    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Arena") float ArenaMinZ = -460.f;    // top of the tentacle layer
    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Arena") float ArenaMaxZ = 560.f;     // just inside the top of the screen

    // ---------------- Spawning / scrolling ----------------
    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Play Area") float SpawnTopZ = 700.f;                 // above the screen
    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Play Area") float KillZ = -700.f;                    // below the screen
    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Play Area") float CompanionFloorZ = -450.f;          // a thrown companion lands here (inside the tentacles)
    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Play Area") float ObstacleSpawnHalfWidth = 950.f;
    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Play Area") float EnemySpawnY = 1000.f;              // at the wall

    // ---------------- Companion ----------------
    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Companion") int32 MaxHealth = 5;
    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Companion") float InvulnSeconds = 1.f;
    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Companion") float Gravity = 900.f;
    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Companion") float ThrowSpeedMin = 500.f;
    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Companion") float ThrowSpeedMax = 1000.f;
    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Companion") float ChargeMaxSeconds = 1.f;
    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Companion") float CatchRange = 150.f;

    // ---------------- Combat ----------------
    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Combat") float SideAttackRadius = 130.f;
    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Combat") float SideAttackCooldown = 0.4f;
    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Combat") float ShriekWidth = 500.f;
    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Combat") float ShriekHeight = 800.f;
    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Combat") float ShriekCooldown = 3.f;

    // ---------------- Difficulty ----------------
    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Difficulty") float BaseScrollSpeed = 250.f;
    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Difficulty") float ObstacleBaseInterval = 1.6f;
    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Difficulty") float EnemyBaseInterval = 5.f;
    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Difficulty") float EnemyBaseSpeed = 220.f;
    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Difficulty") float DifficultyPerSecond = 0.01f;
    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Difficulty") float MaxDifficulty = 4.f;
};

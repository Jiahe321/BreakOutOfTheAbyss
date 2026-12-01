#pragma once

#include "CoreMinimal.h"
#include "VoidHazard.h"
#include "VoidEnemy.generated.h"

class AAbyssGameState;
class ACompanion;

/**
 * Basic chasing void enemy.
 *  - Spawns OUTSIDE a wall (the spawner does that).
 *  - Spawned on the LEFT  (Y < 0) -> slowly chases Hornet.
 *  - Spawned on the RIGHT (Y > 0) -> slowly chases Lace.
 *  - Hurts a companion it touches (AVoidHazard::Damage, with the companion's invulnerability time).
 *  - One Knight hit destroys it.
 * AVoidTentacleEnemy derives from this class and replaces the chase behaviour.
 */
UCLASS()
class BREAKOUTOFTHEABYSS_API AVoidEnemy : public AVoidHazard
{
    GENERATED_BODY()

public:
    AVoidEnemy();

    virtual void BeginPlay() override;
    virtual void Tick(float DeltaSeconds) override;

    // Called when the Knight hits this enemy. One hit destroys it (child classes may play a death first).
    UFUNCTION(BlueprintCallable, Category = "Enemy")
    virtual void TakeHit();

    // True if this enemy touches the given sphere. Used by the Knight's side attack.
    virtual bool IsHitBySphere(const FVector& Center, float Radius) const;

    // True if this enemy touches the given box. Used by the shriek (see AbyssCombatLibrary).
    virtual bool IsHitByBox(const FBox& Box) const;

    UFUNCTION(BlueprintPure, Category = "Enemy")
    bool IsFromLeft() const { return bFromLeft; }

    // ---------- Chase ----------
    // Units per second at difficulty 1. Slow on purpose: the Knight is much faster.
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Enemy|Chase")
    float ChaseSpeed = 90.f;

    // Extra speed per difficulty point above 1 (0.35 = +35% each point). Difficulty goes 1 .. MaxDifficulty.
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Enemy|Chase")
    float SpeedPerDifficulty = 0.35f;

    // true: left spawn chases Hornet, right spawn chases Lace. false: the other way round.
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Enemy|Chase")
    bool bLeftTargetsHornet = true;

    // If true the enemy damages the companion once and dies. If false it stays and keeps hurting
    // (the companion's invulnerability time limits it to one hit per second) until the Knight kills it.
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Enemy|Chase")
    bool bDieOnContact = false;

    // Distance (companion centre to enemy centre) that counts as a contact when bDieOnContact is true.
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Enemy|Chase")
    float ContactDistance = 60.f;

    // Size of the hit zone for the Knight's attacks.
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Enemy|Combat")
    float KnightHitRadius = 50.f;

protected:
    // The companion this enemy chases, or null if both are dead.
    ACompanion* FindChaseTarget(const AAbyssGameState& GS) const;

    bool bFromLeft = false;
};

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "AbyssTypes.h"
#include "Companion.generated.h"

class USphereComponent;
class UStaticMeshComponent;
class UKnightHandComponent;
class USoundBase;

DECLARE_DYNAMIC_MULTICAST_DELEGATE_TwoParams(FCompanionHealthChanged, int32, NewHealth, int32, MaxHealth);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FCompanionDied, ACompanion*, Companion);

UCLASS()
class BREAKOUTOFTHEABYSS_API ACompanion : public AActor
{
    GENERATED_BODY()

public:
    ACompanion();

    virtual void Tick(float DeltaSeconds) override;
    virtual void BeginPlay() override;

    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components")
    TObjectPtr<USphereComponent> Collision;

    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components")
    TObjectPtr<UStaticMeshComponent> Mesh;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Companion")
    int32 Health = 5;

    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Companion")
    ECompanionState State = ECompanionState::Held;

    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Companion")
    FVector Velocity = FVector::ZeroVector;

    UPROPERTY(BlueprintAssignable, Category = "Companion")
    FCompanionHealthChanged OnHealthChanged;

    UPROPERTY(BlueprintAssignable, Category = "Companion")
    FCompanionDied OnDied;

    UFUNCTION(BlueprintCallable, Category = "Companion")
    void AttachToHand(UKnightHandComponent* Hand);

    UFUNCTION(BlueprintCallable, Category = "Companion")
    void Throw(float Speed);

    UFUNCTION(BlueprintCallable, Category = "Companion")
    void Catch(UKnightHandComponent* Hand);

    UFUNCTION(BlueprintCallable, Category = "Companion")
    void TakeVoidDamage(int32 Amount);

    // ---- Hit sound (configure per companion in BP_Hornet / BP_Lace > Class Defaults > "Companion|Audio") ----

    // Played when this companion really takes damage. One entry is picked at random each time.
    // Accepts Sound Wave, Sound Cue, MetaSound. Empty slots are ignored; an empty array means no sound.
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Companion|Audio")
    TArray<TObjectPtr<USoundBase>> HitSounds;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Companion|Audio", meta = (ClampMin = "0.0"))
    float HitSoundVolume = 1.f;

    // Pitch is randomised between these two values for a bit of variety (keep both at 1 for no variation).
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Companion|Audio", meta = (ClampMin = "0.1"))
    float HitSoundPitchMin = 1.f;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Companion|Audio", meta = (ClampMin = "0.1"))
    float HitSoundPitchMax = 1.f;

    // If there are 2+ sounds, never play the same one twice in a row.
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Companion|Audio")
    bool bAvoidRepeatHitSound = true;

    // Picks a random entry from HitSounds and plays it at the companion. Also callable from Blueprints.
    UFUNCTION(BlueprintCallable, Category = "Companion|Audio")
    void PlayHitSound();

protected:
    float InvulnTimeLeft = 0.f;

    // Index of the last hit sound played (used by bAvoidRepeatHitSound).
    int32 LastHitSoundIndex = INDEX_NONE;
};

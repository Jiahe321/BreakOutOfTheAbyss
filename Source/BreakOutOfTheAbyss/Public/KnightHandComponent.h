
#pragma once

#include "CoreMinimal.h"
#include "Components/SceneComponent.h"
#include "AbyssTypes.h"
#include "KnightHandComponent.generated.h"

class ACompanion;
class UAnimMontage;

UCLASS(ClassGroup=(Abyss), meta=(BlueprintSpawnableComponent))
class BREAKOUTOFTHEABYSS_API UKnightHandComponent : public USceneComponent
{
    GENERATED_BODY()

public:
    UKnightHandComponent();

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Hand")
    EKnightHandSide Side = EKnightHandSide::Left;

    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Hand")
    EKnightHandState State = EKnightHandState::Empty;

    // The companion currently in this hand (null after a throw).
    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Hand")
    TObjectPtr<ACompanion> HeldCompanion;

    // The companion that belongs to this hand. Never cleared, so we can catch her later.
    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Hand")
    TObjectPtr<ACompanion> OwnedCompanion;

    // Seconds the key was held on the last throw.
    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Hand")
    float ChargeTime = 0.f;

    // Draws a red sphere for a moment when the side attack is used.
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Hand")
    bool bShowAttackDebug = true;

    // Hand animation montages
    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Animation")
    TObjectPtr<UAnimMontage> ThrowMontage;

    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Animation")
    TObjectPtr<UAnimMontage> CatchMontage;

    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Animation")
    TObjectPtr<UAnimMontage> SlashMontage;

    UFUNCTION(BlueprintCallable, Category="Animation")
    void PlayHandMontage(UAnimMontage* Montage);

    UFUNCTION(BlueprintCallable, Category="Hand")
    void SetCompanion(ACompanion* Companion);

    UFUNCTION(BlueprintCallable, Category="Hand")
    void OnKeyPressed();

    UFUNCTION(BlueprintCallable, Category="Hand")
    void OnKeyReleased();

    UFUNCTION(BlueprintCallable, Category="Hand")
    bool TryCatch();

    // Side attack: hits every enemy inside the attack sphere. Only works when the hand is empty.
    UFUNCTION(BlueprintCallable, Category="Hand")
    void TrySideAttack(float CurrentTime);

protected:
    // World time when the key was pressed (charge = now - this).
    float ChargeStartTime = 0.f;
    float LastAttackTime = -1000.f;
};

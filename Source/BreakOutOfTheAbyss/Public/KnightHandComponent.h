#pragma once

#include "CoreMinimal.h"
#include "Components/SceneComponent.h"
#include "AbyssTypes.h"
#include "KnightHandComponent.generated.h"

class ACompanion;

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

    // FIX: the companion that belongs to this hand. Never cleared, so we can catch her later.
    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Hand")
    TObjectPtr<ACompanion> OwnedCompanion;

    // Seconds the key has been held (updated when the key is released, for HUD use if wanted).
    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Hand")
    float ChargeTime = 0.f;

    UFUNCTION(BlueprintCallable, Category="Hand")
    void SetCompanion(ACompanion* Companion);

    UFUNCTION(BlueprintCallable, Category="Hand")
    void OnKeyPressed();

    UFUNCTION(BlueprintCallable, Category="Hand")
    void OnKeyReleased();

    UFUNCTION(BlueprintCallable, Category="Hand")
    bool TryCatch();

    UFUNCTION(BlueprintCallable, Category="Hand")
    void TrySideAttack(float CurrentTime);

protected:
    // World time when the key was pressed (charge = now - this).
    float ChargeStartTime = 0.f;
};

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Character.h"
#include "KnightCharacter.generated.h"

class UStaticMeshComponent;
class UKnightHandComponent;
class UInputMappingContext;
class UInputAction;
struct FInputActionValue;
class ACompanion;

UCLASS()
class BREAKOUTOFTHEABYSS_API AKnightCharacter : public ACharacter
{
    GENERATED_BODY()

public:
    AKnightCharacter();

    virtual void BeginPlay() override;
    virtual void Tick(float DeltaSeconds) override;
    virtual void SetupPlayerInputComponent(UInputComponent* PlayerInputComponent) override;

    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Components")
    TObjectPtr<UStaticMeshComponent> BodyMesh;

    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Components")
    TObjectPtr<UKnightHandComponent> LeftHand;

    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Components")
    TObjectPtr<UKnightHandComponent> RightHand;

    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category="Input")
    TObjectPtr<UInputMappingContext> InputMapping;

    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category="Input")
    TObjectPtr<UInputAction> MoveAction;

    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category="Input")
    TObjectPtr<UInputAction> LeftHandAction;

    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category="Input")
    TObjectPtr<UInputAction> RightHandAction;

    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category="Input")
    TObjectPtr<UInputAction> AttackUpAction;

    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category="Input")
    TObjectPtr<UInputAction> AttackDownAction;

    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category="Input")
    TObjectPtr<UInputAction> RestartAction;

    UFUNCTION(BlueprintCallable, Category="Knight")
    void InitHands(ACompanion* Hornet, ACompanion* Lace);

    UFUNCTION(BlueprintCallable, Category="Knight")
    bool BothHandsEmpty() const;

    UFUNCTION(BlueprintCallable, Category="Knight")
    void ShriekUp();

    UFUNCTION(BlueprintCallable, Category="Knight")
    void ShriekDown();

protected:
    bool IsPlaying() const;

    void Move(const FInputActionValue& Value);
    void LeftPressed();
    void LeftReleased();
    void RightPressed();
    void RightReleased();

    // FIX: was named Restart(), which overrides APawn::Restart() (called by the engine on possession).
    void RestartPressed();
};

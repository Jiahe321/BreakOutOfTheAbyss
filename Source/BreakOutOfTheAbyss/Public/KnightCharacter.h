#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Character.h"
#include "KnightCharacter.generated.h"

class UStaticMeshComponent;
class UKnightHandComponent;
class UInputMappingContext;
class UInputAction;
class UAnimMontage;
class USoundBase;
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

    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components")
    TObjectPtr<UStaticMeshComponent> BodyMesh;

    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components")
    TObjectPtr<UKnightHandComponent> LeftHand;

    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components")
    TObjectPtr<UKnightHandComponent> RightHand;

    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Input")
    TObjectPtr<UInputMappingContext> InputMapping;

    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Input")
    TObjectPtr<UInputAction> MoveAction;

    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Input")
    TObjectPtr<UInputAction> LeftHandAction;

    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Input")
    TObjectPtr<UInputAction> RightHandAction;

    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Input")
    TObjectPtr<UInputAction> AttackUpAction;

    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Input")
    TObjectPtr<UInputAction> AttackDownAction;

    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Input")
    TObjectPtr<UInputAction> RestartAction;

    // Shriek animations
    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Animation")
    TObjectPtr<UAnimMontage> ShriekUpMontage;

    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Animation")
    TObjectPtr<UAnimMontage> ShriekDownMontage;

    // ---- Attack sounds (configure in BP_Knight > Class Defaults > "Knight|Audio"). One sound per attack, no randomising. ----

    // Played when the Knight shrieks upward.
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Knight|Audio")
    TObjectPtr<USoundBase> ShriekUpSound;

    // Played when the Knight shrieks downward.
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Knight|Audio")
    TObjectPtr<USoundBase> ShriekDownSound;

    // Played for the left hand's AND the right hand's side attack (shared).
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Knight|Audio")
    TObjectPtr<USoundBase> SideAttackSound;

    // Called by the hand components when a side attack really happens (not while on cooldown).
    UFUNCTION(BlueprintCallable, Category = "Knight|Audio")
    void PlaySideAttackSound(const FVector& Location);

    UFUNCTION(BlueprintCallable, Category = "Knight")
    void InitHands(ACompanion* Hornet, ACompanion* Lace);

    UFUNCTION(BlueprintCallable, Category = "Knight")
    bool BothHandsEmpty() const;

    UFUNCTION(BlueprintCallable, Category = "Knight")
    void ShriekUp();

    UFUNCTION(BlueprintCallable, Category = "Knight")
    void ShriekDown();

    UFUNCTION(BlueprintCallable, Category = "Knight")
    bool IsShrieking() const;

    UFUNCTION(BlueprintCallable, Category = "Knight")
    void StartShriek(UAnimMontage* Montage);

protected:
    bool IsPlaying() const;

    // Keeps the Knight AND the companions he holds inside the arena box from the config.
    void ClampToArena();

    void Move(const FInputActionValue& Value);
    void LeftPressed();
    void LeftReleased();
    void RightPressed();
    void RightReleased();

    // Named RestartPressed (not Restart) so it does not override APawn::Restart().
    void RestartPressed();

    // Shriek timing
    double ShriekEndTime = -1.0;
};

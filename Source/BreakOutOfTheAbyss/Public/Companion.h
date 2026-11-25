#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "AbyssTypes.h"
#include "Companion.generated.h"

class USphereComponent;
class UStaticMeshComponent;
class UKnightHandComponent;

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

    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Components")
    TObjectPtr<USphereComponent> Collision;

    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Components")
    TObjectPtr<UStaticMeshComponent> Mesh;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Companion")
    int32 Health = 5;

    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Companion")
    ECompanionState State = ECompanionState::Held;

    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Companion")
    FVector Velocity = FVector::ZeroVector;

    UPROPERTY(BlueprintAssignable, Category="Companion")
    FCompanionHealthChanged OnHealthChanged;

    UPROPERTY(BlueprintAssignable, Category="Companion")
    FCompanionDied OnDied;

    UFUNCTION(BlueprintCallable, Category="Companion")
    void AttachToHand(UKnightHandComponent* Hand);

    UFUNCTION(BlueprintCallable, Category="Companion")
    void Throw(float Speed);

    UFUNCTION(BlueprintCallable, Category="Companion")
    void Catch(UKnightHandComponent* Hand);

    UFUNCTION(BlueprintCallable, Category="Companion")
    void TakeVoidDamage(int32 Amount);

protected:
    float InvulnTimeLeft = 0.f;
};

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/GameStateBase.h"
#include "AbyssTypes.h"
#include "AbyssGameState.generated.h"

class UAbyssConfig;
class ACompanion;

UCLASS()
class BREAKOUTOFTHEABYSS_API AAbyssGameState : public AGameStateBase
{
    GENERATED_BODY()

public:
    AAbyssGameState();

    virtual void Tick(float DeltaSeconds) override;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Abyss")
    TObjectPtr<UAbyssConfig> Config;

    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Abyss")
    float SurvivalTime = 0.f;

    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Abyss")
    EAbyssGamePhase Phase = EAbyssGamePhase::Playing;

    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Abyss")
    TObjectPtr<ACompanion> Hornet;

    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Abyss")
    TObjectPtr<ACompanion> Lace;

    UFUNCTION(BlueprintPure, Category="Abyss")
    float GetDifficulty() const;

    UFUNCTION(BlueprintPure, Category="Abyss")
    float GetScrollSpeed() const;

    UFUNCTION(BlueprintPure, Category="Abyss")
    float GetScore() const;
};

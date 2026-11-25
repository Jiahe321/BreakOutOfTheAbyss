#pragma once

#include "CoreMinimal.h"
#include "GameFramework/GameModeBase.h"
#include "AbyssGameMode.generated.h"

class UAbyssConfig;
class ACompanion;
class AKnightCharacter;
class UAbyssHUDWidget;

UCLASS()
class BREAKOUTOFTHEABYSS_API AAbyssGameMode : public AGameModeBase
{
    GENERATED_BODY()

public:
    AAbyssGameMode();

    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category="Abyss")
    TObjectPtr<UAbyssConfig> Config;

    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category="Abyss")
    TSubclassOf<ACompanion> HornetClass;

    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category="Abyss")
    TSubclassOf<ACompanion> LaceClass;

    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category="Abyss")
    TSubclassOf<UAbyssHUDWidget> HUDWidgetClass;

    // FIX: give the GameState its Config as early as possible.
    virtual void InitGameState() override;

    virtual void HandleStartingNewPlayer_Implementation(APlayerController* NewPlayer) override;

    UFUNCTION(BlueprintCallable, Category="Abyss")
    void OnCompanionDied(ACompanion* Companion);

    UFUNCTION(BlueprintCallable, Category="Abyss")
    void EndGame();

    UFUNCTION(BlueprintCallable, Category="Abyss")
    void RestartRun();

protected:
    void SpawnCompanionsAndHUD(AKnightCharacter* Knight, APlayerController* PC);
};

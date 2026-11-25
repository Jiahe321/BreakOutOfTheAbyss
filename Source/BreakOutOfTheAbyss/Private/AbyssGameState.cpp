#include "AbyssGameState.h"
#include "AbyssConfig.h"

AAbyssGameState::AAbyssGameState()
{
    PrimaryActorTick.bCanEverTick = true;
}

void AAbyssGameState::Tick(float DeltaSeconds)
{
    Super::Tick(DeltaSeconds);
    if (Phase == EAbyssGamePhase::Playing)
    {
        SurvivalTime += DeltaSeconds;
    }
}

float AAbyssGameState::GetDifficulty() const
{
    return Config ? FMath::Min(1.f + SurvivalTime * Config->DifficultyPerSecond, Config->MaxDifficulty) : 1.f;
}

float AAbyssGameState::GetScrollSpeed() const
{
    return Config ? Config->BaseScrollSpeed * GetDifficulty() : 250.f;
}

float AAbyssGameState::GetScore() const
{
    return SurvivalTime;
}

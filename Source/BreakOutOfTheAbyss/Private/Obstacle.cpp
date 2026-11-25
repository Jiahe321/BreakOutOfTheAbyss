#include "Obstacle.h"
#include "AbyssGameState.h"
#include "AbyssConfig.h"
#include "Engine/World.h"

AObstacle::AObstacle()
{
    PrimaryActorTick.bCanEverTick = true;
}

void AObstacle::BeginPlay()
{
    Super::BeginPlay();
    SetActorScale3D(FVector(1.f, FMath::FRandRange(0.6f, 1.5f), FMath::FRandRange(0.6f, 1.5f)));
}

void AObstacle::Tick(float DeltaSeconds)
{
    Super::Tick(DeltaSeconds);

    const AAbyssGameState* GS = GetWorld()->GetGameState<AAbyssGameState>();
    if (GS && GS->Phase == EAbyssGamePhase::GameOver) return;   // FIX: freeze on game over

    const float Speed = GS ? GS->GetScrollSpeed() : 250.f;
    AddActorWorldOffset(FVector(0.f, 0.f, -Speed * DeltaSeconds));

    const float KillZ = (GS && GS->Config) ? GS->Config->KillZ : -700.f;
    if (GetActorLocation().Z < KillZ) Destroy();
}

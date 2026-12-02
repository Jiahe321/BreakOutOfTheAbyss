#include "Obstacle.h"
#include "AbyssGameState.h"
#include "AbyssConfig.h"
#include "Components/BoxComponent.h"
#include "Engine/World.h"

AObstacle::AObstacle()
{
    PrimaryActorTick.bCanEverTick = true;

    bDestroyOnHit = true;   // obstacles shatter after hurting a companion
}

void AObstacle::BeginPlay()
{
    Super::BeginPlay();

    if (bRandomizeScale)
    {
        SetActorScale3D(FVector(1.f, FMath::FRandRange(0.6f, 1.5f), FMath::FRandRange(0.6f, 1.5f)));
    }
}

void AObstacle::Tick(float DeltaSeconds)
{
    Super::Tick(DeltaSeconds);

    const AAbyssGameState* GS = GetWorld()->GetGameState<AAbyssGameState>();
    if (GS && GS->Phase == EAbyssGamePhase::GameOver) return;   // freeze on game over

    const float Difficulty = GS ? FMath::Max(GS->GetDifficulty(), 1.f) : 1.f;
    const float Speed = FallSpeed * (1.f + (Difficulty - 1.f) * SpeedPerDifficulty);
    AddActorWorldOffset(FVector(0.f, 0.f, -Speed * DeltaSeconds));

    // Gone when the whole block has sunk into the tentacle layer (top edge below the arena floor).
    const float KillZ = (GS && GS->Config) ? GS->Config->ArenaMinZ - 60.f : -520.f;
    const float TopEdge = static_cast<float>(GetActorLocation().Z + Collision->GetScaledBoxExtent().Z);
    if (TopEdge < KillZ)
    {
        Destroy();
    }
}

void AObstacle::Shatter()
{
    Destroy();
}

FBox AObstacle::GetWorldBox() const
{
    return Collision->Bounds.GetBox();
}

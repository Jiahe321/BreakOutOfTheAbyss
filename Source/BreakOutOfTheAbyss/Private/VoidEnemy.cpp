#include "VoidEnemy.h"
#include "AbyssGameState.h"
#include "AbyssConfig.h"
#include "Companion.h"
#include "Engine/World.h"

AVoidEnemy::AVoidEnemy()
{
    PrimaryActorTick.bCanEverTick = true;
}

void AVoidEnemy::Tick(float DeltaSeconds)
{
    Super::Tick(DeltaSeconds);

    const AAbyssGameState* GS = GetWorld()->GetGameState<AAbyssGameState>();
    if (!GS || GS->Phase == EAbyssGamePhase::GameOver) return;   // freeze on game over

    ACompanion* Target = nullptr;
    float BestDistSq = TNumericLimits<float>::Max();

    for (ACompanion* Candidate : { GS->Hornet.Get(), GS->Lace.Get() })
    {
        if (!IsValid(Candidate) || Candidate->Health <= 0) continue;
        const float DistSq = static_cast<float>(FVector::DistSquared(GetActorLocation(), Candidate->GetActorLocation()));
        if (DistSq < BestDistSq)
        {
            BestDistSq = DistSq;
            Target = Candidate;
        }
    }

    if (Target)
    {
        FVector Direction = Target->GetActorLocation() - GetActorLocation();
        Direction.X = 0.f;
        Direction = Direction.GetSafeNormal();
        const float Speed = GS->Config ? GS->Config->EnemyBaseSpeed * GS->GetDifficulty() : 220.f;
        AddActorWorldOffset(Direction * Speed * DeltaSeconds);
    }
}

void AVoidEnemy::TakeHit()
{
    Destroy();
}

bool AVoidEnemy::IsHitBySphere(const FVector& Center, float Radius) const
{
    const float R = Radius + 50.f;   // 50 = rough size of the placeholder enemy
    return FVector::DistSquared(GetActorLocation(), Center) <= static_cast<double>(R) * R;
}

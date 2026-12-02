#include "VoidEnemy.h"
#include "AbyssGameState.h"
#include "Companion.h"
#include "Components/BoxComponent.h"
#include "Engine/World.h"

AVoidEnemy::AVoidEnemy()
{
    PrimaryActorTick.bCanEverTick = true;

    // Matches a Sphere mesh at scale 0.8 (radius 40). Child classes may change it.
    Collision->InitBoxExtent(FVector(40.f, 40.f, 40.f));

    bDestroyOnHit = true;   // chasers (and tentacles, which derive from this) vanish after hurting a companion
}

void AVoidEnemy::BeginPlay()
{
    Super::BeginPlay();

    // Spawned on the left half of the screen (Y < 0) -> "from the left".
    bFromLeft = GetActorLocation().Y < 0.0;
}

ACompanion* AVoidEnemy::FindChaseTarget(const AAbyssGameState& GS) const
{
    // Left spawn -> Hornet, right spawn -> Lace (swap with bLeftTargetsHornet).
    const bool bWantsHornet = (bFromLeft == bLeftTargetsHornet);
    ACompanion* Primary = bWantsHornet ? GS.Hornet.Get() : GS.Lace.Get();
    ACompanion* Other = bWantsHornet ? GS.Lace.Get() : GS.Hornet.Get();

    if (IsValid(Primary) && Primary->Health > 0) return Primary;
    if (IsValid(Other) && Other->Health > 0) return Other;   // the chosen one is gone: go for the other
    return nullptr;
}

void AVoidEnemy::Tick(float DeltaSeconds)
{
    Super::Tick(DeltaSeconds);

    const AAbyssGameState* GS = GetWorld()->GetGameState<AAbyssGameState>();
    if (!GS || GS->Phase == EAbyssGamePhase::GameOver) return;   // freeze on game over

    ACompanion* Target = FindChaseTarget(*GS);
    if (!Target) return;

    FVector ToTarget = Target->GetActorLocation() - GetActorLocation();
    ToTarget.X = 0.0;   // stay in the game plane
    const double Dist = ToTarget.Size();

    if (bDieOnContact && Dist <= ContactDistance)
    {
        Target->TakeVoidDamage(Damage);   // ignored by the companion while she is invulnerable
        Destroy();
        return;
    }

    const float Difficulty = FMath::Max(GS->GetDifficulty(), 1.f);
    const double Speed = ChaseSpeed * (1.f + (Difficulty - 1.f) * SpeedPerDifficulty);
    if (Dist > 1.0)
    {
        const double Step = FMath::Min(Speed * DeltaSeconds, Dist);   // never overshoot
        AddActorWorldOffset(ToTarget / Dist * Step);
    }
}

void AVoidEnemy::TakeHit()
{
    Destroy();
}

bool AVoidEnemy::IsHitBySphere(const FVector& Center, float Radius) const
{
    const double R = static_cast<double>(Radius) + KnightHitRadius;
    return FVector::DistSquared(GetActorLocation(), Center) <= R * R;
}

bool AVoidEnemy::IsHitByBox(const FBox& Box) const
{
    return Box.ExpandBy(KnightHitRadius).IsInside(GetActorLocation());
}

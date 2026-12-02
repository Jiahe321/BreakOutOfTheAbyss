#include "Companion.h"
#include "AbyssConfig.h"
#include "AbyssGameState.h"
#include "VoidHazard.h"
#include "KnightHandComponent.h"
#include "Components/SphereComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/World.h"
#include "Kismet/GameplayStatics.h"
#include "Sound/SoundBase.h"

ACompanion::ACompanion()
{
    PrimaryActorTick.bCanEverTick = true;
    Collision = CreateDefaultSubobject<USphereComponent>(TEXT("Collision"));
    SetRootComponent(Collision);
    Collision->SetSphereRadius(30.f);   // smaller than before (was 40). Mesh: Sphere at scale 0.6.
    Collision->SetCollisionProfileName(TEXT("OverlapAllDynamic"));
    Collision->SetGenerateOverlapEvents(true);

    Mesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("Mesh"));
    Mesh->SetupAttachment(Collision);
    Mesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);
}

void ACompanion::BeginPlay()
{
    Super::BeginPlay();
    int32 MaxHealth = Health;
    if (const AAbyssGameState* GS = GetWorld()->GetGameState<AAbyssGameState>())
    {
        if (GS->Config)
        {
            MaxHealth = GS->Config->MaxHealth;
            Health = MaxHealth;
        }
    }
    OnHealthChanged.Broadcast(Health, MaxHealth);
}

void ACompanion::Tick(float DeltaSeconds)
{
    Super::Tick(DeltaSeconds);

    const AAbyssGameState* GS = GetWorld()->GetGameState<AAbyssGameState>();
    if (GS && GS->Phase == EAbyssGamePhase::GameOver) return;

    InvulnTimeLeft = FMath::Max(0.f, InvulnTimeLeft - DeltaSeconds);

    // Flight only happens while thrown.
    if (State == ECompanionState::Thrown)
    {
        const float Gravity = (GS && GS->Config) ? GS->Config->Gravity : 900.f;
        Velocity.Z -= Gravity * DeltaSeconds;
        FVector Next = GetActorLocation() + Velocity * DeltaSeconds;

        const float FloorZ = (GS && GS->Config) ? GS->Config->CompanionFloorZ : -450.f;
        if (Next.Z <= FloorZ)
        {
            Next.Z = FloorZ;
            Velocity.Z = 0.f;
        }

        // The top of the arena is a ceiling: a strong throw bounces off it instead of leaving the screen.
        const float Ceiling = ((GS && GS->Config) ? GS->Config->ArenaMaxZ : 560.f) - Collision->GetScaledSphereRadius();
        if (Next.Z >= Ceiling)
        {
            Next.Z = Ceiling;
            Velocity.Z = FMath::Min(Velocity.Z, 0.f);
        }
        SetActorLocation(Next);
    }

    // Void damage is checked in every state (held AND thrown).
    if (InvulnTimeLeft <= 0.f && Health > 0)
    {
        TArray<AActor*> Overlaps;
        Collision->GetOverlappingActors(Overlaps, AVoidHazard::StaticClass());
        for (AActor* Actor : Overlaps)
        {
            if (AVoidHazard* Hazard = Cast<AVoidHazard>(Actor))
            {
                const int32 HealthBefore = Health;
                TakeVoidDamage(Hazard->Damage);

                // Only a hazard that really hurt us is removed (walls and the base opt out via bDestroyOnHit).
                if (Health < HealthBefore)
                {
                    Hazard->OnDealtDamage();
                }
                break;
            }
        }
    }
}

void ACompanion::AttachToHand(UKnightHandComponent* Hand)
{
    if (!Hand) return;
    State = ECompanionState::Held;
    Velocity = FVector::ZeroVector;
    AttachToComponent(Hand, FAttachmentTransformRules::SnapToTargetNotIncludingScale);
    // Collision stays ON while held, so hazards can still hurt a held companion.
}

void ACompanion::Throw(float Speed)
{
    DetachFromActor(FDetachmentTransformRules::KeepWorldTransform);
    State = ECompanionState::Thrown;
    Velocity = FVector(0.f, 0.f, Speed);
}

void ACompanion::Catch(UKnightHandComponent* Hand)
{
    AttachToHand(Hand);
}

void ACompanion::TakeVoidDamage(int32 Amount)
{
    if (Amount <= 0 || InvulnTimeLeft > 0.f || Health <= 0) return;

    Health = FMath::Max(0, Health - Amount);
    const AAbyssGameState* GS = GetWorld()->GetGameState<AAbyssGameState>();
    InvulnTimeLeft = (GS && GS->Config) ? GS->Config->InvulnSeconds : 1.f;
    OnHealthChanged.Broadcast(Health, (GS && GS->Config) ? GS->Config->MaxHealth : 5);

    // Every real hit ends up here (the early return above filters out invulnerable / zero-damage calls).
    PlayHitSound();

    if (Health == 0)
    {
        OnDied.Broadcast(this);
    }
}

void ACompanion::PlayHitSound()
{
    // Collect the slots that actually hold a sound (a slot left empty in the Blueprint is skipped).
    TArray<int32, TInlineAllocator<8>> Candidates;
    for (int32 i = 0; i < HitSounds.Num(); ++i)
    {
        if (HitSounds[i]) Candidates.Add(i);
    }
    if (Candidates.IsEmpty()) return;

    // With 2+ sounds, drop the one we played last time so it never repeats back to back.
    if (bAvoidRepeatHitSound && Candidates.Num() > 1)
    {
        Candidates.Remove(LastHitSoundIndex);
    }

    const int32 Pick = Candidates[FMath::RandRange(0, Candidates.Num() - 1)];
    LastHitSoundIndex = Pick;

    const float PitchLo = FMath::Min(HitSoundPitchMin, HitSoundPitchMax);
    const float PitchHi = FMath::Max(HitSoundPitchMin, HitSoundPitchMax);
    UGameplayStatics::PlaySoundAtLocation(this, HitSounds[Pick], GetActorLocation(),
        HitSoundVolume, FMath::FRandRange(PitchLo, PitchHi));
}

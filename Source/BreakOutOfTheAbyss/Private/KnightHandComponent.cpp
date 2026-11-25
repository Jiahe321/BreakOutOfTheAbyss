#include "KnightHandComponent.h"
#include "Companion.h"
#include "AbyssGameState.h"
#include "AbyssConfig.h"
#include "Engine/World.h"

UKnightHandComponent::UKnightHandComponent()
{
    PrimaryComponentTick.bCanEverTick = false;
}

void UKnightHandComponent::SetCompanion(ACompanion* Companion)
{
    HeldCompanion = Companion;
    if (Companion) OwnedCompanion = Companion;   // FIX: remember who belongs to this hand
    State = Companion ? EKnightHandState::Holding : EKnightHandState::Empty;
    if (Companion) Companion->AttachToHand(this);
}

void UKnightHandComponent::OnKeyPressed()
{
    if (State == EKnightHandState::Holding)
    {
        State = EKnightHandState::Charging;
        ChargeTime = 0.f;
        ChargeStartTime = GetWorld()->GetTimeSeconds();   // FIX: charge is measured from this
    }
    else if (State == EKnightHandState::Empty)
    {
        // FIX: try to catch first; if nothing to catch, do a side attack.
        if (!TryCatch())
        {
            TrySideAttack(GetWorld()->GetTimeSeconds());
        }
    }
}

void UKnightHandComponent::OnKeyReleased()
{
    if (State != EKnightHandState::Charging || !HeldCompanion) return;

    // FIX: read all numbers from the config instead of hard-coding them.
    const AAbyssGameState* GS = GetWorld()->GetGameState<AAbyssGameState>();
    const UAbyssConfig* C = GS ? GS->Config.Get() : nullptr;
    const float MaxSeconds = (C && C->ChargeMaxSeconds > KINDA_SMALL_NUMBER) ? C->ChargeMaxSeconds : 1.f;
    const float SpeedMin = C ? C->ThrowSpeedMin : 500.f;
    const float SpeedMax = C ? C->ThrowSpeedMax : 1000.f;

    ChargeTime = GetWorld()->GetTimeSeconds() - ChargeStartTime;
    const float Alpha = FMath::Clamp(ChargeTime / MaxSeconds, 0.f, 1.f);

    HeldCompanion->Throw(FMath::Lerp(SpeedMin, SpeedMax, Alpha));
    HeldCompanion = nullptr;
    State = EKnightHandState::Empty;
}

bool UKnightHandComponent::TryCatch()
{
    // Can only catch our own companion, and only while she is in the air.
    if (!OwnedCompanion || OwnedCompanion->State != ECompanionState::Thrown || OwnedCompanion->Health <= 0)
    {
        return false;
    }

    const AAbyssGameState* GS = GetWorld()->GetGameState<AAbyssGameState>();
    const float Range = (GS && GS->Config) ? GS->Config->CatchRange : 150.f;

    // Gameplay is in the Y/Z plane, so ignore X.
    FVector Delta = OwnedCompanion->GetActorLocation() - GetComponentLocation();
    Delta.X = 0.f;
    if (Delta.Size() > Range) return false;

    SetCompanion(OwnedCompanion);   // re-attach, State = Holding
    return true;
}

void UKnightHandComponent::TrySideAttack(float CurrentTime)
{
    // TODO (combat pass): overlap test at the hand for AVoidEnemy (call TakeHit),
    // using SideAttackRadius and SideAttackCooldown from the config.
}

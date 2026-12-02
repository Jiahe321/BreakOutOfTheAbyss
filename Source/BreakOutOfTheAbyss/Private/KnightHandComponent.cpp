#include "KnightHandComponent.h"
#include "Companion.h"
#include "VoidEnemy.h"
#include "AbyssGameState.h"
#include "AbyssConfig.h"
#include "DrawDebugHelpers.h"
#include "EngineUtils.h"
#include "Engine/World.h"
#include "GameFramework/Character.h"
#include "Animation/AnimMontage.h"
#include "KnightCharacter.h"

UKnightHandComponent::UKnightHandComponent()
{
    PrimaryComponentTick.bCanEverTick = false;
}

void UKnightHandComponent::SetCompanion(ACompanion* Companion)
{
    HeldCompanion = Companion;
    if (Companion) OwnedCompanion = Companion;   // remember who belongs to this hand
    State = Companion ? EKnightHandState::Holding : EKnightHandState::Empty;
    if (Companion) Companion->AttachToHand(this);
}

void UKnightHandComponent::PlayHandMontage(UAnimMontage* Montage)
{
    // Left and right montages use different slot GROUPS, so one side never interrupts the other.
    ACharacter* Character = Cast<ACharacter>(GetOwner());
    if (Character && Montage) Character->PlayAnimMontage(Montage);
}

void UKnightHandComponent::OnKeyPressed()
{
    if (State == EKnightHandState::Holding)
    {
        State = EKnightHandState::Charging;
        ChargeTime = 0.f;
        ChargeStartTime = GetWorld()->GetTimeSeconds();
    }
    else if (State == EKnightHandState::Empty)
    {
        // Try to catch first; if there is nothing to catch, do a side attack.
        if (!TryCatch())
        {
            TrySideAttack(GetWorld()->GetTimeSeconds());
        }
    }
}

void UKnightHandComponent::OnKeyReleased()
{
    if (State != EKnightHandState::Charging || !HeldCompanion) return;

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
    PlayHandMontage(ThrowMontage);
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
    PlayHandMontage(CatchMontage);
    return true;
}

void UKnightHandComponent::TrySideAttack(float CurrentTime)
{
    const AAbyssGameState* GS = GetWorld()->GetGameState<AAbyssGameState>();
    const float Radius = (GS && GS->Config) ? GS->Config->SideAttackRadius : 130.f;
    const float Cooldown = (GS && GS->Config) ? GS->Config->SideAttackCooldown : 0.4f;

    if (CurrentTime - LastAttackTime < Cooldown) return;
    LastAttackTime = CurrentTime;
    PlayHandMontage(SlashMontage);

    // One sound shared by both hands, configured on BP_Knight.
    if (AKnightCharacter* Knight = Cast<AKnightCharacter>(GetOwner()))
    {
        Knight->PlaySideAttackSound(GetComponentLocation());
    }

    // The attack sphere sits just outside the hand (left hand -> left, right hand -> right).
    const float Dir = (Side == EKnightHandSide::Left) ? -1.f : 1.f;
    FVector Center = GetComponentLocation() + FVector(0.f, Dir * Radius * 0.5f, 0.f);
    Center.X = 0.f;

    //#if ENABLE_DRAW_DEBUG
    //    if (bShowAttackDebug)
    //    {
    //        DrawDebugSphere(GetWorld(), Center, Radius, 16, FColor::Red, false, 0.15f);
    //    }
    //#endif

        // Collect first, then hit: hitting may destroy actors.
    TArray<AVoidEnemy*> Hits;
    for (TActorIterator<AVoidEnemy> It(GetWorld()); It; ++It)
    {
        AVoidEnemy* Enemy = *It;
        if (IsValid(Enemy) && Enemy->IsHitBySphere(Center, Radius))
        {
            Hits.Add(Enemy);
        }
    }
    for (AVoidEnemy* Enemy : Hits)
    {
        if (IsValid(Enemy)) Enemy->TakeHit();
    }
}

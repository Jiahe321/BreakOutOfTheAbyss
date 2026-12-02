#include "KnightCharacter.h"
#include "KnightHandComponent.h"
#include "Companion.h"
#include "AbyssGameMode.h"
#include "AbyssGameState.h"
#include "AbyssConfig.h"
#include "EnhancedInputComponent.h"
#include "EnhancedInputSubsystems.h"
#include "InputAction.h"
#include "InputMappingContext.h"
#include "GameFramework/PlayerController.h"
#include "Components/CapsuleComponent.h"
#include "Components/SphereComponent.h"
#include "Components/StaticMeshComponent.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "Engine/World.h"
#include "Engine/LocalPlayer.h"
#include "Components/SkeletalMeshComponent.h"
#include "Animation/AnimMontage.h"
#include "Kismet/GameplayStatics.h"
#include "Sound/SoundBase.h"
#include "AbyssCombatLibrary.h"

AKnightCharacter::AKnightCharacter()
{
    PrimaryActorTick.bCanEverTick = true;
    // Run AFTER the movement component, so the arena clamp corrects the Knight in the same frame
    // (no visible overshoot at the walls).
    PrimaryActorTick.TickGroup = TG_PostPhysics;

    // Smaller Knight (was 34 x 88 capsule). Use a Cube at scale (0.6, 0.6, 0.8) for BodyMesh in BP_Knight.
    GetCapsuleComponent()->InitCapsuleSize(30.f, 40.f);

    BodyMesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("BodyMesh"));
    BodyMesh->SetupAttachment(GetRootComponent());
    BodyMesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);

    // The skinned tentacle model goes on the inherited Mesh component (visual only).
    GetMesh()->SetCollisionEnabled(ECollisionEnabled::NoCollision);

    // Hands are closer to the body now (was +-120, 40).
    LeftHand = CreateDefaultSubobject<UKnightHandComponent>(TEXT("LeftHand"));
    LeftHand->SetupAttachment(GetRootComponent());
    LeftHand->SetRelativeLocation(FVector(0.f, -85.f, 10.f));
    LeftHand->Side = EKnightHandSide::Left;

    RightHand = CreateDefaultSubobject<UKnightHandComponent>(TEXT("RightHand"));
    RightHand->SetupAttachment(GetRootComponent());
    RightHand->SetRelativeLocation(FVector(0.f, 85.f, 10.f));
    RightHand->Side = EKnightHandSide::Right;

    // The engine resets the movement mode to DefaultLandMovementMode when the pawn is restarted
    // after possession, so set the default (not only the current mode).
    UCharacterMovementComponent* MoveComp = GetCharacterMovement();
    MoveComp->DefaultLandMovementMode = MOVE_Flying;
    MoveComp->SetMovementMode(MOVE_Flying);
    MoveComp->GravityScale = 0.f;
    MoveComp->MaxFlySpeed = 1000.f;
    MoveComp->BrakingDecelerationFlying = 3500.f;
    MoveComp->SetPlaneConstraintEnabled(true);
    MoveComp->SetPlaneConstraintNormal(FVector(1.f, 0.f, 0.f));
    MoveComp->SetPlaneConstraintOrigin(FVector::ZeroVector);
}

void AKnightCharacter::BeginPlay()
{
    Super::BeginPlay();

    // Belt and braces: make sure we are in flying mode once play has started.
    GetCharacterMovement()->SetMovementMode(MOVE_Flying);

    if (APlayerController* PC = Cast<APlayerController>(GetController()))
    {
        if (ULocalPlayer* LP = PC->GetLocalPlayer())
        {
            if (UEnhancedInputLocalPlayerSubsystem* Subsystem = LP->GetSubsystem<UEnhancedInputLocalPlayerSubsystem>())
            {
                if (InputMapping) Subsystem->AddMappingContext(InputMapping, 0);
            }
        }
    }
}

void AKnightCharacter::Tick(float DeltaSeconds)
{
    Super::Tick(DeltaSeconds);
    ClampToArena();
}

void AKnightCharacter::ClampToArena()
{
    const AAbyssGameState* GS = GetWorld()->GetGameState<AAbyssGameState>();
    if (!GS || !GS->Config) return;
    const UAbyssConfig* C = GS->Config;

    // One box around everything that must stay inside: the Knight's body and every companion he holds.
    // (A thrown companion is on her own, so she is not included.)
    FBox Box(ForceInit);
    if (const UCapsuleComponent* Capsule = GetCapsuleComponent())
    {
        Box += Capsule->Bounds.GetBox();
    }
    if (BodyMesh)
    {
        Box += BodyMesh->Bounds.GetBox();
    }
    for (const UKnightHandComponent* Hand : { LeftHand.Get(), RightHand.Get() })
    {
        if (!Hand || !IsValid(Hand->HeldCompanion)) continue;
        const ACompanion* Companion = Hand->HeldCompanion;
        if (Companion->Collision) Box += Companion->Collision->Bounds.GetBox();
        if (Companion->Mesh) Box += Companion->Mesh->Bounds.GetBox();
    }
    if (!Box.IsValid) return;

    // How far the box reaches from the actor origin on each side.
    const FVector Old = GetActorLocation();
    const FVector MinOffset = Box.Min - Old;
    const FVector MaxOffset = Box.Max - Old;

    // The actor may move until the box touches an arena line.
    const double LoY = C->ArenaMinY - MinOffset.Y;
    const double HiY = C->ArenaMaxY - MaxOffset.Y;
    const double LoZ = C->ArenaMinZ - MinOffset.Z;
    const double HiZ = C->ArenaMaxZ - MaxOffset.Z;

    FVector New = Old;
    New.X = 0.0;
    if (LoY <= HiY) New.Y = FMath::Clamp(Old.Y, LoY, HiY);
    if (LoZ <= HiZ) New.Z = FMath::Clamp(Old.Z, LoZ, HiZ);

    if (!New.Equals(Old, 0.01))
    {
        SetActorLocation(New);

        // Stop pushing into the wall (no sticking or jitter).
        UCharacterMovementComponent* MoveComp = GetCharacterMovement();
        if (FMath::Abs(New.Y - Old.Y) > 0.01) MoveComp->Velocity.Y = 0.0;
        if (FMath::Abs(New.Z - Old.Z) > 0.01) MoveComp->Velocity.Z = 0.0;
    }
}

void AKnightCharacter::SetupPlayerInputComponent(UInputComponent* PlayerInputComponent)
{
    Super::SetupPlayerInputComponent(PlayerInputComponent);

    if (UEnhancedInputComponent* EIC = Cast<UEnhancedInputComponent>(PlayerInputComponent))
    {
        if (MoveAction) EIC->BindAction(MoveAction, ETriggerEvent::Triggered, this, &AKnightCharacter::Move);
        if (LeftHandAction)
        {
            EIC->BindAction(LeftHandAction, ETriggerEvent::Started, this, &AKnightCharacter::LeftPressed);
            EIC->BindAction(LeftHandAction, ETriggerEvent::Completed, this, &AKnightCharacter::LeftReleased);
        }
        if (RightHandAction)
        {
            EIC->BindAction(RightHandAction, ETriggerEvent::Started, this, &AKnightCharacter::RightPressed);
            EIC->BindAction(RightHandAction, ETriggerEvent::Completed, this, &AKnightCharacter::RightReleased);
        }
        if (AttackUpAction) EIC->BindAction(AttackUpAction, ETriggerEvent::Started, this, &AKnightCharacter::ShriekUp);
        if (AttackDownAction) EIC->BindAction(AttackDownAction, ETriggerEvent::Started, this, &AKnightCharacter::ShriekDown);
        if (RestartAction) EIC->BindAction(RestartAction, ETriggerEvent::Started, this, &AKnightCharacter::RestartPressed);
    }
}

bool AKnightCharacter::IsPlaying() const
{
    const AAbyssGameState* GS = GetWorld()->GetGameState<AAbyssGameState>();
    return !GS || GS->Phase == EAbyssGamePhase::Playing;
}

void AKnightCharacter::Move(const FInputActionValue& Value)
{
    if (!IsPlaying()) return;   // no movement after game over

    const FVector2D Axis = Value.Get<FVector2D>();
    AddMovementInput(FVector(0.f, 1.f, 0.f), Axis.X);
    AddMovementInput(FVector(0.f, 0.f, 1.f), Axis.Y);
}

void AKnightCharacter::LeftPressed() { if (LeftHand && IsPlaying() && !IsShrieking()) LeftHand->OnKeyPressed(); }
void AKnightCharacter::LeftReleased() { if (LeftHand && IsPlaying()) LeftHand->OnKeyReleased(); }
void AKnightCharacter::RightPressed() { if (RightHand && IsPlaying() && !IsShrieking()) RightHand->OnKeyPressed(); }
void AKnightCharacter::RightReleased() { if (RightHand && IsPlaying()) RightHand->OnKeyReleased(); }

void AKnightCharacter::InitHands(ACompanion* Hornet, ACompanion* Lace)
{
    if (LeftHand) LeftHand->SetCompanion(Hornet);
    if (RightHand) RightHand->SetCompanion(Lace);
}

bool AKnightCharacter::BothHandsEmpty() const
{
    return (!LeftHand || LeftHand->State == EKnightHandState::Empty)
        && (!RightHand || RightHand->State == EKnightHandState::Empty);
}

bool AKnightCharacter::IsShrieking() const
{
    return GetWorld()->GetTimeSeconds() < ShriekEndTime;
}

void AKnightCharacter::StartShriek(UAnimMontage* Montage)
{
    // Both hands stay busy for as long as the animation lasts (0.6 s if no montage is set).
    const float Duration = Montage ? PlayAnimMontage(Montage) : 0.f;
    ShriekEndTime = GetWorld()->GetTimeSeconds() + (Duration > 0.f ? Duration : 0.6f);
}

void AKnightCharacter::ShriekUp()
{
    if (!IsPlaying() || IsShrieking() || !BothHandsEmpty()) return;
    StartShriek(ShriekUpMontage);
    if (ShriekUpSound) UGameplayStatics::PlaySoundAtLocation(this, ShriekUpSound, GetActorLocation());

    // Destroy every obstacle and enemy inside a box above the Knight (size from the config).
    const AAbyssGameState* GS = GetWorld()->GetGameState<AAbyssGameState>();
    const UAbyssConfig* C = GS ? GS->Config.Get() : nullptr;
    const float W = C ? C->ShriekWidth : 500.f;
    const float H = C ? C->ShriekHeight : 800.f;
    UAbyssCombatLibrary::DestroyHazardsInBox(this, GetActorLocation() + FVector(0.f, 0.f, H * 0.5f),
        FVector(500.f, W * 0.5f, H * 0.5f));
}

void AKnightCharacter::ShriekDown()
{
    if (!IsPlaying() || IsShrieking() || !BothHandsEmpty()) return;
    StartShriek(ShriekDownMontage);
    if (ShriekDownSound) UGameplayStatics::PlaySoundAtLocation(this, ShriekDownSound, GetActorLocation());

    // Destroy every obstacle and enemy inside a box below the Knight (size from the config).
    const AAbyssGameState* GS = GetWorld()->GetGameState<AAbyssGameState>();
    const UAbyssConfig* C = GS ? GS->Config.Get() : nullptr;
    const float W = C ? C->ShriekWidth : 500.f;
    const float H = C ? C->ShriekHeight : 800.f;
    UAbyssCombatLibrary::DestroyHazardsInBox(this, GetActorLocation() + FVector(0.f, 0.f, -H * 0.5f),
        FVector(500.f, W * 0.5f, H * 0.5f));
}

void AKnightCharacter::PlaySideAttackSound(const FVector& Location)
{
    if (SideAttackSound) UGameplayStatics::PlaySoundAtLocation(this, SideAttackSound, Location);
}

void AKnightCharacter::RestartPressed()
{
    if (AAbyssGameMode* GM = GetWorld()->GetAuthGameMode<AAbyssGameMode>())
    {
        GM->RestartRun();
    }
}

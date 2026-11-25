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
#include "Components/StaticMeshComponent.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "Engine/World.h"
#include "Engine/LocalPlayer.h"

AKnightCharacter::AKnightCharacter()
{
    PrimaryActorTick.bCanEverTick = true;   // FIX: needed for the play-area clamp in Tick

    BodyMesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("BodyMesh"));
    BodyMesh->SetupAttachment(GetRootComponent());
    BodyMesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);

    LeftHand = CreateDefaultSubobject<UKnightHandComponent>(TEXT("LeftHand"));
    LeftHand->SetupAttachment(GetRootComponent());
    LeftHand->SetRelativeLocation(FVector(0.f, -120.f, 40.f));
    LeftHand->Side = EKnightHandSide::Left;

    RightHand = CreateDefaultSubobject<UKnightHandComponent>(TEXT("RightHand"));
    RightHand->SetupAttachment(GetRootComponent());
    RightHand->SetRelativeLocation(FVector(0.f, 120.f, 40.f));
    RightHand->Side = EKnightHandSide::Right;

    // FIX: the engine resets the movement mode to DefaultLandMovementMode when the pawn is
    // restarted after possession, so set the default (not only the current mode).
    UCharacterMovementComponent* MoveComp = GetCharacterMovement();
    MoveComp->DefaultLandMovementMode = MOVE_Flying;
    MoveComp->SetMovementMode(MOVE_Flying);
    MoveComp->GravityScale = 0.f;
    MoveComp->MaxFlySpeed = 600.f;
    MoveComp->BrakingDecelerationFlying = 3000.f;   // FIX: default 0 made the Knight drift after releasing keys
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

    // FIX: clamp every frame (not only while a key is pressed), so the Knight can never leave the play area.
    const AAbyssGameState* GS = GetWorld()->GetGameState<AAbyssGameState>();
    if (GS && GS->Config)
    {
        const FVector Old = GetActorLocation();
        FVector P = Old;
        P.X = 0.f;
        P.Y = FMath::Clamp(P.Y, -GS->Config->KnightHalfWidth, GS->Config->KnightHalfWidth);
        P.Z = FMath::Clamp(P.Z, GS->Config->KnightMinZ, GS->Config->KnightMaxZ);
        if (!P.Equals(Old, 0.01f))
        {
            SetActorLocation(P);
        }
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
    if (!IsPlaying()) return;   // FIX: no movement after game over

    const FVector2D Axis = Value.Get<FVector2D>();
    AddMovementInput(FVector(0.f, 1.f, 0.f), Axis.X);
    AddMovementInput(FVector(0.f, 0.f, 1.f), Axis.Y);
}

void AKnightCharacter::LeftPressed()   { if (LeftHand && IsPlaying()) LeftHand->OnKeyPressed(); }
void AKnightCharacter::LeftReleased()  { if (LeftHand && IsPlaying()) LeftHand->OnKeyReleased(); }
void AKnightCharacter::RightPressed()  { if (RightHand && IsPlaying()) RightHand->OnKeyPressed(); }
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

void AKnightCharacter::ShriekUp()
{
    if (!IsPlaying() || !BothHandsEmpty()) return;
    // TODO (combat pass): box overlap above the Knight, destroy AObstacle / call AVoidEnemy::TakeHit.
}

void AKnightCharacter::ShriekDown()
{
    if (!IsPlaying() || !BothHandsEmpty()) return;
    // TODO (combat pass): same as ShriekUp, but below the Knight.
}

void AKnightCharacter::RestartPressed()
{
    if (AAbyssGameMode* GM = GetWorld()->GetAuthGameMode<AAbyssGameMode>())
    {
        GM->RestartRun();
    }
}

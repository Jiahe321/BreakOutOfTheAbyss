#include "VoidTentacleEnemy.h"
#include "AbyssGameState.h"
#include "Companion.h"
#include "Components/BoxComponent.h"
#include "Components/CapsuleComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/Engine.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"
#include "Materials/MaterialInterface.h"
#include "Math/RotationMatrix.h"
#include "UObject/ConstructorHelpers.h"

AVoidTentacleEnemy::AVoidTentacleEnemy()
{
    PrimaryActorTick.bCanEverTick = true;

    // The root box from AVoidHazard is only an anchor here. Damage comes from StrikeHitbox.
    Collision->SetCollisionEnabled(ECollisionEnabled::NoCollision);

    StrikeHitbox = CreateDefaultSubobject<UCapsuleComponent>(TEXT("StrikeHitbox"));
    StrikeHitbox->SetupAttachment(Collision);
    StrikeHitbox->InitCapsuleSize(HitRadius, HitRadius * 2.f);
    StrikeHitbox->SetCollisionProfileName(TEXT("OverlapAllDynamic"));
    StrikeHitbox->SetGenerateOverlapEvents(true);
    StrikeHitbox->SetCollisionEnabled(ECollisionEnabled::NoCollision);   // switched on only while striking

    static ConstructorHelpers::FObjectFinder<UStaticMesh> ConeFinder(TEXT("/Engine/BasicShapes/Cone.Cone"));
    if (ConeFinder.Succeeded())
    {
        SegmentMesh = ConeFinder.Object;
    }
}

// ------------------------------------------------------------------ interface

AVoidTentacleEnemy* AVoidTentacleEnemy::SpawnTentacle(UObject* WorldContextObject, TSubclassOf<AVoidTentacleEnemy> TentacleClass,
                                                      FVector SpawnLocation, EVoidTentacleSide InSide, float InSize)
{
    UWorld* World = GEngine ? GEngine->GetWorldFromContextObject(WorldContextObject, EGetWorldErrorMode::LogAndReturnNull) : nullptr;
    if (!World || !*TentacleClass) return nullptr;

    // Deferred spawn: side and size must be known before BeginPlay builds the tentacle.
    const FTransform SpawnTransform(FRotator::ZeroRotator, SpawnLocation);
    AVoidTentacleEnemy* Tentacle = World->SpawnActorDeferred<AVoidTentacleEnemy>(
        TentacleClass, SpawnTransform, nullptr, nullptr, ESpawnActorCollisionHandlingMethod::AlwaysSpawn);
    if (!Tentacle) return nullptr;

    Tentacle->ConfigureTentacle(InSide, InSize);
    Tentacle->FinishSpawning(SpawnTransform);
    return Tentacle;
}

void AVoidTentacleEnemy::ConfigureTentacle(EVoidTentacleSide InSide, float InSize)
{
    TentacleSide = InSide;
    TentacleSize = FMath::Clamp(InSize, 0.2f, 1.f);
    bConfigured = true;
}

// ------------------------------------------------------------------ setup

void AVoidTentacleEnemy::BeginPlay()
{
    Super::BeginPlay();

    // The spawn point. The base of the tentacle stays here for the whole life of the actor.
    Home = GetActorLocation();

    if (!bConfigured)
    {
        // Placed in the level or spawned the old way: pick the side from where we are.
        TentacleSide = (Home.Y >= 0.f) ? EVoidTentacleSide::Right : EVoidTentacleSide::Left;
    }
    TentacleSize = GetSize();
    SideSign = (TentacleSide == EVoidTentacleSide::Right) ? 1.f : -1.f;

    AimAngle = GetRestAngle();
    StrikeAngle = AimAngle;
    StrikeLength = TentacleLength * TentacleSize;
    TentacleState = EVoidTentacleState::Floating;
    StateTime = 0.f;
    GrowAlpha = 0.f;

    BuildTentacle();
    ApplyPose();
}

void AVoidTentacleEnemy::BuildTentacle()
{
    if (!SegmentMesh) return;

    // Remember the mesh's local size and center so any pivot works.
    const FBoxSphereBounds B = SegmentMesh->GetBounds();
    MeshCenter = B.Origin;
    const float ExX = static_cast<float>(B.BoxExtent.X);
    const float ExY = static_cast<float>(B.BoxExtent.Y);
    const float ExZ = static_cast<float>(B.BoxExtent.Z);
    MeshSize = FVector(FMath::Max(ExX * 2.f, 1.f), FMath::Max(ExY * 2.f, 1.f), FMath::Max(ExZ * 2.f, 1.f));

    auto MakeCone = [this](const FString& Name) -> UStaticMeshComponent*
    {
        UStaticMeshComponent* C = NewObject<UStaticMeshComponent>(this, FName(*Name));
        C->SetStaticMesh(SegmentMesh);
        if (SegmentMaterial) C->SetMaterial(0, SegmentMaterial);
        C->SetCollisionEnabled(ECollisionEnabled::NoCollision);
        C->SetGenerateOverlapEvents(false);
        C->SetupAttachment(GetRootComponent());
        C->RegisterComponent();
        return C;
    };

    const int32 N = FMath::Clamp(NumSegments, 4, 30);
    Segments.Reset();
    Barbs.Reset();
    SegCenters.Init(Home, N);
    SegRadii.Init(0.f, N);
    for (int32 i = 0; i < N; ++i)
    {
        Segments.Add(MakeCone(FString::Printf(TEXT("Seg_%d"), i)));
        // A barb on every second segment.
        Barbs.Add((bAddBarbs && (i % 2 == 1)) ? MakeCone(FString::Printf(TEXT("Barb_%d"), i)) : nullptr);
    }
}

float AVoidTentacleEnemy::GetRestAngle() const
{
    const float Up = FMath::DegreesToRadians(RestAngleDeg);
    // right side points toward -Y, left side toward +Y
    return (SideSign > 0.f) ? static_cast<float>(UE_PI) - Up : Up;
}

ACompanion* AVoidTentacleEnemy::FindTarget(const AAbyssGameState& GS, const FVector& From) const
{
    ACompanion* Best = nullptr;
    float BestDistSq = TNumericLimits<float>::Max();
    for (ACompanion* Candidate : { GS.Hornet.Get(), GS.Lace.Get() })
    {
        if (!IsValid(Candidate) || Candidate->Health <= 0) continue;
        const float DistSq = static_cast<float>(FVector::DistSquared(From, Candidate->GetActorLocation()));
        if (DistSq < BestDistSq)
        {
            BestDistSq = DistSq;
            Best = Candidate;
        }
    }
    return Best;
}

// ------------------------------------------------------------------ Knight hits

void AVoidTentacleEnemy::TakeHit()
{
    if (TentacleState == EVoidTentacleState::Dying) return;

    SetHitbox(false);   // a dying tentacle can no longer hurt anyone
    TentacleState = EVoidTentacleState::Dying;
    StateTime = 0.f;
}

bool AVoidTentacleEnemy::IsHitBySphere(const FVector& Center, float Radius) const
{
    if (TentacleState == EVoidTentacleState::Dying) return false;
    if (SegCenters.Num() == 0) return Super::IsHitBySphere(Center, Radius);

    for (int32 i = 0; i < SegCenters.Num(); ++i)
    {
        const float R = Radius + SegRadii[i];
        if (FVector::DistSquared(SegCenters[i], Center) <= static_cast<double>(R) * R)
        {
            return true;
        }
    }
    return false;
}

bool AVoidTentacleEnemy::IsHitByBox(const FBox& Box) const
{
    if (TentacleState == EVoidTentacleState::Dying) return false;
    if (SegCenters.Num() == 0) return Super::IsHitByBox(Box);

    for (int32 i = 0; i < SegCenters.Num(); ++i)
    {
        if (Box.ExpandBy(SegRadii[i]).IsInside(SegCenters[i]))
        {
            return true;
        }
    }
    return false;
}

// ------------------------------------------------------------------ state machine

void AVoidTentacleEnemy::Tick(float DeltaSeconds)
{
    // Call AActor::Tick on purpose: AVoidEnemy::Tick is the old "chase" behavior, which we replace.
    AActor::Tick(DeltaSeconds);

    const AAbyssGameState* GS = GetWorld()->GetGameState<AAbyssGameState>();
    if (!GS || GS->Phase == EAbyssGamePhase::GameOver) return;   // freeze on game over

    TimeAlive += DeltaSeconds;
    StateTime += DeltaSeconds;

    UpdateState(DeltaSeconds, *GS);
    if (IsActorBeingDestroyed()) return;
    ApplyPose();
}

void AVoidTentacleEnemy::SetState(EVoidTentacleState NewState, const AAbyssGameState& GS)
{
    TentacleState = NewState;
    StateTime = 0.f;
    StartAim = AimAngle;
    StartCurl = CurlAmount;
    StartExtend = ExtendAlpha;

    switch (NewState)
    {
    case EVoidTentacleState::Curling:
        CurlSign = FMath::RandBool() ? 1.f : -1.f;
        break;

    case EVoidTentacleState::Striking:
    {
        if (const ACompanion* Target = FindTarget(GS, Home))
        {
            // Lock the attack position now: the player has the curl time to dodge.
            const FVector D = Target->GetActorLocation() - Home;
            StrikeAngle = static_cast<float>(FMath::Atan2(D.Z, D.Y));
            const float Dist = static_cast<float>(FMath::Sqrt(D.Y * D.Y + D.Z * D.Z));

            // Stretch so the tip reaches the target (never shorter than normal, never longer than MaxReach).
            const float BaseLen = TentacleLength * GetSize();
            StrikeLength = FMath::Clamp(Dist, BaseLen, FMath::Max(MaxReach * GetSize(), BaseLen));
            SetHitbox(true);
        }
        else
        {
            SetState(EVoidTentacleState::Recovering, GS);   // nobody alive to attack
        }
        break;
    }

    case EVoidTentacleState::Recovering:
    case EVoidTentacleState::Leaving:
        SetHitbox(false);
        break;

    default:
        break;
    }
}

void AVoidTentacleEnemy::UpdateState(float Dt, const AAbyssGameState& GS)
{
    const float Diff = FMath::Max(GS.GetDifficulty(), 1.f);   // higher difficulty = faster telegraph

    switch (TentacleState)
    {
    case EVoidTentacleState::Floating:
    {
        // Grow out of the spawn point.
        GrowAlpha = FMath::FInterpConstantTo(GrowAlpha, 1.f, Dt, 1.f / FMath::Max(EmergeTime, 0.05f));
        if (StateTime >= FloatTime / Diff)
        {
            SetState(EVoidTentacleState::Curling, GS);
        }
        break;
    }

    case EVoidTentacleState::Curling:
    {
        GrowAlpha = FMath::FInterpConstantTo(GrowAlpha, 1.f, Dt, 1.f / FMath::Max(EmergeTime, 0.05f));
        const float A = FMath::Clamp(StateTime / FMath::Max(CurlTime / Diff, 0.05f), 0.f, 1.f);
        CurlAmount = FMath::InterpEaseInOut(StartCurl, 1.f, A, 2.f);

        // While coiling, slowly turn toward the nearest companion.
        if (const ACompanion* Target = FindTarget(GS, Home))
        {
            const FVector D = Target->GetActorLocation() - Home;
            const float Desired = static_cast<float>(FMath::Atan2(D.Z, D.Y));
            AimAngle += FMath::FindDeltaAngleRadians(AimAngle, Desired) * FMath::Clamp(Dt * AimTrackSpeed, 0.f, 1.f);
        }

        if (A >= 1.f)
        {
            SetState(EVoidTentacleState::Striking, GS);
        }
        break;
    }

    case EVoidTentacleState::Striking:
    {
        const float A = FMath::Clamp(StateTime / FMath::Max(StrikeTime, 0.02f), 0.f, 1.f);
        const float E = FMath::InterpEaseOut(0.f, 1.f, A, 2.f);
        AimAngle    = StartAim + FMath::FindDeltaAngleRadians(StartAim, StrikeAngle) * E;
        CurlAmount  = FMath::Lerp(StartCurl, 0.f, E);       // unwind
        ExtendAlpha = FMath::Lerp(StartExtend, 1.f, E);     // stretch toward the target
        if (A >= 1.f)
        {
            SetState(EVoidTentacleState::Holding, GS);
        }
        break;
    }

    case EVoidTentacleState::Holding:
    {
        AimAngle = StrikeAngle;
        CurlAmount = 0.f;
        ExtendAlpha = 1.f;
        if (StateTime >= HoldTime)
        {
            SetState(EVoidTentacleState::Recovering, GS);
        }
        break;
    }

    case EVoidTentacleState::Recovering:
    {
        const float A = FMath::Clamp(StateTime / FMath::Max(RecoverTime, 0.05f), 0.f, 1.f);
        const float S = FMath::SmoothStep(0.f, 1.f, A);
        AimAngle    = StartAim + FMath::FindDeltaAngleRadians(StartAim, GetRestAngle()) * S;
        CurlAmount  = FMath::Lerp(StartCurl, 0.f, S);
        ExtendAlpha = FMath::Lerp(StartExtend, 0.f, S);
        if (A >= 1.f)
        {
            ++AttacksDone;
            const bool bLeave = (AttacksBeforeLeaving > 0) && (AttacksDone >= AttacksBeforeLeaving);
            SetState(bLeave ? EVoidTentacleState::Leaving : EVoidTentacleState::Floating, GS);
        }
        break;
    }

    case EVoidTentacleState::Leaving:
    {
        // Pull back into the spawn point.
        GrowAlpha = FMath::FInterpConstantTo(GrowAlpha, 0.f, Dt, 1.f / FMath::Max(LeaveTime, 0.05f));
        if (GrowAlpha <= 0.f)
        {
            Destroy();
        }
        break;
    }

    case EVoidTentacleState::Dying:
    {
        GrowAlpha = FMath::FInterpConstantTo(GrowAlpha, 0.f, Dt, 1.f / FMath::Max(DeathTime, 0.05f));
        if (GrowAlpha <= 0.f)
        {
            Destroy();
        }
        break;
    }
    }
}

// ------------------------------------------------------------------ pose and meshes

void AVoidTentacleEnemy::PlaceMesh(UStaticMeshComponent* C, const FVector& Center, const FVector& Dir, float Len, float Radius) const
{
    if (!C) return;

    Len = FMath::Max(Len, 0.01f);          // avoid zero scale while the tentacle is fully pulled in
    Radius = FMath::Max(Radius, 0.01f);

    const FVector Axis = bFlipSegmentMesh ? -Dir : Dir;
    const FQuat Rot = FRotationMatrix::MakeFromZ(Axis).ToQuat();
    const FVector Scale(Radius * 2.f / MeshSize.X, Radius * 2.f / MeshSize.Y, Len / MeshSize.Z);
    const FVector Loc = Center - Rot.RotateVector(MeshCenter * Scale);   // cancel the mesh pivot offset
    C->SetWorldTransform(FTransform(Rot, Loc, Scale));
}

void AVoidTentacleEnemy::ApplyPose()
{
    const FVector Base = Home;   // the base never moves
    const float Size = GetSize();
    const float G = FMath::SmoothStep(0.f, 1.f, GrowAlpha);

    // ----- length -----
    const float BaseLen = TentacleLength * Size;
    const float StrikeScale = (BaseLen > KINDA_SMALL_NUMBER) ? (StrikeLength / BaseLen) : 1.f;
    CurrentLength = BaseLen * G
                  * FMath::Lerp(1.f, CurledLengthScale, CurlAmount)
                  * FMath::Lerp(1.f, StrikeScale, ExtendAlpha);

    const int32 N = Segments.Num();
    if (N == 0)
    {
        TipLocation = Base;
        return;
    }
    const float SegLen = CurrentLength / N;

    // Curl is spread over the segments, with more bend toward the tip.
    float WeightSum = 0.f;
    for (int32 i = 0; i < N; ++i)
    {
        WeightSum += 0.4f + 0.6f * ((i + 0.5f) / N);
    }
    const float CurlTotal = FMath::DegreesToRadians(CurlTotalAngleDeg) * CurlSign * CurlAmount;
    const float SwayScale = (1.f - CurlAmount) * (1.f - ExtendAlpha);   // stiff while coiled or striking

    // Whole tentacle rocks gently while floating (the base itself stays put).
    float Theta = AimAngle + FMath::DegreesToRadians(WobbleDeg) * SwayScale * FMath::Sin(TimeAlive * WobbleSpeed);
    FVector Pos = Base;   // end of the previous segment
    for (int32 i = 0; i < N; ++i)
    {
        const float T = (i + 0.5f) / N;                      // 0 = base, 1 = tip
        const float W = (0.4f + 0.6f * T) / WeightSum;
        Theta += CurlTotal * W
               + SwayAmplitude * SwayScale * FMath::Sin(TimeAlive * SwaySpeed - i * SwayPhase);

        const FVector Dir(0.f, FMath::Cos(Theta), FMath::Sin(Theta));
        const FVector Mid = Pos + Dir * (SegLen * 0.5f);
        const float Radius = FMath::Lerp(BaseRadius, TipRadius, T) * Size * G;

        PlaceMesh(Segments[i], Mid, Dir, SegLen * SegmentOverlap, Radius);
        SegCenters[i] = Mid;
        SegRadii[i] = Radius;

        // Barb: a small spike on the side of the segment, swept backward.
        if (Barbs.IsValidIndex(i) && Barbs[i])
        {
            const float BarbSide = ((i / 2) % 2 == 0) ? 1.f : -1.f;
            const FVector Normal(0.f, -FMath::Sin(Theta) * BarbSide, FMath::Cos(Theta) * BarbSide);
            const float BarbAngle = Theta + BarbSide * 2.1f;
            const FVector BarbDir(0.f, FMath::Cos(BarbAngle), FMath::Sin(BarbAngle));
            const float BarbLen = Radius * 2.f;
            const FVector BarbStart = Mid + Normal * (Radius * 0.6f);
            PlaceMesh(Barbs[i], BarbStart + BarbDir * (BarbLen * 0.5f), BarbDir, BarbLen, Radius * 0.45f);
        }

        Pos += Dir * SegLen;
    }
    TipLocation = Pos;

    UpdateHitbox(Base);
}

void AVoidTentacleEnemy::SetHitbox(bool bOn)
{
    bHitboxOn = bOn;
    StrikeHitbox->SetCollisionEnabled(bOn ? ECollisionEnabled::QueryOnly : ECollisionEnabled::NoCollision);
}

void AVoidTentacleEnemy::UpdateHitbox(const FVector& Base)
{
    if (!bHitboxOn) return;

    // A capsule along the straight tentacle. It grows as the curl unwinds.
    const float R = HitRadius * GetSize();
    const float Len = FMath::Max(CurrentLength * (1.f - CurlAmount), R * 2.f);
    const FVector Dir(0.f, FMath::Cos(AimAngle), FMath::Sin(AimAngle));
    StrikeHitbox->SetCapsuleSize(R, Len * 0.5f);
    StrikeHitbox->SetWorldLocationAndRotation(Base + Dir * (Len * 0.5f), FRotationMatrix::MakeFromZ(Dir).ToQuat());
}

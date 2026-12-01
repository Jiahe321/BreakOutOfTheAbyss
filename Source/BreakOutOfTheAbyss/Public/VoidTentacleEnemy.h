#pragma once

#include "CoreMinimal.h"
#include "VoidEnemy.h"
#include "VoidTentacleEnemy.generated.h"

class UStaticMesh;
class UStaticMeshComponent;
class UMaterialInterface;
class UCapsuleComponent;
class AAbyssGameState;
class ACompanion;

// Which side of the screen the tentacle comes from.
UENUM(BlueprintType)
enum class EVoidTentacleSide : uint8
{
    Left  UMETA(DisplayName="Left (comes from the left, points right)"),
    Right UMETA(DisplayName="Right (comes from the right, points left)")
};

UENUM(BlueprintType)
enum class EVoidTentacleState : uint8
{
    Floating   UMETA(DisplayName="Floating"),     // grows out of the spawn point and sways
    Curling    UMETA(DisplayName="Curling"),      // coils up and aims at a companion (telegraph)
    Striking   UMETA(DisplayName="Striking"),     // unwinds fast and stretches to the target (hurts)
    Holding    UMETA(DisplayName="Holding"),      // stays straight, pointing at the target (hurts)
    Recovering UMETA(DisplayName="Recovering"),   // back to the floating pose
    Leaving    UMETA(DisplayName="Leaving"),      // pulls back into the spawn point, then is destroyed
    Dying      UMETA(DisplayName="Dying")         // hit by the Knight: shrinks into the spawn point fast
};

/**
 * A single sharp-edged void tentacle built at runtime from a chain of cone meshes (spikes) and side barbs.
 *
 * The BASE of the tentacle is pinned to the spawn point (the actor location) for its whole life.
 * It grows out of that point, and pulls back into it when it leaves or dies.
 *
 * Spawn it from code or Blueprint with the interface function:
 *     AVoidTentacleEnemy::SpawnTentacle(WorldContext, TentacleClass, Location, Side, Size)
 * (AHazardSpawner::SpawnTentacle wraps it.)
 *
 * Attack loop: Floating -> Curling -> Striking -> Holding -> Recovering -> (repeat) -> Leaving.
 * Only Striking/Holding hurt companions. One Knight hit (TakeHit) destroys it.
 */
UCLASS()
class BREAKOUTOFTHEABYSS_API AVoidTentacleEnemy : public AVoidEnemy
{
    GENERATED_BODY()

public:
    AVoidTentacleEnemy();

    virtual void BeginPlay() override;
    virtual void Tick(float DeltaSeconds) override;

    // ============ INTERFACE (for the spawner / future systems) ============
    /**
     * Spawn a tentacle.
     * @param SpawnLocation  World position of the tentacle's base (x, y, z).
     * @param InSide         Left = comes from the left side and points right. Right = comes from the right and points left.
     * @param InSize         0.2 .. 1.0 (values outside are clamped). Scales length, thickness, reach and hit zone.
     */
    UFUNCTION(BlueprintCallable, Category="Tentacle", meta=(WorldContext="WorldContextObject"))
    static AVoidTentacleEnemy* SpawnTentacle(UObject* WorldContextObject, TSubclassOf<AVoidTentacleEnemy> TentacleClass,
                                             FVector SpawnLocation, EVoidTentacleSide InSide, float InSize = 0.8f);

    // Set side and size on an actor that has not started yet (used by SpawnTentacle).
    UFUNCTION(BlueprintCallable, Category="Tentacle")
    void ConfigureTentacle(EVoidTentacleSide InSide, float InSize);

    UFUNCTION(BlueprintPure, Category="Tentacle")
    float GetSize() const { return FMath::Clamp(TentacleSize, 0.2f, 1.f); }

    UFUNCTION(BlueprintPure, Category="Tentacle")
    FVector GetTipLocation() const { return TipLocation; }

    // ============ Knight hits ============
    // One hit destroys the tentacle.
    virtual void TakeHit() override;
    // True if any part of the tentacle touches the sphere (used by the Knight's side attack).
    virtual bool IsHitBySphere(const FVector& Center, float Radius) const override;
    // True if any part of the tentacle touches the box (used by the shriek).
    virtual bool IsHitByBox(const FBox& Box) const override;

    // ---------- Size ----------
    // Used when the tentacle is NOT created through SpawnTentacle / ConfigureTentacle (e.g. placed in the level).
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Tentacle|Size", meta=(ClampMin="0.2", ClampMax="1.0"))
    float TentacleSize = 0.8f;

    // ---------- Look (values are for Size = 1) ----------
    // Defaults to /Engine/BasicShapes/Cone. Any mesh whose long axis is Z works.
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Tentacle|Look") TObjectPtr<UStaticMesh> SegmentMesh;
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Tentacle|Look") TObjectPtr<UMaterialInterface> SegmentMaterial;
    // Tick this if the spikes point toward the base instead of the tip.
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Tentacle|Look") bool bFlipSegmentMesh = false;
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Tentacle|Look") bool bAddBarbs = true;
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Tentacle|Look", meta=(ClampMin="4", ClampMax="30")) int32 NumSegments = 14;
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Tentacle|Look") float TentacleLength = 420.f;
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Tentacle|Look") float BaseRadius = 28.f;
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Tentacle|Look") float TipRadius = 5.f;
    // Each cone is a bit longer than its slot so there are no gaps on bends.
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Tentacle|Look") float SegmentOverlap = 1.35f;

    // ---------- Floating ----------
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Tentacle|Float") float RestAngleDeg = 55.f;      // angle above horizontal, pointing inward
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Tentacle|Float") float WobbleDeg = 4.f;          // whole tentacle rocks a little
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Tentacle|Float") float WobbleSpeed = 2.2f;
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Tentacle|Float") float SwayAmplitude = 0.08f;    // radians per segment
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Tentacle|Float") float SwaySpeed = 3.f;
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Tentacle|Float") float SwayPhase = 0.55f;
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Tentacle|Float") float EmergeTime = 0.5f;        // grows out of the spawn point

    // ---------- Attack ----------
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Tentacle|Attack") float FloatTime = 1.4f;
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Tentacle|Attack") float CurlTime = 0.9f;
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Tentacle|Attack") float StrikeTime = 0.14f;
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Tentacle|Attack") float HoldTime = 0.35f;
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Tentacle|Attack") float RecoverTime = 0.9f;
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Tentacle|Attack") float CurlTotalAngleDeg = 360.f;
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Tentacle|Attack") float CurledLengthScale = 0.7f; // coil is shorter than the straight tentacle
    // Longest the tentacle can stretch while striking (Size = 1). It stretches to touch the target if it can.
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Tentacle|Attack") float MaxReach = 780.f;
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Tentacle|Attack") float AimTrackSpeed = 4.f;      // how fast it follows the target while curling
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Tentacle|Attack") float HitRadius = 24.f;         // thickness of the damage zone
    // After this many strikes the tentacle pulls back and is destroyed. 0 = never leaves.
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Tentacle|Attack") int32 AttacksBeforeLeaving = 3;
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Tentacle|Attack") float LeaveTime = 0.6f;
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Tentacle|Attack") float DeathTime = 0.2f;

    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Tentacle|Debug")
    EVoidTentacleState TentacleState = EVoidTentacleState::Floating;

    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Tentacle|Debug")
    EVoidTentacleSide TentacleSide = EVoidTentacleSide::Right;

    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Components")
    TObjectPtr<UCapsuleComponent> StrikeHitbox;

protected:
    void BuildTentacle();
    void SetState(EVoidTentacleState NewState, const AAbyssGameState& GS);
    void UpdateState(float Dt, const AAbyssGameState& GS);
    void ApplyPose();
    void UpdateHitbox(const FVector& Base);
    void SetHitbox(bool bOn);
    void PlaceMesh(UStaticMeshComponent* C, const FVector& Center, const FVector& Dir, float Len, float Radius) const;
    ACompanion* FindTarget(const AAbyssGameState& GS, const FVector& From) const;
    float GetRestAngle() const;

    UPROPERTY(Transient) TArray<TObjectPtr<UStaticMeshComponent>> Segments;
    UPROPERTY(Transient) TArray<TObjectPtr<UStaticMeshComponent>> Barbs;   // same size as Segments, some null

    // Where each segment is right now (used for Knight hit tests).
    TArray<FVector> SegCenters;
    TArray<float> SegRadii;

    FVector MeshCenter = FVector::ZeroVector;   // local bounds of SegmentMesh
    FVector MeshSize = FVector(100.f);

    FVector Home = FVector::ZeroVector;   // the spawn point: the tentacle base is always here
    FVector TipLocation = FVector::ZeroVector;
    float SideSign = 1.f;                 // +1 = right side (+Y), -1 = left side
    bool bConfigured = false;             // true when side/size were set by ConfigureTentacle

    float TimeAlive = 0.f;
    float StateTime = 0.f;
    int32 AttacksDone = 0;
    bool bHitboxOn = false;

    // Pose values (all driven by the state machine)
    float GrowAlpha = 0.f;     // 0 = nothing visible (inside the spawn point), 1 = full size
    float AimAngle = 0.f;      // base direction, radians in the Y/Z plane (0 = +Y, PI/2 = +Z)
    float CurlAmount = 0.f;    // 0 straight .. 1 fully coiled
    float ExtendAlpha = 0.f;   // 0 normal length .. 1 stretched to StrikeLength
    float CurlSign = 1.f;
    float CurrentLength = 0.f;

    float StrikeAngle = 0.f;
    float StrikeLength = 0.f;

    // Values at the moment the current state started (for smooth blending)
    float StartAim = 0.f;
    float StartCurl = 0.f;
    float StartExtend = 0.f;
};

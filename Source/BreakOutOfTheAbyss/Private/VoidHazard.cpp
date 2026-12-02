#include "VoidHazard.h"
#include "Obstacle.h"
#include "VoidEnemy.h"
#include "Components/BoxComponent.h"

AVoidHazard::AVoidHazard()
{
    PrimaryActorTick.bCanEverTick = false;
    Collision = CreateDefaultSubobject<UBoxComponent>(TEXT("Collision"));
    SetRootComponent(Collision);

    // FIX: default box is only 32 units half-size. The engine Cube is 100 units wide,
    // so use 50 to make the collision match the placeholder mesh (and its scale).
    Collision->InitBoxExtent(FVector(50.f, 50.f, 50.f));

    Collision->SetCollisionProfileName(TEXT("OverlapAllDynamic"));
    Collision->SetGenerateOverlapEvents(true);
}

void AVoidHazard::OnDealtDamage()
{
    if (!bDestroyOnHit) return;

    // Use each type's own "remove" so it keeps its effect.
    if (AVoidEnemy* Enemy = Cast<AVoidEnemy>(this))
    {
        Enemy->TakeHit();          // chaser: Destroy. tentacle: retract animation, then Destroy.
    }
    else if (AObstacle* Obstacle = Cast<AObstacle>(this))
    {
        Obstacle->Shatter();
    }
    else
    {
        Destroy();
    }
}

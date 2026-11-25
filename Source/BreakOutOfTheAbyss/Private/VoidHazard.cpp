#include "VoidHazard.h"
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

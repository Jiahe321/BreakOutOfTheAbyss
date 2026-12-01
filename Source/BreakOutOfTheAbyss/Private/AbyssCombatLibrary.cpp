#include "AbyssCombatLibrary.h"
#include "Obstacle.h"
#include "VoidEnemy.h"
#include "EngineUtils.h"
#include "Engine/Engine.h"
#include "Engine/World.h"

int32 UAbyssCombatLibrary::DestroyHazardsInBox(UObject* WorldContextObject, FVector Center, FVector HalfExtent,
                                               bool bHitObstacles, bool bHitEnemies)
{
    UWorld* World = GEngine ? GEngine->GetWorldFromContextObject(WorldContextObject, EGetWorldErrorMode::LogAndReturnNull) : nullptr;
    if (!World) return 0;

    const FBox Box(Center - HalfExtent, Center + HalfExtent);
    int32 Count = 0;

    // Collect first, then destroy: destroying while iterating is not safe.
    if (bHitObstacles)
    {
        TArray<AObstacle*> Hit;
        for (TActorIterator<AObstacle> It(World); It; ++It)
        {
            AObstacle* Obstacle = *It;
            if (IsValid(Obstacle) && Obstacle->GetWorldBox().Intersect(Box))
            {
                Hit.Add(Obstacle);
            }
        }
        for (AObstacle* Obstacle : Hit)
        {
            if (IsValid(Obstacle)) { Obstacle->Shatter(); ++Count; }
        }
    }

    if (bHitEnemies)
    {
        TArray<AVoidEnemy*> Hit;
        for (TActorIterator<AVoidEnemy> It(World); It; ++It)
        {
            AVoidEnemy* Enemy = *It;
            if (IsValid(Enemy) && Enemy->IsHitByBox(Box))
            {
                Hit.Add(Enemy);
            }
        }
        for (AVoidEnemy* Enemy : Hit)
        {
            if (IsValid(Enemy)) { Enemy->TakeHit(); ++Count; }
        }
    }

    return Count;
}

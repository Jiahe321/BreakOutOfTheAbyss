#include "AbyssGameMode.h"
#include "AbyssConfig.h"
#include "AbyssGameState.h"
#include "KnightCharacter.h"
#include "Companion.h"
#include "AbyssHUDWidget.h"
#include "Kismet/GameplayStatics.h"
#include "GameFramework/PlayerController.h"
#include "Blueprint/UserWidget.h"
#include "Engine/World.h"

AAbyssGameMode::AAbyssGameMode()
{
    GameStateClass = AAbyssGameState::StaticClass();
}

void AAbyssGameMode::InitGameState()
{
    Super::InitGameState();

    // FIX: set Config here so every actor (spawner, obstacles, ...) sees it from the very start.
    if (AAbyssGameState* GS = GetGameState<AAbyssGameState>())
    {
        GS->Config = Config;
    }
}

void AAbyssGameMode::HandleStartingNewPlayer_Implementation(APlayerController* NewPlayer)
{
    // Super spawns and possesses the Knight (RestartPlayer), so the pawn exists after this call.
    Super::HandleStartingNewPlayer_Implementation(NewPlayer);

    if (NewPlayer)
    {
        if (AKnightCharacter* Knight = Cast<AKnightCharacter>(NewPlayer->GetPawn()))
        {
            SpawnCompanionsAndHUD(Knight, NewPlayer);
        }
    }
}

void AAbyssGameMode::SpawnCompanionsAndHUD(AKnightCharacter* Knight, APlayerController* PC)
{
    if (!Knight) return;

    AAbyssGameState* GS = GetGameState<AAbyssGameState>();
    if (GS)
    {
        GS->Config = Config;   // safe to repeat
        if (HornetClass)
        {
            GS->Hornet = GetWorld()->SpawnActor<ACompanion>(HornetClass, Knight->GetActorLocation(), FRotator::ZeroRotator);
        }
        if (LaceClass)
        {
            GS->Lace = GetWorld()->SpawnActor<ACompanion>(LaceClass, Knight->GetActorLocation(), FRotator::ZeroRotator);
        }
        Knight->InitHands(GS->Hornet, GS->Lace);

        if (GS->Hornet) GS->Hornet->OnDied.AddDynamic(this, &AAbyssGameMode::OnCompanionDied);
        if (GS->Lace) GS->Lace->OnDied.AddDynamic(this, &AAbyssGameMode::OnCompanionDied);
    }

    if (HUDWidgetClass && PC)
    {
        if (UAbyssHUDWidget* HUD = CreateWidget<UAbyssHUDWidget>(PC, HUDWidgetClass))
        {
            HUD->AddToViewport();
        }
    }
}

void AAbyssGameMode::OnCompanionDied(ACompanion* Companion)
{
    EndGame();
}

void AAbyssGameMode::EndGame()
{
    if (AAbyssGameState* GS = GetGameState<AAbyssGameState>())
    {
        GS->Phase = EAbyssGamePhase::GameOver;
    }
}

void AAbyssGameMode::RestartRun()
{
    // FIX: in Play-In-Editor GetWorld()->GetName() is "UEDPIE_0_<Map>", which OpenLevel cannot find.
    // GetCurrentLevelName(..., true) removes that prefix.
    const FString LevelName = UGameplayStatics::GetCurrentLevelName(this, true);
    UGameplayStatics::OpenLevel(this, FName(*LevelName));
}

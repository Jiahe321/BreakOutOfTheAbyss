#include "AbyssHUDWidget.h"
#include "AbyssGameState.h"
#include "Companion.h"
#include "Components/TextBlock.h"
#include "Components/PanelWidget.h"
#include "Engine/World.h"

void UAbyssHUDWidget::NativeTick(const FGeometry& MyGeometry, float InDeltaTime)
{
    Super::NativeTick(MyGeometry, InDeltaTime);

    const AAbyssGameState* GS = GetWorld() ? GetWorld()->GetGameState<AAbyssGameState>() : nullptr;
    if (!GS) return;

    if (TimeText) TimeText->SetText(FText::AsNumber(FMath::FloorToInt(GS->SurvivalTime)));
    if (HornetHPText) HornetHPText->SetText(FText::AsNumber(IsValid(GS->Hornet) ? GS->Hornet->Health : 0));
    if (LaceHPText) LaceHPText->SetText(FText::AsNumber(IsValid(GS->Lace) ? GS->Lace->Health : 0));

    const bool bGameOver = GS->Phase == EAbyssGamePhase::GameOver;
    if (GameOverPanel) GameOverPanel->SetVisibility(bGameOver ? ESlateVisibility::Visible : ESlateVisibility::Collapsed);
    if (FinalScoreText && bGameOver) FinalScoreText->SetText(FText::AsNumber(FMath::FloorToInt(GS->GetScore())));
}

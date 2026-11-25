#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "AbyssHUDWidget.generated.h"

class UTextBlock;
class UPanelWidget;

UCLASS()
class BREAKOUTOFTHEABYSS_API UAbyssHUDWidget : public UUserWidget
{
    GENERATED_BODY()

protected:
    virtual void NativeTick(const FGeometry& MyGeometry, float InDeltaTime) override;

    UPROPERTY(meta=(BindWidget), BlueprintReadOnly)
    TObjectPtr<UTextBlock> TimeText;

    UPROPERTY(meta=(BindWidget), BlueprintReadOnly)
    TObjectPtr<UTextBlock> HornetHPText;

    UPROPERTY(meta=(BindWidget), BlueprintReadOnly)
    TObjectPtr<UTextBlock> LaceHPText;

    UPROPERTY(meta=(BindWidget), BlueprintReadOnly)
    TObjectPtr<UPanelWidget> GameOverPanel;

    UPROPERTY(meta=(BindWidget), BlueprintReadOnly)
    TObjectPtr<UTextBlock> FinalScoreText;
};

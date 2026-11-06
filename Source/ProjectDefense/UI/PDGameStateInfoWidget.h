#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "PDGameStateInfoWidget.generated.h"

class UTextBlock;
class APDGameStateBase;

UCLASS()
class PROJECTDEFENSE_API UPDGameStateInfoWidget : public UUserWidget
{
    GENERATED_BODY()

protected:
    virtual void NativeConstruct() override;
    virtual void NativeDestruct() override;

protected:
    UPROPERTY(meta = (BindWidget))
    TObjectPtr<UTextBlock> Text_CountdownLabel;

    UPROPERTY(meta = (BindWidget))
    TObjectPtr<UTextBlock> Text_Countdown;

    UPROPERTY()
    TObjectPtr<APDGameStateBase> PDGameState;

protected:
    void HandleGameStateChanged();
    void HandleRemainingTimeChanged();

    void UpdateGameStateInfo();
};
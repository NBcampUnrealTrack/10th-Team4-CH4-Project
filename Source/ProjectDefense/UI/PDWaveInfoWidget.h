#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "PDWaveInfoWidget.generated.h"

class UTextBlock;
class UProgressBar;
class APDGameStateBase;

UCLASS()
class PROJECTDEFENSE_API UPDWaveInfoWidget : public UUserWidget
{
    GENERATED_BODY()

protected:
    virtual void NativeConstruct() override;
    virtual void NativeDestruct() override;

protected:
    UPROPERTY(meta = (BindWidget))
    TObjectPtr<UTextBlock> Text_WaveNumber;

    UPROPERTY(meta = (BindWidget))
    TObjectPtr<UProgressBar> ProgressBar_Monster;

    UPROPERTY()
    TObjectPtr<APDGameStateBase> PDGameState;

protected:
    void HandleCurrentWaveChanged();
    void HandleRemainingMonsterCountChanged();
    // void HandleTotalMonsterCountChanged();

    void UpdateWaveNumber();
    void UpdateMonsterProgress();
};
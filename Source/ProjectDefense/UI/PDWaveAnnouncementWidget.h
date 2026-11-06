#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "PDWaveAnnouncementWidget.generated.h"

class UTextBlock;
class UWidgetAnimation;
class APDGameStateBase;

UCLASS()
class PROJECTDEFENSE_API UPDWaveAnnouncementWidget : public UUserWidget
{
    GENERATED_BODY()

protected:
    virtual void NativeConstruct() override;
    virtual void NativeDestruct() override;

    UPROPERTY(meta = (BindWidget))
    TObjectPtr<UTextBlock> Text_WaveAnnouncement;

    UPROPERTY(Transient, meta = (BindWidgetAnim))
    TObjectPtr<UWidgetAnimation> Anim_WaveAnnouncement;

    UPROPERTY()
    TObjectPtr<APDGameStateBase> PDGameState;

    void HandleGameStateChanged();

public:
    void ShowWaveAnnouncement(int32 WaveNumber);
};

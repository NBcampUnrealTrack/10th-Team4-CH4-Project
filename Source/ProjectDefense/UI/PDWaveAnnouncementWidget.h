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

    void HandleGameStateChanged();
    void HandleRemainingMonsterCountChanged();

    UFUNCTION()
    void HandleAnnouncementAnimationFinished();

public:
    void ShowWaveAnnouncement(int32 WaveNumber);
    void ShowAnnouncement(const FText& Message);

protected:
    UPROPERTY(meta = (BindWidget))
    TObjectPtr<UTextBlock> Text_WaveAnnouncement;

    UPROPERTY(Transient, meta = (BindWidgetAnim))
    TObjectPtr<UWidgetAnimation> Anim_WaveAnnouncement;

    UPROPERTY()
    TObjectPtr<APDGameStateBase> PDGameState;

    bool bIsShowingAnnouncement = false;

    int32 PendingMonsterCount = INDEX_NONE;
};

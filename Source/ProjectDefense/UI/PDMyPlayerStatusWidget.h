#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "PDMyPlayerStatusWidget.generated.h"

class UTextBlock;
class APDPlayerState;
class APDPlayerController;
class UPDPlayerPortraitWidget;

UCLASS()
class PROJECTDEFENSE_API UPDMyPlayerStatusWidget : public UUserWidget
{
    GENERATED_BODY()

protected:
    virtual void NativeConstruct() override;
    virtual void NativeDestruct() override;

protected:
    UPROPERTY(meta = (BindWidget))
    TObjectPtr<UTextBlock> Text_PlayerName;

    UPROPERTY(meta = (BindWidget))
    TObjectPtr<UPDPlayerPortraitWidget> PlayerPortrait;

    UPROPERTY(meta = (BindWidget))
    TObjectPtr<UTextBlock> Text_HealthValue;

    UPROPERTY()
    TObjectPtr<APDPlayerState> PDPlayerState;

    UPROPERTY()
    TObjectPtr<APDPlayerController> PDPlayerController;

protected:
    void InitializePlayerState();

    UFUNCTION()
    void HandleHealthChanged(float CurrentHealth, float MaxHealth);

    void UpdatePlayerName();
    void UpdateHealthText(float CurrentHealth, float MaxHealth);
};
#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "PDPlayerPortraitWidget.generated.h"

class USizeBox;
class APDPlayerState;
class APDPlayerController;

UCLASS()
class PROJECTDEFENSE_API UPDPlayerPortraitWidget : public UUserWidget
{
    GENERATED_BODY()

protected:
    virtual void NativeConstruct() override;
    virtual void NativeDestruct() override;

    UPROPERTY(meta = (BindWidget))
    TObjectPtr<USizeBox> SizeBox_HealthOverlay;

    UPROPERTY()
    TObjectPtr<APDPlayerState> PDPlayerState;

    UPROPERTY()
    TObjectPtr<APDPlayerController> PDPlayerController;

protected:
    void InitializePlayerState();

    UFUNCTION()
    void HandleHealthChanged(float CurrentHealth, float MaxHealth);

    void UpdateHealth(float CurrentHealth, float MaxHealth);
};
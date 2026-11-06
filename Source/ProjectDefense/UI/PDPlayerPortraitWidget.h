#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "PDPlayerPortraitWidget.generated.h"

class USizeBox;
class APDPlayerState;

UCLASS()
class PROJECTDEFENSE_API UPDPlayerPortraitWidget : public UUserWidget
{
    GENERATED_BODY()

public:
    void SetPlayerState(APDPlayerState* InPlayerState);

protected:
    virtual void NativeDestruct() override;

    UPROPERTY(meta = (BindWidget))
    TObjectPtr<USizeBox> SizeBox_HealthOverlay;

    UPROPERTY()
    TObjectPtr<APDPlayerState> PDPlayerState;

    UFUNCTION()
    void HandleHealthChanged(float CurrentHealth, float MaxHealth);

    void UpdateHealth(float CurrentHealth, float MaxHealth);
};
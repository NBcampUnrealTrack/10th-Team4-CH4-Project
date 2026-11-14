#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "PDAmmoInfoWidget.generated.h"

class UTextBlock;
class UProgressBar;
class APDPlayerState;
class APDPlayerCharacter;
class UPDInventoryComponent;
class UPDWeaponComponent;

UCLASS()
class PROJECTDEFENSE_API UPDAmmoInfoWidget : public UUserWidget
{
    GENERATED_BODY()

protected:
    virtual void NativeConstruct() override;
    virtual void NativeDestruct() override;
    virtual void NativeTick(const FGeometry& MyGeometry,float InDeltaTime) override;

private:
    void InitializePlayerState();
    void RefreshAmmoUI();

    UFUNCTION()
    void OnInventoryChanged();

    UFUNCTION()
    void OnMagazineAmmoChanged();

protected:
    // 현재 탄창 탄약
    UPROPERTY(meta = (BindWidget))
    TObjectPtr<UTextBlock> Text_CurrentAmmo;

    // 예비 탄약
    UPROPERTY(meta = (BindWidget))
    TObjectPtr<UTextBlock> Text_ReserveAmmo;

    // 재장전 진행 바
    UPROPERTY(meta = (BindWidget))
    TObjectPtr<UProgressBar> ProgressBar_Reload;

private:
    UPROPERTY()
    TObjectPtr<APDPlayerState> PDPlayerState;

    UPROPERTY()
    TObjectPtr<UPDInventoryComponent> PDInventory;

    UPROPERTY()
    TObjectPtr<UPDWeaponComponent> PDWeaponComponent;

    UPROPERTY()
    TObjectPtr<APDPlayerCharacter> PDPlayerCharacter;
};

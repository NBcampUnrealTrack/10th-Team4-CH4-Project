#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "PDHealPotionWidget.generated.h"

class UImage;
class UTextBlock;
class APDPlayerState;
class UPDInventoryComponent;

UCLASS()
class PROJECTDEFENSE_API UPDHealPotionWidget : public UUserWidget
{
	GENERATED_BODY()

protected:
	virtual void NativeConstruct() override;
	virtual void NativeDestruct() override;

private:
	void InitializePlayerState();
	void RefreshHealPotionUI();

	UFUNCTION()
	void OnHealthChanged(float CurrentHealth, float MaxHealth);

	UFUNCTION()
	void OnDeathChanged(bool bIsDead);

	UFUNCTION()
	void OnInventoryChanged();

protected:
	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UImage> Img_HealPotion;

	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UTextBlock> Text_HealPotionKey;

	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UTextBlock> Text_HealPotionCount;

private:
	UPROPERTY()
	TObjectPtr<APDPlayerState> PDPlayerState;

	UPROPERTY()
	TObjectPtr<UPDInventoryComponent> PDInventory;

	static const FName HealPotionId;
};

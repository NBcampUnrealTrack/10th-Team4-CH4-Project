#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "PDMortarSkillWidget.generated.h"

class UImage;
class UTextBlock;
class ABunker;
class AMortar;
class APDGameStateBase;

UCLASS()
class PROJECTDEFENSE_API UPDMortarSkillWidget : public UUserWidget
{
	GENERATED_BODY()

protected:
	virtual void NativeConstruct() override;
	virtual void NativeDestruct() override;

private:
	void InitializeMortar();

	void RefreshMortarUI();

	void UpdateCooldownUI();

	void OnMortarInstalled();

	void OnInstalledMortarChanged();

	void OnMortarStateChanged();

private:
	FTimerHandle CooldownTimerHandle;

protected:
	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UImage> Image_MortarIcon;

	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UTextBlock> Text_Cooldown;

	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UTextBlock> Text_MortalAmmoCount;

	UPROPERTY()
	TObjectPtr<APDGameStateBase> PDGameState;

	UPROPERTY()
	TObjectPtr<ABunker> Bunker;

	UPROPERTY()
	TObjectPtr<AMortar> Mortar;
};

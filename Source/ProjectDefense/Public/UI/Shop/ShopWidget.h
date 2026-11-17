// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "Context/ItemContext.h" 
#include "ShopWidget.generated.h"

DECLARE_MULTICAST_DELEGATE_OneParam(FOnItemWidgetClicked, FName)

class UUniformGridPanel;
class UItemWidget;

/**
 * 
 */
UCLASS()
class PROJECTDEFENSE_API UShopWidget : public UUserWidget
{
	GENERATED_BODY()

public:
	FOnItemWidgetClicked OnItemWidgetClicked;

public:
	void DrawItemShopGrid(const UDataTable* InItemShopTable);
	
protected:
	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UUniformGridPanel> WeaponGridBox;

	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UUniformGridPanel> ConsumeGridBox;

	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UUniformGridPanel> BunkerStatGridBox;

	UPROPERTY(EditDefaultsOnly)
	TSubclassOf<UItemWidget> ItemWidgetClass;

	FDelegateHandle ItemWidgetClickHandle;

	FDelegateHandle MortarInstallHandle;

protected:
	virtual void NativeConstruct() override;

	virtual void NativeDestruct() override;

protected:
	UFUNCTION()
	void Rep_OnItemWidgetClicked(FName ItemId);

	UFUNCTION()
	void RefreshShopItemList();

	void MakeEmptySlot(UUniformGridPanel* UniformGridPanel);

protected:
	TArray<FShopItemData*> AllShopItemData;
};

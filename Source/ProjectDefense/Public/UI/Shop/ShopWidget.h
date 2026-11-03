// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "ShopWidget.generated.h"

DECLARE_MULTICAST_DELEGATE_OneParam(FOnItemWidgetClicked, FName)

class UUniformGridPanel;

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

	FDelegateHandle ItemWidgetClickHandle;

protected:
	UFUNCTION()
	void Rep_OnItemWidgetClicked(FName ItemId);
};

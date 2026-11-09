// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "UObject/NoExportTypes.h"
#include "ShopPresenter.generated.h"

DECLARE_MULTICAST_DELEGATE_OneParam(FOnItemWidgetClicked, FName)

class UShopWidget;

/**
 * 
 */
UCLASS(Blueprintable, BlueprintType)
class PROJECTDEFENSE_API UShopPresenter : public UObject
{
	GENERATED_BODY()

public:
	FOnItemWidgetClicked OnItemWidgetClicked;
	
public:
	void DoInitialize(APlayerController* InPlayerController);

	void OpenShop();
	void CloseShop();

	bool IsShopOpen();

protected:

	UPROPERTY()
	TObjectPtr<APlayerController> OwnerController;

	UPROPERTY()
	TObjectPtr<UShopWidget> ShopWidget;

	UPROPERTY(EditDefaultsOnly)
	TSubclassOf<UShopWidget> ShopWidgetClass;

	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	TObjectPtr<UDataTable> ShopItemDataTable;

protected:
	UFUNCTION()
	void OnRep_OnItemWidgetClicked(FName ItemId);

};

// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "UObject/NoExportTypes.h"
#include "ShopPresenter.generated.h"

class UUserWidget;

/**
 * 
 */
UCLASS()
class PROJECTDEFENSE_API UShopPresenter : public UObject
{
	GENERATED_BODY()
	
public:
	void Initialize(APlayerController* InPlayerController);

	void OpenShop();
	void CloseShop();

protected:

	UPROPERTY()
	TObjectPtr<APlayerController> OwnerController;

	UPROPERTY()
	TObjectPtr<UUserWidget> ShopWidget;

	UPROPERTY(EditDefaultsOnly)
	TSubclassOf<UUserWidget> ShopWidgetClass;

};

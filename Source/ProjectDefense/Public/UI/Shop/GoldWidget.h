// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "GoldWidget.generated.h"

class UTextBlock;

/**
 * 
 */
UCLASS()
class PROJECTDEFENSE_API UGoldWidget : public UUserWidget
{
	GENERATED_BODY()

protected:
	virtual void NativeConstruct() override;
	virtual void NativeDestruct() override;

protected:
	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UTextBlock> GoldTextBlock;

	UPROPERTY(EditAnywhere)
	FText DisplayFormat;

	FDelegateHandle OnGoldChanged;
	
protected:
	UFUNCTION()
	void SetGoldText(int32 InGold);
};

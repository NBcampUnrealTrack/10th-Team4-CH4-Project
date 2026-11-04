// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "Context/ItemContext.h"
#include "ItemWidget.generated.h"

DECLARE_MULTICAST_DELEGATE_OneParam(FOnItemClicked, FName)

class USizeBox;
class UTextBlock;
class UImage;
struct FStreamableHandle;

UENUM()
enum class EWidgetState : uint8
{
	NotSet
	, ConstructSet
	, ItemDataSet
};

/**
 * 
 */
UCLASS()
class PROJECTDEFENSE_API UItemWidget : public UUserWidget
{
	GENERATED_BODY()

public:
	FOnItemClicked OnItemClicked;

public:

	void SetShopItemData(const FShopItemData& InShopItemData);

	void DoInitialize();

protected:
	virtual void NativeConstruct() override;

	virtual FReply NativeOnMouseButtonDown(const FGeometry& InGeometry, const FPointerEvent& InMouseEvent) override;
protected:
	UPROPERTY(meta = (BindWidget))
	TObjectPtr<USizeBox> ItemSizeBox;

	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UTextBlock> ItemNameTextBlock;

	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UTextBlock> PriceTextBlock;

	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UImage> ItemImage;

	FShopItemData ShopItemData;

	EWidgetState WidgetState = EWidgetState::NotSet;

protected:
	void AsyncLoadImage(const TSoftObjectPtr<UTexture2D> SoftItemImage);
};

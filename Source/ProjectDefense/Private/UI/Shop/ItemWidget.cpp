// Fill out your copyright notice in the Description page of Project Settings.


#include "UI/Shop/ItemWidget.h"

#include "Components/SizeBox.h"
#include "Components/TextBlock.h"
#include "Components/Image.h"

void UItemWidget::DoInitialize(FShopItemData InShopItemData)
{
	ShopItemData = InShopItemData;

	ItemNameTextBlock->SetText(ShopItemData.ItemName);
	PriceTextBlock->SetText(FText::FromString(FString::Printf(TEXT("%d Gold"), ShopItemData.Price)));
	//ItemImage->SetBrushFromTexture
}

FReply UItemWidget::NativeOnMouseButtonDown(const FGeometry& InGeometry, const FPointerEvent& InMouseEvent)
{
	if (InMouseEvent.GetEffectingButton() == EKeys::LeftMouseButton) {
		OnItemClicked.Broadcast(ShopItemData.ItemId);
	}

	return Super::NativeOnMouseButtonDown(InGeometry, InMouseEvent);
}

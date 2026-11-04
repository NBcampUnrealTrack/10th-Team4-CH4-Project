// Fill out your copyright notice in the Description page of Project Settings.


#include "UI/Shop/ItemWidget.h"

#include "Components/SizeBox.h"
#include "Components/TextBlock.h"
#include "Components/Image.h"

#include "Engine/AssetManager.h"
#include "Engine/StreamableManager.h"

void UItemWidget::DoInitialize(const FShopItemData& InShopItemData)
{
	ShopItemData = InShopItemData;

	ItemNameTextBlock->SetText(ShopItemData.ItemName);
	PriceTextBlock->SetText(FText::FromString(FString::Printf(TEXT("%d Gold"), ShopItemData.Price)));
	AsyncLoadImage(InShopItemData.ItemImage);
}

FReply UItemWidget::NativeOnMouseButtonDown(const FGeometry& InGeometry, const FPointerEvent& InMouseEvent)
{
	if (InMouseEvent.GetEffectingButton() == EKeys::LeftMouseButton) {
		OnItemClicked.Broadcast(ShopItemData.ItemId);
	}

	return Super::NativeOnMouseButtonDown(InGeometry, InMouseEvent);
}

void UItemWidget::AsyncLoadImage(const TSoftObjectPtr<UTexture2D> SoftItemImage)
{
	if (!ItemImage || SoftItemImage.IsNull()) {
		return;
	}

    FStreamableManager& ImageLoadStreamable = UAssetManager::GetStreamableManager();

    ImageLoadStreamable.RequestAsyncLoad(
        SoftItemImage.ToSoftObjectPath(),

        FStreamableDelegate::CreateWeakLambda(
            this,
            [this, SoftItemImage]()
            {
                UTexture2D* LoadedImage = SoftItemImage.Get();

                if (IsValid(LoadedImage) && IsValid(ItemImage))
                {
                    ItemImage->SetBrushFromTexture(
                        LoadedImage,
                        false
                    );
                }
            }
        )
    );
}

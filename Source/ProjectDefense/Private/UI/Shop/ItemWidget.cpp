// Fill out your copyright notice in the Description page of Project Settings.


#include "UI/Shop/ItemWidget.h"

#include "Components/SizeBox.h"
#include "Components/TextBlock.h"
#include "Components/Image.h"

#include "Engine/AssetManager.h"
#include "Engine/StreamableManager.h"

#include "Player/PlayerState/PDPlayerState.h"

void UItemWidget::SetShopItemData(const FShopItemData& InShopItemData)
{
    ShopItemData = InShopItemData;
    if (WidgetState == EWidgetState::ConstructSet) {
        DoInitialize();
    }
    else {
        WidgetState = EWidgetState::ItemDataSet;
    }
}

void UItemWidget::DoInitialize()
{
    if (IsValid(ItemNameTextBlock)) {
        ItemNameTextBlock->SetText(ShopItemData.ItemName);
    }
    else {
        UE_LOG(LogTemp, Error, TEXT("UShopWidget::DoInitialize // ItemNameTextBlock is Null"));
    }
    if (IsValid(PriceTextBlock)) {
        if (ShopItemData.ItemType == EShopItemType::Weapon) {
            APDPlayerState* PDPS = GetOwningPlayerState<APDPlayerState>();
            if (IsValid(PDPS)) {
                if (PDPS->GetOwnedWeaponIds().Find(ShopItemData.ItemId) == INDEX_NONE) {
                    PriceTextBlock->SetText(FText::FromString(FString::Printf(TEXT("%d Gold"), ShopItemData.Price)));
                }
                else {
                    PriceTextBlock->SetText(FText::FromString(TEXT("무기 교체")));
                }
            }
            else {
                UE_LOG(LogTemp, Error, TEXT("UShopWidget::DoInitialize // APDPlayerState is Null"));
            }
        }
        else {
            PriceTextBlock->SetText(FText::FromString(FString::Printf(TEXT("%d Gold"), ShopItemData.Price)));
        }
    }
    else {
        UE_LOG(LogTemp, Error, TEXT("UShopWidget::DoInitialize // PriceTextBlock is Null"));
    }
	AsyncLoadImage(ShopItemData.ItemImage);
}

void UItemWidget::NativeConstruct()
{
    Super::NativeConstruct();

    if (WidgetState == EWidgetState::ItemDataSet) {
        DoInitialize();
    }
    else {
        WidgetState = EWidgetState::ConstructSet;
    }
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

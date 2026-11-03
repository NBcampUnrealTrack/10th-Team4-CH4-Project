// Fill out your copyright notice in the Description page of Project Settings.


#include "UI/Shop/ShopWidget.h"

#include "Components/UniformGridPanel.h"
#include "Components/UniformGridSlot.h"

#include "Context/ItemContext.h"
#include "UI/Shop/ItemWidget.h"

void UShopWidget::DrawItemShopGrid(const UDataTable* InItemShopTable)
{
	if (!InItemShopTable) {
		UE_LOG(LogTemp, Error, TEXT("UShopWidget::DrawItemShopGrid // InItemShopTable is Null"));
		return;
	}

	if (InItemShopTable->RowStruct != FShopItemData::StaticStruct()) {
		UE_LOG(LogTemp, Error, TEXT("UShopWidget::DrawItemShopGrid // InItemShopTable is Not FShopItemData"));
		return;
	}

	TArray<FShopItemData*> AllShopItemData;
	InItemShopTable->GetAllRows<FShopItemData>(TEXT("UShopWidget::DrawItemShopGrid // Table Search"), AllShopItemData);

	WeaponGridBox->ClearChildren();
	ConsumeGridBox->ClearChildren();

	for (const FShopItemData* ShopItemData : AllShopItemData) {
		if (!ShopItemData) continue;

		UItemWidget* NewItemWidget = CreateWidget<UItemWidget>(this);
		NewItemWidget->DoInitialize(*ShopItemData);
		NewItemWidget->OnItemClicked.AddUObject(this, &UShopWidget::Rep_OnItemWidgetClicked);

		if (ShopItemData->ItemType == EShopItemType::Weapon) {
			int32 Index = WeaponGridBox->GetChildrenCount();
			int32 Row = Index / 3;
			int32 Col = Index % 3;
			UUniformGridSlot* ItemSlot = WeaponGridBox->AddChildToUniformGrid(
				NewItemWidget,
				Row,
				Col
			);
			ItemSlot->SetHorizontalAlignment(HAlign_Center);
			ItemSlot->SetVerticalAlignment(VAlign_Center);
		}
		else {
			int32 Index = ConsumeGridBox->GetChildrenCount();
			int32 Row = Index / 3;
			int32 Col = Index % 3;
			UUniformGridSlot* ItemSlot = ConsumeGridBox->AddChildToUniformGrid(
				NewItemWidget,
				Row,
				Col
			);
			ItemSlot->SetHorizontalAlignment(HAlign_Center);
			ItemSlot->SetVerticalAlignment(VAlign_Center);
		}
		
	}
}

void UShopWidget::Rep_OnItemWidgetClicked(FName ItemId)
{
	OnItemWidgetClicked.Broadcast(ItemId);
}

// Fill out your copyright notice in the Description page of Project Settings.


#include "UI/Shop/ShopWidget.h"

#include "Components/UniformGridPanel.h"
#include "Components/UniformGridSlot.h"
#include "Components/SizeBox.h"

#include "UI/Shop/ItemWidget.h"
#include "Player/PlayerState/PDPlayerState.h"
#include "Core/GameStateBase/PDGameStateBase.h"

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

	if (!ItemWidgetClass) {
		UE_LOG(LogTemp, Error, TEXT("UShopWidget::DrawItemShopGrid // ItemWidgetClass is Null"));
		return;
	}

	InItemShopTable->GetAllRows<FShopItemData>(TEXT("UShopWidget::DrawItemShopGrid // Table Search"), AllShopItemData);
	RefreshShopItemList();
}

void UShopWidget::NativeConstruct()
{
	Super::NativeConstruct();

	APDPlayerState* PDPS = GetOwningPlayerState<APDPlayerState>();
	if (IsValid(PDPS)) {
		PDPS->OnWeaponChanged.AddDynamic(this, &UShopWidget::RefreshShopItemList);
	}
	else {
		UE_LOG(LogTemp, Error, TEXT("UShopWidget::NativeConstruct // APDPlayerState is Null"));
	}

	APDGameStateBase* PDGS = GetWorld()->GetGameState<APDGameStateBase>();
	if (IsValid(PDGS)) {
		MortarInstallHandle = PDGS->OnMortarInstalled.AddUObject(this, &UShopWidget::RefreshShopItemList);
	}
	else {
		UE_LOG(LogTemp, Error, TEXT("UShopWidget::NativeConstruct // APDGameStateBase is Null"));
	}
}

void UShopWidget::NativeDestruct()
{
	Super::NativeDestruct();

	APDPlayerState* PDPS = GetOwningPlayerState<APDPlayerState>();
	if (IsValid(PDPS)) {
		PDPS->OnWeaponChanged.RemoveDynamic(this, &UShopWidget::RefreshShopItemList);
	}
	else {
		UE_LOG(LogTemp, Error, TEXT("UShopWidget::NativeDestruct // APDPlayerState is Null"));
	}

	APDGameStateBase* PDGS = GetWorld()->GetGameState<APDGameStateBase>();
	if (IsValid(PDGS)) {
		PDGS->OnMortarInstalled.Remove(MortarInstallHandle);
	}
	else {
		UE_LOG(LogTemp, Error, TEXT("UShopWidget::NativeDestruct // APDGameStateBase is Null"));
	}

	
}

void UShopWidget::Rep_OnItemWidgetClicked(FName ItemId)
{
	OnItemWidgetClicked.Broadcast(ItemId);
}

void UShopWidget::RefreshShopItemList()
{
	APDPlayerState* PDPS = GetOwningPlayerState<APDPlayerState>();
	if (!IsValid(PDPS)) {
		UE_LOG(LogTemp, Error, TEXT("UShopWidget::RefreshShopItemList // APDPlayerState is Null"));
		return;
	}

	APDGameStateBase* PDGS = GetWorld()->GetGameState<APDGameStateBase>();
	if (!IsValid(PDGS)) {
		UE_LOG(LogTemp, Error, TEXT("UShopWidget::RefreshShopItemList // APDGameStateBase is Null"));
		return;
	}


	FName OnHandWeaponIds = PDPS->GetPrimaryWeaponId();
	WeaponGridBox->ClearChildren();
	ConsumeGridBox->ClearChildren();
	BunkerStatGridBox->ClearChildren();

	for (const FShopItemData* ShopItemData : AllShopItemData) {
		if (!ShopItemData) continue;

		UItemWidget* NewItemWidget = CreateWidget<UItemWidget>(this, ItemWidgetClass);
		NewItemWidget->SetShopItemData(*ShopItemData);
		NewItemWidget->OnItemClicked.AddUObject(this, &UShopWidget::Rep_OnItemWidgetClicked);


		if (ShopItemData->ItemType == EShopItemType::Weapon) {
			if (ShopItemData->ItemId.IsEqual(OnHandWeaponIds)) {
				continue;
			}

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
		else if (ShopItemData->ItemType == EShopItemType::Stat) {
			if (ShopItemData->BunkerStatType == EBunkerStatType::Mortar && PDGS->HasMortarInstalled()) {
				continue;
			}

			int32 Index = BunkerStatGridBox->GetChildrenCount();
			int32 Row = Index / 3;
			int32 Col = Index % 3;
			UUniformGridSlot* ItemSlot = BunkerStatGridBox->AddChildToUniformGrid(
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

	MakeEmptySlot(WeaponGridBox);
	MakeEmptySlot(ConsumeGridBox);
	MakeEmptySlot(BunkerStatGridBox);
}

void UShopWidget::MakeEmptySlot(UUniformGridPanel* UniformGridPanel)
{
	if (!IsValid(UniformGridPanel)) return;

	int32 UniformGridPanelRemainCount = 3 - (UniformGridPanel->GetChildrenCount() % 3);

	if (UniformGridPanelRemainCount != 3)
	{
		for (int32 i = 0; i < UniformGridPanelRemainCount; ++i)
		{
			USizeBox* EmptyWidget = NewObject<USizeBox>(this);

			UniformGridPanel->AddChildToUniformGrid(
				EmptyWidget,
				UniformGridPanel->GetChildrenCount() / 3,
				UniformGridPanel->GetChildrenCount() % 3
			);
		}
	}
}

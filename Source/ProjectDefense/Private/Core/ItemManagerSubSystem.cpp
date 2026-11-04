// Fill out your copyright notice in the Description page of Project Settings.


#include "Core/ItemManagerSubSystem.h"

#include "DataTableUtils.h"

const UDataTable* UItemManagerSubSystem::GetShopItemDataTable() const
{
	return ShopItemDataTable;
}

const FShopItemData* UItemManagerSubSystem::GetItemData(FName ItemID) const
{
	if (IsValid(ShopItemDataTable) == false) {
		return nullptr;
	}

	FString FailString = FString::Printf(TEXT("UItemManagerSubSystem::GetItemData // FailString // ItemId %s"), *ItemID.ToString());
	FShopItemData* TargetRow = ShopItemDataTable->FindRow<FShopItemData>(ItemID, FailString);

	if (TargetRow) {
		return TargetRow;
	}
	else {
		UE_LOG(LogTemp, Error, TEXT("UItemManagerSubSystem::GetItemData // Can not find // ItemId %s"), *ItemID.ToString());
		return nullptr;
	}
}

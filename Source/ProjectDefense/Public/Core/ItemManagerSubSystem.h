// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "Subsystems/GameInstanceSubsystem.h"
#include "Context/ItemContext.h"
#include "ItemManagerSubSystem.generated.h"

/**
 * 
 */
UCLASS(Blueprintable, BlueprintType)
class PROJECTDEFENSE_API UItemManagerSubSystem : public UGameInstanceSubsystem
{
	GENERATED_BODY()
	
public:
	const UDataTable* GetShopItemDataTable() const;

	const FShopItemData* GetItemData(FName ItemID) const;

protected:
	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	TObjectPtr<UDataTable> ShopItemDataTable;
};

// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "Subsystems/GameInstanceSubsystem.h"
#include "ItemManagerSubSystem.generated.h"

UENUM(BlueprintType)
enum class EShopItemType : uint8
{
	Weapon,
	Consume
};

USTRUCT(BlueprintType)
struct FShopItemData : public FTableRowBase
{
	GENERATED_BODY()

	FShopItemData() {};

	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	FName ItemId;

	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	FText ItemName = FText::FromString("");

	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	int32 Price = 0;

	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	EShopItemType ItemType = EShopItemType::Weapon;

	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	TSubclassOf<AActor> ItemClass;
};

/**
 * 
 */
UCLASS()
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

// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "ItemContext.generated.h"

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
	TSoftObjectPtr<UTexture2D> ItemImage = nullptr;

	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	EShopItemType ItemType = EShopItemType::Weapon;
};

USTRUCT(BlueprintType)
struct FWeaponeSpec : public FTableRowBase
{
	GENERATED_BODY()

	FWeaponeSpec() {};

	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	FName ItemId;

	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	int32 Damage = 0;

	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	int32 MagazineSize = 0;
};

USTRUCT(BlueprintType)
struct FConsumeSpec : public FTableRowBase
{
	GENERATED_BODY()

	FConsumeSpec() {};

	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	FName ItemId;

	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	int32 Amount = 0;
};

/**
 * 
 */
class PROJECTDEFENSE_API ItemContext
{
public:
	ItemContext();
	~ItemContext();
};

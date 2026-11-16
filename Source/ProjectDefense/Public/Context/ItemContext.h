// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "Player/Weapon/PDWeaponTypes.h"
#include "Actor/Weapon/WeaponBase.h"
#include "ItemContext.generated.h"

UENUM(BlueprintType)
enum class EShopItemType : uint8
{
	Stat,
	Weapon,
	Consume,
	Bullet
};

UENUM(BlueprintType)
enum class EBunkerStatType : uint8
{
	None,
	Hp,
	Defense,
	Repair,
	Mortar,
	MortarAmmo,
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

	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	int32 Amount = 0;

	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	EWeaponType WeaponType = EWeaponType::None;

	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	TSubclassOf<AWeaponBase> WeaponeActor = nullptr;

	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	EBunkerStatType BunkerStatType = EBunkerStatType::None;

};

USTRUCT(BlueprintType)
struct FWeaponData : public FTableRowBase
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	FName ItemId = NAME_None;

	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	EWeaponType WeaponType = EWeaponType::None;

	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	TSubclassOf<AWeaponBase> WeaponActor = nullptr;

	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	float Damage = 0.f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	float Range = 0.f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	float FireRate = 0.f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	int32 Pellet = 1;

	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	int32 MaxMagazineSize = 0;

	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	float ReloadTime = 0.f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	FName AmmoId = NAME_None;
};

// 무기별 런타임 데이터
USTRUCT(BlueprintType)
struct FWeaponRuntimeData
{
	GENERATED_BODY()

	// 현재 탄창에 남은 탄약
	UPROPERTY()
	int32 CurrentMagazineSize = 0;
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

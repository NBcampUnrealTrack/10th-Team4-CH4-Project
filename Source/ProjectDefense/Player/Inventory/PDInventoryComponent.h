#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "PDInventoryComponent.generated.h"

// 인벤토리 변경 알림
DECLARE_DYNAMIC_MULTICAST_DELEGATE(FOnInventoryChanged);

// 스택 데이터
USTRUCT(BlueprintType)
struct FInventoryItemStack
{
    GENERATED_BODY()

    UPROPERTY()
    FName ItemId = NAME_None;

    UPROPERTY()
    int32 Amount = 0;
};

UCLASS(ClassGroup = (Custom), meta = (BlueprintSpawnableComponent))
class PROJECTDEFENSE_API UPDInventoryComponent : public UActorComponent
{
    GENERATED_BODY()

public:
    UPDInventoryComponent();

    // 무기
    bool AddWeapon(FName WeaponId);
    bool RemoveWeapon(FName WeaponId);
    bool HasWeapon(FName WeaponId) const;
    const TArray<FName>& GetOwnedWeaponIds() const { return OwnedWeaponIds; }

    // 소모품
    bool AddConsumeItem(FName ItemId, int32 Amount);
    bool UseConsumeItem(FName ItemId, int32 Amount);
    int32 GetConsumeItemCount(FName ItemId) const;

    // 탄약
    bool AddAmmo(FName AmmoId, int32 Amount);
    bool UseAmmo(FName AmmoId, int32 Amount);
    int32 GetAmmoCount(FName AmmoId) const;

    // 인벤토리 변경 알림
    UPROPERTY(BlueprintAssignable, Category = "Inventory")
    FOnInventoryChanged OnInventoryChanged;

protected:
    virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;

    UFUNCTION()
    void OnRep_OwnedWeaponIds();

    UFUNCTION()
    void OnRep_ConsumeItems();

    UFUNCTION()
    void OnRep_AmmoItems();

protected:
    // 보유 무기 목록
    UPROPERTY(ReplicatedUsing = OnRep_OwnedWeaponIds)
    TArray<FName> OwnedWeaponIds;

    // 보유 소모품 목록
    UPROPERTY(ReplicatedUsing = OnRep_ConsumeItems)
    TArray<FInventoryItemStack> ConsumeItems;

    // 보유 탄약 목록
    UPROPERTY(ReplicatedUsing = OnRep_AmmoItems)
    TArray<FInventoryItemStack> AmmoItems;
};

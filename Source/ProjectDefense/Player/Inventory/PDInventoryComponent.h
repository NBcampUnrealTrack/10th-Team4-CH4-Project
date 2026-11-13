#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "PDInventoryComponent.generated.h"

// 인벤토리 변경 알림
DECLARE_DYNAMIC_MULTICAST_DELEGATE(FOnInventoryChanged);

// 소모품 데이터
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

    // 무기 추가
    bool AddWeapon(FName WeaponId);

    // 무기 제거
    bool RemoveWeapon(FName WeaponId);

    // 무기 보유 여부 확인
    bool HasWeapon(FName WeaponId) const;

    // 보유 무기 목록 반환
    const TArray<FName>& GetOwnedWeaponIds() const { return OwnedWeaponIds; }

    // 소모품 추가
    bool AddConsumeItem(FName ItemId, int32 Amount);

    // 소모품 사용
    bool UseConsumeItem(FName ItemId, int32 Amount);

    // 소모품 보유 수량 조회
    int32 GetConsumeItemCount(FName ItemId) const;

    // 인벤토리 변경 알림
    UPROPERTY(BlueprintAssignable, Category = "Inventory")
    FOnInventoryChanged OnInventoryChanged;

protected:
    virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;

    UFUNCTION()
    void OnRep_OwnedWeaponIds();

    UFUNCTION()
    void OnRep_ConsumeItems();

protected:
    // 보유 무기 목록
    UPROPERTY(ReplicatedUsing = OnRep_OwnedWeaponIds)
    TArray<FName> OwnedWeaponIds;

    // 보유 소모품 목록
    UPROPERTY(ReplicatedUsing = OnRep_ConsumeItems)
    TArray<FInventoryItemStack> ConsumeItems;
};

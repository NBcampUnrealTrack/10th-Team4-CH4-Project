#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "PDInventoryComponent.generated.h"

// 인벤토리 변경 알림
DECLARE_DYNAMIC_MULTICAST_DELEGATE(FOnInventoryChanged);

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

    // 인벤토리 변경 알림
    UPROPERTY(BlueprintAssignable, Category = "Inventory")
    FOnInventoryChanged OnInventoryChanged;

protected:
    virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;

    // 인벤토리 복제 알림
    UFUNCTION()
    void OnRep_OwnedWeaponIds();

protected:
    // 보유 무기 목록
    UPROPERTY(ReplicatedUsing = OnRep_OwnedWeaponIds)
    TArray<FName> OwnedWeaponIds;
};

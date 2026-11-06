#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "PDWeaponTypes.h"
#include "Context/ItemContext.h"
#include "PDWeaponComponent.generated.h"

class AActor;
class AWeaponBase;
class UDataTable;

UCLASS(ClassGroup = (Custom), meta = (BlueprintSpawnableComponent))
class PROJECTDEFENSE_API UPDWeaponComponent : public UActorComponent
{
    GENERATED_BODY()

public:
    UPDWeaponComponent();

    // 주무기 혹은 보조무기 장착
    void EquipWeapon(EWeaponSlot Slot);

    // 현재 장착 중인 무기 해제
    void UnequipCurrentWeapon();

    // 주무기 교체 (상점에서 사용)
    bool ReplacePrimaryWeapon(EWeaponType NewWeaponType, FName NewWeaponId);

    bool EquipDefaultPistol();

    void SetShopItemDataTable(UDataTable* InDataTable);

protected:
    class APDPlayerState* GetPDPlayerState() const;

    bool SpawnWeaponClass(TSubclassOf<AWeaponBase> WeaponClass, EWeaponType WeaponType);

    bool GetWeaponData(FName WeaponId, FShopItemData& OutWeaponData) const;

protected:
    // 현재 장착된 무기 액터
    UPROPERTY()
    TObjectPtr<AActor> CurrentWeaponActor;

    // 현재 장착된 무기 종류
    UPROPERTY()
    EWeaponType CurrentWeaponType = EWeaponType::None;

    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Player|Weapon")
    TSubclassOf<AWeaponBase> PistolWeaponClass;

    UPROPERTY()
    TObjectPtr<UDataTable> ShopItemDataTable;
};
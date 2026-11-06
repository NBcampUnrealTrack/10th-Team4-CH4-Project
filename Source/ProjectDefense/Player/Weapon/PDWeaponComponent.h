#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "PDWeaponTypes.h"
#include "PDWeaponComponent.generated.h"

class AActor;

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
    bool ReplacePrimaryWeapon(EWeaponType NewWeaponType);

protected:
    // 실제 무기 액터 생성
    bool SpawnWeapon(EWeaponType WeaponType);

    class APDPlayerState* GetPDPlayerState() const;

protected:
    // 현재 장착된 무기 액터
    UPROPERTY()
    TObjectPtr<AActor> CurrentWeaponActor;

    // 현재 장착된 무기 종류
    UPROPERTY()
    EWeaponType CurrentWeaponType = EWeaponType::None;
};
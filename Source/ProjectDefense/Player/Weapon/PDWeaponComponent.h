#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "PDWeaponTypes.h"
#include "Context/ItemContext.h"
#include "PDWeaponComponent.generated.h"

class AWeaponBase;
class UDataTable;
class APDPlayerState;

DECLARE_DYNAMIC_MULTICAST_DELEGATE(FOnMagazineAmmoChanged);

UCLASS(ClassGroup = (Custom), meta = (BlueprintSpawnableComponent))
class PROJECTDEFENSE_API UPDWeaponComponent : public UActorComponent
{
    GENERATED_BODY()

public:
    UPDWeaponComponent();

    virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;

    // 주무기 혹은 보조무기 장착
    void EquipWeapon(EWeaponSlot Slot);

    // 주무기 교체
    bool ReplacePrimaryWeapon(EWeaponType NewWeaponType, FName NewWeaponId);

    // 무기 데이터 테이블 설정
    void SetWeaponDataTable(UDataTable* InDataTable);

    // 현재 탄약 소비
    bool ConsumeAmmo(int32 Amount = 1);

    // 현재 무기 재장전
    bool ReloadMagazine();

    // 현재 장착한 무기의 탄약 ID
    FName GetCurrentAmmoId() const { return CurrentAmmoId; }

    // 현재 탄약 확인
    int32 GetCurrentMagazineSize() const;

    // 최대 탄약 확인
    int32 GetMaxMagazineSize() const;

    // 재장전 가능 여부 확인
    bool CanReload() const;

    // 현재 장착 무기 데이터 조회
    const FWeaponData& GetEquippedWeaponData() const { return EquippedWeaponData; }

    // 무기별 능력치
    float GetCurrentDamage() const;
    float GetCurrentRange() const;
    float GetCurrentFireInterval() const;
    int32 GetCurrentPellet() const;
    float GetCurrentReloadTime() const;

    // 무기 최초 구매 시 예비 탄약 지급
    bool AddInitialReserveAmmo(FName WeaponId);

    // 탄창 변경 알림
    UPROPERTY(BlueprintAssignable)
    FOnMagazineAmmoChanged OnMagazineAmmoChanged;

    // 현재 장착한 무기 액터
    AWeaponBase* GetCurrentWeaponActor() const { return CurrentWeaponActor; }

protected:
    APDPlayerState* GetPDPlayerState() const;

    // 무기 액터 생성 및 장착
    bool SpawnWeaponClass(TSubclassOf<AWeaponBase> WeaponClass, EWeaponType WeaponType);

    // 기존 무기 액터 제거
    void DestroyCurrentWeapon();

    // 무기 데이터 조회
    bool GetWeaponData(FName WeaponId, FWeaponData& OutWeaponData) const;

    // 장착할 무기의 데이터 및 런타임 상태 적용
    void ApplyWeaponData(FName WeaponId, const FWeaponData& WeaponData);

    UFUNCTION()
    void OnRep_CurrentMagazineSize();

    UFUNCTION()
    void OnRep_CurrentAmmoId();

protected:
    // 현재 장착한 무기 ID
    UPROPERTY()
    FName CurrentWeaponId = NAME_None;

    // 현재 장착된 무기 액터
    UPROPERTY()
    TObjectPtr<AWeaponBase> CurrentWeaponActor;

    // 현재 장착된 무기 종류
    UPROPERTY()
    EWeaponType CurrentWeaponType = EWeaponType::None;

    // 무기 데이터 테이블
    UPROPERTY()
    TObjectPtr<UDataTable> WeaponDataTable;

    // 현재 장착한 무기의 고정 성능 데이터
    UPROPERTY()
    FWeaponData EquippedWeaponData;

    // 무기별 런타임 데이터
    UPROPERTY()
    TMap<FName, FWeaponRuntimeData> WeaponRuntimeDataMap;

    UPROPERTY(ReplicatedUsing = OnRep_CurrentMagazineSize)
    int32 CurrentMagazineSize = 0;

    UPROPERTY(ReplicatedUsing = OnRep_CurrentAmmoId)
    FName CurrentAmmoId = NAME_None;
};
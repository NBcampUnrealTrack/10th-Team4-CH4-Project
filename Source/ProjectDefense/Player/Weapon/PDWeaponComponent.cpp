#include "PDWeaponComponent.h"

UPDWeaponComponent::UPDWeaponComponent()
{
    SetIsReplicatedByDefault(true);
}

void UPDWeaponComponent::EquipWeapon(EWeaponSlot Slot)
{
    // 현재 장착된 무기 해제
    UnequipCurrentWeapon();

    // 장착할 무기 결정
    EWeaponType WeaponTypeToEquip = EWeaponType::None;
    switch (Slot)
    {
    case EWeaponSlot::Primary:
        WeaponTypeToEquip = EWeaponType::AssaultRifle;

        break;

    case EWeaponSlot::Secondary:
        WeaponTypeToEquip = EWeaponType::Pistol;

        break;

    default:

        break;
    }

    // 무기 생성
    if (WeaponTypeToEquip != EWeaponType::None)
    {
        SpawnWeapon(WeaponTypeToEquip);
	}
}

void UPDWeaponComponent::UnequipCurrentWeapon()
{
    if (CurrentWeaponActor)
    {
        CurrentWeaponActor->Destroy();
        CurrentWeaponActor = nullptr;
        CurrentWeaponType = EWeaponType::None;
	}
}

void UPDWeaponComponent::ReplacePrimaryWeapon(EWeaponType NewWeaponType)
{
    if (CurrentWeaponType == EWeaponType::AssaultRifle)
    {
        UnequipCurrentWeapon();
        SpawnWeapon(NewWeaponType);
	}
}

void UPDWeaponComponent::SpawnWeapon(EWeaponType WeaponType)
{
    // 무기 액터 클래스 결정 (예시)
    TSubclassOf<AActor> WeaponClass = nullptr;
    switch (WeaponType)
    {
    case EWeaponType::AssaultRifle:
        WeaponClass = LoadClass<AActor>(nullptr, TEXT("/Game/Weapons/BP_AssaultRifle.BP_AssaultRifle_C"));
        break;
    case EWeaponType::Shotgun:
        WeaponClass = LoadClass<AActor>(nullptr, TEXT("/Game/Weapons/BP_Shotgun.BP_Shotgun_C"));
        break;
    case EWeaponType::SniperRifle:
        WeaponClass = LoadClass<AActor>(nullptr, TEXT("/Game/Weapons/BP_SniperRifle.BP_SniperRifle_C"));
        break;
    case EWeaponType::Pistol:
        WeaponClass = LoadClass<AActor>(nullptr, TEXT("/Game/Weapons/BP_Pistol.BP_Pistol_C"));
        break;
    default:
        break;
    }

    // 무기 액터 생성 (캐릭터의 오른손에 부착할 예정)
    if (WeaponClass)
    {
        FActorSpawnParameters SpawnParams;
        SpawnParams.Owner = GetOwner();
        SpawnParams.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
        CurrentWeaponActor = GetWorld()->SpawnActor<AActor>(WeaponClass, FVector::ZeroVector, FRotator::ZeroRotator, SpawnParams);
        CurrentWeaponType = WeaponType;
	}
}

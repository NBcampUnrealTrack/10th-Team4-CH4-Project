#include "PDWeaponComponent.h"
#include "Player/PlayerState/PDPlayerState.h"
#include "GameFramework/Pawn.h"

UPDWeaponComponent::UPDWeaponComponent()
{
    SetIsReplicatedByDefault(true);
}

void UPDWeaponComponent::EquipWeapon(EWeaponSlot Slot)
{
    if (!GetOwner() || !GetOwner()->HasAuthority())
    {
        return;
    }

    APDPlayerState* PDPlayerState = GetPDPlayerState();

    if (!PDPlayerState)
    {
        return;
    }

    // PlayerState에서 장착할 무기 종류 가져오기
    EWeaponType WeaponTypeToEquip = EWeaponType::None;
    switch (Slot)
    {
    case EWeaponSlot::Primary:
        WeaponTypeToEquip = PDPlayerState->GetPrimaryWeapon();
        break;

    case EWeaponSlot::Secondary:
        WeaponTypeToEquip = PDPlayerState->GetSecondaryWeapon();
        break;

    default:
        return;
    }

    // 보유하지 않은 무기라면 장착하지 않음
    if (WeaponTypeToEquip == EWeaponType::None)
    {
        return;
    }

    // 기존 무기 해제
    UnequipCurrentWeapon();

    // PlayerState의 현재 장착 슬롯 갱신
    PDPlayerState->SetEquippedWeaponSlot(Slot);

    // 새 무기 생성
    SpawnWeapon(WeaponTypeToEquip);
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
    if (CurrentWeaponType == EWeaponType::AssaultRifle) // 주무기 종류를 판별하는 별도 함수를 만들거나, enum을 검사하는 방식으로 수정
    {
        UnequipCurrentWeapon();
        SpawnWeapon(NewWeaponType);
	}
}

void UPDWeaponComponent::SpawnWeapon(EWeaponType WeaponType) // 서버에서 생성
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

APDPlayerState* UPDWeaponComponent::GetPDPlayerState() const
{
    APawn* OwnerPawn = Cast<APawn>(GetOwner());

    if (!OwnerPawn)
    {
        return nullptr;
    }

    return Cast<APDPlayerState>(OwnerPawn->GetPlayerState());
}

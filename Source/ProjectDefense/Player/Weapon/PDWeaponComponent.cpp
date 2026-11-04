#include "PDWeaponComponent.h"
#include "Player/PlayerState/PDPlayerState.h"
#include "GameFramework/Pawn.h"
#include "GameFramework/Character.h"
#include "Components/SkeletalMeshComponent.h"

UPDWeaponComponent::UPDWeaponComponent()
{
    SetIsReplicatedByDefault(true);
}

void UPDWeaponComponent::EquipWeapon(EWeaponSlot Slot)
{
    // 서버에서만 작동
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

    // 주무기를 보유하지 않았다면 장착하지 않음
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
	// 서버에서만 작동
    if (!GetOwner() || !GetOwner()->HasAuthority())
    {
        return;
    }

    if (CurrentWeaponActor)
    {
        CurrentWeaponActor->Destroy();
        CurrentWeaponActor = nullptr;
        CurrentWeaponType = EWeaponType::None;
	}
}

void UPDWeaponComponent::ReplacePrimaryWeapon(EWeaponType NewWeaponType)
{
    // 서버에서만 작동
    if (!GetOwner() || !GetOwner()->HasAuthority())
    {
        return;
    }

    APDPlayerState* PDPlayerState = GetPDPlayerState();

    if (!PDPlayerState)
    {
        return;
    }

    // PlayerState의 주무기 정보 변경
    PDPlayerState->SetPrimaryWeapon(NewWeaponType);

    // 현재 주무기를 장착 중이라면 새 무기로 교체
    if (PDPlayerState->GetEquippedWeaponSlot() == EWeaponSlot::Primary)
    {
        UnequipCurrentWeapon();
        SpawnWeapon(NewWeaponType);
    }
}

void UPDWeaponComponent::SpawnWeapon(EWeaponType WeaponType) // 서버에서 생성
{
	// 서버에서만 작동
    if (!GetOwner() || !GetOwner()->HasAuthority())
    {
        return;
    }

	// 무기 액터 클래스 결정 (예시) * 현재는 경로를 지정해서 스폰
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

    if (!WeaponClass)
    {
        UE_LOG(LogTemp, Warning, TEXT("WeaponClass is nullptr"));
        return;
    }

    // 캐릭터의 Skeletal Mesh 가져오기
    ACharacter* OwnerCharacter = Cast<ACharacter>(GetOwner());
    if (!OwnerCharacter)
    {
        return;
    }

    USkeletalMeshComponent* CharacterMesh = OwnerCharacter->GetMesh();
    if (!CharacterMesh)
    {
        return;
    }

    // 무기 액터 생성
    FActorSpawnParameters SpawnParams;
    SpawnParams.Owner = GetOwner();
    SpawnParams.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;

    AActor* SpawnedWeapon = GetWorld()->SpawnActor<AActor>(
        WeaponClass,
        CharacterMesh->GetSocketTransform(TEXT("WeaponSocket")),
        SpawnParams
    );

    if (!SpawnedWeapon)
    {
        return;
    }

    // Weapon Socket에 부착
    SpawnedWeapon->AttachToComponent(
        CharacterMesh,
        FAttachmentTransformRules::SnapToTargetNotIncludingScale,
        TEXT("WeaponSocket")
    );

    CurrentWeaponActor = SpawnedWeapon;
    CurrentWeaponType = WeaponType;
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

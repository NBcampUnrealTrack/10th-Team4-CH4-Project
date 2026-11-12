#include "PDWeaponComponent.h"
#include "Player/PlayerState/PDPlayerState.h"
#include "Player/Inventory/PDInventoryComponent.h"
#include "GameFramework/Pawn.h"
#include "GameFramework/Character.h"
#include "Components/SkeletalMeshComponent.h"
#include "Actor/Weapon/WeaponBase.h"
#include "Engine/DataTable.h"

UPDWeaponComponent::UPDWeaponComponent()
{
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

    // 장착할 무기 ID 결정
    FName WeaponId = NAME_None;

    switch (Slot)
    {
    case EWeaponSlot::Primary:
        WeaponId = PDPlayerState->GetPrimaryWeaponId();
        break;

    case EWeaponSlot::Secondary:
        WeaponId = PDPlayerState->GetSecondaryWeaponId();
        break;

    default:
        return;
    }

    if (WeaponId.IsNone())
    {
        return;
    }

    // 인벤토리 소유 여부 확인
    UPDInventoryComponent* Inventory = PDPlayerState->GetInventoryComponent();

    if (!Inventory || !Inventory->HasWeapon(WeaponId))
    {
        UE_LOG(LogTemp, Warning, TEXT("[Weapon] Player does not own weapon: %s"), *WeaponId.ToString());
        return;
    }

    // 무기 데이터 조회
    FWeaponData WeaponData;

    if (!GetWeaponData(WeaponId, WeaponData))
    {
        UE_LOG(LogTemp, Warning, TEXT("[Weapon] Failed to find weapon: %s"), *WeaponId.ToString());
        return;
    }

    // 슬롯과 무기 종류 검증
    const bool bIsValidWeaponType =
        (Slot == EWeaponSlot::Primary && WeaponData.WeaponType != EWeaponType::None && WeaponData.WeaponType != EWeaponType::Pistol)
        ||
        (Slot == EWeaponSlot::Secondary && WeaponData.WeaponType == EWeaponType::Pistol);

    if (!bIsValidWeaponType)
    {
        UE_LOG(LogTemp, Warning, TEXT("[Weapon] Invalid weapon type for slot: %s"), *WeaponId.ToString());
        return;
    }

    // 무기 생성 및 장착
    if (SpawnWeaponClass(WeaponData.WeaponActor, WeaponData.WeaponType))
    {
        PDPlayerState->SetEquippedWeaponSlot(Slot);
    }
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
    }

    CurrentWeaponType = EWeaponType::None;
}

bool UPDWeaponComponent::ReplacePrimaryWeapon(EWeaponType NewWeaponType, FName NewWeaponId)
{
    // 서버에서만 작동
    if (!GetOwner() || !GetOwner()->HasAuthority())
    {
        return false;
    }

    APDPlayerState* PDPlayerState = GetPDPlayerState();

    if (!PDPlayerState)
    {
        return false;
    }

    // 주무기 종류 검증
    if (NewWeaponType != EWeaponType::AssaultRifle &&
        NewWeaponType != EWeaponType::Shotgun &&
        NewWeaponType != EWeaponType::SniperRifle)
    {
        return false;
    }

    // 무기 데이터 조회
    FWeaponData WeaponData;

    if (!GetWeaponData(NewWeaponId, WeaponData))
    {
        return false;
    }

    if (WeaponData.WeaponType != NewWeaponType)
    {
        return false;
    }

    // 현재 주무기를 장착 중이라면 새 무기 생성
    if (PDPlayerState->GetEquippedWeaponSlot() == EWeaponSlot::Primary)
    {
        if (!SpawnWeaponClass(WeaponData.WeaponActor, NewWeaponType))
        {
            return false;
        }
    }

    // PlayerState의 주무기 정보 갱신
    PDPlayerState->SetPrimaryWeapon(NewWeaponType, NewWeaponId);

    return true;
}

void UPDWeaponComponent::SetWeaponDataTable(UDataTable* InDataTable)
{
    if (!GetOwner() || !GetOwner()->HasAuthority())
    {
        return;
    }

    WeaponDataTable = InDataTable;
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

bool UPDWeaponComponent::SpawnWeaponClass(TSubclassOf<AWeaponBase> WeaponClass, EWeaponType WeaponType)
{
    // 서버에서만 작동
    if (!GetOwner() || !GetOwner()->HasAuthority() || !WeaponClass)
    {
        return false;
    }

    ACharacter* OwnerCharacter = Cast<ACharacter>(GetOwner());

    if (!OwnerCharacter)
    {
        return false;
    }

    USkeletalMeshComponent* CharacterMesh = OwnerCharacter->GetMesh();

    if (!CharacterMesh)
    {
        return false;
    }

    FActorSpawnParameters SpawnParams;
    SpawnParams.Owner = GetOwner();
    SpawnParams.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;

    AWeaponBase* NewWeapon = GetWorld()->SpawnActor<AWeaponBase>(
        WeaponClass,
        CharacterMesh->GetSocketTransform(TEXT("WeaponSocket")),
        SpawnParams
    );

    if (!NewWeapon)
    {
        return false;
    }

    // 캐릭터 메시 소켓에 부착
    const bool bAttached = NewWeapon->AttachToComponent(
        CharacterMesh,
        FAttachmentTransformRules::KeepWorldTransform,
        TEXT("WeaponSocket")
    );

    if (!bAttached)
    {
        NewWeapon->Destroy();
        return false;
    }

    // 캐릭터와 무기의 충돌 방지
    NewWeapon->SetActorEnableCollision(false);

    // 기존 무기 해제
    UnequipCurrentWeapon();

    // 현재 무기 정보 갱신
    CurrentWeaponActor = NewWeapon;
    CurrentWeaponType = WeaponType;

    return true;
}

bool UPDWeaponComponent::GetWeaponData(FName WeaponId, FWeaponData& OutWeaponData) const
{
    if (!WeaponDataTable || WeaponId.IsNone())
    {
        return false;
    }

    const FWeaponData* FoundData = WeaponDataTable->FindRow<FWeaponData>(WeaponId, TEXT("GetWeaponData"));

    if (!FoundData)
    {
        return false;
    }

    // 무기 액터 클래스 확인
    if (!FoundData->WeaponActor)
    {
        return false;
    }

    // RowName과 ItemId가 다르게 설정된 경우 방지
    if (!FoundData->ItemId.IsNone() && FoundData->ItemId != WeaponId)
    {
        return false;
    }

    OutWeaponData = *FoundData;

    return true;
}

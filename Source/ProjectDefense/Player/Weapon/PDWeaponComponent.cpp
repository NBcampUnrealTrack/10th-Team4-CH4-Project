#include "PDWeaponComponent.h"
#include "Player/PlayerState/PDPlayerState.h"
#include "GameFramework/Pawn.h"
#include "GameFramework/Character.h"
#include "Components/SkeletalMeshComponent.h"
#include "Actor/Weapon/WeaponBase.h"
#include "Player/Inventory/PDInventoryComponent.h"
#include "Context/ItemContext.h"
#include "Engine/DataTable.h"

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

    // 보조무기 장착
    if (Slot == EWeaponSlot::Secondary)
    {
        EquipDefaultPistol();

        return;
    }

    // 주무기 장착
    if (Slot == EWeaponSlot::Primary)
    {
        FName WeaponId = PDPlayerState->GetPrimaryWeaponId();
        FShopItemData WeaponData;

        if (!GetWeaponData(WeaponId, WeaponData))
        {
            UE_LOG(LogTemp, Warning, TEXT("[Weapon] Failed to find primary weapon: %s"), *WeaponId.ToString());
            return;
        }

        if (SpawnWeaponClass(WeaponData.WeaponeActor, WeaponData.WeaponType))
        {
            PDPlayerState->SetEquippedWeaponSlot(EWeaponSlot::Primary);
        }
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
        CurrentWeaponType = EWeaponType::None;
	}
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

    // DataTable에서 무기 정보 조회
    FShopItemData WeaponData;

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
        if (!SpawnWeaponClass(WeaponData.WeaponeActor, NewWeaponType))
        {
            return false;
        }
    }

    // PlayerState의 주무기 정보 갱신
    PDPlayerState->SetPrimaryWeapon(NewWeaponType, NewWeaponId);

    return true;
}

bool UPDWeaponComponent::EquipDefaultPistol()
{
    if (!GetOwner() || !GetOwner()->HasAuthority())
    {
        return false;
    }

    APDPlayerState* PDPlayerState = GetPDPlayerState();

    if (!PDPlayerState)
    {
        return false;
    }

    UPDInventoryComponent* Inventory = PDPlayerState->GetInventoryComponent();

    if (!Inventory || !Inventory->HasWeapon(FName("Pistol")))
    {
        return false;
    }

    if (!PistolWeaponClass)
    {
        UE_LOG(LogTemp, Error, TEXT("PistolWeaponClass is not assigned."));
        return false;
    }

    if (!SpawnWeaponClass(PistolWeaponClass, EWeaponType::Pistol))
    {
        return false;
    }

    PDPlayerState->SetEquippedWeaponSlot(EWeaponSlot::Secondary);

    return true;
}

void UPDWeaponComponent::SetShopItemDataTable(UDataTable* InDataTable)
{
    if (!GetOwner() || !GetOwner()->HasAuthority())
    {
        return;
    }

    ShopItemDataTable = InDataTable;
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

    NewWeapon->AttachToComponent(CharacterMesh, FAttachmentTransformRules::KeepWorldTransform, TEXT("WeaponSocket"));

    // ** 캐릭터에 부착된 무기의 충돌 비활성화 (이거 안 하면 캐릭터랑 충돌 일어나서 캐릭터 제멋대로 움직임)
    NewWeapon->SetActorEnableCollision(false);

    // 기존 무기 장착 해제
    UnequipCurrentWeapon();

    CurrentWeaponActor = NewWeapon;
    CurrentWeaponType = WeaponType;

    return true;
}

bool UPDWeaponComponent::GetWeaponData(FName WeaponId, FShopItemData& OutWeaponData) const
{
    if (!ShopItemDataTable || WeaponId.IsNone())
    {
        return false;
    }

    const FShopItemData* FoundData = ShopItemDataTable->FindRow<FShopItemData>(WeaponId, TEXT("GetWeaponData"));

    if (!FoundData)
    {
        return false;
    }

    if (FoundData->ItemType != EShopItemType::Weapon || !FoundData->WeaponeActor)
    {
        return false;
    }

    OutWeaponData = *FoundData;

    return true;
}

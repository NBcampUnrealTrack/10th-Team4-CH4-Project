
#include "PDWeaponComponent.h"
#include "Player/PlayerState/PDPlayerState.h"
#include "Player/Inventory/PDInventoryComponent.h"
#include "GameFramework/Pawn.h"
#include "GameFramework/Character.h"
#include "Components/SkeletalMeshComponent.h"
#include "Actor/Weapon/WeaponBase.h"
#include "Engine/DataTable.h"
#include "Net/UnrealNetwork.h"

UPDWeaponComponent::UPDWeaponComponent()
{
    SetIsReplicatedByDefault(true);
}

void UPDWeaponComponent::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
    Super::GetLifetimeReplicatedProps(OutLifetimeProps);

    DOREPLIFETIME_CONDITION(UPDWeaponComponent, CurrentMagazineSize, COND_OwnerOnly);
    DOREPLIFETIME_CONDITION(UPDWeaponComponent, CurrentAmmoId, COND_OwnerOnly);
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

    // 이미 동일한 무기가 장착되어 있다면 종료
    if (PDPlayerState->GetEquippedWeaponSlot() == Slot && CurrentWeaponId == WeaponId && IsValid(CurrentWeaponActor))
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
        (Slot == EWeaponSlot::Primary &&
            WeaponData.WeaponType != EWeaponType::None &&
            WeaponData.WeaponType != EWeaponType::Pistol)
        ||
        (Slot == EWeaponSlot::Secondary &&
            WeaponData.WeaponType == EWeaponType::Pistol);

    if (!bIsValidWeaponType)
    {
        UE_LOG(LogTemp, Warning, TEXT("[Weapon] Invalid weapon type for slot: %s"), *WeaponId.ToString());
        return;
    }

    // 무기 생성 및 장착
    if (!SpawnWeaponClass(WeaponData.WeaponActor, WeaponData.WeaponType))
    {
        return;
    }

    // 무기 데이터 및 런타임 상태 적용
    ApplyWeaponData(WeaponId, WeaponData);

    // PlayerState의 장착 슬롯 갱신
    PDPlayerState->SetEquippedWeaponSlot(Slot);
}

void UPDWeaponComponent::DestroyCurrentWeapon()
{
    if (IsValid(CurrentWeaponActor))
    {
        CurrentWeaponActor->Destroy();
    }

    CurrentWeaponActor = nullptr;
    CurrentWeaponType = EWeaponType::None;
    CurrentWeaponId = NAME_None;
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

    // 인벤토리 소유 여부 확인
    UPDInventoryComponent* Inventory = PDPlayerState->GetInventoryComponent();

    if (!Inventory || !Inventory->HasWeapon(NewWeaponId))
    {
        UE_LOG(LogTemp, Warning, TEXT("[Weapon] Player does not own weapon: %s"), *NewWeaponId.ToString());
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

    const bool bIsPrimaryEquipped = PDPlayerState->GetEquippedWeaponSlot() == EWeaponSlot::Primary;

    if (bIsPrimaryEquipped)
    {
        if (!SpawnWeaponClass(WeaponData.WeaponActor, NewWeaponType))
        {
            return false;
        }
    }

    // PlayerState의 주무기 정보 갱신
    if (!PDPlayerState->SetPrimaryWeapon(NewWeaponType, NewWeaponId))
    {
        return false;
    }

    if (bIsPrimaryEquipped)
    {
        ApplyWeaponData(NewWeaponId, WeaponData);
    }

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

bool UPDWeaponComponent::ConsumeAmmo(int32 Amount)
{
    // 서버에서만 작동
    if (!GetOwner() || !GetOwner()->HasAuthority())
    {
        return false;
    }

    // 소비량 및 현재 무기 검증
    if (Amount <= 0 || CurrentWeaponId.IsNone() || !IsValid(CurrentWeaponActor))
    {
        return false;
    }

    // 현재 무기의 런타임 데이터 조회
    FWeaponRuntimeData* RuntimeData = WeaponRuntimeDataMap.Find(CurrentWeaponId);

    if (!RuntimeData)
    {
        return false;
    }

    // 탄약 부족 확인
    if (RuntimeData->CurrentMagazineSize < Amount)
    {
        return false;
    }

    // 탄약 감소
    RuntimeData->CurrentMagazineSize -= Amount;

    // 현재 탄창 수치 갱신
    CurrentMagazineSize = RuntimeData->CurrentMagazineSize;

    // 서버 UI 갱신 알림
    OnMagazineAmmoChanged.Broadcast();

    return true;
}

bool UPDWeaponComponent::ReloadMagazine()
{
    // 서버에서만 작동
    if (!GetOwner() || !GetOwner()->HasAuthority())
    {
        return false;
    }

    // 현재 무기 확인
    if (CurrentWeaponId.IsNone() || !IsValid(CurrentWeaponActor))
    {
        return false;
    }

    // 잘못된 탄약 ID 확인
    const FName AmmoId = EquippedWeaponData.AmmoId;

    if (AmmoId.IsNone())
    {
        return false;
    }

    // 현재 무기의 런타임 데이터 조회
    FWeaponRuntimeData* RuntimeData = WeaponRuntimeDataMap.Find(CurrentWeaponId);

    if (!RuntimeData)
    {
        return false;
    }

    // 탄창에 필요한 탄약 계산
    const int32 NeededAmmo = EquippedWeaponData.MaxMagazineSize - RuntimeData->CurrentMagazineSize;

    if (NeededAmmo <= 0)
    {
        return false;
    }

    // PlayerState 및 인벤토리 확인
    APDPlayerState* PDPlayerState = GetPDPlayerState();

    if (!PDPlayerState)
    {
        return false;
    }

    UPDInventoryComponent* Inventory = PDPlayerState->GetInventoryComponent();

    if (!Inventory)
    {
        return false;
    }

    int32 ReloadAmmo = NeededAmmo;

    // 실제 재장전할 탄약 계산
    if (AmmoId != FName(TEXT("B00")))
    {
        const int32 ReserveAmmo = Inventory->GetAmmoCount(AmmoId);

        if (ReserveAmmo <= 0)
        {
            return false;
        }

        ReloadAmmo = FMath::Min(NeededAmmo, ReserveAmmo);

        // 인벤토리에서 예비 탄약 차감
        if (!Inventory->UseAmmo(AmmoId, ReloadAmmo))
        {
            return false;
        }
    }

    // 현재 탄창에 탄약 추가
    RuntimeData->CurrentMagazineSize += ReloadAmmo;
    CurrentMagazineSize = RuntimeData->CurrentMagazineSize;

    // HUD 갱신 알림
    OnMagazineAmmoChanged.Broadcast();

    return true;
}

int32 UPDWeaponComponent::GetCurrentMagazineSize() const
{
    return CurrentMagazineSize;
}

int32 UPDWeaponComponent::GetMaxMagazineSize() const
{
    if (CurrentWeaponId.IsNone() || !IsValid(CurrentWeaponActor))
    {
        return 0;
    }

    return EquippedWeaponData.MaxMagazineSize;
}

bool UPDWeaponComponent::CanReload() const
{
    const int32 CurrentAmmo = GetCurrentMagazineSize();
    const int32 MaxAmmo = GetMaxMagazineSize();

    // 탄창이 가득 찼거나 유효하지 않은 무기라면 재장전 불가
    if (MaxAmmo <= 0 || CurrentAmmo >= MaxAmmo)
    {
        return false;
    }

    const FName AmmoId = EquippedWeaponData.AmmoId;

    if (AmmoId.IsNone())
    {
        return false;
    }

    // 권총은 무한 탄약이므로 예비 탄약 확인 없이 재장전 가능
    if (AmmoId == FName(TEXT("B00")))
    {
        return true;
    }

    // 일반 무기는 예비 탄약이 있어야 재장전 가능
    APDPlayerState* PDPlayerState = GetPDPlayerState();

    if (!PDPlayerState)
    {
        return false;
    }

    UPDInventoryComponent* Inventory = PDPlayerState->GetInventoryComponent();

    if (!Inventory)
    {
        return false;
    }

    return Inventory->GetAmmoCount(AmmoId) > 0;
}

float UPDWeaponComponent::GetCurrentDamage() const
{
    return EquippedWeaponData.Damage;
}

float UPDWeaponComponent::GetCurrentRange() const
{
    return EquippedWeaponData.Range;
}

float UPDWeaponComponent::GetCurrentFireInterval() const
{
    return EquippedWeaponData.FireRate > 0.0f ? 60.0f / EquippedWeaponData.FireRate : 0.0f;
}

int32 UPDWeaponComponent::GetCurrentPellet() const
{
    return EquippedWeaponData.Pellet;
}

float UPDWeaponComponent::GetCurrentReloadTime() const
{
    return EquippedWeaponData.ReloadTime;
}

bool UPDWeaponComponent::AddInitialReserveAmmo(FName WeaponId)
{
    // 서버에서만 작동
    if (!GetOwner() || !GetOwner()->HasAuthority())
    {
        return false;
    }

    // 무기 데이터 조회
    FWeaponData WeaponData;

    if (!GetWeaponData(WeaponId, WeaponData))
    {
        return false;
    }

    // 탄약 ID 확인
    if (WeaponData.AmmoId.IsNone())
    {
        return false;
    }

    // 권총 탄약은 무한
    if (WeaponData.AmmoId == FName(TEXT("B00")))
    {
        return true;
    }

    // 탄창 크기 확인
    const int32 ReserveAmmoAmount = WeaponData.MaxMagazineSize * 2;

    if (ReserveAmmoAmount <= 0)
    {
        return false;
    }

    APDPlayerState* PDPlayerState = GetPDPlayerState();

    if (!IsValid(PDPlayerState))
    {
        return false;
    }

    UPDInventoryComponent* Inventory = PDPlayerState->GetInventoryComponent();

    if (!IsValid(Inventory))
    {
        return false;
    }

    // 예비 탄약 지급
    return Inventory->AddAmmo(WeaponData.AmmoId, ReserveAmmoAmount);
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

    if (!CharacterMesh || !CharacterMesh->DoesSocketExist(TEXT("WeaponSocket")))
    {
        UE_LOG(LogTemp, Warning, TEXT("[Weapon] WeaponSocket does not exist."));
        return false;
    }

    UWorld* World = GetWorld();

    if (!World)
    {
        return false;
    }

    // 무기 생성
    FActorSpawnParameters SpawnParams;
    SpawnParams.Owner = GetOwner();
    SpawnParams.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;

    AWeaponBase* NewWeapon = World->SpawnActor<AWeaponBase>(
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
    DestroyCurrentWeapon();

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

void UPDWeaponComponent::ApplyWeaponData(FName WeaponId, const FWeaponData& WeaponData)
{
    // 현재 장착한 무기의 성능 데이터 저장
    EquippedWeaponData = WeaponData;

    // 현재 장착한 무기의 탄약 ID 갱신
    CurrentAmmoId = WeaponData.AmmoId;

    // 해당 무기의 런타임 데이터가 없다면 최초 생성
    if (!WeaponRuntimeDataMap.Contains(WeaponId))
    {
        FWeaponRuntimeData NewRuntimeData;
        NewRuntimeData.CurrentMagazineSize = WeaponData.MaxMagazineSize;

        WeaponRuntimeDataMap.Add(WeaponId, NewRuntimeData);
    }

    // 현재 장착한 무기 ID 갱신
    CurrentWeaponId = WeaponId;

    // 현재 장착한 무기의 탄창 수치 갱신
    const FWeaponRuntimeData* RuntimeData = WeaponRuntimeDataMap.Find(WeaponId);

    if (RuntimeData)
    {
        CurrentMagazineSize = RuntimeData->CurrentMagazineSize;
    }
    else
    {
        CurrentMagazineSize = 0;
    }

    // 서버 UI 갱신 알림
    OnMagazineAmmoChanged.Broadcast();
}

void UPDWeaponComponent::OnRep_CurrentMagazineSize()
{
    // 클라이언트 UI 갱신 알림
    OnMagazineAmmoChanged.Broadcast();
}

void UPDWeaponComponent::OnRep_CurrentAmmoId()
{
    OnMagazineAmmoChanged.Broadcast();
}

#include "PDInventoryComponent.h"
#include "Net/UnrealNetwork.h"

UPDInventoryComponent::UPDInventoryComponent()
{
    PrimaryComponentTick.bCanEverTick = false;

    SetIsReplicatedByDefault(true);
}

bool UPDInventoryComponent::AddWeapon(FName WeaponId)
{
    // 서버에서만 작동
    if (!GetOwner() || !GetOwner()->HasAuthority())
    {
        return false;
    }

    if (WeaponId.IsNone())
    {
        return false;
    }

    if (HasWeapon(WeaponId))
    {
        return false;
    }

    OwnedWeaponIds.Add(WeaponId);

    OnInventoryChanged.Broadcast();

    return true;
}

bool UPDInventoryComponent::RemoveWeapon(FName WeaponId)
{
    // 서버에서만 작동
    if (!GetOwner() || !GetOwner()->HasAuthority())
    {
        return false;
    }

    if (WeaponId.IsNone())
    {
        return false;
    }

    const int32 RemovedCount = OwnedWeaponIds.Remove(WeaponId);

    if (RemovedCount <= 0)
    {
        return false;
    }

    OnInventoryChanged.Broadcast();

    return true;
}

bool UPDInventoryComponent::HasWeapon(FName WeaponId) const
{
    if (WeaponId.IsNone())
    {
        return false;
    }

    return OwnedWeaponIds.Contains(WeaponId);
}

void UPDInventoryComponent::OnRep_OwnedWeaponIds()
{
    OnInventoryChanged.Broadcast();
}

void UPDInventoryComponent::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
    Super::GetLifetimeReplicatedProps(OutLifetimeProps);

    // 보유 무기 목록은 소유자에게만 복제
    DOREPLIFETIME_CONDITION(UPDInventoryComponent, OwnedWeaponIds, COND_OwnerOnly);
}

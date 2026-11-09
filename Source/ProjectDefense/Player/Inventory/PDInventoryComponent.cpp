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

    return OwnedWeaponIds.Remove(WeaponId) > 0;
}

bool UPDInventoryComponent::HasWeapon(FName WeaponId) const
{
    return OwnedWeaponIds.Contains(WeaponId);
}

void UPDInventoryComponent::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
    Super::GetLifetimeReplicatedProps(OutLifetimeProps);

    DOREPLIFETIME(UPDInventoryComponent, OwnedWeaponIds);
}

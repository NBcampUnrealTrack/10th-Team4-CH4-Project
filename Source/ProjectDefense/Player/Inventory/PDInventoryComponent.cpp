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

bool UPDInventoryComponent::AddConsumeItem(FName ItemId, int32 Amount)
{
    if (!GetOwner() || !GetOwner()->HasAuthority())
    {
        return false;
    }

    if (ItemId.IsNone() || Amount <= 0)
    {
        return false;
    }

    // 보유 중인 아이템인지 확인
    for (FInventoryItemStack& Item : ConsumeItems)
    {
        if (Item.ItemId == ItemId)
        {
            Item.Amount += Amount;
            OnInventoryChanged.Broadcast();
            return true;
        }
    }

    // 새 아이템 추가
    FInventoryItemStack NewItem;
    NewItem.ItemId = ItemId;
    NewItem.Amount = Amount;

    ConsumeItems.Add(NewItem);

    OnInventoryChanged.Broadcast();
    return true;
}

bool UPDInventoryComponent::UseConsumeItem(FName ItemId, int32 Amount)
{
    if (!GetOwner() || !GetOwner()->HasAuthority())
    {
        return false;
    }

    if (ItemId.IsNone() || Amount <= 0)
    {
        return false;
    }

    for (int32 i = 0; i < ConsumeItems.Num(); ++i)
    {
        FInventoryItemStack& Item = ConsumeItems[i];

        if (Item.ItemId == ItemId)
        {
            if (Item.Amount < Amount)
            {
                return false;
            }

            Item.Amount -= Amount;

            // 보유 수량이 0이면 인벤토리에서 제거
            if (Item.Amount <= 0)
            {
                ConsumeItems.RemoveAt(i);
            }

            OnInventoryChanged.Broadcast();
            return true;
        }
    }

    return false;
}

int32 UPDInventoryComponent::GetConsumeItemCount(FName ItemId) const
{
    if (ItemId.IsNone())
    {
        return 0;
    }

    for (const FInventoryItemStack& Item : ConsumeItems)
    {
        if (Item.ItemId == ItemId)
        {
            return Item.Amount;
        }
    }

    return 0;
}

bool UPDInventoryComponent::AddAmmo(FName AmmoId, int32 Amount)
{
    if (!GetOwner() || !GetOwner()->HasAuthority())
    {
        return false;
    }

    if (AmmoId.IsNone() || Amount <= 0)
    {
        return false;
    }

    // 권총 탄약은 무한
    if (AmmoId == FName(TEXT("B00")))
    {
        return true;
    }

    // 기존 탄약 보유 여부 확인
    for (FInventoryItemStack& Ammo : AmmoItems)
    {
        if (Ammo.ItemId == AmmoId)
        {
            Ammo.Amount += Amount;
            OnInventoryChanged.Broadcast();
            return true;
        }
    }

    // 새 탄약 추가
    FInventoryItemStack NewAmmo;
    NewAmmo.ItemId = AmmoId;
    NewAmmo.Amount = Amount;

    AmmoItems.Add(NewAmmo);

    OnInventoryChanged.Broadcast();

    return true;
}

bool UPDInventoryComponent::UseAmmo(FName AmmoId, int32 Amount)
{
    if (!GetOwner() || !GetOwner()->HasAuthority())
    {
        return false;
    }

    if (AmmoId.IsNone() || Amount <= 0)
    {
        return false;
    }

    // 권총 탄약은 무한
    if (AmmoId == FName(TEXT("B00")))
    {
        return true;
    }

    for (int32 i = 0; i < AmmoItems.Num(); ++i)
    {
        FInventoryItemStack& Ammo = AmmoItems[i];

        if (Ammo.ItemId == AmmoId)
        {
            if (Ammo.Amount < Amount)
            {
                return false;
            }

            Ammo.Amount -= Amount;

            // 수량이 0이면 배열에서 제거
            if (Ammo.Amount <= 0)
            {
                AmmoItems.RemoveAt(i);
            }

            OnInventoryChanged.Broadcast();

            return true;
        }
    }

    return false;
}

int32 UPDInventoryComponent::GetAmmoCount(FName AmmoId) const
{
    if (AmmoId.IsNone())
    {
        return 0;
    }

    // 권총 탄약은 무한
    if (AmmoId == FName(TEXT("B00")))
    {
        return INT32_MAX;
    }

    for (const FInventoryItemStack& Ammo : AmmoItems)
    {
        if (Ammo.ItemId == AmmoId)
        {
            return Ammo.Amount;
        }
    }

    return 0;
}

void UPDInventoryComponent::OnRep_OwnedWeaponIds()
{
    OnInventoryChanged.Broadcast();
}

void UPDInventoryComponent::OnRep_ConsumeItems()
{
    OnInventoryChanged.Broadcast();
}

void UPDInventoryComponent::OnRep_AmmoItems()
{
    OnInventoryChanged.Broadcast();
}

void UPDInventoryComponent::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
    Super::GetLifetimeReplicatedProps(OutLifetimeProps);

    // 인벤토리 아이템은 소유자에게만 복제
    DOREPLIFETIME_CONDITION(UPDInventoryComponent, OwnedWeaponIds, COND_OwnerOnly);
    DOREPLIFETIME_CONDITION(UPDInventoryComponent, ConsumeItems, COND_OwnerOnly);
    DOREPLIFETIME_CONDITION(UPDInventoryComponent, AmmoItems, COND_OwnerOnly);
}

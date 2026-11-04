#pragma once

#include "CoreMinimal.h"
#include "PDWeaponTypes.generated.h"

// 무기 종류
UENUM(BlueprintType)
enum class EWeaponType : uint8
{
    None,
    AssaultRifle,
    Shotgun,
    SniperRifle,
    Pistol
};

// 무기 슬롯
UENUM(BlueprintType)
enum class EWeaponSlot : uint8
{
    Primary,    // 주무기
    Secondary   // 보조무기
};
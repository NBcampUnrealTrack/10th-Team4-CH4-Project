#pragma once

UENUM(BlueprintType)
enum class EStatKey : uint8
{
    None    UMETA(DisplayName = "None"),
    Hp      UMETA(DisplayName = "Hp"),
    Defense UMETA(DisplayName = "Defense"),
    Attack  UMETA(DisplayName = "Attack"),
};
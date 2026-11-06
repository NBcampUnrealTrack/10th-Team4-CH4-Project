#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "PDInventoryComponent.generated.h"

UCLASS(ClassGroup = (Custom), meta = (BlueprintSpawnableComponent))
class PROJECTDEFENSE_API UPDInventoryComponent : public UActorComponent
{
    GENERATED_BODY()

public:
    UPDInventoryComponent();

    bool AddWeapon(FName WeaponId);

    bool RemoveWeapon(FName WeaponId);

    bool HasWeapon(FName WeaponId) const;

    const TArray<FName>& GetOwnedWeaponIds() const { return OwnedWeaponIds; }

protected:
    virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;

protected:
    UPROPERTY(Replicated)
    TArray<FName> OwnedWeaponIds;
};

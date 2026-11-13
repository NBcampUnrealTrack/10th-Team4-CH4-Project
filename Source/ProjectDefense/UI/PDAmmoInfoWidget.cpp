#include "UI/PDAmmoInfoWidget.h"
#include "Components/TextBlock.h"
#include "Components/ProgressBar.h"
#include "Player/PlayerController/PDPlayerController.h"
#include "Player/PlayerState/PDPlayerState.h"
#include "Player/Inventory/PDInventoryComponent.h"
#include "Player/Weapon/PDWeaponComponent.h"

void UPDAmmoInfoWidget::NativeConstruct()
{
    Super::NativeConstruct();

    // 재장전 바 미구현
    if (ProgressBar_Reload)
    {
        ProgressBar_Reload->SetVisibility(ESlateVisibility::Collapsed);
    }

    APDPlayerController* PC = Cast<APDPlayerController>(GetOwningPlayer());

    if (!PC)
    {
        return;
    }

    PC->OnPlayerStateReady.AddUObject(this, &ThisClass::InitializePlayerState);

    InitializePlayerState();
}

void UPDAmmoInfoWidget::NativeDestruct()
{
    if (APDPlayerController* PC = Cast<APDPlayerController>(GetOwningPlayer()))
    {
        PC->OnPlayerStateReady.RemoveAll(this);
    }

    if (IsValid(PDInventory))
    {
        PDInventory->OnInventoryChanged.RemoveDynamic(this, &ThisClass::OnInventoryChanged);
    }

    if (IsValid(PDWeaponComponent))
    {
        PDWeaponComponent->OnMagazineAmmoChanged.RemoveDynamic(this, &ThisClass::OnMagazineAmmoChanged);
    }

    PDPlayerState = nullptr;
    PDInventory = nullptr;
    PDWeaponComponent = nullptr;

    Super::NativeDestruct();
}

void UPDAmmoInfoWidget::InitializePlayerState()
{
    if (IsValid(PDPlayerState))
    {
        return;
    }

    APDPlayerController* PC = Cast<APDPlayerController>(GetOwningPlayer());

    if (!PC)
    {
        return;
    }

    PDPlayerState = PC->GetPlayerState<APDPlayerState>();

    if (!IsValid(PDPlayerState))
    {
        return;
    }

    PDInventory = PDPlayerState->GetInventoryComponent();

    APawn* PlayerPawn = PC->GetPawn();

    if (IsValid(PlayerPawn))
    {
        PDWeaponComponent = PlayerPawn->FindComponentByClass<UPDWeaponComponent>();
    }

    if (IsValid(PDInventory))
    {
        PDInventory->OnInventoryChanged.AddUniqueDynamic(this, &ThisClass::OnInventoryChanged);
    }

    if (IsValid(PDWeaponComponent))
    {
        PDWeaponComponent->OnMagazineAmmoChanged.AddUniqueDynamic(this, &ThisClass::OnMagazineAmmoChanged);
    }

    RefreshAmmoUI();
}

void UPDAmmoInfoWidget::RefreshAmmoUI()
{
    if (!IsValid(PDInventory) || !IsValid(PDWeaponComponent))
    {
        return;
    }

    const int32 CurrentAmmo = PDWeaponComponent->GetCurrentMagazineSize();
    const FName AmmoId = PDWeaponComponent->GetCurrentAmmoId();
    const int32 ReserveAmmo = PDInventory->GetAmmoCount(AmmoId);

    // 현재 탄창 표시
    if (Text_CurrentAmmo)
    {
        Text_CurrentAmmo->SetText(FText::AsNumber(CurrentAmmo));
    }

    // 예비 탄약 표시
    if (Text_ReserveAmmo)
    {
        if (AmmoId == FName(TEXT("B00")))
        {
            Text_ReserveAmmo->SetText(FText::FromString(TEXT("∞")));
        }
        else
        {
            Text_ReserveAmmo->SetText(FText::AsNumber(ReserveAmmo));
        }
    }
}

void UPDAmmoInfoWidget::OnInventoryChanged()
{
    RefreshAmmoUI();
}

void UPDAmmoInfoWidget::OnMagazineAmmoChanged()
{
    RefreshAmmoUI();
}

#include "PDPlayerPortraitWidget.h"
#include "Components/SizeBox.h"
#include "Player/PlayerState/PDPlayerState.h"
#include "Player/PlayerController/PDPlayerController.h"

void UPDPlayerPortraitWidget::NativeConstruct()
{
    Super::NativeConstruct();

    PDPlayerController = Cast<APDPlayerController>(GetOwningPlayer());

    if (!PDPlayerController)
    {
        return;
    }

    PDPlayerController->OnPlayerStateReady.AddUObject(this, &ThisClass::InitializePlayerState);

    InitializePlayerState();
}

void UPDPlayerPortraitWidget::NativeDestruct()
{
    if (PDPlayerController)
    {
        PDPlayerController->OnPlayerStateReady.RemoveAll(this);
        PDPlayerController = nullptr;
    }

    if (PDPlayerState)
    {
        PDPlayerState->OnHealthChanged.RemoveDynamic(
            this, &ThisClass::HandleHealthChanged);

        PDPlayerState = nullptr;
    }

    Super::NativeDestruct();
}

void UPDPlayerPortraitWidget::InitializePlayerState()
{
    if (PDPlayerState || !PDPlayerController)
    {
        return;
    }

    PDPlayerState = PDPlayerController->GetPlayerState<APDPlayerState>();

    if (!PDPlayerState)
    {
        return;
    }

    PDPlayerState->OnHealthChanged.AddDynamic(this, &ThisClass::HandleHealthChanged);

    UpdateHealth(
        PDPlayerState->GetCurrentHealth(),
        PDPlayerState->GetMaxHealth()
    );
}

void UPDPlayerPortraitWidget::HandleHealthChanged(float CurrentHealth, float MaxHealth)
{
    UpdateHealth(CurrentHealth, MaxHealth);
}

void UPDPlayerPortraitWidget::UpdateHealth(float CurrentHealth, float MaxHealth)
{
    if (!SizeBox_HealthOverlay || MaxHealth <= 0.f)
    {
        return;
    }

    const float HealthRatio = FMath::Clamp(CurrentHealth / MaxHealth, 0.f, 1.f);
    const float OverlayHeight = 100.f * (1.f - HealthRatio);

    SizeBox_HealthOverlay->SetHeightOverride(OverlayHeight);
}
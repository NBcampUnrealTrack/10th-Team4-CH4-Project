#include "PDPlayerPortraitWidget.h"
#include "Components/SizeBox.h"
#include "Player/PlayerState/PDPlayerState.h"

void UPDPlayerPortraitWidget::SetPlayerState(APDPlayerState* InPlayerState)
{
    if (PDPlayerState == InPlayerState)
    {
        return;
    }

    if (PDPlayerState)
    {
        PDPlayerState->OnHealthChanged.RemoveDynamic(this, &ThisClass::HandleHealthChanged);
    }

    PDPlayerState = InPlayerState;
    if (!PDPlayerState)
    {
        return;
    }

    PDPlayerState->OnHealthChanged.AddDynamic(this, &ThisClass::HandleHealthChanged);

    // 초기화
    UpdateHealth(PDPlayerState->GetCurrentHealth(), PDPlayerState->GetMaxHealth());
}

void UPDPlayerPortraitWidget::NativeDestruct()
{
    if (PDPlayerState)
    {
        PDPlayerState->OnHealthChanged.RemoveDynamic(this, &ThisClass::HandleHealthChanged);

        PDPlayerState = nullptr;
    }

    Super::NativeDestruct();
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
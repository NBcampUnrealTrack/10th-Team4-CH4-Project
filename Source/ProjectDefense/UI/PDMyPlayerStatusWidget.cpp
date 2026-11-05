#include "PDMyPlayerStatusWidget.h"
#include "Components/TextBlock.h"
#include "GameFramework/PlayerController.h"
#include "Player/PlayerState/PDPlayerState.h"

void UPDMyPlayerStatusWidget::NativeConstruct()
{
    Super::NativeConstruct();

    APlayerController* PlayerController = GetOwningPlayer();
    if (!PlayerController)
    {
        return;
    }

    PDPlayerState = PlayerController->GetPlayerState<APDPlayerState>();
    if (!PDPlayerState)
    {
        return;
    }

    UpdatePlayerName();

	// Delegate 구독
    PDPlayerState->OnHealthChanged.AddDynamic(
        this,
        &ThisClass::HandleHealthChanged
    );

    // 초기화
    UpdateHealthText(PDPlayerState->GetCurrentHealth(), PDPlayerState->GetMaxHealth());
}

void UPDMyPlayerStatusWidget::NativeDestruct()
{
    if (PDPlayerState)
    {
        // Delegate 해제
        PDPlayerState->OnHealthChanged.RemoveDynamic(
            this,
            &ThisClass::HandleHealthChanged
        );

        PDPlayerState = nullptr;
    }

    Super::NativeDestruct();
}

void UPDMyPlayerStatusWidget::UpdatePlayerName()
{
    if (!PDPlayerState || !Text_PlayerName)
    {
        return;
    }

    Text_PlayerName->SetText(FText::FromString(PDPlayerState->GetPlayerName()));
}

void UPDMyPlayerStatusWidget::HandleHealthChanged(float CurrentHealth, float MaxHealth)
{
    UpdateHealthText(CurrentHealth, MaxHealth);
}

void UPDMyPlayerStatusWidget::UpdateHealthText(float CurrentHealth, float MaxHealth)
{
    if (!Text_HealthValue)
    {
        return;
    }

    const FString HealthText = FString::Printf(TEXT("%.0f / %.0f"), CurrentHealth, MaxHealth);
    Text_HealthValue->SetText(FText::FromString(HealthText));
}
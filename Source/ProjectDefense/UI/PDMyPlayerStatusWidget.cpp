#include "PDMyPlayerStatusWidget.h"
#include "Components/TextBlock.h"
#include "GameFramework/PlayerController.h"
#include "Player/PlayerController/PDPlayerController.h"
#include "Player/PlayerState/PDPlayerState.h"
#include "PDPlayerPortraitWidget.h"

void UPDMyPlayerStatusWidget::NativeConstruct()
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

void UPDMyPlayerStatusWidget::NativeDestruct()
{
    if (PDPlayerController)
    {
        PDPlayerController->OnPlayerStateReady.RemoveAll(this);
        PDPlayerController = nullptr;
    }

    if (PDPlayerState)
    {
        // Delegate 해제
        PDPlayerState->OnHealthChanged.RemoveDynamic(this, &ThisClass::HandleHealthChanged);
        PDPlayerState->OnPlayerNameChanged.RemoveAll(this);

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

void UPDMyPlayerStatusWidget::InitializePlayerState()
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

    if (PlayerPortrait)
    {
        PlayerPortrait->SetPlayerState(PDPlayerState);
    }

    // 플레이어 이름 변경 감지
    PDPlayerState->OnPlayerNameChanged.AddUObject(this, &ThisClass::UpdatePlayerName);

    // 현재 플레이어 이름 갱신
    UpdatePlayerName();

    PDPlayerState->OnHealthChanged.AddDynamic(this, &ThisClass::HandleHealthChanged);

    UpdateHealthText(PDPlayerState->GetCurrentHealth(), PDPlayerState->GetMaxHealth());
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
#include "PDOtherPlayerStatusWidget.h"
#include "Components/TextBlock.h"
#include "Player/PlayerState/PDPlayerState.h"
#include "PDPlayerPortraitWidget.h"

void UPDOtherPlayerStatusWidget::SetPlayerState(APDPlayerState* InPlayerState)
{
    if (!InPlayerState)
    {
        return;
    }

    if (PDPlayerState)
    {
        PDPlayerState->OnPlayerNameChanged.RemoveAll(this);
    }

    PDPlayerState = InPlayerState;
    PDPlayerState->OnPlayerNameChanged.AddUObject(this, &ThisClass::UpdatePlayerName);

    // 초기화
    UpdatePlayerName();

    if (PlayerPortrait)
    {
        PlayerPortrait->SetPlayerState(PDPlayerState);
    }
}

void UPDOtherPlayerStatusWidget::NativeDestruct()
{
    if (PDPlayerState)
    {
        PDPlayerState->OnPlayerNameChanged.RemoveAll(this);
        PDPlayerState = nullptr;
    }

    Super::NativeDestruct();
}

void UPDOtherPlayerStatusWidget::UpdatePlayerName()
{
    if (!PDPlayerState || !Text_PlayerName)
    {
        return;
    }

    const FString PlayerName = PDPlayerState->GetPlayerName();
    UE_LOG(LogTemp, Warning, TEXT("[OtherPlayerStatus] UpdatePlayerName: %s"), *PlayerName);
    Text_PlayerName->SetText(FText::FromString(PlayerName));
}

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

    PDPlayerState = InPlayerState;

    // 플레이어 이름
    if (Text_PlayerName)
    {
        Text_PlayerName->SetText(FText::FromString(PDPlayerState->GetPlayerName()));
    }

    // 초상화 위에 체력 overlay 연결
    if (PlayerPortrait)
    {
        PlayerPortrait->SetPlayerState(PDPlayerState);
    }
}

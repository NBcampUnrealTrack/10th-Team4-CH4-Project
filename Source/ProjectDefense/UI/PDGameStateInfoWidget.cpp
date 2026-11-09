#include "PDGameStateInfoWidget.h"
#include "Core/GameStateBase/PDGameStateBase.h"
#include "Components/TextBlock.h"

void UPDGameStateInfoWidget::NativeConstruct()
{
    Super::NativeConstruct();

    PDGameState = GetWorld()->GetGameState<APDGameStateBase>();

    if (!PDGameState)
    {
        return;
    }

    // Delegate 구독
    PDGameState->OnCurrentGameStateChanged.AddUObject(this, &UPDGameStateInfoWidget::HandleGameStateChanged);
    PDGameState->OnRemainingTimeChanged.AddUObject(this, &UPDGameStateInfoWidget::HandleRemainingTimeChanged);

    // 처음 생성될 때 초기화
    UpdateGameStateInfo();
}

void UPDGameStateInfoWidget::NativeDestruct()
{
    // Delegate 구독 해제
    if (PDGameState)
    {
        PDGameState->OnCurrentGameStateChanged.RemoveAll(this);
        PDGameState->OnRemainingTimeChanged.RemoveAll(this);

        PDGameState = nullptr;
    }

    Super::NativeDestruct();
}

void UPDGameStateInfoWidget::HandleGameStateChanged()
{
    UpdateGameStateInfo();
}

void UPDGameStateInfoWidget::HandleRemainingTimeChanged()
{
    UpdateGameStateInfo();
}

void UPDGameStateInfoWidget::UpdateGameStateInfo()
{
    if (!PDGameState || !Text_CountdownLabel || !Text_Countdown)
    {
        return;
    }

    const EGameState CurrentState = PDGameState->GetCurrentGameState();
    const int32 RemainingTime = FMath::Max(0, PDGameState->GetRemainingTime());

    // 준비와 대기 중일 때만 Visibie하게 설정
    const bool bShouldShow = CurrentState == EGameState::Waiting || CurrentState == EGameState::Preparation;
    SetVisibility(bShouldShow ? ESlateVisibility::Visible : ESlateVisibility::Collapsed);

    if (!bShouldShow)
    {
        return;
    }

    // 플레이어 대기 중
    if (CurrentState == EGameState::Waiting && RemainingTime == 0)
    {
        Text_CountdownLabel->SetText(FText::FromString(TEXT("플레이어 대기 중")));
        Text_Countdown->SetVisibility(ESlateVisibility::Collapsed);

        return;
    }

    Text_Countdown->SetVisibility(ESlateVisibility::Visible);

    if (CurrentState == EGameState::Waiting)
    {
        Text_CountdownLabel->SetText(FText::FromString(TEXT("시작까지 남은 시간")));
    }
    else if (CurrentState == EGameState::Preparation)
    {
        Text_CountdownLabel->SetText(FText::FromString(TEXT("다음 웨이브까지 남은 시간")));
    }

    Text_Countdown->SetText(FText::AsNumber(RemainingTime));
}
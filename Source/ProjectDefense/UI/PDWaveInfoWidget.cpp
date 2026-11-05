#include "PDWaveInfoWidget.h"
#include "Components/TextBlock.h"
#include "Components/ProgressBar.h"
#include "Core/GameStateBase/PDGameStateBase.h"

void UPDWaveInfoWidget::NativeConstruct()
{
    Super::NativeConstruct();

    PDGameState = GetWorld()->GetGameState<APDGameStateBase>();

    if (!PDGameState)
    {
        return;
    }

    // Delegate 구독
    PDGameState->OnCurrentWaveChanged.AddUObject(this, &ThisClass::HandleCurrentWaveChanged);
    PDGameState->OnRemainingMonsterCountChanged.AddUObject(this, &ThisClass::HandleRemainingMonsterCountChanged);
    // PDGameState->OnTotalMonsterCountChanged.AddUObject(this, &ThisClass::HandleTotalMonsterCountChanged); * 전체 몬스터 저장 변수 추가되면 추가

    // 초기화
    UpdateWaveNumber();
    UpdateMonsterProgress();
}

void UPDWaveInfoWidget::NativeDestruct()
{
    if (PDGameState)
    {
        // Delegate 해제
        PDGameState->OnCurrentWaveChanged.RemoveAll(this);
        PDGameState->OnRemainingMonsterCountChanged.RemoveAll(this);
        // PDGameState->OnTotalMonsterCountChanged.RemoveAll(this);

        PDGameState = nullptr;
    }

    Super::NativeDestruct();
}

void UPDWaveInfoWidget::HandleCurrentWaveChanged()
{
    UpdateWaveNumber();
}

void UPDWaveInfoWidget::HandleRemainingMonsterCountChanged()
{
    UpdateMonsterProgress();
}

/* void UPDWaveInfoWidget::HandleTotalMonsterCountChanged()
{
    UpdateMonsterProgress();
} */

void UPDWaveInfoWidget::UpdateWaveNumber()
{
    if (!PDGameState || !Text_WaveNumber)
    {
        return;
    }

    const int32 CurrentWave = PDGameState->GetCurrentWave();
    const FString WaveText = FString::Printf(TEXT("WAVE %02d"), CurrentWave);

    Text_WaveNumber->SetText(FText::FromString(WaveText));
}

void UPDWaveInfoWidget::UpdateMonsterProgress()
{
    if (!PDGameState || !ProgressBar_Monster)
    {
        return;
    }

    // const int32 TotalMonsterCount = PDGameState->GetTotalMonsterCount();
    const int32 RemainingMonsterCount = PDGameState->GetRemainingMonsterCount();

    /* if (TotalMonsterCount <= 0)
    {
        ProgressBar_Monster->SetPercent(0.0f);
        return;
    } */

    // const float Progress = FMath::Clamp(static_cast<float>(RemainingMonsterCount) / static_cast<float>(TotalMonsterCount), 0.0f, 1.0f);

   //  ProgressBar_Monster->SetPercent(Progress);
}
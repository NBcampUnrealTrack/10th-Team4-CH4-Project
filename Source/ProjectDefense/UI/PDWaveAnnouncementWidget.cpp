#include "PDWaveAnnouncementWidget.h"
#include "Components/TextBlock.h"
#include "Core/GameStateBase/PDGameStateBase.h"

void UPDWaveAnnouncementWidget::NativeConstruct()
{
    Super::NativeConstruct();

    FWidgetAnimationDynamicEvent AnimationFinishedEvent;
    AnimationFinishedEvent.BindUFunction(this, FName("HandleAnnouncementAnimationFinished"));

    BindToAnimationFinished(Anim_WaveAnnouncement,AnimationFinishedEvent);

    PDGameState = GetWorld()->GetGameState<APDGameStateBase>();

    if (PDGameState)
    {
        PDGameState->OnCurrentGameStateChanged.AddUObject(this, &ThisClass::HandleGameStateChanged);
        PDGameState->OnRemainingMonsterCountChanged.AddUObject(this, &ThisClass::HandleRemainingMonsterCountChanged);
    }
}

void UPDWaveAnnouncementWidget::NativeDestruct()
{
    if (PDGameState)
    {
        PDGameState->OnCurrentGameStateChanged.RemoveAll(this);
        PDGameState->OnRemainingMonsterCountChanged.RemoveAll(this);
        PDGameState = nullptr;
    }

    Super::NativeDestruct();
}

void UPDWaveAnnouncementWidget::HandleGameStateChanged()
{
    if (!PDGameState)
    {
        return;
    }

    const EGameState CurrentState = PDGameState->GetCurrentGameState();

    if (CurrentState == EGameState::Wave)
    {
        ShowWaveAnnouncement(PDGameState->GetCurrentWave());

        // Wave 시작 시점의 남은 몬스터 수 확인
        HandleRemainingMonsterCountChanged();
    }
    else
    {
        // Wave 종료 시 안내 메시지 즉시 collpase 처리
        PendingMonsterCount = INDEX_NONE;
        StopAnimation(Anim_WaveAnnouncement);
        bIsShowingAnnouncement = false;
        SetVisibility(ESlateVisibility::Collapsed);
    }
}

void UPDWaveAnnouncementWidget::HandleRemainingMonsterCountChanged()
{
    if (!PDGameState || PDGameState->GetCurrentGameState() != EGameState::Wave)
    {
        return;
    }

    const int32 RemainingCount = PDGameState->GetRemainingMonsterCount();

    if (RemainingCount > 0 && RemainingCount <= 10)
    {
        PendingMonsterCount = RemainingCount;

        if (!bIsShowingAnnouncement)
        {
            HandleAnnouncementAnimationFinished();
        }
    }
}

void UPDWaveAnnouncementWidget::HandleAnnouncementAnimationFinished()
{
    bIsShowingAnnouncement = false;

    if (PendingMonsterCount != INDEX_NONE)
    {
        const int32 RemainingCount = PendingMonsterCount;
        PendingMonsterCount = INDEX_NONE;

        const FText Message = FText::Format(FText::FromString(TEXT("남은 몬스터 수 {0}마리")), FText::AsNumber(RemainingCount));

        ShowAnnouncement(Message);
    }
    else
    {
        SetVisibility(ESlateVisibility::Collapsed);
    }
}

void UPDWaveAnnouncementWidget::ShowWaveAnnouncement(int32 WaveNumber)
{
    const FText Message = FText::Format(FText::FromString(TEXT("WAVE {0}")), FText::AsNumber(WaveNumber));

    ShowAnnouncement(Message);
}

void UPDWaveAnnouncementWidget::ShowAnnouncement(const FText& Message)
{
    if (!Text_WaveAnnouncement || !Anim_WaveAnnouncement)
    {
        return;
    }

    Text_WaveAnnouncement->SetText(Message);
    Text_WaveAnnouncement->SetVisibility(ESlateVisibility::HitTestInvisible);
    SetVisibility(ESlateVisibility::HitTestInvisible);

    if (bIsShowingAnnouncement)
    {
        return;
    }

    bIsShowingAnnouncement = true;
    PlayAnimation(Anim_WaveAnnouncement);
}

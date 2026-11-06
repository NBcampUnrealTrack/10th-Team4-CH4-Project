#include "PDWaveAnnouncementWidget.h"
#include "Components/TextBlock.h"
#include "Core/GameStateBase/PDGameStateBase.h"

void UPDWaveAnnouncementWidget::NativeConstruct()
{
    Super::NativeConstruct();

    PDGameState = GetWorld()->GetGameState<APDGameStateBase>();

    if (PDGameState)
    {
        PDGameState->OnCurrentGameStateChanged.AddUObject(this, &ThisClass::HandleGameStateChanged);
    }
}

void UPDWaveAnnouncementWidget::NativeDestruct()
{
    if (PDGameState)
    {
        PDGameState->OnCurrentGameStateChanged.RemoveAll(this);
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

    if (PDGameState->GetCurrentGameState() == EGameState::Wave)
    {
        ShowWaveAnnouncement(PDGameState->GetCurrentWave());
    }
}

void UPDWaveAnnouncementWidget::ShowWaveAnnouncement(int32 WaveNumber)
{
    if (!Text_WaveAnnouncement || !Anim_WaveAnnouncement)
    {
        return;
    }

    const FString WaveText = FString::Printf(TEXT("WAVE %d"), WaveNumber);
    Text_WaveAnnouncement->SetText(FText::FromString(WaveText));

    SetVisibility(ESlateVisibility::HitTestInvisible);

    PlayAnimation(Anim_WaveAnnouncement);
}

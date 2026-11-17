#include "UI/PDBunkerHealthWidget.h"
#include "Components/ProgressBar.h"
#include "Components/TextBlock.h"
#include "Actor/Bunker/Bunker.h"

void UPDBunkerHealthWidget::SetBunker(ABunker* InBunker)
{
    if (!IsValid(InBunker))
    {
        return;
    }

    if (IsValid(Bunker))
    {
        Bunker->OnHealthChanged.RemoveAll(this);
    }

    Bunker = InBunker;

    // 이벤트 등록
    Bunker->OnHealthChanged.AddUObject(this, &UPDBunkerHealthWidget::HandleBunkerHealthChanged);

    // 초기화
    UpdateBunkerHealth(Bunker);
    SetVisibility(ESlateVisibility::Collapsed);
}

void UPDBunkerHealthWidget::UpdateBunkerHealth(ABunker* InBunker)
{
    if (!IsValid(InBunker))
    {
        return;
    }

    const float CurrentHP = InBunker->GetBunkerHealth();
    const float MaxHP = InBunker->GetBunkerMaxHealth();

    // 프로그레스 바
    if (IsValid(ProgressBar_BunkerHP))
    {
        const float Percent = MaxHP > 0.f ? CurrentHP / MaxHP : 0.f;
        ProgressBar_BunkerHP->SetPercent(Percent);
    }

    // 텍스트
    if (IsValid(Text_BunkerHP))
    {
        const FText HealthText = FText::FromString(FString::Printf(TEXT("%.0f / %.0f"), CurrentHP, MaxHP));
        Text_BunkerHP->SetText(HealthText);
    }
}

void UPDBunkerHealthWidget::NativeDestruct()
{
    if (UWorld* World = GetWorld())
    {
        World->GetTimerManager().ClearTimer(HideTimerHandle);
    }

    if (IsValid(Bunker))
    {
        Bunker->OnHealthChanged.RemoveAll(this);
    }

    Bunker = nullptr;

    Super::NativeDestruct();
}

void UPDBunkerHealthWidget::HandleBunkerHealthChanged()
{
    UpdateBunkerHealth(Bunker);

    SetVisibility(ESlateVisibility::Visible);

    if (UWorld* World = GetWorld())
    {
        World->GetTimerManager().ClearTimer(HideTimerHandle);

        World->GetTimerManager().SetTimer(
            HideTimerHandle,
            this,
            &UPDBunkerHealthWidget::HideHealthWidget,
            3.0f,
            false
        );
    }
}

void UPDBunkerHealthWidget::HideHealthWidget()
{
    if (!IsValid(this))
    {
        return;
    }

    SetVisibility(ESlateVisibility::Collapsed);
}

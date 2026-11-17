#include "UI/PDHealPotionWidget.h"
#include "Components/Image.h"
#include "Components/TextBlock.h"
#include "Player/PlayerController/PDPlayerController.h"
#include "Player/PlayerState/PDPlayerState.h"
#include "Player/Inventory/PDInventoryComponent.h"

const FName UPDHealPotionWidget::HealPotionId(TEXT("H01"));

void UPDHealPotionWidget::NativeConstruct()
{
    Super::NativeConstruct();

    APDPlayerController* PC = Cast<APDPlayerController>(GetOwningPlayer());

    if (!PC)
    {
        return;
    }

    PC->OnPlayerStateReady.AddUObject(this, &ThisClass::InitializePlayerState);
    InitializePlayerState();
}

void UPDHealPotionWidget::NativeDestruct()
{
    if (APDPlayerController* PC = Cast<APDPlayerController>(GetOwningPlayer()))
    {
        PC->OnPlayerStateReady.RemoveAll(this);
    }

    if (IsValid(PDPlayerState))
    {
        PDPlayerState->OnHealthChanged.RemoveDynamic(this, &UPDHealPotionWidget::OnHealthChanged);

        PDPlayerState->OnDeathChanged.RemoveDynamic(this, &UPDHealPotionWidget::OnDeathChanged);
    }

    if (IsValid(PDInventory))
    {
        PDInventory->OnInventoryChanged.RemoveDynamic(this, &UPDHealPotionWidget::OnInventoryChanged);
    }

    PDPlayerState = nullptr;
    PDInventory = nullptr;

    Super::NativeDestruct();
}

void UPDHealPotionWidget::InitializePlayerState()
{
    if (PDPlayerState)
    {
        return;
    }

    APDPlayerController* PC = Cast<APDPlayerController>(GetOwningPlayer());

    if (!PC)
    {
        return;
    }

    PDPlayerState = PC->GetPlayerState<APDPlayerState>();

    if (!IsValid(PDPlayerState))
    {
        return;
    }

    PDInventory = PDPlayerState->GetInventoryComponent();

    PDPlayerState->OnHealthChanged.AddUniqueDynamic(this, &ThisClass::OnHealthChanged);
    PDPlayerState->OnDeathChanged.AddUniqueDynamic(this, &ThisClass::OnDeathChanged);

    if (IsValid(PDInventory))
    {
        PDInventory->OnInventoryChanged.AddUniqueDynamic(this, &ThisClass::OnInventoryChanged);
    }

    RefreshHealPotionUI();
}

void UPDHealPotionWidget::RefreshHealPotionUI()
{
    if (!IsValid(PDPlayerState) || !IsValid(PDInventory))
    {
        return;
    }

    const int32 PotionCount = PDInventory->GetConsumeItemCount(HealPotionId);
    const float CurrentHealth = PDPlayerState->GetCurrentHealth();
    const float MaxHealth = PDPlayerState->GetMaxHealth();
    const bool bIsDead = PDPlayerState->IsDead();

    const bool bCanUse = !bIsDead && CurrentHealth < MaxHealth && PotionCount > 0;

    // 회복약 보유 수량 표시
    if (Text_HealPotionCount)
    {
        Text_HealPotionCount->SetText(FText::Format(FText::FromString(TEXT("Left: {0}")), FText::AsNumber(PotionCount)));
    }

    // 사용 가능 여부에 따라 RenderOpacity 변경
    SetRenderOpacity(bCanUse ? 1.0f : 0.f);
}

void UPDHealPotionWidget::OnHealthChanged(float CurrentHealth, float MaxHealth)
{
    RefreshHealPotionUI();
}

void UPDHealPotionWidget::OnDeathChanged(bool bIsDead)
{
    RefreshHealPotionUI();
}

void UPDHealPotionWidget::OnInventoryChanged()
{
    RefreshHealPotionUI();
}

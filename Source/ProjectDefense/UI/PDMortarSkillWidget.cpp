#include "PDMortarSkillWidget.h"
#include "Components/Image.h"
#include "Components/TextBlock.h"
#include "GameFramework/GameStateBase.h"
#include "Core/GameStateBase/PDGameStateBase.h"
#include "Actor/Bunker/Bunker.h"
#include "Actor/Bunker/Mortar.h"
#include "Subsystems/ImportantObjectsCache.h"
#include "Engine/World.h"

void UPDMortarSkillWidget::NativeConstruct()
{
	Super::NativeConstruct();

	SetVisibility(ESlateVisibility::Collapsed);

	if (Text_Cooldown)
	{
		Text_Cooldown->SetVisibility(ESlateVisibility::Collapsed);
	}

	InitializeMortar();
}

void UPDMortarSkillWidget::NativeDestruct()
{
	if (GetWorld())
	{
		GetWorld()->GetTimerManager().ClearTimer(CooldownTimerHandle);
	}

	if (IsValid(PDGameState))
	{
		PDGameState->OnMortarInstalled.RemoveAll(this);
	}

	if (IsValid(Bunker))
	{
		Bunker->OnInstalledMortarChanged.RemoveAll(this);
	}

	if (IsValid(Mortar))
	{
		Mortar->OnMortarStateChanged.RemoveAll(this);
	}

	PDGameState = nullptr;
	Bunker = nullptr;
	Mortar = nullptr;

	Super::NativeDestruct();
}

void UPDMortarSkillWidget::InitializeMortar()
{
	UWorld* World = GetWorld();

	if (!World)
	{
		return;
	}

	PDGameState = World->GetGameState<APDGameStateBase>();

	if (IsValid(PDGameState))
	{
		PDGameState->OnMortarInstalled.AddUObject(this, &UPDMortarSkillWidget::OnMortarInstalled);
	}

	UImportantObjectsCache* Cache = World->GetSubsystem<UImportantObjectsCache>();
	Bunker = Cache ? Cache->GetBunker() : nullptr;

	if (IsValid(Bunker))
	{
		Bunker->OnInstalledMortarChanged.AddUObject(this, &UPDMortarSkillWidget::OnInstalledMortarChanged);

		OnInstalledMortarChanged();
	}
	else
	{
		RefreshMortarUI();
	}
}

void UPDMortarSkillWidget::RefreshMortarUI()
{
	// 박격포 없으면 안 보임
	if (!IsValid(Mortar))
	{
		SetVisibility(ESlateVisibility::Collapsed);
		Text_Cooldown->SetVisibility(ESlateVisibility::Collapsed);
		GetWorld()->GetTimerManager().ClearTimer(CooldownTimerHandle);
		return;
	}

	const FMortarState& State = Mortar->GetMortarState();

	// 탄약 없으면 안 보임
	if (State.AmmoCount <= 0)
	{
		SetVisibility(ESlateVisibility::Collapsed);
		Text_Cooldown->SetVisibility(ESlateVisibility::Collapsed);
		GetWorld()->GetTimerManager().ClearTimer(CooldownTimerHandle);
		return;
	}

	SetVisibility(ESlateVisibility::Visible);

	if (Text_MortalAmmoCount)
	{
		Text_MortalAmmoCount->SetText(FText::AsNumber(State.AmmoCount));
	}

	UpdateCooldownUI();
}

void UPDMortarSkillWidget::UpdateCooldownUI()
{
	if (!IsValid(Mortar) || !IsValid(PDGameState) || !GetWorld())
	{
		if (GetWorld())
		{
			GetWorld()->GetTimerManager().ClearTimer(CooldownTimerHandle);
		}

		return;
	}

	const double CurrentServerTime = PDGameState->GetServerWorldTimeSeconds();
	const double ReadyAtServerTime = Mortar->GetMortarState().ReadyAtServerTime;
	const double RemainingTime = ReadyAtServerTime - CurrentServerTime;

	// 타이머가 끝나면 안 보임
	if (RemainingTime <= 0.f)
	{
		if (Text_Cooldown)
		{
			Text_Cooldown->SetVisibility(ESlateVisibility::Collapsed);
		}

		GetWorld()->GetTimerManager().ClearTimer(CooldownTimerHandle);
		return;
	}

	// 쿨타임 표시
	if (Text_Cooldown)
	{
		Text_Cooldown->SetVisibility(ESlateVisibility::Visible);
		Text_Cooldown->SetText(FText::AsNumber(FMath::CeilToInt(RemainingTime)));
	}

	if (!GetWorld()->GetTimerManager().IsTimerActive(CooldownTimerHandle))
	{
		GetWorld()->GetTimerManager().SetTimer(
			CooldownTimerHandle,
			this,
			&UPDMortarSkillWidget::UpdateCooldownUI,
			1.f,
			true
		);
	}
}

void UPDMortarSkillWidget::OnMortarInstalled()
{
	OnInstalledMortarChanged();
}

void UPDMortarSkillWidget::OnInstalledMortarChanged()
{
	if (IsValid(Mortar))
	{
		Mortar->OnMortarStateChanged.RemoveAll(this);
	}

	Mortar = IsValid(Bunker) ? Bunker->GetInstalledMortar() : nullptr;

	if (IsValid(Mortar))
	{
		Mortar->OnMortarStateChanged.AddUObject(this, &UPDMortarSkillWidget::OnMortarStateChanged);
	}

	RefreshMortarUI();
}

void UPDMortarSkillWidget::OnMortarStateChanged()
{
	RefreshMortarUI();
}

// Fill out your copyright notice in the Description page of Project Settings.


#include "UI/Shop/GoldWidget.h"

#include "Components/TextBlock.h"

#include "Player/PlayerState/PDPlayerState.h"

void UGoldWidget::NativeConstruct()
{
	Super::NativeConstruct();

	APDPlayerState* PDPS = GetOwningPlayerState<APDPlayerState>();
	if (IsValid(PDPS)) {
		SetGoldText(PDPS->GetGold());
		PDPS->OnGoldChanged.AddDynamic(this, &UGoldWidget::SetGoldText);
	}
	else {
		UE_LOG(LogTemp, Error, TEXT("UShopWidget::NativeConstruct // APDPlayerState Null"));
	}
}

void UGoldWidget::NativeDestruct()
{
	Super::NativeDestruct();

	APDPlayerState* PDPS = GetOwningPlayerState<APDPlayerState>();
	if (IsValid(PDPS)) {
		PDPS->OnGoldChanged.RemoveDynamic(this, &UGoldWidget::SetGoldText);
	}
}

void UGoldWidget::SetGoldText(int32 InGold)
{
	const FText Result = FText::Format(
		DisplayFormat,
		FText::AsNumber(InGold)
	);

	GoldTextBlock->SetText(Result);
}

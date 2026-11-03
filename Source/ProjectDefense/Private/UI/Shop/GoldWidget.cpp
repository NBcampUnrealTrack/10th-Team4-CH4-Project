// Fill out your copyright notice in the Description page of Project Settings.


#include "UI/Shop/GoldWidget.h"

#include "Components/TextBlock.h"

void UGoldWidget::NativeConstruct()
{
	Super::NativeConstruct();

	//ToDo : PlayerState에서 골드 변화 구독
	// 초기 골드 값 가져와서 표기 하기
	//OnGoldChanged
}

void UGoldWidget::NativeDestruct()
{
	Super::NativeDestruct();

	//ToDo : 구독 해제 하기

}

void UGoldWidget::SetGoldText(int32 InGold)
{
	const FText Result = FText::Format(
		DisplayFormat,
		FText::AsNumber(InGold)
	);

	GoldTextBlock->SetText(Result);
}


#include "UI/MainMenuWidget.h"

#include "Components/Button.h"
#include "Components/EditableText.h"
#include "Core/GameInstance/PDGameInstance.h"
#include "Kismet/KismetSystemLibrary.h"

void UMainMenuWidget::NativeConstruct()
{
	Super::NativeConstruct();

	Button_CreateRoom.Get()->OnClicked.AddDynamic(this, &ThisClass::OnCreateRoomButtonClicked);
	Button_JoinRoom.Get()->OnClicked.AddDynamic(this, &ThisClass::OnJoinRoomButtonClicked);
	Button_Credit.Get()->OnClicked.AddDynamic(this, &ThisClass::OnCreditButtonClicked);
	Button_QuitGame.Get()->OnClicked.AddDynamic(this, &ThisClass::OnQuitGameButtonClicked);
}

void UMainMenuWidget::NativeDestruct()
{
	Button_CreateRoom.Get()->OnClicked.RemoveDynamic(this, &ThisClass::OnCreateRoomButtonClicked);
	Button_JoinRoom.Get()->OnClicked.RemoveDynamic(this, &ThisClass::OnJoinRoomButtonClicked);
	Button_Credit.Get()->OnClicked.RemoveDynamic(this, &ThisClass::OnCreditButtonClicked);
	Button_QuitGame.Get()->OnClicked.RemoveDynamic(this, &ThisClass::OnQuitGameButtonClicked);

	Super::NativeDestruct();
}

void UMainMenuWidget::OnCreateRoomButtonClicked()
{
	UGameInstance* GI = GetGameInstance();
	if (!IsValid(GI))
	{
		return;
	}

	UPDGameInstance* PDGI = Cast<UPDGameInstance>(GI);
	if (!IsValid(PDGI))
	{
		return;
	}

	PDGI->HostGame();
}

void UMainMenuWidget::OnJoinRoomButtonClicked()
{
}

void UMainMenuWidget::OnCreditButtonClicked()
{
}

void UMainMenuWidget::OnQuitGameButtonClicked()
{
	UKismetSystemLibrary::QuitGame(this, GetOwningPlayer(), EQuitPreference::Quit, false);
}

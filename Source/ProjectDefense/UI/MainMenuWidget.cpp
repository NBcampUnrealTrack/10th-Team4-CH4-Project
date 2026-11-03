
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
	UPDGameInstance* PDGameInstance = Cast<UPDGameInstance>(GetGameInstance());
	if (!IsValid(PDGameInstance))
	{
		return;
	}

	PDGameInstance->HostGame();
}

void UMainMenuWidget::OnJoinRoomButtonClicked()
{
	UPDGameInstance* PDGameInstance = Cast<UPDGameInstance>(GetGameInstance());
	if (!IsValid(PDGameInstance))
	{
		return;
	}

	PDGameInstance->FindGameByCode(EditableText_IP->GetText().ToString());
}

void UMainMenuWidget::OnCreditButtonClicked()
{
}

void UMainMenuWidget::OnQuitGameButtonClicked()
{
	UKismetSystemLibrary::QuitGame(this, GetOwningPlayer(), EQuitPreference::Quit, false);
}

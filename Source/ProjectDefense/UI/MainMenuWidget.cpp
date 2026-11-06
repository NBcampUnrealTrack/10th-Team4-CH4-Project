
#include "UI/MainMenuWidget.h"

#include "Components/Button.h"
#include "Components/EditableText.h"
#include "Components/Border.h"
#include "Components/TextBlock.h"
#include "Core/GameInstance/PDGameInstance.h"
#include "Kismet/KismetSystemLibrary.h"

void UMainMenuWidget::NativeConstruct()
{
	Super::NativeConstruct();

	Button_CreateRoom.Get()->OnClicked.AddDynamic(this, &ThisClass::OnCreateRoomButtonClicked);
	Button_JoinRoom.Get()->OnClicked.AddDynamic(this, &ThisClass::OnJoinRoomButtonClicked);
	Button_Credit.Get()->OnClicked.AddDynamic(this, &ThisClass::OnCreditButtonClicked);
	Button_QuitGame.Get()->OnClicked.AddDynamic(this, &ThisClass::OnQuitGameButtonClicked);
	Button_Close->OnClicked.AddDynamic(this, &ThisClass::OnClosePopupClicked);

	Border_Popup->SetVisibility(ESlateVisibility::Collapsed);

	PDGameInstance = Cast<UPDGameInstance>(GetGameInstance());

	if (IsValid(PDGameInstance))
	{
		PDGameInstance->OnConnectionMessageChanged.AddUObject(this, &ThisClass::HandleConnectionMessage);

		// 접속 실패 후 메뉴가 다시 만들어진 경우에도 사유 표시
		if (!PDGameInstance->GetConnectionError().IsEmpty())
		{
			HandleConnectionMessage(PDGameInstance->GetConnectionError(), true);
		}
	}
}

void UMainMenuWidget::NativeDestruct()
{
	if (IsValid(PDGameInstance))
	{
		PDGameInstance->OnConnectionMessageChanged.RemoveAll(this);
	}

	Button_CreateRoom.Get()->OnClicked.RemoveDynamic(this, &ThisClass::OnCreateRoomButtonClicked);
	Button_JoinRoom.Get()->OnClicked.RemoveDynamic(this, &ThisClass::OnJoinRoomButtonClicked);
	Button_Credit.Get()->OnClicked.RemoveDynamic(this, &ThisClass::OnCreditButtonClicked);
	Button_QuitGame.Get()->OnClicked.RemoveDynamic(this, &ThisClass::OnQuitGameButtonClicked);
	Button_Close->OnClicked.RemoveDynamic(this, &ThisClass::OnClosePopupClicked);

	Super::NativeDestruct();
}

void UMainMenuWidget::OnCreateRoomButtonClicked()
{
	if (!IsValid(PDGameInstance))
	{
		return;
	}

	PDGameInstance->HostGame();
}

void UMainMenuWidget::OnJoinRoomButtonClicked()
{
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

void UMainMenuWidget::OnClosePopupClicked()
{
	Border_Popup->SetVisibility(ESlateVisibility::Collapsed);

	Button_CreateRoom->SetIsEnabled(true);
	EditableText_IP->SetIsEnabled(true);
	Button_JoinRoom->SetIsEnabled(true);
	Button_Credit->SetIsEnabled(true);
	Button_QuitGame->SetIsEnabled(true);

	if (IsValid(PDGameInstance))
	{
		PDGameInstance->ClearConnectionError();
	}
}

void UMainMenuWidget::HandleConnectionMessage(const FText& Message, bool bCanClose)
{
	Text_Message->SetText(Message);
	Button_Close->SetVisibility(bCanClose ? ESlateVisibility::Visible : ESlateVisibility::Collapsed);
	Border_Popup->SetVisibility(ESlateVisibility::Visible);

	Button_CreateRoom->SetIsEnabled(false);
	EditableText_IP->SetIsEnabled(false);
	Button_JoinRoom->SetIsEnabled(false);
	Button_Credit->SetIsEnabled(false);
	Button_QuitGame->SetIsEnabled(false);
}

#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "MainMenuWidget.generated.h"

class UButton;
class UEditableText;
class UBorder;
class UTextBlock;
class UPDGameInstance;

UCLASS()
class PROJECTDEFENSE_API UMainMenuWidget : public UUserWidget
{
	GENERATED_BODY()

protected:
	virtual void NativeConstruct() override;
	virtual void NativeDestruct() override;

protected:
	UFUNCTION()
	void OnCreateRoomButtonClicked();

	UFUNCTION()
	void OnJoinRoomButtonClicked();

	UFUNCTION()
	void OnCreditButtonClicked();

	UFUNCTION()
	void OnQuitGameButtonClicked();

	UFUNCTION()
	void OnClosePopupClicked();

	void HandleConnectionMessage(const FText& Message, bool bCanClose);

protected:
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, meta = (BindWidget))
	TObjectPtr<UButton> Button_CreateRoom;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, meta = (BindWidget))
	TObjectPtr<UEditableText> EditableText_IP;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, meta = (BindWidget))
	TObjectPtr<UButton> Button_JoinRoom;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, meta = (BindWidget))
	TObjectPtr<UButton> Button_Credit;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, meta = (BindWidget))
	TObjectPtr<UButton> Button_QuitGame;

	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UBorder> Border_Popup;

	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UTextBlock> Text_Message;

	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UButton> Button_Close;

private:
	UPROPERTY()
	TObjectPtr<UPDGameInstance> PDGameInstance;
};

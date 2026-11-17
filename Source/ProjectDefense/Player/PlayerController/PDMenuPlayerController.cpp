
#include "PDMenuPlayerController.h"

#include "Blueprint/UserWidget.h"
#include "Kismet/GameplayStatics.h"
#include "Core/GameInstance/PDGameInstance.h"

void APDMenuPlayerController::BeginPlay()
{
	Super::BeginPlay();

	if (!IsValid(UIWidgetClass))
	{
		return;
	}

	UIWidgetInstance = CreateWidget<UUserWidget>(this, UIWidgetClass);
	if (!IsValid(UIWidgetInstance))
	{
		return;
	}

	UIWidgetInstance->AddToViewport();

	FInputModeUIOnly Mode;
	SetInputMode(Mode);
	bShowMouseCursor = true;

	if (UPDGameInstance* GI = Cast<UPDGameInstance>(GetGameInstance()))
	{
		GI->CleanupSession();
	}
}

// Fill out your copyright notice in the Description page of Project Settings.


#include "UI/ShopPresenter.h"

#include "Core/ItemManagerSubSystem.h"

#include "Blueprint/UserWidget.h"

void UShopPresenter::Initialize(APlayerController* InPlayerController)
{
    if (OwnerController) return;

    OwnerController = InPlayerController;
}

void UShopPresenter::OpenShop()
{
	if (ShopWidget) return;

	if (!OwnerController || !ShopWidgetClass) return;


    ShopWidget = CreateWidget<UUserWidget>(
        OwnerController,
        ShopWidgetClass
    );

    if (!ShopWidget)
        return;

    ShopWidget->AddToViewport(10);

    OwnerController->SetInputMode(
        FInputModeGameAndUI()
    );

    OwnerController->SetShowMouseCursor(true);
}

void UShopPresenter::CloseShop()
{
    if (!ShopWidget) return;

    ShopWidget->RemoveFromParent();
    ShopWidget = nullptr;

    OwnerController->SetInputMode(
        FInputModeGameOnly()
    );

    OwnerController->SetShowMouseCursor(false);
}

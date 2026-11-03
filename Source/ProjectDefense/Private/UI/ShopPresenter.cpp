// Fill out your copyright notice in the Description page of Project Settings.


#include "UI/ShopPresenter.h"

#include "Core/ItemManagerSubSystem.h"

#include "UI/Shop/ShopWidget.h"

void UShopPresenter::Initialize(APlayerController* InPlayerController)
{
    if (OwnerController) return;

    OwnerController = InPlayerController;
}

void UShopPresenter::OpenShop()
{
	if (ShopWidget) return;

	if (!OwnerController || !ShopWidgetClass) return;

    UItemManagerSubSystem* ItemManagerSubSystem = nullptr;

    UWorld* World = GetWorld();
    UGameInstance* GameInstance = World->GetGameInstance();
    if (!GameInstance) {
        UE_LOG(LogTemp, Error, TEXT("UShopPresenter::OpenShop // GameInstance is Null"));
        return;
    }
    ItemManagerSubSystem = GameInstance->GetSubsystem<UItemManagerSubSystem>();
    if (!ItemManagerSubSystem) {
        UE_LOG(LogTemp, Error, TEXT("UShopPresenter::OpenShop // ItemManagerSubSystem is Null"));
        return;
    }


    ShopWidget = CreateWidget<UShopWidget>(
        OwnerController,
        ShopWidgetClass
    );

    if (!ShopWidget) return;

    ShopWidget->DrawItemShopGrid(ItemManagerSubSystem->GetShopItemDataTable());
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

// Fill out your copyright notice in the Description page of Project Settings.


#include "UI/ShopPresenter.h"

#include "UI/Shop/ShopWidget.h"

void UShopPresenter::DoInitialize(APlayerController* InPlayerController)
{
    if (OwnerController) return;

    OwnerController = InPlayerController;
}

void UShopPresenter::OpenShop()
{
    if (ShopWidget) {
        UE_LOG(LogTemp, Warning, TEXT("UShopPresenter::OpenShop // Shop is On Open"));
        return;
    }

    if (!OwnerController || !ShopWidgetClass) {
        UE_LOG(LogTemp, Error, TEXT("UShopPresenter::OpenShop // OwnerController, ShopWidgetClass is Null"));
        return;
    }

    if (!ShopItemDataTable) {
        UE_LOG(LogTemp, Error, TEXT("UShopPresenter::OpenShop // ShopItemDataTable is Null"));
        return;
    }

    ShopWidget = CreateWidget<UShopWidget>(
        OwnerController,
        ShopWidgetClass
    );

    if (!ShopWidget) return;

    ShopWidget->DrawItemShopGrid(ShopItemDataTable);
    ShopWidget->AddToViewport(10);
    ShopWidget->OnItemWidgetClicked.AddUObject(this, &UShopPresenter::OnRep_OnItemWidgetClicked);

    OwnerController->SetInputMode(
        FInputModeGameAndUI()
    );

    OwnerController->SetShowMouseCursor(true);
}

void UShopPresenter::CloseShop()
{
    if (!ShopWidget) {
        UE_LOG(LogTemp, Warning, TEXT("UShopPresenter::CloseShop // Shop is On Close"));
        return;
    }

    ShopWidget->RemoveFromParent();
    ShopWidget = nullptr;

    OwnerController->SetInputMode(
        FInputModeGameOnly()
    );

    OwnerController->SetShowMouseCursor(false);
}

bool UShopPresenter::IsShopOpen()
{
    return IsValid(ShopWidget);
}

void UShopPresenter::OnRep_OnItemWidgetClicked(FName ItemId)
{
    OnItemWidgetClicked.Broadcast(ItemId);
}

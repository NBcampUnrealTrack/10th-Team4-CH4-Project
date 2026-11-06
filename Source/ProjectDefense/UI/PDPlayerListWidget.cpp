#include "PDPlayerListWidget.h"
#include "Components/HorizontalBox.h"
#include "GameFramework/GameStateBase.h"
#include "GameFramework/PlayerState.h"
#include "Player/PlayerState/PDPlayerState.h"
#include "Player/PlayerController/PDPlayerController.h"
#include "PDOtherPlayerStatusWidget.h"
#include "Core/GameStateBase/PDGameStateBase.h"
#include "Components/HorizontalBoxSlot.h"

void UPDPlayerListWidget::NativeConstruct()
{
    Super::NativeConstruct();

    PDGameState = GetWorld()->GetGameState<APDGameStateBase>();

    if (PDGameState)
    {
        PDGameState->OnPlayerArrayChanged.AddUObject(this, &ThisClass::RefreshPlayerList);
    }

    PDPlayerController = Cast<APDPlayerController>(GetOwningPlayer());

    if (PDPlayerController)
    {
        PDPlayerController->OnPlayerStateReady.AddUObject(this, &ThisClass::RefreshPlayerList);
    }

    RefreshPlayerList();
}

void UPDPlayerListWidget::NativeDestruct()
{
    if (PDGameState)
    {
        PDGameState->OnPlayerArrayChanged.RemoveAll(this);
        PDGameState = nullptr;
    }

    if (PDPlayerController)
    {
        PDPlayerController->OnPlayerStateReady.RemoveAll(this);
        PDPlayerController = nullptr;
    }

    Super::NativeDestruct();
}

void UPDPlayerListWidget::RefreshPlayerList()
{
    if (!HorizontalBox_PlayerList)
    {
        UE_LOG(LogTemp, Error, TEXT("[PlayerList] HorizontalBox_PlayerList is NULL"));
        return;
    }

    if (!OtherPlayerStatusClass)
    {
        UE_LOG(LogTemp, Error, TEXT("[PlayerList] OtherPlayerStatusClass is NULL"));
        return;
    }

    AGameStateBase* GameState = GetWorld()->GetGameState<AGameStateBase>();
    if (!GameState)
    {
        UE_LOG(LogTemp, Error, TEXT("[PlayerList] GameState is NULL"));
        return;
    }

    APlayerController* OwningPlayer = GetOwningPlayer();
    if (!OwningPlayer)
    {
        UE_LOG(LogTemp, Error, TEXT("[PlayerList] OwningPlayer is NULL"));
        return;
    }

    APDPlayerState* MyPlayerState = OwningPlayer->GetPlayerState<APDPlayerState>();
    UE_LOG(LogTemp, Warning, TEXT("[PlayerList] PlayerArray Num: %d"), GameState->PlayerArray.Num());
    HorizontalBox_PlayerList->ClearChildren();

    for (APlayerState* PlayerState : GameState->PlayerArray)
    {
        APDPlayerState* OtherPlayerState = Cast<APDPlayerState>(PlayerState);
        if (!OtherPlayerState)
        {
            UE_LOG(LogTemp, Warning, TEXT("[PlayerList] Cast failed"));
            continue;
        }

        UE_LOG(LogTemp, Warning, TEXT("[PlayerList] Found Player: %s"), *OtherPlayerState->GetPlayerName());

        if (OtherPlayerState == MyPlayerState)
        {
            continue;
        }

        UPDOtherPlayerStatusWidget* OtherPlayerWidget = CreateWidget<UPDOtherPlayerStatusWidget>(OwningPlayer, OtherPlayerStatusClass);

        if (!OtherPlayerWidget)
        {
            UE_LOG(LogTemp, Error, TEXT("[PlayerList] CreateWidget failed"));
            continue;
        }

        UHorizontalBoxSlot* PlayerSlot = HorizontalBox_PlayerList->AddChildToHorizontalBox(OtherPlayerWidget);
        
        if (PlayerSlot)
        {
            PlayerSlot->SetPadding(FMargin(8.f, 0.f));
        }


        OtherPlayerWidget->SetPlayerState(OtherPlayerState);
    }
}
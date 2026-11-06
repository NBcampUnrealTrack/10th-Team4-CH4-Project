#include "PDPlayerController.h"
#include "EnhancedInputSubsystems.h"
#include "Engine/LocalPlayer.h"
#include "InputMappingContext.h"
#include "EnhancedInputComponent.h"
#include "InputAction.h"
#include "Player/PlayerState/PDPlayerState.h"
#include "Blueprint/UserWidget.h"
#include "UI/ShopPresenter.h"

APDPlayerController::APDPlayerController()
{
}

void APDPlayerController::BeginPlay()
{
    Super::BeginPlay();

    if (!IsLocalController())
    {
        return;
    }

    // 게임 입력 모드 설정
    FInputModeGameOnly Mode;
    SetInputMode(Mode);

    // 마우스 커서 숨기기
    bShowMouseCursor = false;

    // HUD
    if (PlayerHUDClass)
    {
        PlayerHUD = CreateWidget<UUserWidget>(this, PlayerHUDClass);

        if (IsValid(PlayerHUD))
        {
            PlayerHUD->AddToViewport();
        }
    }
    else
    {
        UE_LOG(LogTemp, Warning, TEXT("PlayerHUDClass is not assigned."));
    }

    // Mapping Context 등록
    ULocalPlayer* LocalPlayer = GetLocalPlayer();
    if (LocalPlayer)
    {
        UEnhancedInputLocalPlayerSubsystem* Subsystem =
            LocalPlayer->GetSubsystem<UEnhancedInputLocalPlayerSubsystem>();

        if (Subsystem && InputMappingContext)
        {
            Subsystem->AddMappingContext(InputMappingContext, 0);
        }
    }

    ShopPresenter = NewObject<UShopPresenter>(this, ShopPresenterClass);

    if (IsValid(ShopPresenter))
    {
        ShopPresenter->DoInitialize(this);

        ShopPresenter->OnItemWidgetClicked.AddUObject(
            this,
            &ThisClass::HandleItemClicked
        );
    }
    else
    {
        UE_LOG(LogTemp, Error, TEXT("APDPlayerController::BeginPlay // ShopPresenter is Null"));
    }

    // Input Binding
    if (UEnhancedInputComponent* EnhancedInputComponent =
        Cast<UEnhancedInputComponent>(InputComponent))
    {
        if (ToggleShopAction)
        {
            EnhancedInputComponent->BindAction(
                ToggleShopAction,
                ETriggerEvent::Started,
                this,
                &ThisClass::ToggleShop
            );
        }
    }

    // PlayerState 초기화 확인
    NotifyPlayerStateReady();
}

void APDPlayerController::OnRep_PlayerState()
{
    Super::OnRep_PlayerState();

    NotifyPlayerStateReady();
}

void APDPlayerController::NotifyPlayerStateReady()
{
    APDPlayerState* CurrentPlayerState = GetPlayerState<APDPlayerState>();

    if (!CurrentPlayerState)
    {
        return;
    }

    OnPlayerStateReady.Broadcast();
}

void APDPlayerController::ToggleShop()
{
    if (!IsLocalController() || !IsValid(ShopPresenter))
    {
        return;
    }

    if (ShopPresenter->IsShopOpen())
    {
        ShopPresenter->CloseShop();
    }
    else
    {
        ShopPresenter->OpenShop();
    }
}

void APDPlayerController::HandleItemClicked(FName ItemId)
{
    Server_TryPurchaseItem(ItemId);
}

void APDPlayerController::Server_TryPurchaseItem_Implementation(FName ItemId)
{
}

#include "PDPlayerController.h"
#include "EnhancedInputSubsystems.h"
#include "Engine/LocalPlayer.h"
#include "InputMappingContext.h"
#include "EnhancedInputComponent.h"
#include "InputAction.h"
#include "Player/PlayerState/PDPlayerState.h"
#include "Blueprint/UserWidget.h"
#include "UI/ShopPresenter.h"
#include "Engine/DataTable.h"
#include "Context/ItemContext.h"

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
    // 서버에서만 작동
    if (!HasAuthority())
    {
        return;
    }

    if (ItemId.IsNone() || !IsValid(ShopItemDataTable))
    {
        UE_LOG(LogTemp, Error, TEXT("Server_TryPurchaseItem // Invalid ItemId or DataTable"));
        return;
    }

    // DataTable의 모든 row 조회
    TArray<FShopItemData*> AllShopItems;
    ShopItemDataTable->GetAllRows<FShopItemData>(TEXT("Server_TryPurchaseItem"), AllShopItems);

    // ItemId로 상품 조회
    const FShopItemData* FoundItem = nullptr;
    for (const FShopItemData* ItemData : AllShopItems)
    {
        if (ItemData && ItemData->ItemId == ItemId)
        {
            FoundItem = ItemData;
            break;
        }
    }

    // 상품 조회 실패
    if (!FoundItem)
    {
        UE_LOG(LogTemp, Warning, TEXT("Server_TryPurchaseItem // Item Not Found: %s"), *ItemId.ToString());
        return;
    }

    // 상품 가격 검증
    if (FoundItem->Price < 0)
    {
        UE_LOG(LogTemp, Warning, TEXT("Server_TryPurchaseItem // Invalid Price: %d"), FoundItem->Price);
        return;
    }

    // 플레이어 골드 확인
    APDPlayerState* PDPS = GetPlayerState<APDPlayerState>();
    if (!IsValid(PDPS))
    {
        return;
    }

    // 보유 골드 부족
    if (PDPS->GetGold() < FoundItem->Price)
    {
        UE_LOG(LogTemp, Warning, TEXT("Server_TryPurchaseItem // Not Enough Gold"));
        return;
    }

    UE_LOG(LogTemp, Warning, TEXT("Server_TryPurchaseItem // Purchase Available: %s / Price: %d"), *ItemId.ToString(), FoundItem->Price);
}

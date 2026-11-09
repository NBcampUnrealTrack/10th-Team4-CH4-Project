#include "PDPlayerController.h"
#include "EnhancedInputSubsystems.h"
#include "Engine/LocalPlayer.h"
#include "InputMappingContext.h"
#include "EnhancedInputComponent.h"
#include "InputAction.h"
#include "Player/Character/PDPlayerCharacter.h"
#include "Player/PlayerState/PDPlayerState.h"
#include "Player/Weapon/PDWeaponComponent.h"
#include "Player/Inventory/PDInventoryComponent.h"
#include "Blueprint/UserWidget.h"
#include "UI/ShopPresenter.h"
#include "Engine/DataTable.h"
#include "Context/ItemContext.h"
#include "Kismet/GameplayStatics.h"
#include "HAL/PlatformApplicationMisc.h"
#include "Core/GameStateBase/PDGameStateBase.h"
#include "Core/GameInstance/PDGameInstance.h"
#include "Components/TextBlock.h"

APDPlayerController::APDPlayerController()
{
}

bool APDPlayerController::IsPauseMenuOpen() const
{
    return PauseMenuWidget && PauseMenuWidget->IsInViewport();
}

void APDPlayerController::BeginPlay()
{
    Super::BeginPlay();

    if (!IsLocalController())
    {
        return;
    }

    APDGameStateBase* GS = GetWorld()->GetGameState<APDGameStateBase>();

    if (IsValid(GS))
    {
        GS->OnGameResultChanged.AddUObject(
            this,
            &ThisClass::HandleGameResultChanged
        );

        HandleGameResultChanged();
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

        if (TogglePauseMenuAction)
        {
            EnhancedInputComponent->BindAction(
                TogglePauseMenuAction,
                ETriggerEvent::Started,
                this,
                &APDPlayerController::TogglePauseMenu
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

    if (IsPauseMenuOpen())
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

void APDPlayerController::TogglePauseMenu()
{
    if (!IsLocalController())
    {
        return;
    }

    if (IsValid(ShopPresenter) && ShopPresenter->IsShopOpen())
    {
        return;
    }

    // close menu
    if (PauseMenuWidget && PauseMenuWidget->IsInViewport())
    {
        ClosePauseMenu();
        return;
    }

    // open menu
    if (!PauseMenuWidgetClass)
    {
        UE_LOG(LogTemp, Warning, TEXT("PauseMenuWidgetClass is nullptr"));
        return;
    }

    if (!PauseMenuWidget)
    {
        PauseMenuWidget = CreateWidget<UUserWidget>(this, PauseMenuWidgetClass);
    }

    if (PauseMenuWidget)
    {
        PauseMenuWidget->AddToViewport();

        bShowMouseCursor = true;
        SetIgnoreMoveInput(true);
        SetIgnoreLookInput(true);

        FInputModeGameAndUI InputMode;
        InputMode.SetWidgetToFocus(PauseMenuWidget->TakeWidget());
        InputMode.SetLockMouseToViewportBehavior(EMouseLockMode::DoNotLock);

        SetInputMode(InputMode);
    }
}

void APDPlayerController::ClosePauseMenu()
{
    if (!IsLocalController())
    {
        return;
    }

    if (PauseMenuWidget && PauseMenuWidget->IsInViewport())
    {
        PauseMenuWidget->RemoveFromParent();
    }

    bShowMouseCursor = false;
    SetIgnoreMoveInput(false);
    SetIgnoreLookInput(false);

    FInputModeGameOnly InputMode;
    SetInputMode(InputMode);
}

void APDPlayerController::CopyInviteCodeToClipboard()
{
    UPDGameInstance* GameInstance = GetGameInstance<UPDGameInstance>();

    if (!GameInstance)
    {
        UE_LOG(LogTemp, Warning, TEXT("CopyInviteCodeToClipboard // GameInstance is Null"));
        return;
    }

    const FString InviteCode = GameInstance->GetInviteCode();

    if (InviteCode.IsEmpty())
    {
        UE_LOG(LogTemp, Warning, TEXT("CopyInviteCodeToClipboard // InviteCode is Empty"));
        return;
    }

    FPlatformApplicationMisc::ClipboardCopy(*InviteCode);

    UE_LOG(LogTemp, Log, TEXT("InviteCode Copied: %s"), *InviteCode);
}

void APDPlayerController::HandleItemClicked(FName ItemId)
{
    Server_TryPurchaseItem(ItemId);
}

void APDPlayerController::OnPossess(APawn* InPawn)
{
    Super::OnPossess(InPawn);

    if (!HasAuthority())
    {
        return;
    }

    APDPlayerCharacter* PlayerCharacter = Cast<APDPlayerCharacter>(InPawn);

    if (!PlayerCharacter)
    {
        return;
    }

    APDPlayerState* PDPlayerState = Cast<APDPlayerState>(PlayerCharacter->GetPlayerState());
    UPDWeaponComponent* WeaponComponent = PlayerCharacter->GetWeaponComponent();

    if (!PDPlayerState || !WeaponComponent)
    {
        return;
    }

    PDPlayerState->InitializeDefaultInventory();

    const bool bSuccess = WeaponComponent->EquipDefaultPistol();
    UE_LOG(LogTemp, Warning, TEXT("[OnPossess] Pistol Equip Result: %d"), bSuccess);

    WeaponComponent->SetShopItemDataTable(ShopItemDataTable);
}

void APDPlayerController::HandleGameResultChanged()
{
    // 로컬 플레이어에서만 작동
    if (!IsLocalController())
    {
        return;
    }

    APDGameStateBase* GS = GetWorld()->GetGameState<APDGameStateBase>();

    if (!IsValid(GS))
    {
        return;
    }

    if (GS->GetGameResult() == EGameResult::None)
    {
        return;
    }

    if (!ResultScreenWidgetClass)
    {
        UE_LOG(LogTemp, Warning, TEXT("ResultScreenWidgetClass is nullptr"));
        return;
    }

    // 결과 위젯
    if (!ResultScreenWidget)
    {
        ResultScreenWidget = CreateWidget<UUserWidget>(this, ResultScreenWidgetClass);
    }

    UTextBlock* ResultMessage = Cast<UTextBlock>(ResultScreenWidget->GetWidgetFromName(TEXT("Text_ResultMessage")));

    if (IsValid(ResultMessage))
    {
        switch (GS->GetGameResult())
        {
        case EGameResult::Victory:
            ResultMessage->SetText(FText::FromString(TEXT("VICTORY!")));
            break;

        case EGameResult::Defeat:
            ResultMessage->SetText(FText::FromString(TEXT("DEFEAT!")));
            break;

        default:
            break;
        }
    }

    if (ResultScreenWidget && !ResultScreenWidget->IsInViewport())
    {
        ResultScreenWidget->AddToViewport();
    }

    bShowMouseCursor = true;

    SetIgnoreMoveInput(true);
    SetIgnoreLookInput(true);

    FInputModeUIOnly InputMode;
    InputMode.SetWidgetToFocus(ResultScreenWidget->TakeWidget());
    InputMode.SetLockMouseToViewportBehavior(EMouseLockMode::DoNotLock);

    SetInputMode(InputMode);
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

    // 인벤토리 가져오기
    UPDInventoryComponent* Inventory = PDPS->GetInventoryComponent();

    if (!IsValid(Inventory))
    {
        UE_LOG(LogTemp, Error, TEXT("Server_TryPurchaseItem // Inventory Not Found"));
        return;
    }

    // 무기 상품인지 확인
    if (FoundItem->ItemType == EShopItemType::Weapon)
    {
        // 무기 종류 및 무기 클래스 검증
        if (FoundItem->WeaponType == EWeaponType::None || !FoundItem->WeaponeActor)
        {
            UE_LOG(LogTemp, Warning, TEXT("Server_TryPurchaseItem // Invalid Weapon Data"));
            return;
        }

        // 이미 보유한 무기인지 확인
        if (Inventory->HasWeapon(ItemId))
        {
            UE_LOG(LogTemp, Warning, TEXT("Server_TryPurchaseItem // Already Owned: %s"), *ItemId.ToString());
            return;
        }

        // 인벤토리에 무기 등록
        if (!Inventory->AddWeapon(ItemId))
        {
            UE_LOG(LogTemp, Warning, TEXT("Server_TryPurchaseItem // Add Weapon Failed"));
            return;
        }

        // 골드 차감
        if (FoundItem->Price > 0 && !PDPS->TrySpendGold(FoundItem->Price))
        {
            // 골드 차감 실패 시 인벤토리 등록 취소
            Inventory->RemoveWeapon(ItemId);

            UE_LOG(LogTemp, Warning, TEXT("Server_TryPurchaseItem // Spend Gold Failed"));
            return;
        }

        if (FoundItem->WeaponType != EWeaponType::Pistol)
        {
            APDPlayerCharacter* PlayerCharacter = Cast<APDPlayerCharacter>(GetPawn());

            if (!PlayerCharacter)
            {
                UE_LOG(LogTemp, Error, TEXT("Server_TryPurchaseItem // PlayerCharacter Not Found"));
                return;
            }

            UPDWeaponComponent* WeaponComponent = PlayerCharacter->GetWeaponComponent();

            if (!WeaponComponent)
            {
                UE_LOG(LogTemp, Error, TEXT("Server_TryPurchaseItem // WeaponComponent Not Found"));
                return;
            }

            if (!WeaponComponent->ReplacePrimaryWeapon(FoundItem->WeaponType, FoundItem->ItemId))
            {
                UE_LOG(LogTemp, Warning, TEXT("Server_TryPurchaseItem // Replace Primary Weapon Failed"));
                return;
            }
        }
    }
}

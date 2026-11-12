#include "PDPlayerController.h"
#include "EnhancedInputSubsystems.h"
#include "EnhancedInputComponent.h"
#include "Engine/LocalPlayer.h"
#include "Engine/DataTable.h"
#include "InputMappingContext.h"
#include "InputAction.h"
#include "Player/Character/PDPlayerCharacter.h"
#include "Player/PlayerState/PDPlayerState.h"
#include "Player/Weapon/PDWeaponComponent.h"
#include "Player/Inventory/PDInventoryComponent.h"
#include "Blueprint/UserWidget.h"
#include "Components/TextBlock.h"
#include "UI/ShopPresenter.h"
#include "Context/ItemContext.h"
#include "HAL/PlatformApplicationMisc.h"
#include "Core/GameStateBase/PDGameStateBase.h"
#include "Core/GameInstance/PDGameInstance.h"

APDPlayerController::APDPlayerController()
{
}

bool APDPlayerController::IsPauseMenuOpen() const
{
	return IsValid(PauseMenuWidget) && PauseMenuWidget->IsInViewport();
}

void APDPlayerController::BeginPlay()
{
	Super::BeginPlay();

	if (!IsLocalController())
	{
		return;
	}

	if (GetNetMode() == NM_Client)
	{
		if (UPDGameInstance* GI = Cast<UPDGameInstance>(GetGameInstance()))
		{
			GI->NotifyServerConnected();
		}
	}

	APDGameStateBase* GS = GetWorld()->GetGameState<APDGameStateBase>();

	if (IsValid(GS))
	{
		GS->OnGameResultChanged.AddUObject(this, &ThisClass::HandleGameResultChanged);

		HandleGameResultChanged();
	}

	// 게임 입력 모드 설정
	FInputModeGameOnly Mode;
	SetInputMode(Mode);

	bShowMouseCursor = false;

	// HUD 생성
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
		UEnhancedInputLocalPlayerSubsystem* Subsystem = LocalPlayer->GetSubsystem<UEnhancedInputLocalPlayerSubsystem>();

		if (Subsystem && InputMappingContext)
		{
			Subsystem->AddMappingContext(InputMappingContext, 0);
		}
	}

	// 상점 UI 생성 및 초기화
	if (ShopPresenterClass)
	{
		ShopPresenter = NewObject<UShopPresenter>(this, ShopPresenterClass);
	}

	if (IsValid(ShopPresenter))
	{
		ShopPresenter->DoInitialize(this);

		ShopPresenter->OnItemWidgetClicked.AddUObject(this, &ThisClass::HandleItemClicked);
	}
	else
	{
		UE_LOG(LogTemp, Error, TEXT("APDPlayerController::BeginPlay // ShopPresenter is Null"));
	}

	// PlayerState 초기화 확인
	NotifyPlayerStateReady();
}

void APDPlayerController::SetupInputComponent()
{
	Super::SetupInputComponent();

	UEnhancedInputComponent* EnhancedInputComponent = Cast<UEnhancedInputComponent>(InputComponent);

	if (!EnhancedInputComponent)
	{
		UE_LOG(LogTemp, Warning, TEXT("EnhancedInputComponent is nullptr"));
		return;
	}

	// 상점 열기 / 닫기 (T)
	if (ToggleShopAction)
	{
		EnhancedInputComponent->BindAction(
			ToggleShopAction,
			ETriggerEvent::Started,
			this,
			&ThisClass::ToggleShop
		);
	}

	// 일시정지 메뉴 열기 / 닫기 (Esc)
	if (TogglePauseMenuAction)
	{
		EnhancedInputComponent->BindAction(
			TogglePauseMenuAction,
			ETriggerEvent::Started,
			this,
			&ThisClass::TogglePauseMenu
		);
	}
}

void APDPlayerController::OnRep_PlayerState()
{
	Super::OnRep_PlayerState();

	NotifyPlayerStateReady();
}

void APDPlayerController::NotifyPlayerStateReady()
{
	APDPlayerState* CurrentPlayerState = GetPlayerState<APDPlayerState>();

	if (!IsValid(CurrentPlayerState))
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

	// 상점 UI에서 Esc 메뉴 못 열게 하기
	if (IsValid(ShopPresenter) && ShopPresenter->IsShopOpen())
	{
		return;
	}

	// 열려 있으면 닫음
	if (IsPauseMenuOpen())
	{
		ClosePauseMenu();
		return;
	}

	if (!PauseMenuWidgetClass)
	{
		UE_LOG(LogTemp, Warning, TEXT("PauseMenuWidgetClass is nullptr"));
		return;
	}

	if (!PauseMenuWidget)
	{
		PauseMenuWidget = CreateWidget<UUserWidget>(this, PauseMenuWidgetClass);
	}

	if (!IsValid(PauseMenuWidget))
	{
		UE_LOG(LogTemp, Warning, TEXT("Failed to create PauseMenuWidget"));
		return;
	}

	PauseMenuWidget->AddToViewport();

	bShowMouseCursor = true;

	SetIgnoreMoveInput(true);
	SetIgnoreLookInput(true);

	FInputModeGameAndUI InputMode;
	InputMode.SetWidgetToFocus(PauseMenuWidget->TakeWidget());
	InputMode.SetLockMouseToViewportBehavior(EMouseLockMode::DoNotLock);

	SetInputMode(InputMode);
}

void APDPlayerController::ClosePauseMenu()
{
	if (!IsLocalController())
	{
		return;
	}

	if (IsPauseMenuOpen())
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
	if (ItemId.IsNone())
	{
		return;
	}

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

	// 무기 DataTable 설정
	WeaponComponent->SetWeaponDataTable(WeaponDataTable);

	// 기본 인벤토리 초기화
	PDPlayerState->InitializeDefaultInventory();

	// 기본 보조무기 장착
	WeaponComponent->EquipWeapon(EWeaponSlot::Secondary);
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

	const EGameResult GameResult = GS->GetGameResult();

	if (GameResult == EGameResult::None)
	{
		return;
	}

	if (!ResultScreenWidgetClass)
	{
		UE_LOG(LogTemp, Warning, TEXT("ResultScreenWidgetClass is nullptr"));
		return;
	}

	// 결과 화면
	if (!ResultScreenWidget)
	{
		ResultScreenWidget = CreateWidget<UUserWidget>(this, ResultScreenWidgetClass);
	}

	if (!IsValid(ResultScreenWidget))
	{
		UE_LOG(LogTemp, Warning, TEXT("Failed to create ResultScreenWidget"));
		return;
	}

	// 결과 메시지 설정
	UTextBlock* ResultMessage = Cast<UTextBlock>(ResultScreenWidget->GetWidgetFromName(TEXT("Text_ResultMessage")));

	if (IsValid(ResultMessage))
	{
		switch (GameResult)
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

	// 게임 입력 차단 및 UI 입력 설정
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
	if (!HasAuthority())
	{
		return;
	}

	if (ItemId.IsNone() || !IsValid(ShopItemDataTable))
	{
		UE_LOG(LogTemp, Error, TEXT("Server_TryPurchaseItem // Invalid ItemId or DataTable"));
		return;
	}

	// 상품 조회
	TArray<FShopItemData*> AllShopItems;
	ShopItemDataTable->GetAllRows<FShopItemData>(TEXT("Server_TryPurchaseItem"), AllShopItems);

	const FShopItemData* FoundItem = nullptr;
	for (const FShopItemData* ItemData : AllShopItems)
	{
		if (ItemData && ItemData->ItemId == ItemId)
		{
			FoundItem = ItemData;
			break;
		}
	}

	if (!FoundItem)
	{
		UE_LOG(LogTemp, Warning, TEXT("Server_TryPurchaseItem // Item Not Found: %s"), *ItemId.ToString());
		return;
	}

	// 현재는 무기 구매만 처리
	if (FoundItem->ItemType != EShopItemType::Weapon)
	{
		UE_LOG(LogTemp, Warning, TEXT("Server_TryPurchaseItem // Unsupported Item Type"));
		return;
	}

	// 가격 검증
	if (FoundItem->Price < 0)
	{
		UE_LOG(LogTemp, Warning, TEXT("Server_TryPurchaseItem // Invalid Price: %d"), FoundItem->Price);
		return;
	}

	// 무기 종류 검증
	const bool bIsPrimaryWeapon =
		FoundItem->WeaponType == EWeaponType::AssaultRifle ||
		FoundItem->WeaponType == EWeaponType::Shotgun ||
		FoundItem->WeaponType == EWeaponType::SniperRifle;

	if (!bIsPrimaryWeapon || !FoundItem->WeaponeActor)
	{
		UE_LOG(LogTemp, Warning, TEXT("Server_TryPurchaseItem // Invalid Weapon Data"));
		return;
	}

	// PlayerState 확인
	APDPlayerState* PDPlayerState = GetPlayerState<APDPlayerState>();

	if (!IsValid(PDPlayerState))
	{
		return;
	}

	// 보유 골드 확인
	if (PDPlayerState->GetGold() < FoundItem->Price)
	{
		UE_LOG(LogTemp, Warning, TEXT("Server_TryPurchaseItem // Not Enough Gold"));
		return;
	}

	// 인벤토리 확인
	UPDInventoryComponent* Inventory = PDPlayerState->GetInventoryComponent();

	if (!IsValid(Inventory))
	{
		UE_LOG(LogTemp, Error, TEXT("Server_TryPurchaseItem // Inventory Not Found"));
		return;
	}

	// 이미 보유한 무기인지 확인
	if (Inventory->HasWeapon(ItemId))
	{
		UE_LOG(LogTemp, Warning, TEXT("Server_TryPurchaseItem // Already Owned: %s"), *ItemId.ToString());
		return;
	}

	// 캐릭터 및 WeaponComponent 사전 검증
	APDPlayerCharacter* PlayerCharacter = Cast<APDPlayerCharacter>(GetPawn());

	if (!IsValid(PlayerCharacter))
	{
		UE_LOG(LogTemp, Error, TEXT("Server_TryPurchaseItem // PlayerCharacter Not Found"));
		return;
	}

	UPDWeaponComponent* WeaponComponent = PlayerCharacter->GetWeaponComponent();

	if (!IsValid(WeaponComponent))
	{
		UE_LOG(LogTemp, Error, TEXT("Server_TryPurchaseItem // WeaponComponent Not Found"));
		return;
	}

	// 인벤토리에 무기 등록
	if (!Inventory->AddWeapon(ItemId))
	{
		UE_LOG(LogTemp, Warning, TEXT("Server_TryPurchaseItem // Add Weapon Failed"));
		return;
	}

	// 골드 차감
	if (FoundItem->Price > 0 && !PDPlayerState->TrySpendGold(FoundItem->Price))
	{
		// 골드 차감 실패 시 인벤토리 등록 취소
		Inventory->RemoveWeapon(ItemId);

		UE_LOG(LogTemp, Warning, TEXT("Server_TryPurchaseItem // Spend Gold Failed"));
		return;
	}

	// 주무기 교체
	if (!WeaponComponent->ReplacePrimaryWeapon(FoundItem->WeaponType, ItemId))
	{
		UE_LOG(LogTemp, Warning, TEXT("Server_TryPurchaseItem // Replace Primary Weapon Failed"));
		return;
	}
}

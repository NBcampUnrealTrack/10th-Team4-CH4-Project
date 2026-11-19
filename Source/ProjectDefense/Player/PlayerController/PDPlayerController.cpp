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
#include "UI/PDBunkerHealthWidget.h"
#include "Context/ItemContext.h"
#include "HAL/PlatformApplicationMisc.h"
#include "Core/GameStateBase/PDGameStateBase.h"
#include "Core/GameInstance/PDGameInstance.h"
#include "Subsystems/ImportantObjectsCache.h"
#include "Actor/Bunker/Bunker.h"
#include "Actor/Bunker/Mortar.h"
#include "Camera/PlayerCameraManager.h"

APDPlayerController::APDPlayerController()
{
}

bool APDPlayerController::IsShopOpen() const
{
	return IsValid(ShopPresenter) && ShopPresenter->IsShopOpen();
}

bool APDPlayerController::IsPauseMenuOpen() const
{
	return IsValid(PauseMenuWidget) && PauseMenuWidget->IsInViewport();
}

void APDPlayerController::ServerRPCUseMortar_Implementation()
{
	UImportantObjectsCache* Cache = GetWorld()->GetSubsystem<UImportantObjectsCache>();

	ABunker* Bunker = Cache ? Cache->GetBunker() : nullptr;
	if (!IsValid(Bunker) || !Bunker->IsAlive())
	{
		return;
	}

	AMortar* Mortar = Bunker->GetInstalledMortar();
	if (IsValid(Mortar))
	{
		Mortar->TryUseMortar();
	}
}

void APDPlayerController::ClientRPCPlayDamaged_Implementation()
{
	if (!IsLocalController())
	{
		return;
	}

	if (PlayerCameraManager && DamageCameraShakeClass)
	{
		PlayerCameraManager->StartCameraShake(DamageCameraShakeClass, DamageCameraShakeScale);
	}

	PlayDamageScreenEffect();
}

void APDPlayerController::BeginPlay()
{
	Super::BeginPlay();

	if (PlayerCameraManager)
	{
		// 시야 제한
		PlayerCameraManager->ViewPitchMin = -40.0f;
	}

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

			// 벙커 위젯
			UPDBunkerHealthWidget* BunkerHealthWidget = Cast<UPDBunkerHealthWidget>(PlayerHUD->GetWidgetFromName(TEXT("BunkerHealthWidget")));

			if (IsValid(BunkerHealthWidget))
			{
				// 벙커 캐시
				UImportantObjectsCache* Cache = GetWorld()->GetSubsystem<UImportantObjectsCache>();

				if (IsValid(Cache))
				{
					ABunker* Bunker = Cache->GetBunker();

					if (IsValid(Bunker))
					{
						BunkerHealthWidget->SetBunker(Bunker);
					}
					else
					{
						UE_LOG(LogTemp, Warning, TEXT("Bunker is nullptr"));
					}
				}
			}
			else
			{
				UE_LOG(LogTemp, Warning, TEXT("BunkerHealthWidget is nullptr"));
			}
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
		APDPlayerCharacter* PlayerCharacter = Cast<APDPlayerCharacter>(GetPawn());

		// 재장전 중에는 상점 열기 차단
		if (!IsValid(PlayerCharacter) || PlayerCharacter->IsReloading())
		{
			return;
		}

		PlayerCharacter->StopFiring();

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
	if (IsShopOpen())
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

	if (APDPlayerCharacter* PlayerCharacter = Cast<APDPlayerCharacter>(GetPawn()))
	{
		PlayerCharacter->StopFiring();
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

	// 결과 화면 표시 전 상점 닫기
	if (IsShopOpen())
	{
		ShopPresenter->CloseShop();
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

	// 공통 가격 검증
	if (FoundItem->Price < 0)
	{
		UE_LOG(LogTemp, Warning, TEXT("Server_TryPurchaseItem // Invalid Price"));
		return;
	}

	// 상품 종류에 따른 구매 처리
	bool bPurchaseSuccess = false;

	switch (FoundItem->ItemType)
	{
	case EShopItemType::Weapon:
		bPurchaseSuccess = PurchaseWeapon(*FoundItem);
		break;

	case EShopItemType::Consume:
		bPurchaseSuccess = PurchaseConsumeItem(*FoundItem);
		break;

	case EShopItemType::Bullet:
		bPurchaseSuccess = PurchaseBulletItem(*FoundItem);
		break;

	case EShopItemType::Stat:
		bPurchaseSuccess = PurchaseStatItem(*FoundItem);
		break;

	default:
		UE_LOG(LogTemp, Warning, TEXT("Server_TryPurchaseItem // Unknown Item Type"));
		return;
	}

	if (!bPurchaseSuccess)
	{
		UE_LOG(LogTemp, Warning, TEXT("Server_TryPurchaseItem // Purchase Failed: %s"), *ItemId.ToString());
	}
}

bool APDPlayerController::ValidateWeaponItem(const FShopItemData& ItemData) const
{
	const bool bIsPrimaryWeapon =
		ItemData.WeaponType == EWeaponType::AssaultRifle ||
		ItemData.WeaponType == EWeaponType::Shotgun ||
		ItemData.WeaponType == EWeaponType::SniperRifle;

	if (!bIsPrimaryWeapon || !ItemData.WeaponeActor)
	{
		UE_LOG(LogTemp, Warning, TEXT("ValidateWeaponItem // Invalid Weapon Data"));
		return false;
	}

	return true;
}

bool APDPlayerController::PurchaseWeapon(const FShopItemData& ItemData)
{
	if (!ValidateWeaponItem(ItemData))
	{
		return false;
	}

	APDPlayerState* PDPlayerState = GetPlayerState<APDPlayerState>();

	if (!IsValid(PDPlayerState))
	{
		return false;
	}

	UPDInventoryComponent* Inventory = PDPlayerState->GetInventoryComponent();

	if (!IsValid(Inventory))
	{
		return false;
	}

	APDPlayerCharacter* PlayerCharacter = Cast<APDPlayerCharacter>(GetPawn());

	if (!IsValid(PlayerCharacter))
	{
		return false;
	}

	UPDWeaponComponent* WeaponComponent = PlayerCharacter->GetWeaponComponent();

	if (!IsValid(WeaponComponent))
	{
		return false;
	}

	// 보유한 무기는 교체
	if (Inventory->HasWeapon(ItemData.ItemId))
	{
		WeaponComponent->ReplacePrimaryWeapon(ItemData.WeaponType, ItemData.ItemId);
		return true;
	}

	if (PDPlayerState->GetGold() < ItemData.Price)
	{
		return false;
	}

	// 인벤토리 등록
	if (!Inventory->AddWeapon(ItemData.ItemId))
	{
		return false;
	}

	// 골드 차감
	if (ItemData.Price > 0 && !PDPlayerState->TrySpendGold(ItemData.Price))
	{
		Inventory->RemoveWeapon(ItemData.ItemId);
		return false;
	}

	// 주무기 교체
	if (!WeaponComponent->ReplacePrimaryWeapon(ItemData.WeaponType, ItemData.ItemId))
	{
		Inventory->RemoveWeapon(ItemData.ItemId);
		return false;
	}

	// 최초 구매시	 예비 탄약 지급
	if (!WeaponComponent->AddInitialReserveAmmo(ItemData.ItemId))
	{
		UE_LOG(LogTemp, Warning, TEXT("[Weapon] Failed to add initial reserve ammo: %s"), *ItemData.ItemId.ToString());
	}

	return true;
}

bool APDPlayerController::PurchaseConsumeItem(const FShopItemData& ItemData)
{
	if (!HasAuthority())
	{
		return false;
	}

	if (ItemData.ItemId.IsNone() || ItemData.Amount <= 0 || ItemData.Price < 0)
	{
		return false;
	}

	APDPlayerState* PS = GetPlayerState<APDPlayerState>();

	if (!IsValid(PS))
	{
		return false;
	}

	UPDInventoryComponent* Inventory = PS->GetInventoryComponent();

	if (!IsValid(Inventory))
	{
		return false;
	}

	// 골드 확인
	if (PS->GetGold() < ItemData.Price)
	{
		return false;
	}

	// 소모품 추가
	if (!Inventory->AddConsumeItem(ItemData.ItemId, ItemData.Amount))
	{
		return false;
	}

	// 골드 차감
	if (!PS->TrySpendGold(ItemData.Price))
	{
		// 골드 차감 실패 시 소모품 추가 취소
		Inventory->UseConsumeItem(ItemData.ItemId, ItemData.Amount);
		return false;
	}

	return true;
}

bool APDPlayerController::PurchaseBulletItem(const FShopItemData& ItemData)
{
	if (!HasAuthority())
	{
		UE_LOG(LogTemp, Warning, TEXT("[PurchaseBulletItem] 실패: 서버 권한이 없음"));
		return false;
	}

	// 상품 데이터 검증
	if (ItemData.ItemId.IsNone() || ItemData.Amount <= 0 || ItemData.Price < 0)
	{
		UE_LOG(LogTemp, Warning,
			TEXT("[PurchaseBulletItem] 실패: 상품 데이터 오류 | ItemId: %s | Amount: %d | Price: %d"),
			*ItemData.ItemId.ToString(), ItemData.Amount, ItemData.Price);
		return false;
	}

	if (ItemData.ItemId == FName(TEXT("B00")))
	{
		UE_LOG(LogTemp, Warning,
			TEXT("[PurchaseBulletItem] 실패: 구매할 수 없는 탄약 ID | ItemId: %s"),
			*ItemData.ItemId.ToString());
		return false;
	}

	APDPlayerState* PS = GetPlayerState<APDPlayerState>();

	if (!IsValid(PS))
	{
		UE_LOG(LogTemp, Error, TEXT("[PurchaseBulletItem] 실패: PlayerState가 유효하지 않음"));
		return false;
	}

	UPDInventoryComponent* Inventory = PS->GetInventoryComponent();

	if (!IsValid(Inventory))
	{
		UE_LOG(LogTemp, Error, TEXT("[PurchaseBulletItem] 실패: InventoryComponent가 유효하지 않음"));
		return false;
	}

	// 골드 확인
	const int32 CurrentGold = PS->GetGold();

	if (CurrentGold < ItemData.Price)
	{
		UE_LOG(LogTemp, Warning,
			TEXT("[PurchaseBulletItem] 실패: 골드 부족 | 보유 골드: %d | 필요 골드: %d"),
			CurrentGold, ItemData.Price);
		return false;
	}

	// 탄약 추가
	if (!Inventory->AddAmmo(ItemData.ItemId, ItemData.Amount))
	{
		UE_LOG(LogTemp, Error,
			TEXT("[PurchaseBulletItem] 실패: 탄약 추가 실패 | ItemId: %s | Amount: %d"),
			*ItemData.ItemId.ToString(), ItemData.Amount);
		return false;
	}

	// 골드 차감
	if (!PS->TrySpendGold(ItemData.Price))
	{
		UE_LOG(LogTemp, Error,
			TEXT("[PurchaseBulletItem] 실패: 골드 차감 실패 | ItemId: %s | Price: %d | 탄약 롤백 시도"),
			*ItemData.ItemId.ToString(), ItemData.Price);

		// 골드 차감 실패 시 탄약 추가 취소
		if (!Inventory->UseAmmo(ItemData.ItemId, ItemData.Amount))
		{
			UE_LOG(LogTemp, Error,
				TEXT("[PurchaseBulletItem] 심각한 오류: 탄약 롤백 실패 | ItemId: %s | Amount: %d"),
				*ItemData.ItemId.ToString(), ItemData.Amount);
		}

		return false;
	}

	UE_LOG(LogTemp, Log,
		TEXT("[PurchaseBulletItem] 구매 성공 | ItemId: %s | Amount: %d | Price: %d | 남은 골드: %d"),
		*ItemData.ItemId.ToString(), ItemData.Amount, ItemData.Price, PS->GetGold());

	return true;
}

bool APDPlayerController::PurchaseStatItem(const FShopItemData& ItemData)
{
	// 서버 권한 확인
	if (!HasAuthority())
	{
		return false;
	}

	// 상품 데이터 검증
	if (ItemData.ItemId.IsNone() ||
		ItemData.Amount <= 0 ||
		ItemData.Price < 0 ||
		ItemData.BunkerStatType == EBunkerStatType::None)
	{
		UE_LOG(LogTemp, Warning, TEXT("[PurchaseStatItem] 실패: 상품 데이터 오류"));
		return false;
	}

	// 월드 서브시스템에서 벙커 참조 획득
	UImportantObjectsCache* Cache = GetWorld()->GetSubsystem<UImportantObjectsCache>();

	if (!IsValid(Cache))
	{
		return false;
	}

	ABunker* Bunker = Cache->GetBunker();

	if (!IsValid(Bunker))
	{
		UE_LOG(LogTemp, Warning, TEXT("[PurchaseStatItem] 실패: 벙커가 유효하지 않음"));
		return false;
	}

	// 벙커 상태 확인
	if (Bunker->GetBunkerState() == EBunkerState::Destroyed)
	{
		UE_LOG(LogTemp, Warning, TEXT("[PurchaseStatItem] 실패: 벙커가 파괴된 상태"));
		return false;
	}

	// 박격포 구매 제한
	AMortar* InstalledMortar = Bunker->GetInstalledMortar();

	if (ItemData.BunkerStatType == EBunkerStatType::Mortar)
	{
		if (IsValid(InstalledMortar))
		{
			UE_LOG(LogTemp, Warning, TEXT("[PurchaseStatItem] 실패: 박격포가 이미 설치되어 있음"));
			return false;
		}
	}

	if (ItemData.BunkerStatType == EBunkerStatType::MortarAmmo)
	{
		if (!IsValid(InstalledMortar))
		{
			UE_LOG(LogTemp, Warning, TEXT("[PurchaseStatItem] 실패: 박격포가 설치되어 있지 않음"));
			return false;
		}
	}

	// 골드 확인
	APDPlayerState* PS = GetPlayerState<APDPlayerState>();

	if (!IsValid(PS))
	{
		return false;
	}

	if (PS->GetGold() < ItemData.Price)
	{
		UE_LOG(LogTemp, Warning, TEXT("[PurchaseStatItem] 실패: 골드 부족"));
		return false;
	}

	// 골드 차감
	if (!PS->TrySpendGold(ItemData.Price))
	{
		UE_LOG(LogTemp, Error, TEXT("[PurchaseStatItem] 실패: 골드 차감 실패"));
		return false;
	}

	// 벙커 능력치 적용
	Bunker->ApplyBunkerStat(ItemData.BunkerStatType, static_cast<float>(ItemData.Amount));

	// 박격포 구매 후 실제 설치 여부 확인
	if (ItemData.BunkerStatType == EBunkerStatType::Mortar)
	{
		if (IsValid(Bunker->GetInstalledMortar()))
		{
			APDGameStateBase* PDGS = GetWorld()->GetGameState<APDGameStateBase>();

			if (IsValid(PDGS))
			{
				PDGS->SetMortarInstall(true);
			}
		}

	}

	UE_LOG(LogTemp, Log, TEXT("[PurchaseStatItem] 구매 성공 | ItemId: %s | 남은 골드: %d"), *ItemData.ItemId.ToString(), PS->GetGold());

	return true;
}